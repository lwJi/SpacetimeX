#if defined(AMREX_USE_GPU) && defined(__CUDACC__) && !defined(CCTK_DEBUG)
#define Z4C_BLOCK_RHS
#endif

namespace Pack {
constexpr int pitch = 208;
constexpr int w = 0, lapse = w + 10, g = lapse + 10;
constexpr int shift = g + 6 * 5, kh = shift + 3 * 6, gt = kh + 4;
constexpr int theta = gt + 3 * 4, at = theta + 4, size = at + 6;

using triple = std::array<CCTK_REAL, 3>;
using metric = std::array<const CCTK_REAL *, 6>;

inline ARITH_DEVICE ARITH_INLINE CCTK_REAL
row_deriv(const CCTK_REAL *const f, const int step, const CCTK_REAL invh) {
  return ((-1.0/280) * (f[4*step] - f[-4*step]) +
          (4.0/105) * (f[3*step] - f[-3*step]) -
          (1.0/5) * (f[2*step] - f[-2*step]) +
          (4.0/5) * (f[step] - f[-step])) * invh;
}

struct line_result {
  CCTK_REAL d, dd, ko;
};

// The centered second derivative and KO share the symmetric pairs.
// Subtract the constant mode before combining the pairs.
template <bool hessian>
inline ARITH_DEVICE ARITH_INLINE line_result
line(const CCTK_REAL *const f, const int s, const CCTK_REAL invh) {
  const CCTK_REAL c = 2*f[0];
  const CCTK_REAL a1 = f[s] + f[-s] - c;
  const CCTK_REAL a2 = f[2*s] + f[-2*s] - c;
  const CCTK_REAL a3 = f[3*s] + f[-3*s] - c;
  const CCTK_REAL ko = (a3 - 6*a2 + 15*a1)*invh;
  CCTK_REAL dd = 0;
  if constexpr (hessian) {
    const CCTK_REAL a4 = f[4*s] + f[-4*s] - c;
    dd = ((-1.0/560)*a4 + (8.0/315)*a3 - (1.0/5)*a2 + (8.0/5)*a1)
         * (invh*invh);
  }
  return {row_deriv(f, s, invh), dd, ko};
}

struct stencil_match {
  bool fd, ko;
};

// Check the impulse responses of the linked FiniteDiffX operators once.
// Test KO separately so a different normalization need not disable packing.
stencil_match check_stencils(const cGH *const cctkGH) {
  const GF3D2layout layout({0, 0, 0}, {17, 17, 17});
  const amrex::Box box(amrex::IntVect(0, 0, 0), amrex::IntVect(16, 16, 16));
  amrex::FArrayBox probe(box, 3, amrex::The_Managed_Arena());
  CCTK_REAL *const values = probe.dataPtr(0);
  CCTK_REAL *const error = probe.dataPtr(1);
  CCTK_REAL *const ko_error = probe.dataPtr(2);
  const CCTK_REAL *const f = values;
  const triple invh{1.0, 0.5, 0.25};
  const vect<int, 3> lo{4, 4, 4}, hi{13, 13, 13};
  const Loop::GridDescBaseDevice grid(cctkGH);
  grid.loop_box_device<0, 0, 0>(
      lo, hi, layout.imin, layout.imax,
      [=] ARITH_DEVICE(const PointDesc &p) ARITH_INLINE {
        const int q = layout.linear(p.i, p.j, p.k);
        values[q] = q == layout.linear(8, 8, 8) ? 1.0 : 0.0;
        error[q] = ko_error[q] = 0;
      });
  grid.loop_box_device<0, 0, 0>(
      lo, hi, lo, hi, [=] ARITH_DEVICE(const PointDesc &p) ARITH_INLINE {
        const int i = p.i, j = p.j, k = p.k;
        const int q = layout.linear(i, j, k);
        const auto x = line<true>(f + q, 1, invh[0]);
        const auto y = line<true>(f + q, layout.dj, invh[1]);
        const auto z = line<true>(f + q, layout.dk, invh[2]);
        error[q] =
            fabs(x.d - fd_1st<8, 1>(layout, f, i, j, k, invh)) +
            fabs(y.d - fd_1st<8, 2>(layout, f, i, j, k, invh)) +
            fabs(z.d - fd_1st<8, 3>(layout, f, i, j, k, invh)) +
            fabs(x.dd - fd_2nd<8, 1, 1>(layout, f, i, j, k, invh)) +
            fabs(y.dd - fd_2nd<8, 2, 2>(layout, f, i, j, k, invh)) +
            fabs(z.dd - fd_2nd<8, 3, 3>(layout, f, i, j, k, invh));
        ko_error[q] =
            fabs((x.ko + y.ko + z.ko)/64 - calc_diss<4>(layout, f, i, j, k, invh));
      });
#ifdef AMREX_USE_GPU
  amrex::Gpu::streamSynchronize();
#endif
  stencil_match match{true, true};
  constexpr auto tol = 32*std::numeric_limits<CCTK_REAL>::epsilon();
  for (int q = 0; q < layout.np; ++q) {
    match.fd &= error[q] <= tol;
    match.ko &= ko_error[q] <= tol;
  }
  if (!match.fd)
    CCTK_INFO("Packed derivative mismatch; using FiniteDiffX");
  else if (!match.ko)
    CCTK_INFO("Using FiniteDiffX dissipation in the packed RHS");
  return match;
}

template <std::size_t N>
inline ARITH_DEVICE ARITH_INLINE const CCTK_REAL *
field(const std::array<const CCTK_REAL *, N> &u, const int a) {
  const CCTK_REAL *ptr = u[0];
#pragma unroll
  for (int b = 1; b < int(N); ++b)
    if (a == b)
      ptr = u[b];
  return ptr;
}

} // namespace Pack

#ifdef Z4C_BLOCK_RHS
#include "rhs_block.hxx"
#endif

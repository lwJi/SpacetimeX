#include <cctk.h>
#include <cctk_Arguments.h>
#include <cctk_Parameters.h>
#include <loop_device.hxx>
#include <carpetx_rk.hxx>

#include <array>
#include <cmath>

#include <cformx.hxx>

namespace Z4cowGPU {
using namespace Arith;
using namespace Loop;
using namespace CFormX;

using sym_tensor = std::array<CCTK_REAL, 6>;

inline ARITH_DEVICE ARITH_INLINE CCTK_REAL
volume_factor(const CCTK_REAL det) {
#if defined(__CUDA_ARCH__)
  if (det > 0)
    return ::rcbrt(double(det));
#endif
  return Power(cbrt(sqrt(CCTK_REAL(1) / det)), 2);
}

// Det(g)=1 followed by tr_g(A)=0, as in Z4cowGPU_enforce.hxx.
inline ARITH_DEVICE ARITH_INLINE void
project_pair(sym_tensor &g, sym_tensor &a) {
  const auto det = -(Power(g[2], 2) * g[3]) + 2 * g[1] * g[2] * g[4] -
                   g[0] * Power(g[4], 2) - Power(g[1], 2) * g[5] + g[0] * g[3] * g[5];
  const auto factor = volume_factor(det);
#pragma unroll
  for (int v = 0; v < 6; ++v)
    g[v] *= factor;
  const auto tr =
      a[0] * (-Power(g[4], 2) + g[3]*g[5]) +
      2*a[1] * (g[2]*g[4] - g[1]*g[5]) +
      2*a[2] * (-(g[2]*g[3]) + g[1]*g[4]) +
      a[3] * (-Power(g[2], 2) + g[0]*g[5]) +
      2*a[4] * (g[1]*g[2] - g[0]*g[4]) +
      a[5] * (-Power(g[1], 2) + g[0]*g[3]);
  const auto tr3 = tr * (1.0/3.0);
#pragma unroll
  for (int v = 0; v < 6; ++v)
    a[v] -= tr3 * g[v];
}

template <int stage>
void advance_interior(const amrex::Box &box, amrex::FArrayBox &state,
                      const amrex::FArrayBox &slope, amrex::FArrayBox &old,
                      amrex::FArrayBox &acc, const CCTK_REAL dt,
                      const CCTK_REAL inc, const CCTK_REAL weight) {
  DECLARE_CCTK_PARAMETERS;
  auto *const u = state.dataPtr();
  const auto *const f = slope.dataPtr();
  auto *const base = old.dataPtr();
  auto *const sum = acc.dataPtr();
  // The integrator checks matching fab boxes and 32-bit offsets.
  const auto fab = state.box();
  const int stride = int(fab.numPts());
  const int sx = fab.length(0), sy = fab.length(1);
  const int i0 = fab.smallEnd(0), j0 = fab.smallEnd(1);
  const CCTK_REAL wf = W_floor, af = alphaG_floor;
  const int top = box.bigEnd(2) - fab.smallEnd(2), k0 = box.smallEnd(2);
  amrex::ParallelFor<128>(
      box, [=] AMREX_GPU_DEVICE(int i, int j, int plane) noexcept {
        const int k = top - (plane - k0);
        const int q = i - i0 + sx*(j - j0 + sy*k);
        // state and state_rhs have identical component order (interface.ccl).
        sym_tensor g, a;
#pragma unroll
        for (int v = 0; v < 6; ++v) {
          const int l = q + (1+v)*stride, r = q + (8+v)*stride;
          g[v] = CarpetX::rk4_advance<stage>(
              u[l], f[l], base[l], sum[l], dt, inc, weight);
          a[v] = CarpetX::rk4_advance<stage>(
              u[r], f[r], base[r], sum[r], dt, inc, weight);
        }
        project_pair(g, a);
#pragma unroll
        for (int v = 0; v < 6; ++v) {
          u[q + (1+v)*stride] = g[v];
          u[q + (8+v)*stride] = a[v];
        }
#pragma unroll
        for (int t = 0; t < 10; ++t) {
          const int n = t == 0 ? 0 : t == 1 ? 7 : t+12;
          const int r = q + n*stride;
          const auto y = CarpetX::rk4_advance<stage>(
              u[r], f[r], base[r], sum[r], dt, inc, weight);
          u[r] = n == 0 ? fmax(wf, y) : n == 18 ? fmax(af, y) : y;
        }
      });
}

void advance_and_project(const amrex::Box &box, amrex::FArrayBox &state,
                         const amrex::FArrayBox &slope, amrex::FArrayBox &old,
                         amrex::FArrayBox &acc, int stage, CCTK_REAL dt,
                         CCTK_REAL inc, CCTK_REAL weight) {
  using CarpetX::rk4_saved_base;
  using CarpetX::rk4_saved_slope;
  assert(state.nComp() == 22 &&
         ((stage >= 0 && stage < 3) || stage == rk4_saved_base || stage == rk4_saved_slope));
  const auto update = stage == rk4_saved_base ? advance_interior<rk4_saved_base>
                    : stage == rk4_saved_slope ? advance_interior<rk4_saved_slope>
                    : stage == 0 ? advance_interior<0>
                    : stage == 1 ? advance_interior<1> : advance_interior<2>;
  update(box, state, slope, old, acc, dt, inc, weight);
}

extern "C" void Z4cowGPU_Enforce(CCTK_ARGUMENTS) {
  DECLARE_CCTK_ARGUMENTS_Z4cowGPU_Enforce;
  DECLARE_CCTK_PARAMETERS;

  const GF3D2layout layout2(cctkGH, {0, 0, 0});

  // Output grid functions
  const std::array<CCTK_REAL *, 6> gf_gamt{gammatxx, gammatxy, gammatxz,
                                      gammatyy, gammatyz, gammatzz};
  const std::array<CCTK_REAL *, 6> gf_exAt{Atxx, Atxy, Atxz, Atyy, Atyz, Atzz};
  CCTK_REAL *gf_alpha = alphaG;

  // Parameters
  const CCTK_REAL cWfloor = W_floor;
  const CCTK_REAL calphafloor = alphaG_floor;

  // Loop
  const Loop::GridDescBaseDevice grid(cctkGH);

  // PROBE: with probe_enforce_adm = no a call that enforces the whole box runs
  // the generated kernel of the base commit. A call after the fused update,
  // which enforces the ghost shells only, has no generated kernel and stays.
  if (!probe_enforce_adm && CarpetX::projected_interior() != W) {
#include "../wolfram/Z4cowGPU_enforce.hxx"
    return;
  }

  const auto enforce = [=] ARITH_DEVICE(int q) ARITH_INLINE {
    sym_tensor g, a;
#pragma unroll
    for (int v = 0; v < 6; ++v) {
      g[v] = gf_gamt[v][q];
      a[v] = gf_exAt[v][q];
    }
    project_pair(g, a);
#pragma unroll
    for (int v = 0; v < 6; ++v) {
      gf_gamt[v][q] = g[v];
      gf_exAt[v][q] = a[v];
    }
    W[q] = fmax(cWfloor, W[q]);
    gf_alpha[q] = fmax(calphafloor, gf_alpha[q]);
  };
  if (CarpetX::projected_interior() != W) {
    grid.loop_all_device<0, 0, 0>(
        grid.nghostzones, [=] ARITH_DEVICE(const PointDesc &p) ARITH_INLINE {
          enforce(layout2.linear(p.i, p.j, p.k));
        });
    return;
  }

  // Peeling z, y, then x gives full rows wherever possible. Concatenate
  // the lower and upper strips so even the four-wide x faces fill warps.
  vect<int, 3> lo, hi, begin, end;
  grid.box_int<0, 0, 0>(grid.nghostzones, lo, hi);
  grid.box_all<0, 0, 0>(grid.nghostzones, begin, end);
  for (int d = 2; d >= 0; --d) {
    auto limit = end;
    limit[d] -= hi[d] - lo[d];
    const int split = lo[d];
    const int offset = (hi[d] - lo[d]) * (d == 0 ? 1 : d == 1 ? layout2.dj : layout2.dk);
    grid.loop_box_device<0, 0, 0>(
        begin, limit, begin, limit, [=] ARITH_DEVICE(const PointDesc &p) ARITH_INLINE {
          const int pos = d == 0 ? p.i : d == 1 ? p.j : p.k;
          enforce(layout2.linear(p.i, p.j, p.k) + (pos < split ? 0 : offset));
        });
    begin[d] = lo[d];
    end[d] = hi[d];
  }
}

extern "C" void Z4cowGPU_EnforceADM(CCTK_ARGUMENTS) {
  DECLARE_CCTK_ARGUMENTS_Z4cowGPU_EnforceADM;
  DECLARE_CCTK_PARAMETERS;

  const GF3D2layout layout2(cctkGH, {0, 0, 0});

  CCTK_REAL *const gamt11 = gammatxx, *const gamt12 = gammatxy, *const gamt13 = gammatxz;
  CCTK_REAL *const gamt22 = gammatyy, *const gamt23 = gammatyz, *const gamt33 = gammatzz;
  CCTK_REAL *const exAt11 = Atxx, *const exAt12 = Atxy, *const exAt13 = Atxz;
  CCTK_REAL *const exAt22 = Atyy, *const exAt23 = Atyz, *const exAt33 = Atzz;
  CCTK_REAL *const alpha = alphaG;
  const CCTK_REAL *const exKh = Kh;
  const CCTK_REAL *const beta1 = betaGx, *const beta2 = betaGy, *const beta3 = betaGz;

  const CCTK_REAL cWfloor = W_floor;
  const CCTK_REAL calphafloor = alphaG_floor;

  const Loop::GridDescBaseDevice grid(cctkGH);

  noinline([&]() __attribute__((__flatten__, __hot__)) {
    grid.loop_all_device<0, 0, 0>(
        grid.nghostzones, [=] ARITH_DEVICE(const PointDesc &p) ARITH_INLINE {
          const int ijk = layout2.linear(p.i, p.j, p.k);

          const CCTK_REAL Wn = fmax(cWfloor, W[ijk]);
          const CCTK_REAL alphan = fmax(calphafloor, alpha[ijk]);
          sym_tensor g{gamt11[ijk], gamt12[ijk], gamt13[ijk],
                       gamt22[ijk], gamt23[ijk], gamt33[ijk]};
          sym_tensor a{exAt11[ijk], exAt12[ijk], exAt13[ijk],
                       exAt22[ijk], exAt23[ijk], exAt33[ijk]};
          project_pair(g, a);
          W[ijk] = Wn;
          alpha[ijk] = alphan;
          gamt11[ijk] = g[0];
          gamt12[ijk] = g[1];
          gamt13[ijk] = g[2];
          gamt22[ijk] = g[3];
          gamt23[ijk] = g[4];
          gamt33[ijk] = g[5];
          exAt11[ijk] = a[0];
          exAt12[ijk] = a[1];
          exAt13[ijk] = a[2];
          exAt22[ijk] = a[3];
          exAt23[ijk] = a[4];
          exAt33[ijk] = a[5];

          // ADM variables (Z4cowGPU_set_ADM.hxx), from the enforced values
          const auto KT3 = (exKh[ijk] + 2 * Theta[ijk]) / 3.;
          const auto invW2 = CCTK_REAL(1) / Power(Wn, 2);
          gxx[ijk] = g[0] * invW2;
          gxy[ijk] = g[1] * invW2;
          gxz[ijk] = g[2] * invW2;
          gyy[ijk] = g[3] * invW2;
          gyz[ijk] = g[4] * invW2;
          gzz[ijk] = g[5] * invW2;
          kxx[ijk] = (a[0] + g[0] * KT3) * invW2;
          kxy[ijk] = (a[1] + g[1] * KT3) * invW2;
          kxz[ijk] = (a[2] + g[2] * KT3) * invW2;
          kyy[ijk] = (a[3] + g[3] * KT3) * invW2;
          kyz[ijk] = (a[4] + g[4] * KT3) * invW2;
          kzz[ijk] = (a[5] + g[5] * KT3) * invW2;
          alp[ijk] = alphan;
          betax[ijk] = beta1[ijk];
          betay[ijk] = beta2[ijk];
          betaz[ijk] = beta3[ijk];
        });
  });
}

} // namespace Z4cowGPU

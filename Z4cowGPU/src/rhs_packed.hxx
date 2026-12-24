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

// 10: full Hessian. 5: metric Laplacian. 6: shift Laplacian and
// gradient of div(beta). 4: first derivatives only. 1: advection + KO.
template <int width, bool shared_ko, std::size_t N>
inline ARITH_DEVICE ARITH_INLINE void
lines(const GF3D2layout &layout, const int i, const int j, const int k,
      const bool ix, const bool iy, CCTK_REAL *const out,
      const std::array<const CCTK_REAL *, N> &u, const metric &m,
      const std::array<const CCTK_REAL *, 3> &beta,
      const triple &invh, const CCTK_REAL eps) {
  constexpr int S = pitch;
  const int ijk = layout.linear(i, j, k);
  if (!ix || !iy) {
    if constexpr (width >= 5) {
      if (!ix && !iy)
        return;
#pragma unroll 1
      for (int a = 0; a < int(N); ++a) {
        const auto *f = field(u, a) + ijk;
        auto *v = out + a * width * S;
        if (iy)
          v[S] = row_deriv(f, layout.dj, invh[1]);
        v[2*S] = row_deriv(f, layout.dk, invh[2]);
      }
    }
    return;
  }
  CCTK_REAL fx = 0, fy = 0, fz = 0;
  if constexpr (width == 5 || width == 6) {
    fx = -Power(m[4][ijk], 2) + m[3][ijk]*m[5][ijk];
    fy = -Power(m[2][ijk], 2) + m[0][ijk]*m[5][ijk];
    fz = -Power(m[1][ijk], 2) + m[0][ijk]*m[3][ijk];
  } else if constexpr (width == 1) {
    fx = beta[0][ijk];
    fy = beta[1][ijk];
    fz = beta[2][ijk];
  }
#pragma unroll 1
  for (int a = 0; a < int(N); ++a) {
    const auto *base = field(u, a);
    const auto *f = base + ijk;
    auto *v = out + a * width * S;
    const auto x = line<(width >= 5)>(f, 1, invh[0]);
    const auto y = line<(width >= 5)>(f, layout.dj, invh[1]);
    const auto z = line<(width >= 5)>(f, layout.dk, invh[2]);
    const auto diss = shared_ko ? (x.ko + y.ko + z.ko) * (1.0/64)
                                : calc_diss<4>(layout, base, i, j, k, invh);
    if constexpr (width >= 5) {
      if constexpr (width == 10) {
        v[3*S] = x.dd;
        v[6*S] = y.dd;
        v[8*S] = z.dd;
      } else {
        v[3*S] = fx*x.dd + fy*y.dd + fz*z.dd;
        if constexpr (width == 6)
          v[4*S] = a == 0 ? x.dd : a == 1 ? y.dd : z.dd;
      }
    }
    if constexpr (width == 1) {
      v[0] = fx*x.d + fy*y.d + fz*z.d + eps*diss;
    } else {
      v[0] = x.d;
      v[S] = y.d;
      v[2*S] = z.d;
      v[(width-1)*S] = diss;
    }
  }
}

template <int width, int count>
inline ARITH_DEVICE ARITH_INLINE void
mixed(CCTK_REAL *const out, const metric &m, const int ijk, const triple &invh) {
  constexpr int S = pitch;
  CCTK_REAL fxy = 0, fxz = 0, fyz = 0;
  if constexpr (width != 10) {
    fxy = m[2][ijk]*m[4][ijk] - m[1][ijk]*m[5][ijk];
    fxz = -(m[2][ijk]*m[3][ijk]) + m[1][ijk]*m[4][ijk];
    fyz = m[1][ijk]*m[2][ijk] - m[0][ijk]*m[4][ijk];
  }
  CCTK_REAL divx = 0, divy = 0, divz = 0;
#pragma unroll 1
  for (int a = 0; a < count; ++a) {
    auto *v = out + a * width * S;
    const CCTK_REAL *const dy = v + S, *const dz = v + 2*S;
    const auto xy = row_deriv(dy, 1, invh[0]);
    const auto xz = row_deriv(dz, 1, invh[0]);
    const auto yz = row_deriv(dz, S * size, invh[1]);
    if constexpr (width == 10) {
      v[4*S] = xy;
      v[5*S] = xz;
      v[7*S] = yz;
    } else {
      v[3*S] += 2*(fxy*xy + fxz*xz + fyz*yz);
      if constexpr (width == 6) {
        const auto diagonal = v[4*S];
        divx += a == 0 ? diagonal : a == 1 ? xy : xz;
        divy += a == 0 ? xy : a == 1 ? diagonal : yz;
        divz += a == 0 ? xz : a == 1 ? yz : diagonal;
      }
    }
  }
  if constexpr (width == 6) {
    static_assert(count == 3);
    out[4*S] = divx;
    out[10*S] = divy;
    out[16*S] = divz;
  }
}

// Multiplex independent field bundles along the slow dimension. The
// reverse traversal in the second pass reuses the newest derivative rows.
template <bool shared_ko>
void derivatives(const GridDescBaseDevice &grid, const GF3D2layout layout,
                 const GF3D2layout tmp, const vect<int, 3> lo,
                 const vect<int, 3> hi, CCTK_REAL *const data,
                 const std::array<const CCTK_REAL *, 2> scalars,
                 const metric m, const std::array<const CCTK_REAL *, 3> beta,
                 const std::array<const CCTK_REAL *, 5> lower, const metric aij,
                 const triple invh, const CCTK_REAL eps) {
  const int nz = hi[2] - lo[2];
  const vect<int, 3> l1{lo[0]-4, lo[1]-4, 0}, h1{hi[0]+4, hi[1]+4, 5*nz};
  grid.loop_box_device<0, 0, 0, 1, 1, 128>(
      l1, h1, l1, h1, [=] ARITH_DEVICE(const PointDesc &p) ARITH_INLINE {
        const int group = p.k / nz;
        const int plane = p.k - group*nz;
        const int i = p.i, j = p.j, k = lo[2] + plane;
        const bool ix = i >= lo[0] && i < hi[0];
        const bool iy = j >= lo[1] && j < hi[1];
        auto *v = data + tmp.linear(i, j, plane);
        switch (group) {
        case 0:
          lines<4, shared_ko>(layout, i, j, k, ix, iy, v + kh*pitch,
                              lower, m, beta, invh, eps);
          break;
        case 1:
          lines<1, shared_ko>(layout, i, j, k, ix, iy, v + at*pitch,
                              aij, m, beta, invh, eps);
          break;
        case 2:
          lines<10, shared_ko>(layout, i, j, k, ix, iy, v + w*pitch,
                               scalars, m, beta, invh, eps);
          break;
        case 3:
          lines<5, shared_ko>(layout, i, j, k, ix, iy, v + g*pitch,
                              m, m, beta, invh, eps);
          break;
        case 4:
          lines<6, shared_ko>(layout, i, j, k, ix, iy, v + shift*pitch,
                              beta, m, beta, invh, eps);
          break;
        }
      });

  const vect<int, 3> l2{lo[0], lo[1], 0}, h2{hi[0], hi[1], 3*nz};
  grid.loop_box_device<0, 0, 0, 1, 1, 128>(
      l2, h2, l2, h2, [=] ARITH_DEVICE(const PointDesc &p) ARITH_INLINE {
        const int group = p.k / nz;
        const int plane = nz - 1 - (p.k - group*nz);
        const int ijk = layout.linear(p.i, p.j, lo[2] + plane);
        auto *v = data + tmp.linear(p.i, p.j, plane);
        switch (group) {
        case 0:
          mixed<6, 3>(v + shift*pitch, m, ijk, invh);
          break;
        case 1:
          mixed<5, 6>(v + g*pitch, m, ijk, invh);
          break;
        case 2:
          mixed<10, 2>(v + w*pitch, m, ijk, invh);
          break;
        }
      });
}

template <int base>
inline ARITH_DEVICE ARITH_INLINE void prepare(const CCTK_REAL *) {}

enum class producer {
  slab, block, cached_block, shared, lane, pencil, cached, square, depth,
  brick, fixed, fixed_pencil
};

// The name of a kernel as the enumeration spells it, for the line
// "packed-rhs kept" of rhs_packed.
inline const char *producer_name(const producer kernel) {
  switch (kernel) {
  case producer::slab:
    return "slab";
  case producer::block:
    return "block";
  case producer::cached_block:
    return "cached_block";
  case producer::shared:
    return "shared";
  case producer::lane:
    return "lane";
  case producer::pencil:
    return "pencil";
  case producer::cached:
    return "cached";
  case producer::square:
    return "square";
  case producer::depth:
    return "depth";
  case producer::brick:
    return "brick";
  case producer::fixed:
    return "fixed";
  case producer::fixed_pencil:
    return "fixed_pencil";
  }
  return "unknown";
}

struct slab_size {
  int y, z;
  producer kernel = producer::slab;
};

// Tune block order only for the winning fused kernel. Adjacent z
// blocks reuse most of their stencil but compete for cache with the
// x/y neighbors. The signed depth selects x-fast (+) or z-fast (-).
struct sweep_tuning {
  static constexpr std::array<int, 11> depths{
      0, 8, 20, 32, 40, 80, -4, -8, -16, -32, -80};
  int trial = 0;
  int winner = 0;
  double fastest = 0;
  bool sampling() const { return trial < 3*int(depths.size()); }
  int index() const { return trial % int(depths.size()); }
  slab_size select(slab_size slab) const {
    const int depth = depths[sampling() ? index() : winner];
    if (depth)
      slab.z = slab.kernel == producer::brick ? depth / slab.y : depth;
    return slab;
  }
  void record(double t) {
    if (fastest == 0 || t < fastest) {
      fastest = t;
      winner = index();
    }
    ++trial;
  }
};

// Probe on actual calls. Ignore the first use of a kernel/shape pair
// for selection, but prune very slow, already warm kernels after round one.
struct slab_tuning {
  static constexpr int nchoices = 44;
  static constexpr std::array<slab_size, nchoices> choices{{
      {256, 16}, {256, 4}, {48, 4}, {256, 2}, {48, 8},
      {256, 1}, {24, 8}, {256, 8}, {256, 32},
      {256, 2, producer::block}, {256, 4, producer::block},
      {48, 8, producer::block}, {256, 8, producer::block},
      {256, 1, producer::shared}, {256, 4, producer::shared},
      {256, 16, producer::shared}, {256, 1, producer::lane},
      {256, 4, producer::lane}, {256, 16, producer::lane},
      {256, 1, producer::pencil}, {256, 4, producer::pencil},
      {256, 16, producer::pencil}, {256, 1, producer::cached},
      {256, 4, producer::cached}, {256, 16, producer::cached},
      {256, 2, producer::cached_block}, {256, 4, producer::cached_block},
      {48, 8, producer::cached_block},
      {256, 4, producer::square}, {256, 16, producer::square},
      {42, 8, producer::depth}, {84, 4, producer::depth},
      {28, 16, producer::depth}, {56, 12, producer::depth},
      // For bricks the first size is the depth of one thread block
      // and the second is the number of block layers in a stripe.
      {4, 1, producer::brick}, {4, 4, producer::brick}, {4, 8, producer::brick},
      {2, 4, producer::brick}, {2, 12, producer::brick},
      {256, 1, producer::fixed}, {256, 4, producer::fixed},
      {256, 12, producer::fixed},
      {256, 4, producer::fixed_pencil}, {256, 12, producer::fixed_pencil}}};
  int count = 9, trial = 0, best = 0;
  double fastest = 0.0;
  double warm_best = 0.0;
  std::array<double, nchoices> times{};
  sweep_tuning sweep;
  bool sampling() const { return trial < 4 * count; }
  slab_size slab() const {
    return choices[sampling() ? trial % count : best];
  }
  void record(double elapsed) {
    static thread_local std::array<bool, nchoices> warm{};
    const int choice = trial % count;
    auto &time = times[choice];
    if (trial < count) {
      if (warm[choice])
        time = elapsed;
      if (warm_best == 0 || elapsed < warm_best)
        warm_best = elapsed;
      warm[choice] = true;
    } else {
      if (trial < 2*count || time == 0 || elapsed < time)
        time = elapsed;
      if (fastest == 0 || elapsed < fastest) {
        fastest = elapsed;
        best = choice;
      }
    }
    ++trial;
    while (sampling() && trial >= count &&
           times[trial % count] >
               (trial < 2*count ? 1.6*warm_best : 1.15*fastest))
      ++trial;
  }
};
} // namespace Pack

#ifdef Z4C_BLOCK_RHS
#include "rhs_block.hxx"
#endif

template <bool vacuum>
void rhs_packed(CCTK_ARGUMENTS, const bool shared_ko,
                const vect<int, 3> *sub_lo = nullptr,
                const vect<int, 3> *sub_hi = nullptr) {
  DECLARE_CCTK_ARGUMENTS_Z4cowGPU_RHS;
  DECLARE_CCTK_PARAMETERS;
#include "rhs_setup.hxx"

  vect<int, 3> begin, end, blo, bhi;
  grid.box_int<0, 0, 0>(grid.nghostzones, begin, end);
  grid.boundary_box<0, 0, 0>(grid.nghostzones, blo, bhi);
  if (sub_lo && sub_hi) {
    begin = *sub_lo;
    end = *sub_hi;
  }
  if (any(end <= begin))
    return;
  PhaseProfiler profiler(profile_rhs);
  profiler.start(PhaseProfiler::temporaries);
  const auto chunk = [](int n, int maxlen) {
    const int pieces = (n + maxlen - 1) / maxlen;
    return (n + pieces - 1) / pieces;
  };
  const int nx = chunk(end[0] - begin[0], Pack::pitch - 8);
  Pack::slab_size slab{256, 16};
#ifdef AMREX_USE_GPU
  const int ni = end[0] - begin[0], nj = end[1] - begin[1], nk = end[2] - begin[2];
  // Coarse grids can change size often. Share their timings per point
  // across nearby sizes, but keep narrow strips and small boxes exact.
  const auto bin = [=](int length) {
    return std::max(ni, nj) <= 192 || length <= 64 ? length
                                                   : 32*((length+15)/32);
  };
  int count = 9;
#ifdef Z4C_BLOCK_RHS
  static const bool blocks =
      Loop::check_linear_blocks<128>() && Loop::check_linear_blocks<256>();
  constexpr int side = 160 + 1 + 2*4;
  const bool fixed = layout2.dj == side && layout2.dk == side*side;
  if (probe_block_kernels && blocks && vacuum && shared_ko && nx >= 16 &&
      nj >= 16) {
    const int tail = 1 + (ni-1)%nx;
    count = nx < 18 ? 19 : tail < 18 ? 30 :
            fixed ? Pack::slab_tuning::nchoices : nk >= 4 ? 39 : 34;
  }
#endif
  static thread_local std::map<std::array<int, 4>, Pack::slab_tuning> plans;
  auto &plan = plans[{bin(ni), bin(nj), nk <= 64 ? nk : 16*((nk+7)/16), count}];
  plan.count = count;
  slab = plan.slab();
  const bool sweep = !plan.sampling() && ni >= 96 && nj >= 96 && nk >= 48 &&
                     slab.kernel != Pack::producer::slab &&
                     slab.kernel != Pack::producer::block &&
                     slab.kernel != Pack::producer::cached_block &&
                     slab.kernel != Pack::producer::depth;
  if (sweep)
    slab = plan.sweep.select(slab);
  const bool sampling =
      (plan.sampling() || (sweep && plan.sweep.sampling())) && !profile_rhs;
  std::chrono::steady_clock::time_point start;
  if (sampling) {
    amrex::Gpu::streamSynchronize();
    start = std::chrono::steady_clock::now();
  }
  const auto record = [&] {
    if (sampling) {
      amrex::Gpu::streamSynchronize();
      const double elapsed = std::chrono::duration<double>(
          std::chrono::steady_clock::now() - start).count();
      const double per_site = elapsed / (double(ni)*nj*nk);
      // A probe: three kinds of lines on stderr say what the plan of this box
      // shape ends on. The plan is read before and after the timing is
      // recorded and is not changed, and a line is printed after the interval
      // that was timed. A plan belongs to a thread and to a key of binned
      // lengths and not to a level, so a line has the level and the lengths
      // of the call it is printed in.
      const bool first_timing = plan.trial == 0;
      const bool plan_was_sampling = plan.sampling();
      const bool sweep_was_sampling = plan.sweep.sampling();
      if (sweep)
        plan.sweep.record(per_site);
      else
        plan.record(per_site);
      const int rank = CCTK_MyProc(cctkGH), level = cctkGH->cctk_level;
      if (first_timing)
        fprintf(stderr, "packed-rhs seen %d %d %d %d %d %d\n", rank, level, ni,
                nj, nk, count);
      if (plan_was_sampling && !plan.sampling()) {
        const Pack::slab_size kept = plan.slab();
        fprintf(stderr, "packed-rhs kept %d %d %d %d %d %d %s %d %d\n", rank,
                level, ni, nj, nk, count, Pack::producer_name(kept.kernel),
                kept.y, kept.z);
      }
      if (sweep_was_sampling && !plan.sweep.sampling())
        fprintf(stderr, "packed-rhs depth %d %d %d %d %d %d %d\n", rank, level,
                ni, nj, nk, count,
                Pack::sweep_tuning::depths[plan.sweep.winner]);
    }
  };
#ifdef Z4C_BLOCK_RHS
  if (slab.kernel == Pack::producer::brick && nk >= slab.y) {
    const int extent = (nk+slab.y-1)/slab.y;
    const int stripe = std::max(-extent, std::min(slab.z, extent));
    if (slab.y == 2 && fixed)
      rhs_brick<2, side>(CCTK_PASS_CTOC, begin, end, stripe);
    else if (slab.y == 2)
      rhs_brick<2, 0>(CCTK_PASS_CTOC, begin, end, stripe);
    else if (fixed)
      rhs_brick<4, side>(CCTK_PASS_CTOC, begin, end, stripe);
    else
      rhs_brick<4, 0>(CCTK_PASS_CTOC, begin, end, stripe);
    record();
    return;
  }
  if (slab.kernel == Pack::producer::depth) {
    const int nz = chunk(nk, slab.z);
    // Keep the scratch working set small and the interior y cuts on
    // tile boundaries. Merge a short tail into the preceding slab.
    const int height = std::min(nj, slab.y+13);
    const vect<int, 3> shape{Pack::depth_stride, height+8, nz};
    const GF3D5layout storage({0, 0, 0}, shape);
    GF3D5vector<CCTK_REAL> scratch(storage, 1);
    auto *const cache = scratch(0).ptr;
    const std::array<const CCTK_REAL *, 22> u{
        gf_gamt[0], gf_gamt[1], gf_gamt[2], gf_gamt[3], gf_gamt[4], gf_gamt[5],
        gf_beta[0], gf_beta[1], gf_beta[2], gf_W, gf_alpha, gf_exKh,
        gf_trGt[0], gf_trGt[1], gf_trGt[2], gf_Theta,
        gf_exAt[0], gf_exAt[1], gf_exAt[2], gf_exAt[3], gf_exAt[4], gf_exAt[5]};
    for (int j = begin[1]; j < end[1];) {
      const int top = end[1]-j <= height ? end[1] : j+slab.y;
      for (int i = begin[0]; i < end[0]; i += nx)
        for (int k = begin[2]; k < end[2]; k += nz) {
          const vect<int, 3> lo{i, j, k};
          const vect<int, 3> hi{std::min(i+nx, end[0]), top, std::min(k+nz, end[2])};
          profiler.start(PhaseProfiler::derivs);
          Pack::depth_derivatives(grid, layout2, lo, hi, cache, u, invDxyz[2]);
          profiler.start(PhaseProfiler::rhs);
          rhs_block<1, 14, true, true>(CCTK_PASS_CTOC, lo, hi, hi[2]-k, cache);
        }
      j = top;
    }
    record();
    return;
  }
  if (slab.kernel != Pack::producer::slab && slab.kernel != Pack::producer::block &&
      slab.kernel != Pack::producer::cached_block) {
    profiler.start(PhaseProfiler::rhs);
    const int stripe = std::max(-nk, std::min(slab.z, nk));
    if (slab.kernel == Pack::producer::fixed_pencil && fixed)
      rhs_block<1, 14, false, false, side>(CCTK_PASS_CTOC, begin, end, stripe);
    else if (slab.kernel == Pack::producer::fixed && fixed)
      rhs_block<1, 14, true, false, side>(CCTK_PASS_CTOC, begin, end, stripe);
    else if (slab.kernel == Pack::producer::square)
      rhs_block<1, 16, true>(CCTK_PASS_CTOC, begin, end, stripe);
    else if (slab.kernel == Pack::producer::cached)
      rhs_block<1, 14, true>(CCTK_PASS_CTOC, begin, end, stripe);
    else if (slab.kernel == Pack::producer::pencil)
      rhs_block<1, 14>(CCTK_PASS_CTOC, begin, end, stripe);
    else if (slab.kernel == Pack::producer::lane)
      rhs_block<1>(CCTK_PASS_CTOC, begin, end, stripe);
    else
      rhs_block<128>(CCTK_PASS_CTOC, begin, end, stripe);
    record();
    return;
  }
#endif
#endif
  const int ny = chunk(end[1] - begin[1], slab.y);
  const int nz = chunk(end[2] - begin[2], slab.z);
  const vect<int, 3> shape{Pack::pitch * Pack::size, ny + 8, nz};
  const GF3D5layout storage({0, 0, 0}, shape);
  GF3D5vector<CCTK_REAL> scratch(storage, 1);
  CCTK_REAL *const data = scratch(0).ptr;
  const CCTK_REAL eps = epsdiss;
  const auto derivatives = shared_ko ? Pack::derivatives<true>
                                     : Pack::derivatives<false>;
  for (int j0 = begin[1]; j0 < end[1]; j0 += ny)
    for (int i0 = begin[0]; i0 < end[0]; i0 += nx)
      for (int k0 = begin[2]; k0 < end[2]; k0 += nz) {
        const vect<int, 3> lo{i0, j0, k0};
        const vect<int, 3> hi{std::min(i0 + nx, end[0]),
                              std::min(j0 + ny, end[1]),
                              std::min(k0 + nz, end[2])};
        const GF3D2layout tmp({lo[0]-4, lo[1]-4, 0},
                              {hi[0]+4, hi[1]+4, hi[2]-k0}, shape);
        profiler.start(PhaseProfiler::derivs);
        auto produce = derivatives;
#ifdef Z4C_BLOCK_RHS
        if (slab.kernel == Pack::producer::block && hi[0] - lo[0] >= 16 &&
            hi[1] - lo[1] >= 16)
          produce = Pack::block_derivatives<16>;
        if (slab.kernel == Pack::producer::cached_block && hi[0] - lo[0] >= 18 &&
            hi[1] - lo[1] >= 14)
          produce = Pack::block_derivatives<14>;
#endif
        produce(grid, layout2, tmp, lo, hi, data,
                {gf_W, gf_alpha}, gf_gamt, gf_beta,
                {gf_exKh, gf_trGt[0], gf_trGt[1], gf_trGt[2], gf_Theta},
                gf_exAt, invDxyz, eps);
        profiler.start(PhaseProfiler::rhs);
        grid.loop_box_device<0, 0, 0, 1, 1, 128>(
            blo, bhi, lo, hi, [=] ARITH_DEVICE(const PointDesc &p) ARITH_INLINE {
              const int ijk = layout2.linear(p.i, p.j, p.k);
              const CCTK_REAL *const deriv = data + tmp.linear(p.i, p.j, p.k-k0);
              constexpr bool store = true;
#include "../wolfram/Z4cowGPU_rhs_packed.hxx"
            });
      }
#ifdef AMREX_USE_GPU
  record();
#endif
  profiler.start(PhaseProfiler::temporaries);
}

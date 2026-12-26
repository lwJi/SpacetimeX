namespace Pack {

// Depth cache: three rows (D, KO, DD) for each Hessian field and
// two rows (D, KO) for each first-derivative field.
constexpr int depth_rows = 11*3 + 11*2;
constexpr int depth_stride = depth_rows*pitch;

template <bool second>
inline ARITH_DEVICE ARITH_INLINE void
roll_depth(const CCTK_REAL *f, int dk, CCTK_REAL *dst, int skip,
           int nz, CCTK_REAL invh, bool inside) {
  CCTK_REAL v[9];
#pragma unroll
  for (int r = 0; r < 8; ++r)
    v[r] = f[(r-4)*dk];
#pragma unroll 1
  for (int k = 0; k < nz; ++k) {
    v[8] = f[(k+4)*dk];
    const auto z = line<second>(v+4, 1, invh);
    dst[k*skip] = z.d;
    if (inside) {
      dst[k*skip+pitch] = z.ko;
      if constexpr (second)
        dst[k*skip+2*pitch] = z.dd;
    }
#pragma unroll
    for (int r = 0; r < 8; ++r)
      v[r] = v[r+1];
  }
}

void depth_derivatives(const GridDescBaseDevice &grid, const GF3D2layout layout,
                       const vect<int, 3> lo, const vect<int, 3> hi,
                       CCTK_REAL *const depth,
                       const std::array<const CCTK_REAL *, 22> u,
                       const CCTK_REAL invh) {
  const int nx = hi[0] - lo[0], ny = hi[1] - lo[1], nz = hi[2] - lo[2];
  const vect<int, 3> l{0, 0, 0}, r{nx+8, ny+8, 22};
  grid.loop_box_device<0, 0, 0, 1, 1, 128>(
      l, r, l, r, [=] ARITH_DEVICE(const PointDesc &p) ARITH_INLINE {
        const int a = p.k;
        const bool ix = p.i >= 4 && p.i < nx+4;
        const bool iy = p.j >= 4 && p.j < ny+4;
        const bool inside = ix && iy;
        if (!inside && (a >= 11 || (!ix && !iy)))
          return;
        const int q = layout.linear(lo[0]+p.i-4, lo[1]+p.j-4, lo[2]);
        const auto *f = field(u, a) + q;
        auto *dst = depth + p.i + p.j*depth_stride;
        const int skip = (ny+8)*depth_stride;
        if (a < 11)
          roll_depth<true>(f, layout.dk, dst + 3*a*pitch, skip, nz, invh, inside);
        else
          roll_depth<false>(f, layout.dk, dst + (33+2*(a-11))*pitch, skip, nz, invh, true);
      });
}

// The generator consumes each bundle completely before preparing the
// next, except the three derivatives of div(beta). Keep these above
// the 20 slots used by the scalar and lower-order bundles.
inline ARITH_DEVICE ARITH_INLINE int slot(const int col) {
  if (col < g)
    return col;
  if (col < shift)
    return col - g;
  if (col < kh) {
    const int k = col - shift;
    return k % 6 == 4 ? 20 + k/6 : k;
  }
  return col < at ? col - kh : col - at;
}

template <int Y, bool cache_xy = false> struct planes {
  static constexpr int X = Y == 14 ? 18 : 16;
  // An extra 16 doubles per row preserves bank alignment when a
  // half-warp straddles two rows of the 18-wide tile.
  static constexpr int ld = Y == 14 ? X+16 : 24;
  CCTK_REAL dy[Y*ld], dz[(Y+8)*ld];
  CCTK_REAL xy[cache_xy ? (Y+8)*ld : 1];
};

// One 8x8x4 brick. The four z planes of a row occupy one warp.
// Shifting successive planes by eight doubles spreads a half warp
// over all shared-memory banks, for all three stencil directions.
template <> struct planes<4, true> {
  static constexpr int row = 16, full = 16*row + 8;
  CCTK_REAL data[20*full];

  template <bool second>
  ARITH_DEVICE ARITH_INLINE triple
  brick(const CCTK_REAL *f, int lane, int dj, int dk, int bank, const triple &h,
        line_result &x, line_result &y, line_result &z) {
    // With no Hessian the y halos are only eight wide. Pack the last
    // three rows of one plane beside the first three of the next.
    // Two of these sparse bricks fit in the same space as one dense brick.
    constexpr int plane = second ? full : 13*row + 8;
    auto *const values = data + (second ? 0 : bank*10*full);
    auto *const dy = data + 12*full;
    auto *const dz = data + 16*full;
    const int i = lane & 7, j = lane >> 5, k = (lane >> 3) & 3;
    const int q = k*plane + (4+j)*row + 4+i;
    const int ix = i < 4 ? -4 : 4, jy = j < 4 ? -4 : 4;
    auto *const v = values + 4*plane + q;

    // Pair the two eight-wide rows in half a warp for full 16-wide
    // global loads. The stencils intersect at most two halo directions;
    // none use a corner outside all three interior intervals.
    const int dk0 = (k & 1) ? -1 : 0, dx = (k & 1) ? 4 : -4;
    const auto *const src = f + (dx + dk0*dk);
    auto *const dst = v + (dx + dk0*plane);
#pragma unroll
    for (int r = 0; r < 2; ++r) {
      dst[r*plane] = src[r*dk];
      if constexpr (second) {
        dst[r*plane+jy*row] = src[r*dk+jy*dj];
        dst[(r-4)*plane] = src[(r-4)*dk];
        dst[(r+4)*plane] = src[(r+4)*dk];
      }
    }
    if constexpr (second) {
      v[jy*row-4*plane] = f[jy*dj-4*dk];
      v[jy*row+4*plane] = f[jy*dj+4*dk];
    } else {
      v[jy*row] = f[jy*dj];
      v[-4*plane] = f[-4*dk];
      v[4*plane] = f[4*dk];
    }
    __syncthreads();
    x = line<second>(v, 1, h[0]);
    y = line<second>(v, row, h[1]);
    z = line<second>(v, plane, h[2]);
    if constexpr (second) {
      dy[q] = y.d;
      dz[q] = z.d;
      dy[q+ix] = row_deriv(v+ix, row, h[1]);
      dz[q+ix] = row_deriv(v+ix, plane, h[2]);
      dz[q+jy*row] = row_deriv(v+jy*row, plane, h[2]);
      // The next field can load values while other warps finish mixed rows.
      __syncthreads();
      return {row_deriv(dy+q, 1, h[0]), row_deriv(dz+q, 1, h[0]),
              row_deriv(dz+q, row, h[1])};
    }
    return {};
  }
};

// Wider 16x8x2 brick. Each half warp handles 16 consecutive x sites.
// Opposite halves of the block compute adjacent z planes. Keep every
// other sample of the z stencil in registers; share the intervening ones.
template <> struct planes<2, true> {
  static constexpr int row = 24, plane = 16*row + 8;
  CCTK_REAL data[14*plane];

  template <bool second>
  ARITH_DEVICE ARITH_INLINE triple
  brick(const CCTK_REAL *f, int lane, int dj, int dk, int bank, const triple &h,
        line_result &x, line_result &y, line_result &z) {
    const int i = lane & 15, j = (lane >> 4) & 7, k = lane >> 7;
    const int q = k*plane + (4+j)*row + 4+i;
    const int jy = j < 4 ? -4 : 4;
    auto *const base = data + (second ? 0 : bank*7*plane);
    auto *const v = base + (second ? 4*plane : 0) + q;
    // Only the center pencils need z neighbors for gradient-only fields.
    constexpr int ps = second ? plane : 128;
    auto *const deep = second ? v : base + 2*plane + 4*128 + lane;
    CCTK_REAL pencil[9];
#pragma unroll
    for (int t = 0; t < 9; t += 2) {
      pencil[t] = f[(t-4)*dk];
      deep[(t-4)*ps] = pencil[t];
      if constexpr (second)
        v[(t-4)*plane + jy*row] = f[(t-4)*dk + jy*dj];
    }
    // Assign four sites at each end of the row, for both z parities.
    const int ix = (i&7) - 4 + ((i&4) ? 16 : 0) - i;
    const int kz = (i >> 3) - k;
    const int side = ix + kz*plane;
    const auto *const edge = f + (ix + kz*dk);
    if constexpr (second) {
      v[side + (2*k-4)*plane] = edge[(2*k-4)*dk];
      v[side + (2*k+2)*plane] = edge[(2*k+2)*dk];
      v[side + k*jy*row] = edge[k*jy*dj];
    } else {
      v[0] = pencil[4];
      v[jy*row] = f[jy*dj];
      if (k == 0)
        v[side] = *edge;
    }
    __syncthreads();
#pragma unroll
    for (int t = 1; t < 9; t += 2)
      pencil[t] = deep[(t-4)*ps];
    z = line<second>(pencil+4, 1, h[2]);
    y = line<second>(v, row, h[1]);
    x = line<second>(v, 1, h[0]);
    if constexpr (second) {
      auto *const dy = data + 10*plane;
      auto *const dz = data + 12*plane;
      dy[q] = y.d;
      dz[q] = z.d;
      dz[q+jy*row] = row_deriv(v+jy*row, plane, h[2]);
      if (k == 0) {
        dy[q+side] = row_deriv(v+side, row, h[1]);
        dz[q+side] = row_deriv(v+side, plane, h[2]);
      }
      __syncthreads();
      return {row_deriv(dy+q, 1, h[0]), row_deriv(dz+q, 1, h[0]),
              row_deriv(dz+q, row, h[1])};
    }
    return {};
  }
};

// The mixed stencils reuse dy and dz from the axial stencils. Only
// these two rows need neighbors. Alternate buffers so one block
// barrier per field suffices, including between adjacent bundles.
template <int Y, int step, bool cache_xy = false, bool depth = false>
struct block_rows {
  planes<Y, cache_xy> *work;
  CCTK_REAL *out;
  int ijk, dj, dk, lane;
  bool store;
  const triple &h;
  CCTK_REAL eps;
  const std::array<const CCTK_REAL *, 2> &scalars;
  const metric &m;
  const std::array<const CCTK_REAL *, 3> &beta;
  const std::array<const CCTK_REAL *, 5> &lower;
  const metric &aij;
  const CCTK_REAL *dz_cache = nullptr;

  ARITH_DEVICE ARITH_INLINE void put(int col, CCTK_REAL v) const {
    if constexpr (step == pitch) {
      if (store)
        out[col*step] = v;
    } else {
      out[slot(col)*step] = v;
    }
  }
  ARITH_DEVICE ARITH_INLINE CCTK_REAL operator[](int index) const {
    return out[slot(index/pitch)*step];
  }

  ARITH_DEVICE ARITH_INLINE triple
  cross(const CCTK_REAL *f, CCTK_REAL dy, CCTK_REAL dz, int bank) const {
    const int x = lane % 16, y = lane / 16;
    const int q = y*24 + x+4;
    auto &tmp = work[bank];
    tmp.dy[q] = dy;
    tmp.dz[q + 4*24] = dz;
    if (lane < 8*Y) {
      // Four x halo samples at either end of each interior row.
      const int i = (lane % 8) + ((lane & 4) ? 16 : 0);
      const int j = lane / 8;
      const auto *v = f + (i-4-x) + (j-y)*dj;
      tmp.dy[j*24+i] = row_deriv(v, dj, h[1]);
      tmp.dz[(j+4)*24+i] = row_deriv(v, dk, h[2]);
    }
    if (lane < 8*16) {
      const int off = y < 4 ? -4 : Y-4;
      tmp.dz[q + (off+4)*24] = row_deriv(f + off*dj, dk, h[2]);
    }
    __syncthreads();
    const auto *z = tmp.dz + q + 4*24;
    return {row_deriv(tmp.dy + q, 1, h[0]), row_deriv(z, 1, h[0]),
            row_deriv(z, 24, h[1])};
  }

  // On an 18 by 14 tile, the two four-wide halo strips have
  // 8*(18+14) points. Give each lane one extra z pencil. The four
  // lanes without an interior point still participate in the halo and
  // both barriers. X halo points also need a y derivative.
  template <bool second>
  ARITH_DEVICE ARITH_INLINE triple
  pencils(const CCTK_REAL *f, int bank, int row, line_result &x,
          line_result &y, line_result &z) const {
    constexpr int X = planes<Y>::X, ld = planes<Y>::ld;
    const int pos = lane < X*Y ? lane : 0;
    const int ix = pos%X, iy = pos/X;
    const int q = (iy+4)*ld + ix+4;
    const bool side = lane < 8*Y;
    const int other = lane - 8*Y;
    const int hx = side ? (lane%8) - 4 + ((lane & 4) ? X : 0) : other%X;
    const int hy = side ? lane/8 : other/X - 4 + (other >= 4*X ? Y : 0);
    const int halo = (hy+4)*ld + hx+4;
    auto &tmp = work[bank];
    const auto *edge = f + ((hx-ix) + (hy-iy)*dj);
    if constexpr (depth) {
      const auto *v = dz_cache + row*pitch;
      z = {v[0], second ? v[2*pitch] : CCTK_REAL(0), v[pitch]};
      if constexpr (second)
        tmp.dz[halo] = v[(hx-ix) + (hy-iy)*depth_stride];
    } else {
      z = line<second>(f, dk, h[2]);
      if constexpr (second)
        tmp.dz[halo] = row_deriv(edge, dk, h[2]);
    }
    if constexpr (second) {
      if (lane < X*Y)
        tmp.dz[q] = z.d;
    }
    if constexpr (cache_xy) {
      if (lane < X*Y)
        tmp.xy[q] = *f;
      tmp.xy[halo] = *edge;
      if (second && lane < 64) {
        const int cx = (lane%8) - 4 + ((lane & 4) ? X : 0);
        const int cy = (lane/8) - 4 + ((lane & 32) ? Y : 0);
        tmp.xy[(cy+4)*ld+cx+4] = f[(cx-ix) + (cy-iy)*dj];
      }
      __syncthreads();
    }
    const auto *v = cache_xy ? tmp.xy + q : f;
    const int stride = cache_xy ? ld : dj;
    y = line<second>(v, stride, h[1]);
    x = line<second>(v, 1, h[0]);
    if constexpr (second) {
      if (lane < X*Y)
        tmp.dy[q-4*ld] = y.d;
      if (side)
        tmp.dy[halo-4*ld] =
            row_deriv(cache_xy ? tmp.xy + halo : edge, stride, h[1]);
      __syncthreads();
      return {row_deriv(tmp.dy + (q-4*ld), 1, h[0]),
              row_deriv(tmp.dz + q, 1, h[0]), row_deriv(tmp.dz + q, ld, h[1])};
    } else {
      return {};
    }
  }

  template <int base, int width, std::size_t N>
  ARITH_DEVICE ARITH_INLINE void
  fill(const std::array<const CCTK_REAL *, N> &u) const {
    CCTK_REAL fx = 0, fy = 0, fz = 0, fxy = 0, fxz = 0, fyz = 0;
    if constexpr (width == 5 || width == 6) {
      fx = -Power(m[4][ijk], 2) + m[3][ijk]*m[5][ijk];
      fy = -Power(m[2][ijk], 2) + m[0][ijk]*m[5][ijk];
      fz = -Power(m[1][ijk], 2) + m[0][ijk]*m[3][ijk];
      fxy = m[2][ijk]*m[4][ijk] - m[1][ijk]*m[5][ijk];
      fxz = -(m[2][ijk]*m[3][ijk]) + m[1][ijk]*m[4][ijk];
      fyz = m[1][ijk]*m[2][ijk] - m[0][ijk]*m[4][ijk];
    } else if constexpr (width == 1) {
      fx = beta[0][ijk];
      fy = beta[1][ijk];
      fz = beta[2][ijk];
    }
    CCTK_REAL divx = 0, divy = 0, divz = 0;
    constexpr int unroll_count = step == 1 ? int(N) : 1;
#pragma unroll unroll_count
    for (int a = 0; a < int(N); ++a) {
      const auto *f = field(u, a) + ijk;
      const int o = base + a*width;
      line_result y, z, x;
      triple mix;
      if constexpr ((Y == 2 || Y == 4) && cache_xy) {
        // Five gradient-only fields, then the six A_ij. Start in
        // the value bank, away from the preceding Hessian's dy/dz.
        const int bank = (a + (base == at)) & 1;
        mix = work->template brick<(width >= 5)>(f, lane, dj, dk, bank, h, x, y, z);
      } else if constexpr (Y == 14 || cache_xy) {
        const int bank = (a + (base == w || base == kh)) & 1;
        constexpr int first = base == g ? 0 : base == shift ? 18 : base == w ? 27
                              : base == lapse ? 30 : base == kh ? 33 : 43;
        mix = pencils<(width >= 5)>(f, bank, first + (width >= 5 ? 3 : 2)*a, x, y, z);
      } else {
        y = line<(width >= 5)>(f, dj, h[1]);
        z = line<(width >= 5)>(f, dk, h[2]);
        x = line<(width >= 5)>(f, 1, h[0]);
      }
      const auto diss = (x.ko + y.ko + z.ko)*(1.0/64);
      if constexpr (width == 1) {
        put(o, fx*x.d + fy*y.d + fz*z.d + eps*diss);
      } else {
        put(o, x.d);
        put(o+1, y.d);
        put(o+2, z.d);
        put(o+width-1, diss);
      }
      if constexpr (width >= 5) {
        // g: six fields, shift: three, w/lapse: two.
        if constexpr (Y != 14 && !cache_xy)
          mix = cross(f, y.d, z.d, (a + (base == w ? 1 : 0)) & 1);
        if constexpr (width == 10) {
          put(o+3, x.dd);
          put(o+4, mix[0]);
          put(o+5, mix[1]);
          put(o+6, y.dd);
          put(o+7, mix[2]);
          put(o+8, z.dd);
        } else {
          const CCTK_REAL diag = fx*x.dd + fy*y.dd + fz*z.dd;
          put(o+3, diag + 2*(fxy*mix[0] + fxz*mix[1] + fyz*mix[2]));
          if constexpr (width == 6) {
            divx += a == 0 ? x.dd : a == 1 ? mix[0] : mix[1];
            divy += a == 0 ? mix[0] : a == 1 ? y.dd : mix[2];
            divz += a == 0 ? mix[1] : a == 1 ? mix[2] : z.dd;
          }
        }
      }
    }
    if constexpr (width == 6) {
      put(base+4, divx);
      put(base+10, divy);
      put(base+16, divz);
    }
  }
};

template <int base, int Y, int step, bool cache_xy, bool depth>
inline ARITH_DEVICE ARITH_INLINE void
prepare(const block_rows<Y, step, cache_xy, depth> &d) {
  if constexpr (base == g)
    d.template fill<g, 5>(d.m);
  if constexpr (base == shift)
    d.template fill<shift, 6>(d.beta);
  if constexpr (base == at)
    d.template fill<at, 1>(d.aij);
  if constexpr (base == w || base == lapse) {
    const std::array<const CCTK_REAL *, 1> scalar{d.scalars[base == w ? 0 : 1]};
    d.template fill<base, 10>(scalar);
  }
  if constexpr (base == kh)
    d.template fill<kh, 4>(d.lower);
}

// Back the last block up to keep all stencil loads in bounds. Every
// lane must reach the barriers; predicate just the overlapping stores.
inline ARITH_DEVICE ARITH_INLINE int
block_index(int start, int limit, int n, int offset) {
  return (start + n <= limit ? start : limit - n) + offset;
}

template <int Y>
void block_derivatives(const GridDescBaseDevice &grid, const GF3D2layout layout,
                       const GF3D2layout tmp, const vect<int, 3> lo,
                       const vect<int, 3> hi, CCTK_REAL *const data,
                       const std::array<const CCTK_REAL *, 2> scalars,
                       const metric m, const std::array<const CCTK_REAL *, 3> beta,
                       const std::array<const CCTK_REAL *, 5> lower, const metric aij,
                       const triple invh, const CCTK_REAL eps) {
  constexpr int X = planes<Y>::X;
  const int nx = (hi[0] - lo[0] + X-1) / X;
  const int ny = (hi[1] - lo[1] + Y-1) / Y;
  const int nz = hi[2] - lo[2];
  const vect<int, 3> l{0, 0, 0}, r{256*nx, ny, 5*nz};
  grid.loop_box_device<0, 0, 0, 1, 1, 256>(
      l, r, l, r, [=] ARITH_DEVICE(const PointDesc &p) ARITH_INLINE {
        __shared__ planes<Y, Y == 14> work[2];
        const int lane = p.i % 256;
        const int pos = lane < X*Y ? lane : 0;
        const int i0 = lo[0] + (p.i/256)*X, j0 = lo[1] + p.j*Y;
        const int i = block_index(i0, hi[0], X, pos % X);
        const int j = block_index(j0, hi[1], Y, pos / X);
        const int group = p.k/nz;
        const int plane = p.k - nz*group;
        const block_rows<Y, pitch, Y == 14> d{
            work, data + tmp.linear(i, j, plane),
            layout.linear(i, j, lo[2]+plane), layout.dj, layout.dk, lane,
            lane < X*Y && i >= i0 && j >= j0, invh, eps, scalars, m, beta, lower, aij};
        switch (group) {
        case 0: prepare<kh>(d); break;
        case 1: prepare<at>(d); break;
        case 2: prepare<w>(d); prepare<lapse>(d); break;
        case 3: prepare<g>(d); break;
        case 4: prepare<shift>(d); break;
        }
        __syncthreads();
      });
}
} // namespace Pack

template <int Z, int fixed_side>
void rhs_brick(CCTK_ARGUMENTS, const vect<int, 3> lo, const vect<int, 3> hi,
               const int order) {
  DECLARE_CCTK_ARGUMENTS_Z4cowGPU_RHS;
  DECLARE_CCTK_PARAMETERS;
#include "rhs_setup.hxx"
  const std::array<const CCTK_REAL *, 2> scalars{gf_W, gf_alpha};
  const std::array<const CCTK_REAL *, 5> lower{
      gf_exKh, gf_trGt[0], gf_trGt[1], gf_trGt[2], gf_Theta};
  const CCTK_REAL eps = epsdiss;
  constexpr int X = 32/Z;
  const int nx = (hi[0]-lo[0]+X-1)/X, ny = (hi[1]-lo[1]+7)/8;
  const int nz = (hi[2]-lo[2]+Z-1)/Z;
  const bool zfast = order < 0;
  const int stripe = zfast ? -order : order;
  const int inner = zfast ? stripe : nx, outer = zfast ? nx : stripe;
  const vect<int, 3> l{0, 0, 0}, r{256*inner, ny*outer, (nz+stripe-1)/stripe};
  grid.loop_box_device<0, 0, 0, 1, 1, 256>(
      l, r, l, r, [=] ARITH_DEVICE(const PointDesc &tile) ARITH_INLINE {
        __shared__ Pack::planes<Z, true> work;
        const int tx = tile.i/256, tz = tile.j%outer;
        const int k0 = lo[2] + Z*(tile.k*stripe + (zfast ? tx : tz));
        if (k0 >= hi[2])
          return;
        const int i0 = lo[0] + (zfast ? tz : tx)*X, j0 = lo[1] + (tile.j/outer)*8;
        const int lane = tile.i%256;
        const int i = Pack::block_index(i0, hi[0], X, lane % X);
        const int j = Pack::block_index(j0, hi[1], 8, Z == 4 ? lane >> 5 : (lane >> 4) & 7);
        const int k = Pack::block_index(k0, hi[2], Z, Z == 4 ? (lane >> 3) & 3 : lane >> 7);
        const auto p = grid.point_desc({false, false, false}, {i, j, k}, 0,
                                       {0, 0, 0}, {0, 0, 0}, {0, 0, 0},
                                       lo, hi, lo, hi);
        const int ijk = layout2.linear(i, j, k);
        const bool store = i >= i0 && j >= j0 && k >= k0;
        constexpr bool vacuum = true;
        CCTK_REAL local[30];
        const int dj = fixed_side ? fixed_side : layout2.dj;
        const int dk = fixed_side ? fixed_side*fixed_side : layout2.dk;
        const Pack::block_rows<Z, 1, true> deriv{
            &work, local, ijk, dj, dk, lane, store, invDxyz, eps,
            scalars, gf_gamt, gf_beta, lower, gf_exAt};
#include "../wolfram/Z4cowGPU_rhs_packed.hxx"
        __syncthreads();
      });
}

template <int step, int Y = 8, bool cache_xy = false, bool depth = false,
          int fixed_side = 0>
void rhs_block(CCTK_ARGUMENTS, const vect<int, 3> lo, const vect<int, 3> hi,
               const int order, const CCTK_REAL *const cache = nullptr) {
  DECLARE_CCTK_ARGUMENTS_Z4cowGPU_RHS;
  DECLARE_CCTK_PARAMETERS;
#include "rhs_setup.hxx"
  static_assert(step == 1 || (step == 128 && Y == 8 && !cache_xy));
  const std::array<const CCTK_REAL *, 2> scalars{gf_W, gf_alpha};
  const std::array<const CCTK_REAL *, 5> lower{
      gf_exKh, gf_trGt[0], gf_trGt[1], gf_trGt[2], gf_Theta};
  const CCTK_REAL eps = epsdiss;
  constexpr int X = Pack::planes<Y>::X;
  constexpr int nt = Y == 8 ? 128 : 256;
  const int nx = (hi[0] - lo[0] + X-1) / X;
  const int ny = (hi[1] - lo[1] + Y-1) / Y;
  const int nz = hi[2] - lo[2];
  const bool zfast = order < 0;
  const int stripe = zfast ? -order : order;
  const int inner = zfast ? stripe : nx, outer = zfast ? nx : stripe;
  const vect<int, 3> l{0, 0, 0}, r{nt*inner, ny*outer, (nz+stripe-1)/stripe};
  grid.loop_box_device<0, 0, 0, 1, 1, nt>(
      l, r, l, r, [=] ARITH_DEVICE(const PointDesc &tile) ARITH_INLINE {
        __shared__ Pack::planes<Y, cache_xy> work[2];
        __shared__ CCTK_REAL rows[step == 1 ? 1 : 30*128];
        CCTK_REAL local[step == 1 ? 30 : 1];
        const int tx = tile.i/nt, tz = tile.j%outer;
        const int k = lo[2] + tile.k*stripe + (zfast ? tx : tz);
        if (k >= hi[2])
          return;
        const int lane = tile.i % nt;
        const int pos = lane < X*Y ? lane : 0;
        const int i0 = lo[0] + (zfast ? tz : tx)*X, j0 = lo[1] + (tile.j/outer)*Y;
        const int i = Pack::block_index(i0, hi[0], X, pos % X);
        const int j = Pack::block_index(j0, hi[1], Y, pos / X);
        const auto p = grid.point_desc({false, false, false}, {i, j, k}, 0,
                                       {0, 0, 0}, {0, 0, 0}, {0, 0, 0},
                                       lo, hi, lo, hi);
        const int ijk = layout2.linear(i, j, k);
        const bool store = lane < X*Y && i >= i0 && j >= j0;
        constexpr bool vacuum = true;
        const CCTK_REAL *const pencil =
            depth ? cache + (i-lo[0]+4) + Pack::depth_stride*
                        ((j-lo[1]+4) + (hi[1]-lo[1]+8)*(k-lo[2]))
                  : nullptr;
        // Constant strides let the compiler fold the nine sample
        // offsets into the load instructions for each pencil.
        const int dj = fixed_side ? fixed_side : layout2.dj;
        const int dk = fixed_side ? fixed_side*fixed_side : layout2.dk;
        const Pack::block_rows<Y, step, cache_xy, depth> deriv{
            work, step == 1 ? local : rows + lane,
            ijk, dj, dk, lane, store, invDxyz, eps,
            scalars, gf_gamt, gf_beta, lower, gf_exAt, pencil};
#include "../wolfram/Z4cowGPU_rhs_packed.hxx"
        __syncthreads();
      });
}

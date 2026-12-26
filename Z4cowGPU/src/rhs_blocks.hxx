// The RHS of `rhs_in_blocks`: one kernel takes the derivatives and the
// dissipation of a field where the statements first read them, and no array
// is stored between kernels. The statements are generated
// (`../wolfram/Z4cowGPU_set_rhs_blocks.wl`), and what is here is handwritten:
// the stencils of one field at one point, the two loops, and the choice
// between them.
//
// The statements ask for a field's stencils by one of two calls and read the
// members of what the call returns (the `.wl` script lists what else they
// find in the function they are pasted into):
//
//   stencils.first(pointer)    d1, d2, d3 and diss
//   stencils.second(pointer)   those, and dd11, dd12, dd13, dd22, dd23, dd33
//
// `pointer` is the field at the point. `diss` is the dissipation as the
// equations read it, a term of the field's time derivative: `epsdiss` times
// the Kreiss-Oliger operator of order 5.
//
// Two things hand out stencils:
//
// - `point_stencils`, for a build without a device. Each point takes every
//   derivative from the grid, a mixed second derivative as a stencil of
//   stencils. It is what the testsuite runs.
// - `tile_stencils`, for an optimised CUDA build. A block of 128 threads is a
//   tile of 16 by 8 points in one plane of z. For a mixed second derivative
//   the threads put the first derivatives in y and in z of their points in
//   the block's shared memory, some of them fill the four points around the
//   tile, and after a barrier each thread takes a line stencil there: 8 loads
//   where the grid would need 64. The arrangement is that of the kernel
//   `lane` of the speed-up patch that was sent to us, which was timed on dev
//   before this was written.
//
// Both take a line stencil with the functions `d1_on_line` and `on_line`
// below, which are for order 8 and for the dissipation of order 5 only.
// FiniteDiffX has the same weights (`finitediffx_derivsinline.hxx`,
// `finitediffx_dissinline.hxx`); these are a second statement of them, with
// no division and with the sums of opposite samples shared between the second
// derivative and the dissipation. The test `qc0-SC-o8-blocks` holds them to
// the reference data of a path that takes its stencils from FiniteDiffX.
//
// `rhs.cxx` pastes this once, inside the namespace of the thorn.

// The tile kernel is written with CUDA's shared memory and barrier, and an
// optimised build is the one it was timed on.
#if defined(AMREX_USE_GPU) && defined(__CUDACC__) && !defined(CCTK_DEBUG)
#define Z4COWGPU_RHS_IN_TILES
#endif

namespace Blocks {

// How far a stencil reaches on each side of its point
constexpr int reach = 4;

// The first derivative, of order 8, along a line of samples `step` apart
inline ARITH_DEVICE ARITH_INLINE CCTK_REAL d1_on_line(const CCTK_REAL *const f,
                                                      const int step,
                                                      const CCTK_REAL invh) {
  return ((-1.0 / 280) * (f[4 * step] - f[-4 * step]) +
          (4.0 / 105) * (f[3 * step] - f[-3 * step]) -
          (1.0 / 5) * (f[2 * step] - f[-2 * step]) +
          (4.0 / 5) * (f[step] - f[-step])) *
         invh;
}

// What one line gives: the first derivative, the second derivative, and the
// sixth difference over the spacing, of which the dissipation is the sum over
// the three lines over 64
struct line_t {
  CCTK_REAL first, second, sixth;
};

// The second derivative and the sixth difference share the sums of opposite
// samples, each less twice the centre. `second` is zero without `SECOND`.
template <bool SECOND>
inline ARITH_DEVICE ARITH_INLINE line_t on_line(const CCTK_REAL *const f,
                                                const int step,
                                                const CCTK_REAL invh) {
  const CCTK_REAL centre = 2 * f[0];
  const CCTK_REAL pair1 = f[step] + f[-step] - centre;
  const CCTK_REAL pair2 = f[2 * step] + f[-2 * step] - centre;
  const CCTK_REAL pair3 = f[3 * step] + f[-3 * step] - centre;
  const CCTK_REAL sixth = (pair3 - 6 * pair2 + 15 * pair1) * invh;
  CCTK_REAL second = 0;
  if constexpr (SECOND) {
    const CCTK_REAL pair4 = f[4 * step] + f[-4 * step] - centre;
    second = ((-1.0 / 560) * pair4 + (8.0 / 315) * pair3 - (1.0 / 5) * pair2 +
              (8.0 / 5) * pair1) *
             (invh * invh);
  }
  return {d1_on_line(f, step, invh), second, sixth};
}

// The three lines through a point, and the dissipation
struct lines_t {
  line_t x, y, z;
  CCTK_REAL diss;
};

template <bool SECOND>
inline ARITH_DEVICE ARITH_INLINE lines_t
on_lines(const CCTK_REAL *const f, const int dj, const int dk,
         const std::array<CCTK_REAL, 3> &invh, const CCTK_REAL epsdiss) {
  const line_t y = on_line<SECOND>(f, dj, invh[1]);
  const line_t z = on_line<SECOND>(f, dk, invh[2]);
  const line_t x = on_line<SECOND>(f, 1, invh[0]);
  return {x, y, z, epsdiss * ((x.sixth + y.sixth + z.sixth) * (1.0 / 64))};
}

// What the statements read of a field whose second derivatives no equation
// reads, and of one whose second derivatives an equation reads. They are two
// types, so a statement that reads a second derivative of a field it asked
// `first` of does not compile.
struct first_t {
  CCTK_REAL d1, d2, d3, diss;
};
struct second_t {
  CCTK_REAL d1, d2, d3, dd11, dd12, dd13, dd22, dd23, dd33, diss;
};

inline ARITH_DEVICE ARITH_INLINE first_t first_of(const lines_t &lines) {
  return {lines.x.first, lines.y.first, lines.z.first, lines.diss};
}

// Every derivative from the grid
struct point_stencils {
  const int dj, dk;
  const std::array<CCTK_REAL, 3> invh;
  const CCTK_REAL epsdiss;

  ARITH_DEVICE ARITH_INLINE first_t first(const CCTK_REAL *const f) const {
    return first_of(on_lines<false>(f, dj, dk, invh, epsdiss));
  }

  // A mixed derivative is the line stencil of the first derivatives at the
  // eight points beside this one, the same two stencils in the same order as
  // on a tile: in x of the one in y, in x of the one in z, and in y of the
  // one in z.
  ARITH_DEVICE ARITH_INLINE second_t second(const CCTK_REAL *const f) const {
    const lines_t lines = on_lines<true>(f, dj, dk, invh, epsdiss);
    CCTK_REAL dy_along_x[2 * reach + 1], dz_along_x[2 * reach + 1],
        dz_along_y[2 * reach + 1];
    for (int n = -reach; n <= reach; ++n) {
      if (n == 0)
        continue;
      dy_along_x[reach + n] = d1_on_line(f + n, dj, invh[1]);
      dz_along_x[reach + n] = d1_on_line(f + n, dk, invh[2]);
      dz_along_y[reach + n] = d1_on_line(f + n * dj, dk, invh[2]);
    }
    // The line stencil of a first derivative does not read its centre
    dy_along_x[reach] = dz_along_x[reach] = dz_along_y[reach] = 0;
    return {lines.x.first,
            lines.y.first,
            lines.z.first,
            lines.x.second,
            d1_on_line(dy_along_x + reach, 1, invh[0]),
            d1_on_line(dz_along_x + reach, 1, invh[0]),
            lines.y.second,
            d1_on_line(dz_along_y + reach, 1, invh[1]),
            lines.z.second,
            lines.diss};
  }
};

#ifdef Z4COWGPU_RHS_IN_TILES

// A tile: the points of one block of threads, in one plane of z. Thread
// `lane` of a block has the point `lane % tile_x`, `lane / tile_x` of its
// tile.
constexpr int tile_x = 16, tile_y = 8;
constexpr int tile_threads = tile_x * tile_y;

// A row of a plane in shared memory: a row of the tile and the points that a
// stencil in x reaches beside it
constexpr int plane_x = tile_x + 2 * reach;

// The threads of the first `halo_threads` lanes fill the points beside the
// tile in x, eight a row, and every thread fills one point above or below
// its own in y: the lower half of the tile the rows below it, the upper half
// the rows above.
constexpr int halo_threads = 2 * reach * tile_y;
static_assert(halo_threads <= tile_threads);
static_assert(tile_y == 2 * reach);

// The first derivatives of one field that the mixed derivatives are taken
// from: the one in y on the rows of the tile, and the one in z on those rows
// and on the rows that a stencil in y reaches above and below the tile
struct tile_planes {
  CCTK_REAL dy[tile_y * plane_x];
  CCTK_REAL dz[(tile_y + 2 * reach) * plane_x];
};

// The derivatives of a thread's own point from the grid, and the mixed ones
// from the block's shared memory.
//
// A block has two sets of planes and a field takes the one the field before
// it did not. A thread that is past the barrier of a field reads that field's
// planes while a faster thread may already write those of the next field, so
// the next field writes the other set; and no thread writes a set again
// before every thread has passed the barrier of the field in between, when
// all of them have read it. So one barrier a field is enough.
struct tile_stencils {
  tile_planes *const planes;
  const int lane, dj, dk;
  const std::array<CCTK_REAL, 3> invh;
  const CCTK_REAL epsdiss;
  // The set of planes that the next call of `second` takes
  int set = 0;

  ARITH_DEVICE ARITH_INLINE first_t first(const CCTK_REAL *const f) const {
    return first_of(on_lines<false>(f, dj, dk, invh, epsdiss));
  }

  ARITH_DEVICE ARITH_INLINE second_t second(const CCTK_REAL *const f) {
    const lines_t lines = on_lines<true>(f, dj, dk, invh, epsdiss);
    tile_planes &plane = planes[set];
    set ^= 1;

    // This thread's point: column `x` and row `y` of the tile, and `q` in a
    // plane of `dy`. A plane of `dz` has `reach` rows more below it.
    const int x = lane % tile_x, y = lane / tile_x;
    const int q = y * plane_x + x + reach;
    CCTK_REAL *const dz = plane.dz + reach * plane_x;
    plane.dy[q] = lines.y.first;
    dz[q] = lines.z.first;
    if (lane < halo_threads) {
      // Row `j` of the tile, and in it the column `i` of the plane: the four
      // before the tile or the four after it
      const int n = lane % (2 * reach);
      const int i = n < reach ? n : n + tile_x;
      const int j = lane / (2 * reach);
      const CCTK_REAL *const beside = f + (i - reach - x) + (j - y) * dj;
      plane.dy[j * plane_x + i] = d1_on_line(beside, dj, invh[1]);
      dz[j * plane_x + i] = d1_on_line(beside, dk, invh[2]);
    }
    {
      const int rows = y < reach ? -reach : tile_y - reach;
      dz[q + rows * plane_x] = d1_on_line(f + rows * dj, dk, invh[2]);
    }
    __syncthreads();
    return {lines.x.first,
            lines.y.first,
            lines.z.first,
            lines.x.second,
            d1_on_line(plane.dy + q, 1, invh[0]),
            d1_on_line(dz + q, 1, invh[0]),
            lines.y.second,
            d1_on_line(dz + q, plane_x, invh[1]),
            lines.z.second,
            lines.diss};
  }
};

// The first tile of a row or of a column of tiles starts at the box, and the
// last one is moved back so that it ends at the box: every thread of a block
// then has a point of the box and its stencils stay in the ghost zones. This
// is the index of the thread at `offset` in a tile that would start at
// `start`, in a box that ends before `limit`.
inline ARITH_DEVICE ARITH_INLINE int
tile_index(const int start, const int limit, const int size, const int offset) {
  return (start + size <= limit ? start : limit - size) + offset;
}

// Whether a launch of NT threads a block gives the threads of a block NT
// consecutive points of the launch, in order, which is what lets a block be a
// tile. AMReX does so today (`AMReX_GpuLaunchFunctsG.H`) and does not promise
// to, so one launch at startup records what each thread sees.
template <int NT> bool blocks_in_order() {
  const amrex::Box box(amrex::IntVect(0, 0, 0),
                       amrex::IntVect(2 * NT - 1, 1, 1));
  amrex::FArrayBox seen(box, 1, amrex::The_Managed_Arena());
  CCTK_REAL *const in_order = seen.dataPtr();
  amrex::ParallelFor<NT>(box, [=] AMREX_GPU_DEVICE(const int i, const int j,
                                                   const int k) noexcept {
    const int q = i + 2 * NT * (j + 2 * k);
    in_order[q] = int(blockDim.x) == NT && blockDim.y == 1 && blockDim.z == 1 &&
                  int(threadIdx.x) == q % NT && int(blockIdx.x) == q / NT;
  });
  amrex::Gpu::streamSynchronize();
  for (int q = 0; q < int(box.numPts()); ++q)
    if (in_order[q] != 1)
      return false;
  return true;
}

// The launch takes the planes of z in stripes of this many: the tiles of the
// first stripe of planes come first, row of tiles by row of tiles, and within
// a row of tiles plane by plane. It is the depth the kernel was timed with.
// The depth changes the order of the blocks and nothing a point computes.
constexpr int stripe_depth = 16;

// The shortest side in x and in y of a box that takes the tile kernel. The
// kernel was timed on boxes of this size and more.
constexpr int min_side = 16;

#endif // #ifdef Z4COWGPU_RHS_IN_TILES

// The path of one call of the RHS: a kernel of this file, or `other`, the
// path the call takes without `rhs_in_blocks`. `needs` is then what the
// kernel needs and the call does not have, or null when the parameter is not
// set.
enum class path_t { tiles, points, other };
struct choice_t {
  path_t path;
  const char *needs;
};

// The kernels have the equations in vacuum, at order 8 with the dissipation of
// order 5 and with `Theta` evolved, and `calc_derivs_live` asks for another
// path by name. The conditions of a device are tested last: the first of them
// launches a kernel, once.
inline choice_t choose(const vect<int, 3> &imin, const vect<int, 3> &imax) {
  DECLARE_CCTK_PARAMETERS;
  if (!rhs_in_blocks)
    return {path_t::other, nullptr};
  if (!vacuum_rhs)
    return {path_t::other, "vacuum_rhs = yes"};
  if (calc_derivs_live)
    return {path_t::other, "calc_derivs_live = no"};
  if (deriv_order != 8)
    return {path_t::other, "deriv_order = 8"};
  if (diss_order != 5)
    return {path_t::other, "diss_order = 5"};
  if (set_Theta_zero)
    return {path_t::other, "set_Theta_zero = no"};
#if defined(Z4COWGPU_RHS_IN_TILES)
  static const bool in_order = blocks_in_order<tile_threads>();
  if (!in_order)
    return {path_t::other, "a device that gives the threads of a block "
                           "consecutive points of a launch"};
  if (imax[0] - imin[0] < min_side || imax[1] - imin[1] < min_side ||
      imax[2] - imin[2] < 1)
    return {path_t::other, "a box of 16 points or more in x and in y"};
  return {path_t::tiles, nullptr};
#elif defined(AMREX_USE_GPU)
  return {path_t::other, "an optimised CUDA build or a build without a device"};
#else
  return {path_t::points, nullptr};
#endif
}

// Says once in a run, for each thing a call lacked, that calls which lack it
// take another path. The driver may call the RHS for several boxes at once
// from several threads.
inline void say_once(const char *const needs, const char *const taken) {
  static std::mutex mutex;
  static std::set<std::string> said;
  {
    const std::lock_guard<std::mutex> lock(mutex);
    if (!said.insert(needs).second)
      return;
  }
#pragma omp critical
  CCTK_VINFO("rhs_in_blocks = yes, and a call of the RHS that does not have "
             "%s takes the %s path",
             needs, taken);
}

} // namespace Blocks

#ifdef Z4COWGPU_RHS_IN_TILES

// The kernel on the interior `imin` to `imax` of a box, one launch.
//
// It is a named function, as `rhs_live` is, and declares the Cactus arguments
// and parameters itself, because the headers pasted into it find what they
// use by name.
template <int VARIANT>
void rhs_in_tiles(CCTK_ARGUMENTS, const vect<int, 3> imin,
                  const vect<int, 3> imax) {
  DECLARE_CCTK_ARGUMENTS_Z4cowGPU_RHS;
  DECLARE_CCTK_PARAMETERS;

  // Grid spacing, layout, grid functions, parameters and loop
#include "rhs_setup.hxx"

  using namespace Blocks;
  const CCTK_REAL eps = epsdiss;
  const int tiles_x = (imax[0] - imin[0] + tile_x - 1) / tile_x;
  const int tiles_y = (imax[1] - imin[1] + tile_y - 1) / tile_y;
  const int planes = imax[2] - imin[2];
  const int stripe = std::min(stripe_depth, planes);
  const int stripes = (planes + stripe - 1) / stripe;

  // The launch is a box of its own, with a block for each tile of each plane.
  // Along its first side are the threads of a block and the tiles of a row of
  // tiles, along its second the planes of a stripe and the rows of tiles, and
  // along its third the stripes.
  const vect<int, 3> launch_min{0, 0, 0},
      launch_max{tile_threads * tiles_x, stripe * tiles_y, stripes};
  grid.loop_box_device<0, 0, 0, 1, 1, tile_threads>(
      launch_min, launch_max, launch_min, launch_max,
      [=] ARITH_DEVICE(const PointDesc &launched) ARITH_INLINE {
        __shared__ tile_planes planes_of_block[2];

        // The last stripe may have planes past the box. A block is in one
        // plane, so all of its threads leave here together.
        const int k = imin[2] + launched.k * stripe + launched.j % stripe;
        if (k >= imax[2])
          return;

        const int lane = launched.i % tile_threads;
        const int tile_imin = imin[0] + (launched.i / tile_threads) * tile_x;
        const int tile_jmin = imin[1] + (launched.j / stripe) * tile_y;
        const int i = tile_index(tile_imin, imax[0], tile_x, lane % tile_x);
        const int j = tile_index(tile_jmin, imax[1], tile_y, lane / tile_x);
        const PointDesc p =
            grid.point_desc({false, false, false}, {i, j, k}, 0, {0, 0, 0},
                            {0, 0, 0}, {0, 0, 0}, imin, imax, imin, imax);
        const int ijk = layout2.linear(i, j, k);

        // A tile that was moved back computes points of the tile before it,
        // which that tile stores. Its threads still take every stencil, since
        // the threads of the block wait for each other at each barrier.
        const bool store = i >= tile_imin && j >= tile_jmin;

        tile_stencils stencils{planes_of_block, lane,    layout2.dj,
                               layout2.dk,      invDxyz, eps};

        // A probe: the statements as generated, or the variant of them that
        // loads a value at the point again after a barrier
        if constexpr (VARIANT == 0) {
#include "../wolfram/Z4cowGPU_set_rhs_blocks.hxx"
        } else {
#include "../wolfram/Z4cowGPU_set_rhs_blocks_reload.hxx"
        }

        // The kernel that was timed ends with a barrier, so this one does.
        // No thread reads shared memory after it.
        __syncthreads();
      });
}

#endif // #ifdef Z4COWGPU_RHS_IN_TILES

#ifndef AMREX_USE_GPU

// The same statements at every interior point of a box, with every derivative
// taken from the grid
template <int VARIANT>
void rhs_at_points(CCTK_ARGUMENTS) {
  DECLARE_CCTK_ARGUMENTS_Z4cowGPU_RHS;
  DECLARE_CCTK_PARAMETERS;

  // Grid spacing, layout, grid functions, parameters and loop
#include "rhs_setup.hxx"

  const CCTK_REAL eps = epsdiss;
  grid.loop_int_device<0, 0, 0>(
      grid.nghostzones, [=] ARITH_DEVICE(const PointDesc &p) ARITH_INLINE {
        const int ijk = layout2.linear(p.i, p.j, p.k);
        constexpr bool store = true;
        const Blocks::point_stencils stencils{layout2.dj, layout2.dk, invDxyz,
                                              eps};

        // A probe: the statements as generated, or the variant of them that
        // loads a value at the point again after a barrier
        if constexpr (VARIANT == 0) {
#include "../wolfram/Z4cowGPU_set_rhs_blocks.hxx"
        } else {
#include "../wolfram/Z4cowGPU_set_rhs_blocks_reload.hxx"
        }
      });
}

#endif // #ifndef AMREX_USE_GPU

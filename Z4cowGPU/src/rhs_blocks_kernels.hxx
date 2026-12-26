// rhs_blocks_kernels.hxx: the two kernels of `rhs_in_blocks`, for a probe pasted twice by `rhs_blocks.hxx`, once
// for each header of statements. The paster defines Z4COWGPU_BLOCKS_IN_TILES and Z4COWGPU_BLOCKS_AT_POINTS, the names
// of the two functions, and Z4COWGPU_BLOCKS_STATEMENTS, the header. (A template on the variant with the two headers in
// the branches of an `if constexpr` is refused by nvcc: a device lambda cannot first-capture a variable there.)

#ifdef Z4COWGPU_RHS_IN_TILES

// The kernel on the interior `imin` to `imax` of a box, one launch.
//
// It is a named function, as `rhs_live` is, and declares the Cactus arguments
// and parameters itself, because the headers pasted into it find what they
// use by name.
void Z4COWGPU_BLOCKS_IN_TILES(CCTK_ARGUMENTS, const vect<int, 3> imin,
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

#include Z4COWGPU_BLOCKS_STATEMENTS

        // The kernel that was timed ends with a barrier, so this one does.
        // No thread reads shared memory after it.
        __syncthreads();
      });
}

#endif // #ifdef Z4COWGPU_RHS_IN_TILES

#ifndef AMREX_USE_GPU

// The same statements at every interior point of a box, with every derivative
// taken from the grid
void Z4COWGPU_BLOCKS_AT_POINTS(CCTK_ARGUMENTS) {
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

#include Z4COWGPU_BLOCKS_STATEMENTS
      });
}

#endif // #ifndef AMREX_USE_GPU

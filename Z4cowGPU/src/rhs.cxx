#include <cctk.h>
#include <cctk_Arguments.h>
#include <cctk_Parameters.h>
#include <loop_device.hxx>
#include <finitediffx_gf3d5factory.hxx>

#include <algorithm>
#include <array>
#include <cmath>
#include <mutex>

#include <finitediffx_derivsinline.hxx>
#include <finitediffx_dissinline.hxx>
#include <finitediffx_storedfields.hxx>
#include <cformx.hxx>

namespace Z4cowGPU {
using namespace Arith;
using namespace Loop;
using namespace FiniteDiffX;
using namespace CFormX;

namespace {

// Times the phases of the RHS when the parameter `profile_rhs` is set.
//
// Kernels on a device are only queued when they are launched, so a phase has
// finished only after the device has been waited for. The driver waits once,
// after the last box (`CarpetX/src/schedule/callfunction.cxx`, the local
// mode), which is why its timer for this function cannot tell the phases
// apart. Waiting after each phase costs a little, and the driver may call
// this function for several boxes at once from several threads, so the lock
// lets one box through at a time. Neither happens when the parameter is off.
//
// The timers have the names below. Each belongs to one MPI process and holds
// the time summed over that process's boxes and over all calls.
//
// The thorn TimerReport does not print them by default: its schedule report
// lists the scheduled functions only (`TimerReport/src/Output.cc`, the
// function `Output`). Set `TimerReport::output_all_timers` for one file per
// process, or `output_all_timers_together`, `output_all_timers_readable` or
// `n_top_timers` for the average, minimum and maximum over all processes.
class PhaseProfiler {
public:
  // `temporaries` is both the allocation and the release of the temporaries.
  // The other phases are their kernels.
  enum phase_t { temporaries, derivs, rhs, diss, num_phases };

private:
  static std::mutex mutex;
  std::unique_lock<std::mutex> lock;
  const bool active;
  int running;

  static int handle(const int phase) {
    static const std::array<int, num_phases> handles = []() {
      std::array<int, num_phases> handles1;
      // The flesh's timers are not thread safe. The driver guards its own
      // with this same unnamed critical region
      // (`CarpetX/src/util/timer.cxx`).
#pragma omp critical
      {
        handles1[temporaries] = CCTK_TimerCreate("Z4cowGPU_RHS::temporaries");
        handles1[derivs] = CCTK_TimerCreate("Z4cowGPU_RHS::derivs");
        handles1[rhs] = CCTK_TimerCreate("Z4cowGPU_RHS::rhs");
        handles1[diss] = CCTK_TimerCreate("Z4cowGPU_RHS::diss");
      }
      return handles1;
    }();
    return handles[phase];
  }

  static void wait_for_device() {
#ifdef AMREX_USE_GPU
    amrex::Gpu::streamSynchronizeAll();
#endif
  }

public:
  PhaseProfiler() = delete;
  PhaseProfiler(const PhaseProfiler &) = delete;
  PhaseProfiler &operator=(const PhaseProfiler &) = delete;

  PhaseProfiler(const bool active)
      : lock(mutex, std::defer_lock), active(active), running(-1) {
    if (!active)
      return;
    lock.lock();
    // Work queued before this box belongs to no phase
    wait_for_device();
  }

  ~PhaseProfiler() { stop(); }

  // End the running phase, if any, and begin the given one
  void start(const phase_t phase) {
    if (!active)
      return;
    stop();
    const int handle1 = handle(phase);
#pragma omp critical
    CCTK_TimerStartI(handle1);
    running = phase;
  }

  void stop() {
    if (!active || running < 0)
      return;
    wait_for_device();
    const int handle1 = handle(running);
#pragma omp critical
    CCTK_TimerStopI(handle1);
    running = -1;
  }
};

std::mutex PhaseProfiler::mutex;

// Launches a kernel on the interior of a tile once per slab of at most
// `max_size_y` rows in y, where the driver's grid launches it once.
//
// At one time a kernel then reaches the rows of one slab, and not the whole
// plane of the tile. Slabs are full from the first row of the interior and the
// last takes what is left, so they are disjoint, their union is the interior,
// and `max_size_y` is the number of rows a launch covers. A value of at least
// the rows of the tile gives the one launch of the driver's grid.
//
// What a point is given does not depend on the slab it is launched in: the
// boundary fields of `PointDesc` come from `bnd_min` and `bnd_max`, which are
// the component's, and the launched box only decides which points are visited
// (`CarpetX/Loop/src/loop_device.hxx`, the function `loop_box_device`).
//
// This has what a generated kernel uses of `grid`, `nghostzones` and
// `loop_int_device`, and nothing else, so anything else a later header asks of
// it does not compile. It is not a `GridDescBaseDevice`: a derived grid that
// hides `loop_int_device` launches the whole tile wherever it is taken as its
// base. It is at namespace scope and not a template: a local class cannot have
// a member template, and with a type that does not depend on `ORD` the
// header's `grid.loop_int_device<0, 0, 0>(` needs no `template` in
// `rhs_stored`.
class SlabLauncher {
  const Loop::GridDescBaseDevice &tile;
  const int max_size_y;

public:
  const Arith::vect<int, Loop::dim> nghostzones;

  SlabLauncher() = delete;

  // `tile` must outlive this. `max_size_y` is at least 1, which is the range
  // of the parameter `max_rhs_slab_size_y` (`param.ccl`)
  SlabLauncher(const Loop::GridDescBaseDevice &tile, const int max_size_y)
      : tile(tile), max_size_y(max_size_y), nghostzones(tile.nghostzones) {}

  // Loop over all interior points of the tile. This is `loop_int_device` of
  // `GridDescBaseDevice` (`CarpetX/Loop/src/loop_device.hxx`) with a loop over
  // the slabs around its last line
  template <int CI, int CJ, int CK, typename F>
  inline CCTK_KERNEL void
  loop_int_device(const Arith::vect<int, Loop::dim> &group_nghostzones,
                  const F &f) const {
    vect<int, dim> bnd_min, bnd_max;
    tile.boundary_box<CI, CJ, CK>(group_nghostzones, bnd_min, bnd_max);
    vect<int, dim> imin, imax;
    tile.box_int<CI, CJ, CK>(group_nghostzones, imin, imax);
    for (int j = imin[1]; j < imax[1];) {
      // The rows are computed before they are added: `j + max_size_y` can
      // overflow, and this cannot
      const int rows = std::min(max_size_y, imax[1] - j);
      vect<int, dim> smin = imin, smax = imax;
      smin[1] = j;
      smax[1] = j + rows;
      tile.loop_box_device<CI, CJ, CK>(bnd_min, bnd_max, smin, smax, f);
      j += rows;
    }
  }
};

} // namespace

// The live RHS: one kernel takes the derivatives where it uses them, and holds
// the stencils of the one order ORD. `Z4cowGPU_RHS` chooses ORD on the host.
//
// This is a named function template and not a generic lambda: nvcc does not
// allow an extended lambda inside a generic lambda (CUDA Programming Guide,
// C++ language support, restrictions on extended lambdas). It declares the
// Cactus arguments and parameters itself, because the headers pasted into it
// find what they use by name.
template <int ORD> void rhs_live(CCTK_ARGUMENTS) {
  DECLARE_CCTK_ARGUMENTS_Z4cowGPU_RHS;
  DECLARE_CCTK_PARAMETERS;

  // Grid spacing, layout, grid functions, parameters and loop
#include "rhs_setup.hxx"

  // Nothing is stored: every derivative is a stencil on the grid function
  const FiniteDiffX::LiveStencils<CCTK_REAL> stencils{layout2, invDxyz};

  // The derivatives, taken with `stencils`
#include "../wolfram/Z4cowGPU_derivs1st.hxx"
#include "../wolfram/Z4cowGPU_derivs2nd.hxx"

  // The kernel names every evolved variable after its `gf_` pointer, without
  // the prefix. Two of those names, `W` and `Theta`, are also Cactus arguments
  // of this function, and in this block they shadow them, on purpose.
  {
#include "../wolfram/Z4cowGPU_set_rhs.hxx"
  }
}

// The stored RHS: the same kernel as the live one, with the mixed second
// derivatives taken from stored arrays. What is stored is d_y and d_z of the
// fields in the one list below, filled by one kernel before the RHS kernel
// (`finitediffx_storedfields.hxx`). It is a function template for the reasons
// given at `rhs_live`. It starts the phases `temporaries`, `derivs` and `rhs`
// of the profiler itself, and returns in `temporaries`.
template <int ORD> void rhs_stored(CCTK_ARGUMENTS, PhaseProfiler &profiler) {
  DECLARE_CCTK_ARGUMENTS_Z4cowGPU_RHS;
  DECLARE_CCTK_PARAMETERS;

  // Grid spacing, layout, grid functions, parameters and loop. The grid
  // functions are pointers here
#include "rhs_setup.hxx"

  profiler.start(PhaseProfiler::temporaries);

  // The fields the kernel takes second derivatives of. This list is the only
  // statement of what is stored: the number of arrays follows from it, and a
  // second derivative of a field that is not in it does not compile
  const GF3D5layout layout5 = FiniteDiffX::get_GF3D5layout<0, 0, 0>(cctkGH);
  const FiniteDiffX::StoredFields stored(layout5, gf_W, gf_gamt, gf_alpha,
                                         gf_beta);

  profiler.start(PhaseProfiler::derivs);

  stored.template store<ORD>(grid, layout2, invDxyz);

  profiler.start(PhaseProfiler::rhs);

  // The RHS kernel is launched once per slab of the tile, so that it has the
  // rows of one slab in reach at a time, and not the whole plane. The slabs
  // are cut from the grid that `store` took its box from, so what is stored
  // for and what is launched on are one tile interior
  const SlabLauncher slabs(grid, max_rhs_slab_size_y);

  {
    // In this block the four names of the list are the stored fields, in the
    // order of the list. The other fields stay the pointers they are
    const auto &[gf_W, gf_gamt, gf_alpha, gf_beta] = stored.fields();

    // The mixed second derivatives are stencils on the stored arrays, and
    // every other derivative is a stencil on the grid function
    const FiniteDiffX::StoredStencils<CCTK_REAL> stencils{layout2, layout5,
                                                          invDxyz};

    // In this block `grid` is the slab launcher: the kernel's header launches
    // with whatever has that name. It is built above and renamed here because
    // a `grid` declared from `grid` would name itself
    const SlabLauncher &grid = slabs;

    // The derivatives, taken with `stencils`
#include "../wolfram/Z4cowGPU_derivs1st.hxx"
#include "../wolfram/Z4cowGPU_derivs2nd.hxx"

    // `W` and `Theta` shadow the Cactus arguments here, as in `rhs_live`. The
    // kernel captures the copies of the fields that its header makes, not the
    // names above
#include "../wolfram/Z4cowGPU_set_rhs.hxx"
  }

  // The stored arrays are released where this function ends. On a device the
  // release is only queued there (`The_Async_Arena`,
  // `CarpetX/Loop/src/loop.hxx`) and is carried out by the next wait
  // (`StreamManager::sync`, `amrex/Src/Base/AMReX_GpuDevice.cpp`). End the
  // RHS phase first, so that neither is charged to the RHS kernel.
  profiler.start(PhaseProfiler::temporaries);
}

extern "C" void Z4cowGPU_RHS(CCTK_ARGUMENTS) {
  DECLARE_CCTK_ARGUMENTS_Z4cowGPU_RHS;
  DECLARE_CCTK_PARAMETERS;

  for (int d = 0; d < 3; ++d)
    if (cctk_nghostzones[d] < deriv_order / 2)
      CCTK_VERROR("Need at least %d ghost zones", deriv_order / 2);

  // Grid spacing, layout, grid functions, parameters and loop
#include "rhs_setup.hxx"

  PhaseProfiler profiler(profile_rhs);

  if (calc_derivs_live) {

    // The derivatives are part of the one kernel here
    profiler.start(PhaseProfiler::rhs);

    // The order is chosen here, on the host, once per call
    switch (deriv_order) {
    case 2:
      rhs_live<2>(CCTK_PASS_CTOC);
      break;
    case 4:
      rhs_live<4>(CCTK_PASS_CTOC);
      break;
    case 6:
      rhs_live<6>(CCTK_PASS_CTOC);
      break;
    case 8:
      rhs_live<8>(CCTK_PASS_CTOC);
      break;
    default:
      CCTK_VERROR("Unsupported deriv_order %d", int(deriv_order));
    }

  } else {

    // `rhs_stored` starts its own phases. The order is chosen as above
    switch (deriv_order) {
    case 2:
      rhs_stored<2>(CCTK_PASS_CTOC, profiler);
      break;
    case 4:
      rhs_stored<4>(CCTK_PASS_CTOC, profiler);
      break;
    case 6:
      rhs_stored<6>(CCTK_PASS_CTOC, profiler);
      break;
    case 8:
      rhs_stored<8>(CCTK_PASS_CTOC, profiler);
      break;
    default:
      CCTK_VERROR("Unsupported deriv_order %d", int(deriv_order));
    }
  }

  // Dissipation
  profiler.start(PhaseProfiler::diss);

#include "../wolfram/Z4cowGPU_applydiss.hxx"

  applydiss(gf_W, gf_dtW);
  for (int a = 0; a < 6; ++a)
    applydiss(gf_gamt[a], gf_dtgamt[a]);
  applydiss(gf_exKh, gf_dtexKh);
  for (int a = 0; a < 6; ++a)
    applydiss(gf_exAt[a], gf_dtexAt[a]);
  for (int a = 0; a < 3; ++a)
    applydiss(gf_trGt[a], gf_dttrGt[a]);
  if (!set_Theta_zero)
    applydiss(gf_Theta, gf_dtTheta);
  applydiss(gf_alpha, gf_dtalpha);
  for (int a = 0; a < 3; ++a)
    applydiss(gf_beta[a], gf_dtbeta[a]);

  profiler.stop();
}

extern "C" void Z4cowGPU_Sync(CCTK_ARGUMENTS) {
  // do nothing
}

} // namespace Z4cowGPU

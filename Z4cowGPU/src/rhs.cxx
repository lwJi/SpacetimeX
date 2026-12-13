#include <cctk.h>
#include <cctk_Arguments.h>
#include <cctk_Parameters.h>
#include <loop_device.hxx>
#include <finitediffx_gf3d5factory.hxx>

#include <array>
#include <cmath>
#include <mutex>

#include <finitediffx_derivsGF3D5.hxx>
#include <finitediffx_derivsinline.hxx>
#include <finitediffx_dissinline.hxx>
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
  //
  // The five `probe_*` phases are the passes of the probe of the stored
  // contractions, which run between `derivs` and `rhs` and change no value
  // that is read. `whole` is the kernels of a family as `derivs` has them, a
  // second time. `sum` and `contracted` are the same kernels storing the sum
  // or the contraction of the derivatives where `whole` stores each of them.
  enum phase_t {
    temporaries,
    derivs,
    rhs,
    diss,
    probe_gamt_whole,
    probe_gamt_sum,
    probe_gamt_contracted,
    probe_exAt_whole,
    probe_exAt_contracted,
    num_phases
  };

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
        handles1[probe_gamt_whole] =
            CCTK_TimerCreate("Z4cowGPU_RHS::probe_gamt_whole");
        handles1[probe_gamt_sum] =
            CCTK_TimerCreate("Z4cowGPU_RHS::probe_gamt_sum");
        handles1[probe_gamt_contracted] =
            CCTK_TimerCreate("Z4cowGPU_RHS::probe_gamt_contracted");
        handles1[probe_exAt_whole] =
            CCTK_TimerCreate("Z4cowGPU_RHS::probe_exAt_whole");
        handles1[probe_exAt_contracted] =
            CCTK_TimerCreate("Z4cowGPU_RHS::probe_exAt_contracted");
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

} // namespace

// The live RHS: one kernel takes the derivatives where it uses them, and holds
// the stencils of the one order ORD. `Z4cowGPU_RHS` chooses ORD on the host.
//
// This is a named function template, as `calc_derivs1st` is
// (`finitediffx_derivsGF3D5.hxx`), and not a generic lambda: nvcc does not
// allow an extended lambda inside a generic lambda (CUDA Programming Guide,
// C++ language support, restrictions on extended lambdas). It declares the
// Cactus arguments and parameters itself, because the headers pasted into it
// find what they use by name.
template <int ORD> void rhs_live(CCTK_ARGUMENTS) {
  DECLARE_CCTK_ARGUMENTS_Z4cowGPU_RHS;
  DECLARE_CCTK_PARAMETERS;

  // Grid spacing, layout, grid functions, parameters and loop
#include "rhs_setup.hxx"

  // Derivs Lambdas
#include "../wolfram/Z4cowGPU_derivs1st.hxx"
#include "../wolfram/Z4cowGPU_derivs2nd.hxx"

#include "../wolfram/Z4cowGPU_set_rhs.hxx"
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

    profiler.start(PhaseProfiler::temporaries);

    // Tile variables for derivatives and so on
    // 132 that the RHS kernel reads, and 18 that the probe writes and
    // nothing reads
    const int ntmps = 150;
    int itmp = 0;
    const GF3D5layout layout5 = FiniteDiffX::get_GF3D5layout<0, 0, 0>(cctkGH);
    FiniteDiffX::GF3D5Factory<CCTK_REAL> fct(layout5, ntmps, itmp);

    const auto tl_dW = fct.make_vec_gf();
    const auto tl_ddW = fct.make_smat_gf();
    const auto tl_dgamt = fct.make_smat_vec_gf();
    const auto tl_ddgamt = fct.make_smat_smat_gf();
    const auto tl_dexKh = fct.make_vec_gf();
    const auto tl_dexAt = fct.make_smat_vec_gf();
    const auto tl_dtrGt = fct.make_vec_vec_gf();
    const auto tl_dTheta = fct.make_vec_gf();
    const auto tl_dalpha = fct.make_vec_gf();
    const auto tl_ddalpha = fct.make_smat_gf();
    const auto tl_dbeta = fct.make_vec_vec_gf();
    const auto tl_ddbeta = fct.make_vec_smat_gf();

    // The arrays of the probe, after the 132 so that those are where they
    // are without it
    const auto tl_probe_sum = fct.make_smat_gf();
    const auto tl_trddgamt = fct.make_smat_gf();
    const auto tl_betadexAt = fct.make_smat_gf();

    if (itmp != ntmps)
      CCTK_VERROR("Wrong number of temporary variables: ntmps=%d itmp=%d",
                  ntmps, itmp);
    itmp = -1;

    // Define derivs lambdas
    const auto calcderivs1st = [&](const auto &dgf, const auto &gf_) {
      calc_derivs1st<0, 0, 0>(grid, layout5, dgf, layout2, gf_, invDxyz,
                              deriv_order);
    };
    const auto calcderivs2nd = [&](const auto &dgf, const auto &ddgf,
                                   const auto &gf_) {
      calc_derivs2nd<0, 0, 0>(grid, layout5, dgf, ddgf, layout2, gf_, invDxyz,
                              deriv_order);
    };

    // What the launchers that hand the derivatives of one field to a sink
    // take: the arrays of its first derivatives, and the field. The element
    // count is written out, since `std::array{tl_dgamt[0]}` deduces a copy
    // of the inner array.
    using dgf1 = std::array<std::array<GF3D5<CCTK_REAL>, 3>, 1>;
    using gf1 = std::array<const CCTK_REAL *, 1>;

    profiler.start(PhaseProfiler::derivs);

    calcderivs2nd(tl_dW, tl_ddW, gf_W);
    calcderivs2nd(tl_dgamt, tl_ddgamt, gf_gamt);
    calcderivs1st(tl_dexKh, gf_exKh);
    calcderivs1st(tl_dexAt, gf_exAt);
    calcderivs1st(tl_dtrGt, gf_trGt);
    calcderivs1st(tl_dTheta, gf_Theta);
    calcderivs2nd(tl_dalpha, tl_ddalpha, gf_alpha);
    calcderivs2nd(tl_dbeta, tl_ddbeta, gf_beta);

    // The probe: five passes over `gamt` and `exAt`, each under a timer of
    // its own. They store again the values that are there, or values that
    // nothing reads, so the RHS kernel below reads what it reads without
    // them.

    // The six kernel pairs of `gamt`, as above
    profiler.start(PhaseProfiler::probe_gamt_whole);
    calcderivs2nd(tl_dgamt, tl_ddgamt, gf_gamt);

    // The same six pairs, the second kernel storing `d_x` and the plain sum
    // of its six second derivatives: two stores for seven. The sink is
    // written here and not in a generic lambda, as nvcc requires of an
    // extended lambda.
    profiler.start(PhaseProfiler::probe_gamt_sum);
    for (int a = 0; a < 6; ++a) {
      const auto p_sum = tl_probe_sum[a].ptr;
      calc_derivs2nd<0, 0, 0>(
          grid, layout5, dgf1{tl_dgamt[a]}, layout2, gf1{gf_gamt[a]}, invDxyz,
          deriv_order,
          [=] CCTK_DEVICE(const PointDesc &p,
                          const std::array<std::array<CCTK_REAL, 6>, 1> &dd)
              CCTK_ATTRIBUTE_ALWAYS_INLINE {
                const int ijk5 = layout5.linear(p.i, p.j, p.k);
                p_sum[ijk5] = dd[0][0] + dd[0][1] + dd[0][2] + dd[0][3] +
                              dd[0][4] + dd[0][5];
              });
    }

    // The same six pairs storing `d_x` and `trddgamt`, then the six kernels
    // of `exAt` as above under `probe_exAt_whole`, then the same six storing
    // `betadexAt` under `probe_exAt_contracted`: the header starts those two
    // timers itself. In a block, since the header names `gamt11` as a
    // pointer and the RHS kernel names it as a value.
    profiler.start(PhaseProfiler::probe_gamt_contracted);
    {
#include "../wolfram/Z4cowGPU_store_derivs_GF3D5.hxx"
    }

    profiler.start(PhaseProfiler::rhs);

#include "../wolfram/Z4cowGPU_set_rhs_GF3D5.hxx"

    // The temporaries are released where this block ends. On a device the
    // release is only queued there (`The_Async_Arena`,
    // `CarpetX/Loop/src/loop.hxx`) and is carried out by the next wait
    // (`StreamManager::sync`, `amrex/Src/Base/AMReX_GpuDevice.cpp`). End the
    // RHS phase first, so that neither is charged to the RHS kernel.
    profiler.start(PhaseProfiler::temporaries);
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

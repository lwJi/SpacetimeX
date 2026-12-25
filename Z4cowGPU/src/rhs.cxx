#include <cctk.h>
#include <cctk_Arguments.h>
#include <cctk_Parameters.h>
#include <loop_device.hxx>
#include <finitediffx_gf3d5factory.hxx>

#include <algorithm>
#include <array>
#include <cmath>
#include <mutex>
#include <string>

#include <finitediffx_derivsGF3D5.hxx>
#include <finitediffx_derivsinline.hxx>
#include <finitediffx_dissinline.hxx>
#include <cformx.hxx>

#include "rhs_packed.hxx"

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
  // The other phases are their kernels. `diss` is a phase of the live path
  // only: on the stored path the kernels of `derivs` store the dissipation
  // and the kernel of `rhs` reads it, so the timer is not started there.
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

  // The wider of the derivative stencil and the dissipation stencil, which is
  // `calc_diss<diss_order - 1>` and reaches `(diss_order + 1) / 2` points
  // (`Z4cowGPU_applydiss.wl`, `finitediffx_dissinline.hxx`)
  const int reach = std::max(deriv_order / 2, (diss_order + 1) / 2);
  for (int d = 0; d < 3; ++d)
    if (cctk_nghostzones[d] < reach)
      CCTK_VERROR("Need at least %d ghost zones", reach);

  // Grid spacing, layout, grid functions, parameters and loop
#include "rhs_setup.hxx"

  PhaseProfiler profiler(profile_rhs);

  // The packed path is for vacuum, without the live derivatives, at order 8
  // with the dissipation of order 5 and with `Theta` evolved: its kernels
  // exist in that form only (`rhs_packed.hxx`). `fuse_dissipation` asks for
  // it. A run that asks and does not meet a condition takes the path it would
  // take without the parameter, and says once which condition it is.
  const bool packed = fuse_dissipation && vacuum_rhs && !calc_derivs_live &&
                      deriv_order == 8 && diss_order == 5 && !set_Theta_zero;
  if (fuse_dissipation && !packed) {
    static std::once_flag said;
    std::call_once(said, [&]() {
      std::string unmet;
      const auto needs = [&](const bool met, const std::string &setting) {
        if (!met)
          unmet += (unmet.empty() ? "" : ", ") + setting;
      };
      needs(vacuum_rhs, "vacuum_rhs = yes");
      needs(!calc_derivs_live, "calc_derivs_live = no");
      needs(deriv_order == 8, "deriv_order = 8");
      needs(diss_order == 5, "diss_order = 5");
      needs(!set_Theta_zero, "set_Theta_zero = no");
#pragma omp critical
      CCTK_VINFO("fuse_dissipation = yes, and the RHS does not take the "
                 "packed path, which needs %s: it takes the %s path",
                 unmet.c_str(), calc_derivs_live ? "live" : "stored");
    });
  }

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

    // Dissipation: a kernel for each field, which adds to what the RHS kernel
    // stored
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

  } else if (packed) {

    rhs_packed(CCTK_PASS_CTOC, profiler);

  } else {

    profiler.start(PhaseProfiler::temporaries);

    // Tile variables for derivatives and so on
    const int ntmps = 132;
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

    if (itmp != ntmps)
      CCTK_VERROR("Wrong number of temporary variables: ntmps=%d itmp=%d",
                  ntmps, itmp);
    itmp = -1;

    // Define derivs lambdas
    //
    // The kernel that stores the derivatives of a field also stores `coeff`
    // times its dissipation in the field's `dt` array, and the RHS kernel
    // reads it there as an input (`Z4cowGPU_set_rhs_GF3D5.wl`). These are the
    // two ways this branch takes a derivative, so no field can be left
    // without its term: a `dt` array that was not stored here is poison when
    // the RHS kernel reads it. `diss_order - 1` is the argument of
    // `calc_diss` that `Z4cowGPU_applydiss.wl` takes.
    const auto calcderivs1st = [&](const auto &dgf, const auto &gf_,
                                   const auto &gf_dt_, const CCTK_REAL coeff) {
      calc_derivs1st_diss<0, 0, 0>(grid, layout5, dgf, layout2, gf_, gf_dt_,
                                   coeff, invDxyz, deriv_order, diss_order - 1);
    };
    const auto calcderivs2nd = [&](const auto &dgf, const auto &ddgf,
                                   const auto &gf_, const auto &gf_dt_,
                                   const CCTK_REAL coeff) {
      calc_derivs2nd_diss<0, 0, 0>(grid, layout5, dgf, ddgf, layout2, gf_,
                                   gf_dt_, coeff, invDxyz, deriv_order,
                                   diss_order - 1);
    };

    profiler.start(PhaseProfiler::derivs);

    calcderivs2nd(tl_dW, tl_ddW, gf_W, gf_dtW, epsdiss);
    calcderivs2nd(tl_dgamt, tl_ddgamt, gf_gamt, gf_dtgamt, epsdiss);
    calcderivs1st(tl_dexKh, gf_exKh, gf_dtexKh, epsdiss);
    calcderivs1st(tl_dexAt, gf_exAt, gf_dtexAt, epsdiss);
    calcderivs1st(tl_dtrGt, gf_trGt, gf_dttrGt, epsdiss);
    // `set_Theta_zero` leaves `Theta` without dissipation: a zero is stored
    calcderivs1st(tl_dTheta, gf_Theta, gf_dtTheta,
                  set_Theta_zero ? 0 : epsdiss);
    calcderivs2nd(tl_dalpha, tl_ddalpha, gf_alpha, gf_dtalpha, epsdiss);
    calcderivs2nd(tl_dbeta, tl_ddbeta, gf_beta, gf_dtbeta, epsdiss);

    profiler.start(PhaseProfiler::rhs);

    // Between the kernels of `derivs` and that of `rhs` a `dt` array holds
    // the dissipation of its field. The RHS kernel reads it under this name
    // and then stores the time derivative in the same array.
    const auto gf_dissW = gf_dtW;
    const auto gf_dissgamt = gf_dtgamt;
    const auto gf_dissexKh = gf_dtexKh;
    const auto gf_dissexAt = gf_dtexAt;
    const auto gf_disstrGt = gf_dttrGt;
    const auto gf_dissTheta = gf_dtTheta;
    const auto gf_dissalpha = gf_dtalpha;
    const auto gf_dissbeta = gf_dtbeta;

#include "../wolfram/Z4cowGPU_set_rhs_GF3D5.hxx"

    // The temporaries are released where this block ends. On a device the
    // release is only queued there (`The_Async_Arena`,
    // `CarpetX/Loop/src/loop.hxx`) and is carried out by the next wait
    // (`StreamManager::sync`, `amrex/Src/Base/AMReX_GpuDevice.cpp`). End the
    // RHS phase first, so that neither is charged to the RHS kernel.
    profiler.start(PhaseProfiler::temporaries);
  }

  profiler.stop();
}

extern "C" void Z4cowGPU_Sync(CCTK_ARGUMENTS) {
  // do nothing
}

} // namespace Z4cowGPU

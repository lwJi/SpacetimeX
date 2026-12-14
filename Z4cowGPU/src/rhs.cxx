#include <cctk.h>
#include <cctk_Arguments.h>
#include <cctk_Parameters.h>
#include <loop_device.hxx>
#include <finitediffx_gf3d5factory.hxx>

#include <array>
#include <cmath>
#include <initializer_list>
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

// PROBE, not for merging. Points every array of a nested std::array of
// temporaries at one array.
template <typename T>
static void probe_alias(Loop::GF3D5<T> &a, const Loop::GF3D5<T> &b) {
  a = b;
}
template <typename A, std::size_t N, typename T>
static void probe_alias(std::array<A, N> &a, const Loop::GF3D5<T> &b) {
  for (auto &x : a)
    probe_alias(x, b);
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
    const auto calcderivs1st = [&](const auto &dgf, const auto &gf_) {
      calc_derivs1st<0, 0, 0>(grid, layout5, dgf, layout2, gf_, invDxyz,
                              deriv_order);
    };
    const auto calcderivs2nd = [&](const auto &dgf, const auto &ddgf,
                                   const auto &gf_) {
      calc_derivs2nd<0, 0, 0>(grid, layout5, dgf, ddgf, layout2, gf_, invDxyz,
                              deriv_order);
    };

    profiler.start(PhaseProfiler::derivs);

    calcderivs2nd(tl_dW, tl_ddW, gf_W);
    calcderivs2nd(tl_dgamt, tl_ddgamt, gf_gamt);
    calcderivs1st(tl_dexKh, gf_exKh);
    calcderivs1st(tl_dexAt, gf_exAt);
    calcderivs1st(tl_dtrGt, gf_trGt);
    calcderivs1st(tl_dTheta, gf_Theta);
    calcderivs2nd(tl_dalpha, tl_ddalpha, gf_alpha);
    calcderivs2nd(tl_dbeta, tl_ddbeta, gf_beta);

    profiler.start(PhaseProfiler::rhs);

    // PROBE, not for merging. The RHS kernel is launched four more times
    // before the real launch, each with some of its 164 input arrays pointed
    // at fewer distinct arrays. All five launches are of one kernel; only the
    // number of distinct arrays a thread loads differs. The first four write
    // to the RHS grid functions, which the last, real launch overwrites.
    //   level 1: the 10 stress-energy arrays are one              155 distinct
    //   level 2: ddgamt, ddbeta, dexAt keep one array a component  107 distinct
    //   level 3: every component keeps only its x derivative        54 distinct
    //   level 4: all derivatives are one, stress-energy is one      24 distinct
    //   level 0: the real launch                                   164 distinct
    const auto &gf_eTt_real = gf_eTt;
    const auto &gf_eT_real = gf_eT;
    const std::array<const CCTK_REAL *, 3> gf_eTt_one{gf_eTtt, gf_eTtt,
                                                      gf_eTtt};
    const std::array<const CCTK_REAL *, 6> gf_eT_one{
        gf_eTtt, gf_eTtt, gf_eTtt, gf_eTtt, gf_eTtt, gf_eTtt};
    for (const int level : {1, 2, 3, 4, 0}) {
      auto al_dW = tl_dW;
      auto al_ddW = tl_ddW;
      auto al_dgamt = tl_dgamt;
      auto al_ddgamt = tl_ddgamt;
      auto al_dexKh = tl_dexKh;
      auto al_dexAt = tl_dexAt;
      auto al_dtrGt = tl_dtrGt;
      auto al_dTheta = tl_dTheta;
      auto al_dalpha = tl_dalpha;
      auto al_ddalpha = tl_ddalpha;
      auto al_dbeta = tl_dbeta;
      auto al_ddbeta = tl_ddbeta;
      if (level == 2) {
        for (int c = 0; c < 6; ++c) {
          probe_alias(al_ddgamt[c], tl_ddgamt[c][0]);
          probe_alias(al_dexAt[c], tl_dexAt[c][0]);
        }
        for (int c = 0; c < 3; ++c)
          probe_alias(al_ddbeta[c], tl_ddbeta[c][0]);
      }
      if (level == 3 || level == 4) {
        const bool one = level == 4;
        probe_alias(al_dW, tl_dW[0]);
        probe_alias(al_ddW, tl_dW[0]);
        for (int c = 0; c < 6; ++c) {
          probe_alias(al_dgamt[c], one ? tl_dW[0] : tl_dgamt[c][0]);
          probe_alias(al_ddgamt[c], one ? tl_dW[0] : tl_dgamt[c][0]);
          probe_alias(al_dexAt[c], one ? tl_dW[0] : tl_dexAt[c][0]);
        }
        probe_alias(al_dexKh, one ? tl_dW[0] : tl_dexKh[0]);
        probe_alias(al_dTheta, one ? tl_dW[0] : tl_dTheta[0]);
        probe_alias(al_dalpha, one ? tl_dW[0] : tl_dalpha[0]);
        probe_alias(al_ddalpha, one ? tl_dW[0] : tl_dalpha[0]);
        for (int c = 0; c < 3; ++c) {
          probe_alias(al_dtrGt[c], one ? tl_dW[0] : tl_dtrGt[c][0]);
          probe_alias(al_dbeta[c], one ? tl_dW[0] : tl_dbeta[c][0]);
          probe_alias(al_ddbeta[c], one ? tl_dW[0] : tl_dbeta[c][0]);
        }
      }
      {
        const auto &tl_dW = al_dW;
        const auto &tl_ddW = al_ddW;
        const auto &tl_dgamt = al_dgamt;
        const auto &tl_ddgamt = al_ddgamt;
        const auto &tl_dexKh = al_dexKh;
        const auto &tl_dexAt = al_dexAt;
        const auto &tl_dtrGt = al_dtrGt;
        const auto &tl_dTheta = al_dTheta;
        const auto &tl_dalpha = al_dalpha;
        const auto &tl_ddalpha = al_ddalpha;
        const auto &tl_dbeta = al_dbeta;
        const auto &tl_ddbeta = al_ddbeta;
        const bool one_eT = level == 1 || level == 4;
        const auto &gf_eTt = one_eT ? gf_eTt_one : gf_eTt_real;
        const auto &gf_eT = one_eT ? gf_eT_one : gf_eT_real;
#include "../wolfram/Z4cowGPU_set_rhs_GF3D5.hxx"
      }
    }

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

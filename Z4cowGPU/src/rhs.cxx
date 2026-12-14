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

// PROBE, not for merging. An output of the RHS kernel that is stored, or one
// that is dropped. A kernel that drops an output does not compute it.
struct ProbeDrop {
  template <typename T>
  CCTK_DEVICE CCTK_HOST const ProbeDrop &operator=(const T &) const {
    return *this;
  }
};
template <bool STORE> struct ProbeOut {
  CCTK_REAL *ptr;
  CCTK_DEVICE CCTK_HOST CCTK_REAL &operator[](const int i) const {
    return ptr[i];
  }
};
template <> struct ProbeOut<false> {
  CCTK_REAL *ptr;
  CCTK_DEVICE CCTK_HOST ProbeDrop operator[](const int) const { return {}; }
};
template <bool STORE, std::size_t N>
std::array<ProbeOut<STORE>, N>
probe_outs(const std::array<CCTK_REAL *, N> &ptrs) {
  std::array<ProbeOut<STORE>, N> outs;
  for (std::size_t n = 0; n < N; ++n)
    outs[n].ptr = ptrs[n];
  return outs;
}

// PROBE, not for merging. The stored RHS kernel with only the output groups
// of MASK: bit 0 W, 1 gamt, 2 exKh, 3 exAt, 4 trGt, 5 Theta, 6 alpha, 7 beta.
// It is the generated kernel of `Z4cowGPU_RHS`, pasted here with the other
// outputs dropped. A function template, for the reason given at `rhs_live`.
using ProbeTmps = FiniteDiffX::GF3D5Factory<CCTK_REAL>;
template <unsigned MASK>
void rhs_part(CCTK_ARGUMENTS, const GF3D5layout &layout5,
              const ProbeTmps::VecGF &tl_dW, const ProbeTmps::SmatGF &tl_ddW,
              const ProbeTmps::SmatVecGF &tl_dgamt,
              const ProbeTmps::SmatSmatGF &tl_ddgamt,
              const ProbeTmps::VecGF &tl_dexKh,
              const ProbeTmps::SmatVecGF &tl_dexAt,
              const ProbeTmps::VecVecGF &tl_dtrGt,
              const ProbeTmps::VecGF &tl_dTheta,
              const ProbeTmps::VecGF &tl_dalpha,
              const ProbeTmps::SmatGF &tl_ddalpha,
              const ProbeTmps::VecVecGF &tl_dbeta,
              const ProbeTmps::VecSmatGF &tl_ddbeta) {
  DECLARE_CCTK_ARGUMENTS_Z4cowGPU_RHS;
  DECLARE_CCTK_PARAMETERS;

#include "rhs_setup.hxx"

  CCTK_REAL *const real_dtW = gf_dtW;
  const auto &real_dtgamt = gf_dtgamt;
  CCTK_REAL *const real_dtexKh = gf_dtexKh;
  const auto &real_dtexAt = gf_dtexAt;
  const auto &real_dttrGt = gf_dttrGt;
  CCTK_REAL *const real_dtTheta = gf_dtTheta;
  CCTK_REAL *const real_dtalpha = gf_dtalpha;
  const auto &real_dtbeta = gf_dtbeta;
  {
    const ProbeOut<(MASK >> 0) & 1> gf_dtW{real_dtW};
    const auto gf_dtgamt = probe_outs<(MASK >> 1) & 1, 6>(real_dtgamt);
    const ProbeOut<(MASK >> 2) & 1> gf_dtexKh{real_dtexKh};
    const auto gf_dtexAt = probe_outs<(MASK >> 3) & 1, 6>(real_dtexAt);
    const auto gf_dttrGt = probe_outs<(MASK >> 4) & 1, 3>(real_dttrGt);
    const ProbeOut<(MASK >> 5) & 1> gf_dtTheta{real_dtTheta};
    const ProbeOut<(MASK >> 6) & 1> gf_dtalpha{real_dtalpha};
    const auto gf_dtbeta = probe_outs<(MASK >> 7) & 1, 3>(real_dtbeta);
#include "../wolfram/Z4cowGPU_set_rhs_GF3D5.hxx"
  }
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

    // PROBE, not for merging. Thirteen launches before the real one, each the
    // RHS kernel with some of its output groups only. The real launch, last,
    // overwrites what they stored.
    //   255: all eight groups, the control
    //   44: exKh exAt Theta      211: W gamt trGt alpha beta
    //   36: exKh Theta           195: W gamt alpha beta
    //   1, 2, 4, 8, 16, 32, 64, 128: one group each
#define PROBE_PART(MASK)                                                       \
  rhs_part<MASK>(CCTK_PASS_CTOC, layout5, tl_dW, tl_ddW, tl_dgamt, tl_ddgamt,  \
                 tl_dexKh, tl_dexAt, tl_dtrGt, tl_dTheta, tl_dalpha,           \
                 tl_ddalpha, tl_dbeta, tl_ddbeta)
    PROBE_PART(255);
    PROBE_PART(44);
    PROBE_PART(211);
    PROBE_PART(36);
    PROBE_PART(195);
    PROBE_PART(1);
    PROBE_PART(2);
    PROBE_PART(4);
    PROBE_PART(8);
    PROBE_PART(16);
    PROBE_PART(32);
    PROBE_PART(64);
    PROBE_PART(128);
#undef PROBE_PART

#undef Z4COWGPU_SET_RHS_GF3D5_HXX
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

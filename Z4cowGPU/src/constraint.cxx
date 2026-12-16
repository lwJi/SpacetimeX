#include <cctk.h>
#include <cctk_Arguments.h>
#include <cctk_Parameters.h>
#include <loop_device.hxx>

#include <array>
#include <cmath>

#include <cformx.hxx>
#include <finitediffx_derivsGF3D5.hxx>
#include <finitediffx_derivsinline.hxx>
#include <finitediffx_gf3d5factory.hxx>

namespace Z4cowGPU {
using namespace Arith;
using namespace Loop;
using namespace FiniteDiffX;
using namespace CFormX;

namespace {

// Waits for the kernels this thread has launched. The wait also carries out
// the releases this thread has queued (`StreamManager::sync`,
// `amrex/Src/Base/AMReX_GpuDevice.cpp`).
void wait_for_device() {
#ifdef AMREX_USE_GPU
  amrex::Gpu::streamSynchronize();
#endif
}

} // namespace

// The live constraints: one kernel takes the derivatives where it uses them,
// and holds the stencils of the one order ORD. `Z4cowGPU_Constraints` chooses
// ORD on the host.
//
// This is a named function template and not a generic lambda, for the reason
// given at `rhs_live` (`rhs.cxx`).
template <int ORD> void constraints_live(CCTK_ARGUMENTS) {
  DECLARE_CCTK_ARGUMENTS_Z4cowGPU_Constraints;
  DECLARE_CCTK_PARAMETERS;

  // Grid spacing, layout, grid functions, pi, mask and loop
#include "constraint_setup.hxx"

  // Derivs Lambdas
#include "../wolfram/Z4cowGPU_derivs1st.hxx"
#include "../wolfram/Z4cowGPU_derivs2nd.hxx"

#include "../wolfram/Z4cowGPU_set_constraint.hxx"
}

// The constraints take their derivatives where the RHS takes its own
// (`Z4cowGPU_RHS`, `rhs.cxx`): with `calc_derivs_live` inside the one kernel,
// and without it from arrays of the tile that are filled first.
extern "C" void Z4cowGPU_Constraints(CCTK_ARGUMENTS) {
  DECLARE_CCTK_ARGUMENTS_Z4cowGPU_Constraints;
  DECLARE_CCTK_PARAMETERS;

  for (int d = 0; d < 3; ++d)
    if (cctk_nghostzones[d] < deriv_order / 2)
      CCTK_VERROR("Need at least %d ghost zones", deriv_order / 2);

  if (calc_derivs_live) {

    // The order is chosen here, on the host, once per call
    switch (deriv_order) {
    case 2:
      constraints_live<2>(CCTK_PASS_CTOC);
      break;
    case 4:
      constraints_live<4>(CCTK_PASS_CTOC);
      break;
    case 6:
      constraints_live<6>(CCTK_PASS_CTOC);
      break;
    case 8:
      constraints_live<8>(CCTK_PASS_CTOC);
      break;
    default:
      CCTK_VERROR("Unsupported deriv_order %d", int(deriv_order));
    }

    return;
  }

  // Grid spacing, layout, grid functions, pi, mask and loop
#include "constraint_setup.hxx"

  {
    // Tile variables for the derivatives: the first 96 of the 132 of the RHS,
    // which also takes the derivatives of the lapse and of the shift
    const int ntmps = 96;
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

    if (itmp != ntmps)
      CCTK_VERROR("Wrong number of temporary variables: ntmps=%d itmp=%d",
                  ntmps, itmp);
    itmp = -1;

    // Define derivs lambdas. The order is an argument of the stored derivatives
    const auto calcderivs1st = [&](const auto &dgf, const auto &gf_) {
      calc_derivs1st<0, 0, 0>(grid, layout5, dgf, layout2, gf_, invDxyz,
                              deriv_order);
    };
    const auto calcderivs2nd = [&](const auto &dgf, const auto &ddgf,
                                   const auto &gf_) {
      calc_derivs2nd<0, 0, 0>(grid, layout5, dgf, ddgf, layout2, gf_, invDxyz,
                              deriv_order);
    };

    // The derivative kernels know no mask and fill every point
    calcderivs2nd(tl_dW, tl_ddW, gf_W);
    calcderivs2nd(tl_dgamt, tl_ddgamt, gf_gamt);
    calcderivs1st(tl_dexKh, gf_exKh);
    calcderivs1st(tl_dexAt, gf_exAt);
    calcderivs1st(tl_dtrGt, gf_trGt);
    calcderivs1st(tl_dTheta, gf_Theta);

#include "../wolfram/Z4cowGPU_set_constraint_GF3D5.hxx"

    // The temporaries are released where this block ends. On a device the
    // release is only queued there, and is carried out by the next wait: see
    // where the stored branch of `Z4cowGPU_RHS` ends (`rhs.cxx`).
  }

  // The driver waits once, after the last tile of the call
  // (`CarpetX/src/schedule/callfunction.cxx`, the local mode), and until then
  // the arrays of every tile would stay queued. Wait here, so that one tile's
  // are queued at a time.
  wait_for_device();
}

// Z4cowGPU_Constraints runs IF this flag is set (schedule.ccl). CarpetX
// outputs at the same iterations: cctk_iteration % out_*_every == 0 (io.cxx)
extern "C" void Z4cowGPU_ConstraintsDue(CCTK_ARGUMENTS) {
  DECLARE_CCTK_ARGUMENTS_Z4cowGPU_ConstraintsDue;
  DECLARE_CCTK_PARAMETERS;
  *constraints_due = cctk_iteration % calc_constraints_every == 0;
}

} // namespace Z4cowGPU

#include <cctk.h>
#include <cctk_Arguments.h>
#include <cctk_Parameters.h>
#include <loop_device.hxx>

#include <array>
#include <cmath>

#include <cformx.hxx>
#include <finitediffx_derivsinline.hxx>

namespace Z4cowGPU {
using namespace Arith;
using namespace Loop;
using namespace FiniteDiffX;
using namespace CFormX;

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

extern "C" void Z4cowGPU_Constraints(CCTK_ARGUMENTS) {
  DECLARE_CCTK_ARGUMENTS_Z4cowGPU_Constraints;
  DECLARE_CCTK_PARAMETERS;

  for (int d = 0; d < 3; ++d)
    if (cctk_nghostzones[d] < deriv_order / 2)
      CCTK_VERROR("Need at least %d ghost zones", deriv_order / 2);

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
}

// Z4cowGPU_Constraints runs IF this flag is set (schedule.ccl). CarpetX
// outputs at the same iterations: cctk_iteration % out_*_every == 0 (io.cxx)
extern "C" void Z4cowGPU_ConstraintsDue(CCTK_ARGUMENTS) {
  DECLARE_CCTK_ARGUMENTS_Z4cowGPU_ConstraintsDue;
  DECLARE_CCTK_PARAMETERS;
  *constraints_due = cctk_iteration % calc_constraints_every == 0;
}

} // namespace Z4cowGPU

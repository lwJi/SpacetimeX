#include <cctk.h>
#include <cctk_Arguments.h>
#include <cctk_Parameters.h>
#include <loop_device.hxx>

#include <array>
#include <cmath>

#include <cformx.hxx>
#include <finitediffx_derivsinline.hxx>

namespace ADMconstraints {
using namespace Arith;
using namespace Loop;
using namespace FiniteDiffX;
using namespace CFormX;

extern "C" void ADMconstraints_Sync(CCTK_ARGUMENTS) {
  // do nothing
}

// The constraints: one kernel takes the derivatives where it uses them, and
// holds the stencils of the one order ORD. `ADMconstraints_CalcConstraints`
// chooses ORD on the host.
//
// The headers pasted below find these names here: invDxyz, layout2, grid and
// cpi; gf_gam, gf_exK, gf_alpha, gf_beta, gf_eTt, gf_eT and gf_MC; and the
// Cactus arguments eTtt and HC under their own names.
//
// This is a named function template and not a generic lambda: nvcc does not
// allow an extended lambda inside a generic lambda.
template <int ORD> void constraints(CCTK_ARGUMENTS) {
  DECLARE_CCTK_ARGUMENTS_ADMconstraints_CalcConstraints;

  const std::array<CCTK_REAL, 3> invDxyz{1. / CCTK_DELTA_SPACE(0),
                                         1. / CCTK_DELTA_SPACE(1),
                                         1. / CCTK_DELTA_SPACE(2)};
  const GF3D2layout layout2(cctkGH, {0, 0, 0});

  const std::array<const CCTK_REAL *, 6> gf_gam{gxx, gxy, gxz, gyy, gyz, gzz};
  const std::array<const CCTK_REAL *, 6> gf_exK{kxx, kxy, kxz, kyy, kyz, kzz};
  const CCTK_REAL *gf_alpha = alp;
  const std::array<const CCTK_REAL *, 3> gf_beta{betax, betay, betaz};
  const std::array<const CCTK_REAL *, 3> gf_eTt{eTtx, eTty, eTtz};
  const std::array<const CCTK_REAL *, 6> gf_eT{eTxx, eTxy, eTxz,
                                               eTyy, eTyz, eTzz};
  const std::array<CCTK_REAL *, 3> gf_MC{MCx, MCy, MCz};

  const CCTK_REAL cpi = M_PI;

#include "../wolfram/ADM_derivs1st.hxx"
#include "../wolfram/ADM_derivs2nd.hxx"

  const Loop::GridDescBaseDevice grid(cctkGH);

#include "../wolfram/ADM_set_constraint.hxx"
}

extern "C" void ADMconstraints_CalcConstraints(CCTK_ARGUMENTS) {
  DECLARE_CCTK_ARGUMENTS_ADMconstraints_CalcConstraints;
  DECLARE_CCTK_PARAMETERS;

  for (int d = 0; d < 3; ++d)
    if (cctk_nghostzones[d] < deriv_order / 2)
      CCTK_VERROR("Need at least %d ghost zones", deriv_order / 2);

  // The order is chosen here, on the host, once per call
  switch (deriv_order) {
  case 2:
    constraints<2>(CCTK_PASS_CTOC);
    break;
  case 4:
    constraints<4>(CCTK_PASS_CTOC);
    break;
  case 6:
    constraints<6>(CCTK_PASS_CTOC);
    break;
  case 8:
    constraints<8>(CCTK_PASS_CTOC);
    break;
  default:
    CCTK_VERROR("Unsupported deriv_order %d", int(deriv_order));
  }
}
} // namespace ADMconstraints

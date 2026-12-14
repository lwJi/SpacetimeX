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

// The constraints: one kernel takes the derivatives where it uses them, and
// holds the stencils of the one order ORD. `Z4cowGPU_Constraints` chooses ORD
// on the host.
//
// This is a named function template and not a generic lambda, for the reason
// given at `rhs_live` (`rhs.cxx`).
template <int ORD> void constraints(CCTK_ARGUMENTS) {
  DECLARE_CCTK_ARGUMENTS_Z4cowGPU_Constraints;
  DECLARE_CCTK_PARAMETERS;

  const std::array<CCTK_REAL, 3> invDxyz{1. / CCTK_DELTA_SPACE(0),
                                         1. / CCTK_DELTA_SPACE(1),
                                         1. / CCTK_DELTA_SPACE(2)};

  const GF3D2layout layout2(cctkGH, {0, 0, 0});

  // Input grid functions
  const std::array<const CCTK_REAL *, 6> gf_gamt{gammatxx, gammatxy, gammatxz,
                                                 gammatyy, gammatyz, gammatzz};
  const CCTK_REAL *gf_exKh = Kh;
  const std::array<const CCTK_REAL *, 6> gf_exAt{Atxx, Atxy, Atxz,
                                                 Atyy, Atyz, Atzz};
  const std::array<const CCTK_REAL *, 3> gf_trGt{Gamtx, Gamty, Gamtz};
  const CCTK_REAL *gf_alpha = alphaG;
  const std::array<const CCTK_REAL *, 3> gf_beta{betaGx, betaGy, betaGz};

  // More input grid functions
  // const GF3D2<const CCTK_REAL> &gf_eTtt = eTtt;
  const std::array<const CCTK_REAL *, 3> gf_eTt{eTtx, eTty, eTtz};
  const std::array<const CCTK_REAL *, 6> gf_eT{eTxx, eTxy, eTxz,
                                               eTyy, eTyz, eTzz};

  // Output grid functions
  const std::array<CCTK_REAL *, 3> gf_ZtC{ZtCx, ZtCy, ZtCz};
  // CCTK_REAL *gf_HC = HC;
  const std::array<CCTK_REAL *, 3> gf_MtC{MtCx, MtCy, MtCz};

  // Parameters
  const CCTK_REAL cpi = M_PI;

  // The mask: a point whose lapse is below the cutoff, or which is farther
  // from the origin than the radius, holds zero. The host squares the radius
  // once.
  const bool mask_on = use_lapse_mask;
  const CCTK_REAL mask_cutoff = lapse_mask_cutoff;
  const CCTK_REAL mask_radius2 =
      lapse_mask_outer_radius * lapse_mask_outer_radius;
  const auto ismasked =
      [=] CCTK_DEVICE(const CCTK_REAL lapse, const vect<CCTK_REAL, 3> &X)
          CCTK_ATTRIBUTE_ALWAYS_INLINE {
            const CCTK_REAL r2 = X[0] * X[0] + X[1] * X[1] + X[2] * X[2];
            return mask_on && (lapse < mask_cutoff || r2 > mask_radius2);
          };

  // Derivs Lambdas
#include "../wolfram/Z4cowGPU_derivs1st.hxx"
#include "../wolfram/Z4cowGPU_derivs2nd.hxx"

  // Loop
  const Loop::GridDescBaseDevice grid(cctkGH);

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

// Z4cowGPU_Constraints runs IF this flag is set (schedule.ccl). CarpetX
// outputs at the same iterations: cctk_iteration % out_*_every == 0 (io.cxx)
extern "C" void Z4cowGPU_ConstraintsDue(CCTK_ARGUMENTS) {
  DECLARE_CCTK_ARGUMENTS_Z4cowGPU_ConstraintsDue;
  DECLARE_CCTK_PARAMETERS;
  *constraints_due = cctk_iteration % calc_constraints_every == 0;
}

} // namespace Z4cowGPU

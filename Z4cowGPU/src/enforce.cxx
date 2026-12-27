#include <cctk.h>
#include <cctk_Arguments.h>
#include <cctk_Parameters.h>
#include <loop_device.hxx>

#include <array>
#include <cmath>

#include <cformx.hxx>

namespace Z4cowGPU {
using namespace Arith;
using namespace Loop;
using namespace CFormX;

extern "C" void Z4cowGPU_Enforce(CCTK_ARGUMENTS) {
  DECLARE_CCTK_ARGUMENTS_Z4cowGPU_Enforce;
  DECLARE_CCTK_PARAMETERS;

  const GF3D2layout layout2(cctkGH, {0, 0, 0});

  // Output grid functions
  const std::array<CCTK_REAL *, 6> gf_gamt{gammatxx, gammatxy, gammatxz,
                                      gammatyy, gammatyz, gammatzz};
  const std::array<CCTK_REAL *, 6> gf_exAt{Atxx, Atxy, Atxz, Atyy, Atyz, Atzz};
  CCTK_REAL *gf_alpha = alphaG;

  // Parameters
  const CCTK_REAL cWfloor = W_floor;
  const CCTK_REAL calphafloor = alphaG_floor;

  // Loop
  const Loop::GridDescBaseDevice grid(cctkGH);

#include "../wolfram/Z4cowGPU_enforce.hxx"
}

// The enforcement and the ADM variables in one kernel, for a run that
// calculates the ADM variables
extern "C" void Z4cowGPU_EnforceADM(CCTK_ARGUMENTS) {
  DECLARE_CCTK_ARGUMENTS_Z4cowGPU_EnforceADM;
  DECLARE_CCTK_PARAMETERS;

  const GF3D2layout layout2(cctkGH, {0, 0, 0});

  // Grid functions that are enforced, and read for the ADM variables
  const std::array<CCTK_REAL *, 6> gf_gamt{gammatxx, gammatxy, gammatxz,
                                      gammatyy, gammatyz, gammatzz};
  const std::array<CCTK_REAL *, 6> gf_exAt{Atxx, Atxy, Atxz, Atyy, Atyz, Atzz};
  CCTK_REAL *gf_alpha = alphaG;

  // Input grid functions
  const CCTK_REAL *gf_exKh = Kh;
  const std::array<const CCTK_REAL *, 3> gf_beta{betaGx, betaGy, betaGz};

  // Output grid functions
  const std::array<CCTK_REAL *, 6> gf_ADMgam{gxx, gxy, gxz, gyy, gyz, gzz};
  const std::array<CCTK_REAL *, 6> gf_ADMK{kxx, kxy, kxz, kyy, kyz, kzz};
  CCTK_REAL *gf_ADMalpha = alp;
  const std::array<CCTK_REAL *, 3> gf_ADMbeta{betax, betay, betaz};

  // Parameters
  const CCTK_REAL cWfloor = W_floor;
  const CCTK_REAL calphafloor = alphaG_floor;

  // Loop
  const Loop::GridDescBaseDevice grid(cctkGH);

#include "../wolfram/Z4cowGPU_enforce_ADM.hxx"
}

} // namespace Z4cowGPU

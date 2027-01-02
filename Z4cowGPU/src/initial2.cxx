#include <cctk.h>
#include <cctk_Arguments.h>
#include <cctk_Parameters.h>
#include <loop_device.hxx>

#include <array>
#include <cmath>

#include <finitediffx_derivsinline.hxx>
#include <cformx.hxx>

namespace Z4cowGPU {
using namespace Arith;
using namespace Loop;
using namespace FiniteDiffX;
using namespace CFormX;

// The second part of the initial data: one kernel takes the derivatives where
// it uses them, and holds the stencils of the one order ORD.
// `Z4cowGPU_Initial2` chooses ORD on the host.
//
// This is a named function template, as `calc_derivs1st` is
// (`finitediffx_derivsGF3D5.hxx`), and not a generic lambda: nvcc does not
// allow an extended lambda inside a generic lambda (CUDA Programming Guide,
// C++ language support, restrictions on extended lambdas). It declares the
// Cactus arguments itself, because the headers pasted into it find what they
// use by name.
template <int ORD> void initial2(CCTK_ARGUMENTS) {
  DECLARE_CCTK_ARGUMENTS_Z4cowGPU_Initial2;

  const std::array<CCTK_REAL, 3> invDxyz{1. / CCTK_DELTA_SPACE(0),
                                    1. / CCTK_DELTA_SPACE(1),
                                    1. / CCTK_DELTA_SPACE(2)};

  const GF3D2layout layout2(cctkGH, {0, 0, 0});

  // Input grid functions
  const std::array<const CCTK_REAL *, 6> gf_gamt{gammatxx, gammatxy, gammatxz,
                                            gammatyy, gammatyz, gammatzz};

  // Output grid functions
  const std::array<CCTK_REAL *, 3> gf_trGt{Gamtx, Gamty, Gamtz};

  // Derivs Lambdas
#include "../wolfram/Z4cowGPU_derivs1st.hxx"

  // Loop
  const Loop::GridDescBaseDevice grid(cctkGH);

#include "../wolfram/Z4cowGPU_initial2.hxx"
}

extern "C" void Z4cowGPU_Initial2(CCTK_ARGUMENTS) {
  DECLARE_CCTK_PARAMETERS;

  // The order is chosen here, on the host, once per call
  switch (deriv_order) {
  case 2:
    initial2<2>(CCTK_PASS_CTOC);
    break;
  case 4:
    initial2<4>(CCTK_PASS_CTOC);
    break;
  case 6:
    initial2<6>(CCTK_PASS_CTOC);
    break;
  case 8:
    initial2<8>(CCTK_PASS_CTOC);
    break;
  default:
    CCTK_VERROR("Unsupported deriv_order %d", int(deriv_order));
  }
}

} // namespace Z4cowGPU

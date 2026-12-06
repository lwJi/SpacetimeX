#include <cctk.h>
#include <cctk_Arguments.h>
#include <cctk_Parameters.h>
#include <loop_device.hxx>
#include <finitediffx_gf3d5factory.hxx>

#include <cmath>

#include <finitediffx_derivsGF3D5.hxx>
#include <finitediffx_derivsinline.hxx>
#include <finitediffx_dissinline.hxx>
#include <cformx.hxx>

namespace WeylScalo {
using namespace Arith;
using namespace Loop;
using namespace FiniteDiffX;
using namespace CFormX;

// The live psi4: one kernel takes the derivatives where it uses them, and
// holds the stencils of the one order ORD. `WeylScalo_calc_psi4` chooses ORD
// on the host. There are two such kernels, and `elecmag_weyl` chooses between
// them here.
//
// This is a named function template, as `calc_derivs1st` is
// (`finitediffx_derivsGF3D5.hxx`), and not a generic lambda: nvcc does not
// allow an extended lambda inside a generic lambda (CUDA Programming Guide,
// C++ language support, restrictions on extended lambdas). It declares the
// Cactus arguments and parameters itself, because the headers pasted into it
// find what they use by name.
template <int ORD> void psi4_live(CCTK_ARGUMENTS) {
  DECLARE_CCTK_ARGUMENTS_WeylScalo_calc_psi4;
  DECLARE_CCTK_PARAMETERS;

  // Grid spacing, layout, grid functions, parameters and loop
#include "psi4_setup.hxx"

  // Derivs Lambdas
#include "../wolfram/WeylScalo_derivs1st.hxx"
#include "../wolfram/WeylScalo_derivs2nd.hxx"

  if (elecmag_weyl) {
#include "../wolfram/WeylScalo_set_Psi4.hxx"
  } else {
#include "../wolfram/WeylScalo_set_Psi4_GaussCodazzi.hxx"
  }
}

extern "C" void WeylScalo_calc_psi4(CCTK_ARGUMENTS) {
  DECLARE_CCTK_ARGUMENTS_WeylScalo_calc_psi4;
  DECLARE_CCTK_PARAMETERS;

  for (int d = 0; d < 3; ++d)
    if (cctk_nghostzones[d] < deriv_order / 2)
      CCTK_VERROR("Need at least %d ghost zones", deriv_order / 2);

  // Grid spacing, layout, grid functions, parameters and loop
#include "psi4_setup.hxx"

  if (calc_derivs_live) {

    // The order is chosen here, on the host, once per call
    switch (deriv_order) {
    case 2:
      psi4_live<2>(CCTK_PASS_CTOC);
      break;
    case 4:
      psi4_live<4>(CCTK_PASS_CTOC);
      break;
    case 6:
      psi4_live<6>(CCTK_PASS_CTOC);
      break;
    case 8:
      psi4_live<8>(CCTK_PASS_CTOC);
      break;
    default:
      CCTK_VERROR("Unsupported deriv_order %d", int(deriv_order));
    }

  } else {

    // Tile variables for derivatives and so on
    const int ntmps = 72;
    int itmp = 0;
    const GF3D5layout layout5 = FiniteDiffX::get_GF3D5layout<0, 0, 0>(cctkGH);
    FiniteDiffX::GF3D5Factory<CCTK_REAL> fct(layout5, ntmps, itmp);

    const auto tl_dgam = fct.make_smat_vec_gf();
    const auto tl_ddgam = fct.make_smat_smat_gf();
    const auto tl_dexK = fct.make_smat_vec_gf();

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

    calcderivs2nd(tl_dgam, tl_ddgam, gf_gam);
    calcderivs1st(tl_dexK, gf_exK);

    if (elecmag_weyl) {
#include "../wolfram/WeylScalo_set_Psi4_GF3D5.hxx"
    } else {
#include "../wolfram/WeylScalo_set_Psi4_GaussCodazzi_GF3D5.hxx"
    }
  }
}

extern "C" void WeylScalo_Sync(CCTK_ARGUMENTS) {
  // do nothing
}

} // namespace WeylScalo

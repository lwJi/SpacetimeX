/* TwoPuncturesX:  File  "TwoPuncturesX.c"*/

#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <ctype.h>
#include <cctk.h>
#include <cctk_Arguments.h>
#include <cctk_Parameters.h>
// #include <loopcontrol.h>
#include "TP_utilities.h"
#include "TwoPunctures.h"
#include "Solution.hh"

namespace TwoPuncturesX {

/* Swap two variables */
static inline void tp_swap(CCTK_REAL *restrict const a,
                           CCTK_REAL *restrict const b) {
  CCTK_REAL const t = *a;
  *a = *b;
  *b = t;
}
#undef SWAP
#define SWAP(a, b) (tp_swap(&(a), &(b)))

/* -------------------------------------------------------------------*/
extern "C"
void TwoPuncturesX_Fill(CCTK_ARGUMENTS);
void TwoPuncturesX_Fill(CCTK_ARGUMENTS) {
  DECLARE_CCTK_ARGUMENTS_TwoPuncturesX_Fill;
  DECLARE_CCTK_PARAMETERS;

  const Solution &s = solution();

  int antisymmetric_lapse, averaged_lapse, pmn_lapse, W_lapse, brownsville_lapse;

  int const nvar = 1, n1 = s.n1, n2 = s.n2, n3 = s.n3;

  /* PunctIntPolAtArbitPositionFast takes a derivs and hands on its d0 alone
     (FuncAndJacobian.cc:777-778), which is read and not written (:721) */
  derivs cf_v = {};
  cf_v.d0 = const_cast<CCTK_REAL *>(s.coeffs.data());

  antisymmetric_lapse =
      CCTK_EQUALS(initial_lapse, "twopunctures-antisymmetric");
  averaged_lapse = CCTK_EQUALS(initial_lapse, "twopunctures-averaged");
  pmn_lapse = CCTK_EQUALS(initial_lapse, "psi^n");
  if (pmn_lapse) {
		CCTK_VInfo(CCTK_THORNSTRING, "Setting initial lapse to psi^%f profile,",
               (double)initial_lapse_psi_exponent);
		CCTK_VInfo(CCTK_THORNSTRING, "where psi is the *uncorrected* conformal");
		CCTK_VInfo(CCTK_THORNSTRING, "factor, not psi+u!");
  }
  W_lapse = CCTK_EQUALS(initial_lapse, "W");
  if (W_lapse)
    CCTK_VInfo(CCTK_THORNSTRING,
               "Setting initial lapse to W=(psi+u)^{-2}, needed for slow-start lapse.");
  brownsville_lapse = CCTK_EQUALS(initial_lapse, "brownsville");
  if (brownsville_lapse)
    CCTK_VINFO("Setting initial lapse to a Brownsville-style profile "
               "with exp %f.",
               (double)initial_lapse_psi_exponent);

  for (int k=cctk_tile_min[2]; k<cctk_tile_max[2]; ++k)
  for (int j=cctk_tile_min[1]; j<cctk_tile_max[1]; ++j)
  for (int i=cctk_tile_min[0]; i<cctk_tile_max[0]; ++i)
  {

    const int ind = CCTK_GFINDEX3D(cctkGH, i, j, k);

    CCTK_REAL xx, yy, zz;
    xx = vcoordx[ind] - center_offset[0];
    yy = vcoordy[ind] - center_offset[1];
    zz = vcoordz[ind] - center_offset[2];

    /* We implement swapping the x and z coordinates as follows.
       The bulk of the code that performs the actual calculations
       is unchanged.  This code looks only at local variables.
       Before the bulk --i.e., here-- we swap all x and z tensor
       components, and after the code --i.e., at the end of this
       main loop-- we swap everything back.  */
    if (swap_xz) {
      /* Swap the x and z coordinates */
      SWAP(xx, zz);
    }

    CCTK_REAL r_plus = sqrt(pow(xx - par_b, 2) + pow(yy, 2) + pow(zz, 2));
    CCTK_REAL r_minus = sqrt(pow(xx + par_b, 2) + pow(yy, 2) + pow(zz, 2));

    CCTK_REAL U;
    U = PunctIntPolAtArbitPositionFast(0, nvar, n1, n2, n3, cf_v, xx, yy, zz);
    r_plus = pow(pow(r_plus, 4) + pow(TP_epsilon, 4), 0.25);
    r_minus = pow(pow(r_minus, 4) + pow(TP_epsilon, 4), 0.25);
    if (r_plus < TP_Tiny)
      r_plus = TP_Tiny;
    if (r_minus < TP_Tiny)
      r_minus = TP_Tiny;
    CCTK_REAL psi1 = 1 + 0.5 * s.mp / r_plus + 0.5 * s.mm / r_minus + U;
#define EXTEND(M, r)                                                           \
  (M * (3. / 8 * pow(r, 4) / pow(TP_Extend_Radius, 5) -                        \
        5. / 4 * pow(r, 2) / pow(TP_Extend_Radius, 3) +                        \
        15. / 8 / TP_Extend_Radius))
    if (r_plus < TP_Extend_Radius) {
      psi1 = 1 + 0.5 * EXTEND(s.mp, r_plus) + 0.5 * s.mm / r_minus + U;
    }
    if (r_minus < TP_Extend_Radius) {
      psi1 = 1 + 0.5 * EXTEND(s.mm, r_minus) + 0.5 * s.mp / r_plus + U;
    }
    CCTK_REAL static_psi = 1;

    CCTK_REAL Aij[3][3];
    BY_Aijofxyz(xx, yy, zz, Aij);

    if ((pmn_lapse) || (brownsville_lapse)) {

      CCTK_REAL xp, yp, zp, rp, ir;
      CCTK_REAL s1;
      CCTK_REAL p;
      p = 1.0;

      /* first puncture */
      xp = xx - par_b;
      yp = yy;
      zp = zz;
      rp = sqrt(xp * xp + yp * yp + zp * zp);
      rp = pow(pow(rp, 4) + pow(TP_epsilon, 4), 0.25);
      if (rp < TP_Tiny)
        rp = TP_Tiny;
      ir = 1.0 / rp;

      if (rp < TP_Extend_Radius) {
        ir = EXTEND(1., rp);
      }

      s1 = 0.5 * s.mp * ir;

      p += s1;

      /* second puncture */
      xp = xx + par_b;
      yp = yy;
      zp = zz;
      rp = sqrt(xp * xp + yp * yp + zp * zp);
      rp = pow(pow(rp, 4) + pow(TP_epsilon, 4), 0.25);
      if (rp < TP_Tiny)
        rp = TP_Tiny;
      ir = 1.0 / rp;

      if (rp < TP_Extend_Radius) {
        ir = EXTEND(1., rp);
      }

      s1 = 0.5 * s.mm * ir;

      p += s1;

      if (pmn_lapse)
        alp[ind] = pow(p, initial_lapse_psi_exponent);
      if (brownsville_lapse)
        alp[ind] = 2.0 / (1.0 + pow(p, initial_lapse_psi_exponent));

    } /* if brownsville_lapse */

    puncture_u[ind] = U;

    gxx[ind] = pow(psi1 / static_psi, 4);
    gxy[ind] = 0;
    gxz[ind] = 0;
    gyy[ind] = pow(psi1 / static_psi, 4);
    gyz[ind] = 0;
    gzz[ind] = pow(psi1 / static_psi, 4);

    // W=(psi+u)^{-2}, needed for slow-start lapse; see arXiv:2404.01137, Phys. Rev. D 110, 064045 (2024)
    if(W_lapse) {
      // ADM gij = e^{4 phi} * gtildeij
      //  --> psi1 / static_psi = e^phi = psi
      alp[ind] = 1.0 / pow (psi1 / static_psi, 2); // <- alpha = W = psi^{-2}
    }

    kxx[ind] = Aij[0][0] / pow(psi1, 2);
    kxy[ind] = Aij[0][1] / pow(psi1, 2);
    kxz[ind] = Aij[0][2] / pow(psi1, 2);
    kyy[ind] = Aij[1][1] / pow(psi1, 2);
    kyz[ind] = Aij[1][2] / pow(psi1, 2);
    kzz[ind] = Aij[2][2] / pow(psi1, 2);

    if (antisymmetric_lapse || averaged_lapse) {
      alp[ind] = ((1.0 - 0.5 * s.mp / r_plus - 0.5 * s.mm / r_minus) /
                  (1.0 + 0.5 * s.mp / r_plus + 0.5 * s.mm / r_minus));

      if (r_plus < TP_Extend_Radius) {
        alp[ind] = ((1.0 - 0.5 * EXTEND(s.mp, r_plus) - 0.5 * s.mm / r_minus) /
                    (1.0 + 0.5 * EXTEND(s.mp, r_plus) + 0.5 * s.mm / r_minus));
      }
      if (r_minus < TP_Extend_Radius) {
        alp[ind] = ((1.0 - 0.5 * EXTEND(s.mm, r_minus) - 0.5 * s.mp / r_plus) /
                    (1.0 + 0.5 * EXTEND(s.mp, r_minus) + 0.5 * s.mp / r_plus));
      }

      if (averaged_lapse) {
        alp[ind] = 0.5 * (1.0 + alp[ind]);
      }
    }

    if (swap_xz) {
      /* Swap the x and z components of all tensors */
      SWAP(gxx[ind], gzz[ind]);
      SWAP(gxy[ind], gyz[ind]);
      SWAP(kxx[ind], kzz[ind]);
      SWAP(kxy[ind], kyz[ind]);
    } /* if swap_xz */
  }
}

}

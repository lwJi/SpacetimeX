/* TwoPuncturesX:  File  "Equations.c"*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <ctype.h>
#include "cctk_Parameters.h"
/* Before TP_utilities.h, whose macros have short names (Pi, TINY, SWAP,
   norm1 and others) that the headers of Loop and AMReX must not meet */
#include "Placement.hh"
#include "TP_utilities.h"
#include "TwoPunctures.h"

namespace TwoPuncturesX {

/* U.d0[ivar]   = U[ivar];  (ivar = 0..nvar-1) */
/* U.d1[ivar]   = U[ivar]_x;  */
/* U.d2[ivar]   = U[ivar]_y;  */
/* U.d3[ivar]   = U[ivar]_z;  */
/* U.d11[ivar]  = U[ivar]_xx; */
/* U.d12[ivar]  = U[ivar]_xy; */
/* U.d13[ivar]  = U[ivar]_xz;*/
/* U.d22[ivar]  = U[ivar]_yy;*/
/* U.d23[ivar]  = U[ivar]_yz;*/
/* U.d33[ivar]  = U[ivar]_zz;*/

CCTK_REAL BY_KKofxyz(const SolverBinary &binary, CCTK_REAL x, CCTK_REAL y,
                     CCTK_REAL z) {
  int i, j;
  CCTK_REAL r_plus, r2_plus, r3_plus, r_minus, r2_minus, r3_minus, np_Pp, nm_Pm,
      Aij, AijAij;
  Vec<Solver> n_plus, n_minus, np_Sp, nm_Sm;
  const Vec<Solver> &P_plus = binary.P_plus, &P_minus = binary.P_minus;

  r2_plus = (x - binary.b) * (x - binary.b) + y * y + z * z;
  r2_minus = (x + binary.b) * (x + binary.b) + y * y + z * z;
  r_plus = sqrt(r2_plus);
  r_minus = sqrt(r2_minus);
  r3_plus = r_plus * r2_plus;
  r3_minus = r_minus * r2_minus;

  n_plus.v[0] = (x - binary.b) / r_plus;
  n_minus.v[0] = (x + binary.b) / r_minus;
  n_plus.v[1] = y / r_plus;
  n_minus.v[1] = y / r_minus;
  n_plus.v[2] = z / r_plus;
  n_minus.v[2] = z / r_minus;

  /* dot product: np_Pp = (n_+).(P_+); nm_Pm = (n_-).(P_-) */
  np_Pp = dot(n_plus, P_plus);
  nm_Pm = dot(n_minus, P_minus);
  /* cross product: np_Sp[i] = [(n_+) x (S_+)]_i; nm_Sm[i] = [(n_-) x (S_-)]_i*/
  np_Sp = cross(n_plus, binary.S_plus);
  nm_Sm = cross(n_minus, binary.S_minus);
  AijAij = 0;
  for (i = 0; i < 3; i++) {
    for (j = 0; j < 3; j++) { /* Bowen-York-Curvature :*/
      Aij = +1.5 *
                (P_plus.v[i] * n_plus.v[j] + P_plus.v[j] * n_plus.v[i] +
                 np_Pp * n_plus.v[i] * n_plus.v[j]) /
                r2_plus +
            1.5 *
                (P_minus.v[i] * n_minus.v[j] + P_minus.v[j] * n_minus.v[i] +
                 nm_Pm * n_minus.v[i] * n_minus.v[j]) /
                r2_minus -
            3.0 * (np_Sp.v[i] * n_plus.v[j] + np_Sp.v[j] * n_plus.v[i]) /
                r3_plus -
            3.0 * (nm_Sm.v[i] * n_minus.v[j] + nm_Sm.v[j] * n_minus.v[i]) /
                r3_minus;
      if (i == j)
        Aij -= +1.5 * (np_Pp / r2_plus + nm_Pm / r2_minus);
      AijAij += Aij * Aij;
    }
  }

  return AijAij;
}

/*-----------------------------------------------------------*/
/********           Nonlinear Equations                ***********/
/*-----------------------------------------------------------*/
void NonLinEquations(const SolverBinary &binary, CCTK_REAL rho_adm, CCTK_REAL A,
                     CCTK_REAL B, CCTK_REAL X, CCTK_REAL R, CCTK_REAL x,
                     CCTK_REAL r, CCTK_REAL phi, CCTK_REAL y, CCTK_REAL z,
                     derivs U, CCTK_REAL *values) {
  DECLARE_CCTK_PARAMETERS;
  CCTK_REAL r_plus, r_minus, psi, psi2, psi4, psi7;

  r_plus = sqrt((x - binary.b) * (x - binary.b) + y * y + z * z);
  r_minus = sqrt((x + binary.b) * (x + binary.b) + y * y + z * z);

  psi = 1. + 0.5 * par_m_plus / r_plus + 0.5 * par_m_minus / r_minus + U.d0[0];
  psi2 = psi * psi;
  psi4 = psi2 * psi2;
  psi7 = psi * psi2 * psi4;

  values[0] = U.d11[0] + U.d22[0] + U.d33[0] +
              0.125 * BY_KKofxyz(binary, x, y, z) / psi7 +
              2.0 * Pi / psi2 / psi * rho_adm;
}

/*-----------------------------------------------------------*/
/********               Linear Equations                ***********/
/*-----------------------------------------------------------*/
void LinEquations(const SolverBinary &binary, CCTK_REAL A, CCTK_REAL B,
                  CCTK_REAL X, CCTK_REAL R, CCTK_REAL x, CCTK_REAL r,
                  CCTK_REAL phi, CCTK_REAL y, CCTK_REAL z, derivs dU, derivs U,
                  CCTK_REAL *values) {
  DECLARE_CCTK_PARAMETERS;
  CCTK_REAL r_plus, r_minus, psi, psi2, psi4, psi8;

  r_plus = sqrt((x - binary.b) * (x - binary.b) + y * y + z * z);
  r_minus = sqrt((x + binary.b) * (x + binary.b) + y * y + z * z);

  psi = 1. + 0.5 * par_m_plus / r_plus + 0.5 * par_m_minus / r_minus + U.d0[0];
  psi2 = psi * psi;
  psi4 = psi2 * psi2;
  psi8 = psi4 * psi4;

  values[0] = dU.d11[0] + dU.d22[0] + dU.d33[0] -
              0.875 * BY_KKofxyz(binary, x, y, z) / psi8 * dU.d0[0];
}

/*-----------------------------------------------------------*/

}

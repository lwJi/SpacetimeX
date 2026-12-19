/* TwoPuncturesX:  File  "SolveInputs.hh"*/

#ifndef TWOPUNCTURESX_SOLVEINPUTS_HH
#define TWOPUNCTURESX_SOLVEINPUTS_HH

#include <cctk.h>

#include <variant>
#include <vector>

/* It brings in the headers of AMReX, so this file comes before
   TP_utilities.h, as Placement.hh does */
#include "Placement.hh"

namespace TwoPuncturesX {

/* The two bare masses the equations are solved with: those given, or the
   present guess of the search */
struct BareMasses {
  CCTK_REAL mp, mm;
};

/* What the solution is a function of. read_inputs is the only code that
   reads these from the parameters. */

/* The bare masses, with give_bare_mass = yes */
struct GivenBareMasses {
  CCTK_REAL mp, mm;
};

/* The ADM masses the search for bare masses is to arrive at, how close to
   them it stops, and the bare masses it starts from, with
   give_bare_mass = no */
struct TargetAdmMasses {
  CCTK_REAL mp_guess, mm_guess, M_plus, M_minus, adm_tol;
};

struct SolveInputs {
  /* npoints_A, npoints_B, npoints_phi */
  int n1, n2, n3;
  GridBinary binary;
  std::variant<GivenBareMasses, TargetAdmMasses> masses;
  CCTK_REAL Newton_tol;
  int Newton_maxit;
};

/* What the solve computes, on the host: the spectral coefficients in the
   order of Solution::coeffs, the two bare masses the equations were solved
   with at the end, the two ADM masses and the energy. The solver makes it,
   or the reader of a solution file. */
struct SolveResult {
  std::vector<CCTK_REAL> coeffs;
  CCTK_REAL mp, mm, mp_adm, mm_adm, E;
};

/* The inputs of the parameter file */
SolveInputs read_inputs();

} // namespace TwoPuncturesX

#endif

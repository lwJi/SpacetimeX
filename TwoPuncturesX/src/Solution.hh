/* TwoPuncturesX:  File  "Solution.hh"*/

#ifndef TWOPUNCTURESX_SOLUTION_HH
#define TWOPUNCTURESX_SOLUTION_HH

#include <cctk.h>

#include <vector>

namespace TwoPuncturesX {

/* What the solve leaves behind: the fill reads the coefficients and the two
   bare masses, and the metadata step the eight numbers. */
struct Solution {
  /* The spectral coefficients of the solution as SpecCoef stores them,
     cf[i + n1 * (j + n2 * k)]: the order in A runs fastest, then the order
     in B, then the Fourier slot in phi. */
  std::vector<CCTK_REAL> coeffs;
  int n1, n2, n3;
  CCTK_REAL mp, mm, mp_adm, mm_adm, E, J1, J2, J3;
};

/* The solution of this process. It is an error to ask for it before
   TwoPuncturesX_Solve has run. */
const Solution &solution();

} // namespace TwoPuncturesX

#endif

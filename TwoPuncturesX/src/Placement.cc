/* TwoPuncturesX:  File  "Placement.cc"*/

#include <cctk.h>
#include <cctk_Parameters.h>

#include "Placement.hh"

namespace TwoPuncturesX {

Placement present_placement() {
  DECLARE_CCTK_PARAMETERS;

  Placement pl;

  /* The centre of the two punctures is center_offset, and with swap_xz the
     solver's x axis is the grid's z axis and its z axis the grid's x axis.
     That exchange is a reflection, so R is orthogonal and not always a
     rotation. */
  for (int i = 0; i < 3; i++) {
    pl.frame.c.x[i] = center_offset[i];
    for (int j = 0; j < 3; j++) {
      const bool is_one = swap_xz ? i + j == 2 : i == j;
      pl.frame.R[i][j] = is_one ? 1 : 0;
    }
  }

  pl.solver.b = par_b;
  for (int i = 0; i < 3; i++) {
    pl.solver.P_plus.v[i] = par_P_plus[i];
    pl.solver.P_minus.v[i] = par_P_minus[i];
    pl.solver.S_plus.v[i] = par_S_plus[i];
    pl.solver.S_minus.v[i] = par_S_minus[i];
  }

  return pl;
}

} // namespace TwoPuncturesX

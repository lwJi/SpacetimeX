/* TwoPuncturesX:  File  "Placement.hh"*/

#ifndef TWOPUNCTURESX_PLACEMENT_HH
#define TWOPUNCTURESX_PLACEMENT_HH

#include <cctk.h>

#include "Frame.hh"

namespace TwoPuncturesX {

/* The binary the solver solves: the punctures are at (+b, 0, 0) and
   (-b, 0, 0) of the solver's frame, with these momenta and spins. The
   equations, the coordinate map and the kernel of the fill read it. */
struct SolverBinary {
  CCTK_REAL b;
  Vec<Solver> P_plus, P_minus, S_plus, S_minus;
};

/* Where the two punctures are: the binary the solver solves, and the frame
   that carries it to the grid. TwoPuncturesX_Solve makes it once, solves with
   it and keeps it in the solution, which is where the fill reads it. */
struct Placement {
  Frame frame;
  SolverBinary solver;
};

/* The placement that par_b, center_offset and swap_xz state, with the
   momenta and spins of the parameter file taken as the solver's. The only
   code that reads these parameters for the solver and the fill. */
Placement present_placement();

} // namespace TwoPuncturesX

#endif

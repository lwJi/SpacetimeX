/* TwoPuncturesX:  File  "Placement.hh"*/

#ifndef TWOPUNCTURESX_PLACEMENT_HH
#define TWOPUNCTURESX_PLACEMENT_HH

#include <cctk.h>

#include "Frame.hh"

namespace TwoPuncturesX {

/* The binary as the parameter file has it: the two positions, the momenta
   and the spins, in grid coordinates. read_binary makes it, place makes the
   rest of the placement from it, and the metadata step writes it out. */
struct GridBinary {
  Point<Grid> X_plus, X_minus;
  Vec<Grid> P_plus, P_minus, S_plus, S_minus;
};

/* The binary the solver solves: the punctures are at (+b, 0, 0) and
   (-b, 0, 0) of the solver's frame, with these momenta and spins. The
   equations, the coordinate map and the kernel of the fill read it. */
struct SolverBinary {
  CCTK_REAL b;
  Vec<Solver> P_plus, P_minus, S_plus, S_minus;
};

/* Where the two punctures are, said twice: the binary as it was written,
   and the binary the solver solves with the frame that carries it to the
   grid. place makes the second from the first, which is why they agree.
   The placement is a function of the binary alone, so the solver places the
   binary to solve with it and make_solution places it again for the
   solution, and the two are the same placement. The fill and the metadata
   step read the one in the solution. */
struct Placement {
  GridBinary written;
  Frame frame;
  SolverBinary solver;
};

/* The binary of the parameter file. The only code that reads the positions,
   the momenta and the spins from the parameters. */
GridBinary read_binary();

/* The placement of a binary. The frame has its centre midway between the
   punctures, and its rotation is the shortest turn that takes the x axis to
   the direction from the minus puncture to the plus puncture: none for a
   binary on x with the plus puncture at larger x, and a relabelling of the
   axes for a binary along y or z. Stops the run when the two positions
   coincide. */
Placement place(const GridBinary &written);

/* The angular momentum of a binary about the origin of the grid's
   coordinates: the sum over the two punctures of position cross momentum,
   plus spin */
Vec<Grid> angular_momentum(const GridBinary &w);

} // namespace TwoPuncturesX

#endif

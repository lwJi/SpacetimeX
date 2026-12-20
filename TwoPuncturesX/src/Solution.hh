/* TwoPuncturesX:  File  "Solution.hh"*/

#ifndef TWOPUNCTURESX_SOLUTION_HH
#define TWOPUNCTURESX_SOLUTION_HH

#include <cctk.h>

#include <AMReX_GpuContainers.H>

#include "Placement.hh"

namespace TwoPuncturesX {

/* What the solve leaves behind. The fill reads the frame and the solver's
   binary of the placement, the coefficients and the two bare masses. The
   metadata step reads the binary as it was written, the four masses and the
   energy. */
struct Solution {
  /* The placement the coefficients were solved in: they mean something in
     its frame alone */
  Placement placement;
  /* The spectral coefficients of the solution as SpecCoef stores them,
     cf[i + n1 * (j + n2 * k)]: the order in A runs fastest, then the order
     in B, then the Fourier slot in phi. On a GPU build they are memory of
     AMReX's arena, which is device memory where the arena is not managed, so
     no host code reads through them: make_solution writes them with one
     amrex::Gpu::copy, from what the solver gave or the solution file, and
     the kernel of the fill reads them. */
  amrex::Gpu::DeviceVector<CCTK_REAL> coeffs;
  int n1, n2, n3;
  CCTK_REAL mp, mm, mp_adm, mm_adm, E;
};

/* The solution of this process. It is an error to ask for it before
   TwoPuncturesX_Solve has run. */
const Solution &solution();

} // namespace TwoPuncturesX

#endif

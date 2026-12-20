/* TwoPuncturesX:  File  "TwoPuncturesX.c"*/

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <ctype.h>
#include "cctk.h"
#include "cctk_Arguments.h"
#include "cctk_Parameters.h"
/* Before TP_utilities.h, whose macros have short names (Pi, TINY, SWAP,
   norm1 and others) that the headers of Loop and AMReX must not meet */
#include "Placement.hh"
#include "TP_utilities.h"
#include "TwoPunctures.h"

/* -------------------------------------------------------------------*/
extern "C"
void TwoPuncturesX_ParamCheck(CCTK_ARGUMENTS) {
  DECLARE_CCTK_ARGUMENTS;
  DECLARE_CCTK_PARAMETERS;

  /* Made here for its refusal alone: positions that coincide stop the run
     at the parameter check, before anything is solved or read. make_solution
     makes the placement that the solution keeps. */
  (void)TwoPuncturesX::place(TwoPuncturesX::read_binary());

  if (use_sources && rescale_sources)
    CCTK_ERROR("Matter sources have been enabled with rescale_sources = yes, "
               "but rescaling is not supported. "
               "Set TwoPuncturesX::rescale_sources = no.");

  /* A solution file is for a solution that is a function of the inputs it
     lists. These come before the check for a provider of Set_Rho_ADM, so
     they need none. */
  if (!CCTK_EQUALS(solution_file, "")) {
    if (use_sources)
      CCTK_ERROR("TwoPuncturesX::solution_file is set with use_sources = yes. "
                 "With sources the solution also depends on the function "
                 "Set_Rho_ADM of another thorn, which a file cannot name, so "
                 "no solution file is kept. "
                 "Leave TwoPuncturesX::solution_file unset.");
    if (use_external_initial_guess)
      CCTK_ERROR("TwoPuncturesX::solution_file is set with "
                 "use_external_initial_guess = yes. "
                 "With an external guess the solution also depends on the "
                 "function Set_Initial_Guess_for_u of another thorn, which a "
                 "file cannot name, so no solution file is kept. "
                 "Leave TwoPuncturesX::solution_file unset.");
    if (!give_bare_mass)
      CCTK_ERROR("TwoPuncturesX::solution_file is set with "
                 "give_bare_mass = no, which is not supported yet. "
                 "Leave TwoPuncturesX::solution_file unset, or give the bare "
                 "masses.");
  }

  if (use_sources) {
    if (!CCTK_IsFunctionAliased("Set_Rho_ADM"))
      CCTK_WARN(0, "Matter sources have been enabled, "
                   "but there is no aliased function for matter sources.");
  }
}

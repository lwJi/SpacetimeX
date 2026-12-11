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
     at the parameter check, before anything is solved. The solve makes the
     placement it keeps. */
  (void)TwoPuncturesX::place(TwoPuncturesX::read_binary());

  if (use_sources && rescale_sources)
    CCTK_ERROR("Matter sources have been enabled with rescale_sources = yes, "
               "but rescaling is not supported. "
               "Set TwoPuncturesX::rescale_sources = no.");

  if (use_sources) {
    if (!CCTK_IsFunctionAliased("Set_Rho_ADM"))
      CCTK_WARN(0, "Matter sources have been enabled, "
                   "but there is no aliased function for matter sources.");
  }
}

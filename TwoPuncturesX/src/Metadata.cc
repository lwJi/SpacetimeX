#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>

#include <cctk.h>
#include <cctk_Arguments.h>
#include <cctk_Parameters.h>

#include "Solution.hh"

using namespace std;

extern "C"
void TwoPuncturesX_Metadata (CCTK_ARGUMENTS)
{
  DECLARE_CCTK_ARGUMENTS_TwoPuncturesX_Metadata;
  DECLARE_CCTK_PARAMETERS;

  const TwoPuncturesX::Solution &s = TwoPuncturesX::solution();
  /* The binary as the parameter file has it, in grid coordinates: the
     positions, momenta and spins are written as they were typed */
  const TwoPuncturesX::GridBinary &w = s.placement.written;
  const TwoPuncturesX::Vec<TwoPuncturesX::Grid> J =
      TwoPuncturesX::angular_momentum(w);
  const TwoPuncturesX::Vec<TwoPuncturesX::Grid> sep = w.X_plus - w.X_minus;

  if (CCTK_MyProc(cctkGH) == 0)
  {
    ofstream o;
    o.open(string(string(out_dir) + "/TwoPuncturesX.bbh").c_str());

    o << setprecision(17);

    o << "\
# ==================================\n\
# Numerical Relativity Metadata file\n\
# ==================================\n\
#\n\
# This file contains information about the simulation provided by the\n\
# TwoPuncturesX thorn.  The format is described in the NR Data Format Document\n\
# http://arxiv.org/abs/0709.0093 [draft SVN r707].\n\
" << "\n";

    o << "[metadata]" << "\n";
    o << "initial-ADM-energy            = " << s.E << "\n";
    o << "initial-ADM-angular-momentumx = " << J.v[0] << "\n";
    o << "initial-ADM-angular-momentumy = " << J.v[1] << "\n";
    o << "initial-ADM-angular-momentumz = " << J.v[2] << "\n";
    o << "initial-separation            = " << sqrt(dot(sep, sep)) << "\n";
    o << "initial-data-type             = Bowen-York" << "\n";
    o << "initial-data-bibtex-keys      = Bowen:1980yu Brandt:1997tf Ansorg:2004ds" << "\n";
    o << "initial-bh-position1x         = " << w.X_plus.x[0] << "\n";
    o << "initial-bh-position1y         = " << w.X_plus.x[1] << "\n";
    o << "initial-bh-position1z         = " << w.X_plus.x[2] << "\n";
    o << "initial-bh-position2x         = " << w.X_minus.x[0] << "\n";
    o << "initial-bh-position2y         = " << w.X_minus.x[1] << "\n";
    o << "initial-bh-position2z         = " << w.X_minus.x[2] << "\n";
    o << "initial-bh-momentum1x         = " << w.P_plus.v[0] << "\n";
    o << "initial-bh-momentum1y         = " << w.P_plus.v[1] << "\n";
    o << "initial-bh-momentum1z         = " << w.P_plus.v[2] << "\n";
    o << "initial-bh-momentum2x         = " << w.P_minus.v[0] << "\n";
    o << "initial-bh-momentum2y         = " << w.P_minus.v[1] << "\n";
    o << "initial-bh-momentum2z         = " << w.P_minus.v[2] << "\n";
    o << "initial-bh-spin1x             = " << w.S_plus.v[0] << "\n";
    o << "initial-bh-spin1y             = " << w.S_plus.v[1] << "\n";
    o << "initial-bh-spin1z             = " << w.S_plus.v[2] << "\n";
    o << "initial-bh-spin2x             = " << w.S_minus.v[0] << "\n";
    o << "initial-bh-spin2y             = " << w.S_minus.v[1] << "\n";
    o << "initial-bh-spin2z             = " << w.S_minus.v[2] << "\n";
    o << "initial-bh-puncture-adm-mass1 = " << s.mp_adm << "\n";
    o << "initial-bh-puncture-adm-mass2 = " << s.mm_adm << "\n";
    o << "initial-bh-puncture-bare-mass1 = " << s.mp << "\n";
    o << "initial-bh-puncture-bare-mass2 = " << s.mm << "\n";
  }
}

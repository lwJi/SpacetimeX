// The names that the kernels of the RHS and of the constraints both find in
// the function they are pasted into: the grid spacing, the layout, the
// pointers to the evolved variables and to the stress-energy tensor, pi and
// the loop. The function must have declared the Cactus arguments of a schedule
// entry that reads `state` and the three groups of TmunuBaseX, as
// `Z4cowGPU_RHS` and `Z4cowGPU_Constraints` do (`schedule.ccl`).
//
// There is no include guard: `rhs_setup.hxx` and `constraint_setup.hxx` paste
// this, and each of them is pasted into the body of a function.

const std::array<CCTK_REAL, 3> invDxyz{1. / CCTK_DELTA_SPACE(0),
                                       1. / CCTK_DELTA_SPACE(1),
                                       1. / CCTK_DELTA_SPACE(2)};

const GF3D2layout layout2(cctkGH, {0, 0, 0});

// Input grid functions
const CCTK_REAL *gf_W = W;
const std::array<const CCTK_REAL *, 6> gf_gamt{gammatxx, gammatxy, gammatxz,
                                               gammatyy, gammatyz, gammatzz};
const CCTK_REAL *gf_exKh = Kh;
const std::array<const CCTK_REAL *, 6> gf_exAt{Atxx, Atxy, Atxz,
                                               Atyy, Atyz, Atzz};
const std::array<const CCTK_REAL *, 3> gf_trGt{Gamtx, Gamty, Gamtz};
const CCTK_REAL *gf_Theta = Theta;
const CCTK_REAL *gf_alpha = alphaG;
const std::array<const CCTK_REAL *, 3> gf_beta{betaGx, betaGy, betaGz};

// More input grid functions
const CCTK_REAL *gf_eTtt = eTtt;
const std::array<const CCTK_REAL *, 3> gf_eTt{eTtx, eTty, eTtz};
const std::array<const CCTK_REAL *, 6> gf_eT{eTxx, eTxy, eTxz,
                                             eTyy, eTyz, eTzz};

// Constants
const CCTK_REAL cpi = M_PI;

// Loop
const Loop::GridDescBaseDevice grid(cctkGH);

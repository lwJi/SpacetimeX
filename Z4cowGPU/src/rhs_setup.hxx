// The names that the RHS kernels, the stored derivatives and the dissipation
// find in the function they are pasted into: the grid spacing, the layout, the
// pointers to the grid functions, the parameters and the loop. The function
// must have declared the Cactus arguments and parameters of `Z4cowGPU_RHS`.
//
// There is no include guard: `rhs.cxx` pastes this into two functions,
// `rhs_live` and `Z4cowGPU_RHS`.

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

// Output grid functions
CCTK_REAL *gf_dtW = W_rhs;
const std::array<CCTK_REAL *, 6> gf_dtgamt{gammatxx_rhs, gammatxy_rhs,
                                           gammatxz_rhs, gammatyy_rhs,
                                           gammatyz_rhs, gammatzz_rhs};
CCTK_REAL *gf_dtexKh = Kh_rhs;
const std::array<CCTK_REAL *, 6> gf_dtexAt{Atxx_rhs, Atxy_rhs, Atxz_rhs,
                                           Atyy_rhs, Atyz_rhs, Atzz_rhs};
const std::array<CCTK_REAL *, 3> gf_dttrGt{Gamtx_rhs, Gamty_rhs, Gamtz_rhs};
CCTK_REAL *gf_dtTheta = Theta_rhs;
CCTK_REAL *gf_dtalpha = alphaG_rhs;
const std::array<CCTK_REAL *, 3> gf_dtbeta{betaGx_rhs, betaGy_rhs, betaGz_rhs};

// Parameters
const CCTK_REAL cpi = M_PI;
const CCTK_REAL ckappa1 = kappa1;
const CCTK_REAL ckappa2 = kappa2;
const CCTK_REAL cmuL = f_mu_L;
const CCTK_REAL cmuS = f_mu_S;
// const CCTK_REAL ceta = eta;
// The quotient is the same at every point, so the host divides once and
// `calceta` captures it.
const CCTK_REAL veta_is4 =
    1.0 / (veta_width * veta_width * veta_width * veta_width);
const auto calceta =
    [=] CCTK_DEVICE(const CCTK_REAL x, const CCTK_REAL y, const CCTK_REAL z)
        CCTK_ATTRIBUTE_ALWAYS_INLINE {
          const CCTK_REAL r2 = x * x + y * y + z * z;
          const CCTK_REAL r4 = r2 * r2;
          return (veta_central - veta_outer) * exp(-r4 * veta_is4) + veta_outer;
        };

// Loop
const Loop::GridDescBaseDevice grid(cctkGH);

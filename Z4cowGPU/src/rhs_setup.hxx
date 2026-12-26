// The names that the RHS kernels, the stored derivatives and the dissipation
// find in the function they are pasted into: the grid spacing, the layout, the
// pointers to the grid functions, the parameters and the loop. The function
// must have declared the Cactus arguments and parameters of `Z4cowGPU_RHS`.
//
// There is no include guard: this is pasted into three functions, `rhs_live`
// and `Z4cowGPU_RHS` in `rhs.cxx` and `rhs_packed` in `rhs_packed.hxx`.

// Grid spacing, layout, input grid functions, pi and loop
#include "state_setup.hxx"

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

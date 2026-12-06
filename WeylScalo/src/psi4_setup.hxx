// The names that the psi4 kernels and the stored derivatives find in the
// function they are pasted into: the grid spacing, the layout, the pointers to
// the grid functions, the parameters and the loop. The function must have
// declared the Cactus arguments of `WeylScalo_calc_psi4`.
//
// There is no include guard: `weylscalo.cxx` pastes this into two functions,
// `psi4_live` and `WeylScalo_calc_psi4`.

const array<CCTK_REAL, 3> invDxyz{1. / CCTK_DELTA_SPACE(0),
                                  1. / CCTK_DELTA_SPACE(1),
                                  1. / CCTK_DELTA_SPACE(2)};

const GF3D2layout layout2(cctkGH, {0, 0, 0});

// Input grid functions
const array<const CCTK_REAL *, 6> gf_gam{gxx, gxy, gxz, gyy, gyz, gzz};
const array<const CCTK_REAL *, 6> gf_exK{kxx, kxy, kxz, kyy, kyz, kzz};

// Output grid functions
CCTK_REAL *gf_Psi4real = Psi4r;
CCTK_REAL *gf_Psi4imag = Psi4i;

// Parameters
// const CCTK_REAL oosqrt2 = 1.0 / sqrt(2);
constexpr CCTK_REAL ncutoff = 1e-16;

// Loop
const Loop::GridDescBaseDevice grid(cctkGH);

// The names that the constraint kernels and the stored derivatives find in
// the function they are pasted into: those of `state_setup.hxx`, the pointers
// to the constraints and the mask. The function must have declared the Cactus
// arguments and parameters of `Z4cowGPU_Constraints`.
//
// There is no include guard: `constraint.cxx` pastes this into two functions,
// `constraints_live` and `Z4cowGPU_Constraints`.

// Grid spacing, layout, input grid functions, pi and loop
#include "state_setup.hxx"

// Output grid functions
const std::array<CCTK_REAL *, 3> gf_ZtC{ZtCx, ZtCy, ZtCz};
// CCTK_REAL *gf_HC = HC;
const std::array<CCTK_REAL *, 3> gf_MtC{MtCx, MtCy, MtCz};

// The mask: a point whose lapse is below the cutoff, or which is farther
// from the origin than the radius, holds zero. The host squares the radius
// once.
const bool mask_on = use_lapse_mask;
const CCTK_REAL mask_cutoff = lapse_mask_cutoff;
const CCTK_REAL mask_radius2 =
    lapse_mask_outer_radius * lapse_mask_outer_radius;
const auto ismasked =
    [=] CCTK_DEVICE(const CCTK_REAL lapse, const vect<CCTK_REAL, 3> &X)
        CCTK_ATTRIBUTE_ALWAYS_INLINE {
          const CCTK_REAL r2 = X[0] * X[0] + X[1] * X[1] + X[2] * X[2];
          return mask_on && (lapse < mask_cutoff || r2 > mask_radius2);
        };

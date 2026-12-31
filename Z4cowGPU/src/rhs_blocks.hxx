// The RHS of `rhs_in_blocks`: one kernel takes the derivatives and the
// dissipation of a field where the statements first read them, and no array
// is stored between kernels. The statements are generated
// (`../wolfram/Z4cowGPU_set_rhs_blocks.wl`). The stencils they read, the loop
// that calls them and what a box needs for it are FiniteDiffX's
// (`finitediffx_blocks.hxx`, whose head says what the statements find and
// what they must hold to). What is here is what only this thorn can say:
// which parameters ask for the kernel, what a run says when a call lacks
// something, and the function that the setup and the statements are pasted
// into.
//
// `rhs.cxx` pastes this once, inside the namespace of the thorn, where
// `Blocks` is `FiniteDiffX::Blocks`.

// Whether one call of the RHS takes the kernel: the box it runs on, or
// `needs`, what the kernel needs and the call does not have. Neither a box
// nor `needs` means that `rhs_in_blocks` is not set.
//
// The kernel has the equations in vacuum, at order 8 with the dissipation of
// order 5 and with `Theta` evolved, and `calc_derivs_live` asks for another
// path by name. FiniteDiffX is asked last: on a device its first answer
// launches a kernel, once.
inline Blocks::answer_t<8> choose(const GridDescBaseDevice &grid) {
  DECLARE_CCTK_PARAMETERS;
  if (!rhs_in_blocks)
    return {std::nullopt, nullptr};
  if (!vacuum_rhs)
    return {std::nullopt, "vacuum_rhs = yes"};
  if (calc_derivs_live)
    return {std::nullopt, "calc_derivs_live = no"};
  if (deriv_order != 8)
    return {std::nullopt, "deriv_order = 8"};
  if (diss_order != 5)
    return {std::nullopt, "diss_order = 5"};
  if (set_Theta_zero)
    return {std::nullopt, "set_Theta_zero = no"};
  return Blocks::ask<8>(grid);
}

// Says once in a run, for each thing a call lacked, that calls which lack it
// take another path. The driver may call the RHS for several boxes at once
// from several threads.
inline void say_once(const char *const needs, const char *const taken) {
  static std::mutex mutex;
  static std::set<std::string> said;
  {
    const std::lock_guard<std::mutex> lock(mutex);
    if (!said.insert(needs).second)
      return;
  }
#pragma omp critical
  CCTK_VINFO("rhs_in_blocks = yes, and a call of the RHS that does not have "
             "%s takes the %s path",
             needs, taken);
}

// The kernel on a box that `choose` gave: over its tiles on a device, over
// its points on a host.
//
// It is a named function, as `rhs_live` is, and declares the Cactus arguments
// and parameters itself, because the headers pasted into it find what they
// use by name. The statements are the body of the lambda, whose parameters
// are the four names they read besides those of `rhs_setup.hxx`.
void rhs_in_blocks(CCTK_ARGUMENTS, const Blocks::box_t<8> &box) {
  DECLARE_CCTK_ARGUMENTS_Z4cowGPU_RHS;
  DECLARE_CCTK_PARAMETERS;

  // Grid spacing, layout, grid functions, parameters and loop
#include "rhs_setup.hxx"

  Blocks::loop<8>(
      box, layout2, invDxyz, epsdiss,
      [=] ARITH_DEVICE(const PointDesc &p, const int ijk, const bool store,
                       Blocks::stencils_t<8> &stencils) ARITH_INLINE {
#include "../wolfram/Z4cowGPU_set_rhs_blocks.hxx"
      });
}

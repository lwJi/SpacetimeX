// The RHS of `rhs_in_blocks`: one kernel takes the derivatives and the
// dissipation of a field where the statements first read them, and no array
// is stored between kernels. The statements are generated
// (`../wolfram/Z4cowGPU_set_rhs_blocks.wl`). The stencils they read, the loop
// that calls them and what a box needs for it are FiniteDiffX's
// (`finitediffx_blocks.hxx`, whose head says what the statements find and
// what they must hold to). What is here is what only this thorn can say:
// which parameters ask for the kernel, and what a run says when a call takes
// it or lacks something. `Z4cowGPU_RHS` hands the statements to the loop in
// the branch that takes the kernel.
//
// `rhs.cxx` pastes this once, inside the namespace of the thorn, where
// `Blocks` is `FiniteDiffX::Blocks`.

// Whether one call of the RHS takes the kernel: the box it runs on, or
// `needs`, what the kernel needs and the call does not have. Neither a box
// nor `needs` means that `rhs_in_blocks` is not set.
//
// The kernel has the equations in vacuum, at order 8 with the dissipation of
// order 5 and with `Theta` evolved. The two orders are held to those
// FiniteDiffX names for its stencils: `diss_order - 1` is the argument of
// `calc_diss`, as on the stored path (`rhs.cxx`). FiniteDiffX is asked last:
// on a device its first answer launches a kernel, once.
inline Blocks::answer_t<8> choose(const GridDescBaseDevice &grid) {
  DECLARE_CCTK_PARAMETERS;
  if (!rhs_in_blocks)
    return {std::nullopt, nullptr};
  if (!vacuum_rhs)
    return {std::nullopt, "vacuum_rhs = yes"};
  static_assert(Blocks::deriv_order == 8 && Blocks::diss_deriv_order == 4,
                "the text below names both orders");
  if (deriv_order != Blocks::deriv_order)
    return {std::nullopt, "deriv_order = 8"};
  if (diss_order - 1 != Blocks::diss_deriv_order)
    return {std::nullopt, "diss_order = 5"};
  if (set_Theta_zero)
    return {std::nullopt, "set_Theta_zero = no"};
  return Blocks::ask<8>(grid);
}

// Says once in a process that a call of the RHS takes the kernel: the first
// call that does. Other calls of the same run can still take the stored path.
// `test/check_rhs_blocks.sh` looks for this line in the log of
// `qc0-SC-o8-blocks`.
inline void say_taken_once() {
  static std::once_flag said;
  std::call_once(said, [] {
#pragma omp critical
    CCTK_INFO("Z4cowGPU_RHS is using the rhs_in_blocks kernel");
  });
}

// Says once in a run, for each thing a call lacked, that calls which lack it
// take the stored path. The driver may call the RHS for several boxes at once
// from several threads.
inline void say_once(const char *const needs) {
  static std::mutex mutex;
  static std::set<std::string> said;
  {
    const std::lock_guard<std::mutex> lock(mutex);
    if (!said.insert(needs).second)
      return;
  }
#pragma omp critical
  CCTK_VINFO("rhs_in_blocks = yes, and a call of the RHS that does not have "
             "%s takes the stored path",
             needs);
}

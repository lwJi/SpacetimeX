// A probe, which is never merged: with `probe_rhs_lane` a box takes
// derivatives and the RHS in the kernel `lane` of the speed-up patch that was
// sent by email, with the statements that were sent. It is here to be timed
// against dev before the kernel is written again with generated statements.
//
// What is the senders', from the commit `447ae98e` of the branch
// `probe/z4cowgpu-packed-patch`:
//
// - `rhs_block.hxx` and `../wolfram/Z4cowGPU_rhs_packed.hxx`, byte for byte.
//   The kernel is `rhs_block<1>`; the other kernels of that file are templates
//   that nothing here names.
// - `rhs_packed.hxx`, its lines 1 to 111 and 386 to 390 and nothing else: the
//   guard `Z4C_BLOCK_RHS`, the constants of the rows, the line stencils, the
//   check of the stencils, and the include of `rhs_block.hxx`. The slab
//   kernels, the choice of a kernel by timing and the function `rhs_packed`
//   are left out.
// - `check_linear_blocks` below, a copy from `Loop/src/loop_device.hxx` of the
//   same branch of CarpetX, which CarpetX dev does not have.
//
// What is the probe's: the choice of the path on the host at each call, the
// count of the functions that add to the stress-energy tensor, and one line
// on stderr for each box shape. Nothing is timed during a run.
//
// `rhs.cxx` pastes this once, inside the namespace of the thorn and after
// `rhs_live`, as the senders' `rhs.cxx` pastes `rhs_packed.hxx`.

#include "rhs_packed.hxx"

namespace LaneProbe {

#ifdef Z4C_BLOCK_RHS
// The senders' check that a launch of NT threads in a block maps to blocks in
// order, which is what lets a block of `rhs_block` be a tile of 16 by 8
// points (`lane = tile.i % nt` there). The statements are theirs; the line
// breaks and the spaces are this repository's formatter's.
template <int NT> bool check_linear_blocks() {
  const amrex::Box box(amrex::IntVect(0, 0, 0),
                       amrex::IntVect(2 * NT - 1, 1, 1));
  amrex::FArrayBox probe(box, 1, amrex::The_Managed_Arena());
  auto *const result = probe.dataPtr();
  amrex::ParallelFor<NT>(box, [=] AMREX_GPU_DEVICE(int i, int j,
                                                   int k) noexcept {
    const int q = i + 2 * NT * (j + 2 * k);
    result[q] = int(blockDim.x) == NT && blockDim.y == 1 && blockDim.z == 1 &&
                int(threadIdx.x) == q % NT && int(blockIdx.x) == q / NT;
  });
  amrex::Gpu::streamSynchronize();
  for (int q = 0; q < 8 * NT; ++q)
    if (result[q] != 1)
      return false;
  return true;
}

// The senders' code times `lane` with its blocks in stripes of several depths
// in z and keeps one for each box shape. Here the depth is the one our three
// runs of their code on the benchmark ended on for the most points, 49% to
// 57% of them: 16 planes, which is their choice `{256, 16, producer::lane}`
// called as `rhs_block<1>(CCTK_PASS_CTOC, begin, end, stripe)` with
// `stripe = std::max(-nk, std::min(slab.z, nk))` (`rhs_packed.hxx` as sent,
// lines 336, 515 and 527). The depth changes the order of the blocks and
// nothing a point computes.
constexpr int stripe_depth = 16;
#endif

// The kernel has no matter terms: `rhs_block` sets `vacuum = true` for the
// header it pastes. TmunuBaseX sets the stress-energy tensor to zero after
// every step and has one group, `TmunuBaseX_AddToTmunu`, for whatever adds to
// it (`TmunuBaseX/schedule.ccl`). This is how many functions the schedule has
// in that group, and -1 until they have been counted.
int matter_functions = -1;

// The flesh calls this in place of each function of the group, and takes what
// it returns as "the function has synchronised its groups"
// (`CCTKi_ScheduleCallFunction` in the flesh's `ScheduleInterface.c`). With 1
// the flesh does not synchronise them itself afterwards
// (`CCTKi_ScheduleCallExit`).
int count_matter_function(void *, cFunctionData *, void *) {
  ++matter_functions;
  return 1;
}

// The path of one call of the RHS under the probe, and when it is not the
// kernel, the first condition that is not met
enum class path_t {
  lane,
  live,       // calc_derivs_live = yes: the live path, as without the probe
  order,      // not deriv_order = 8 with diss_order = 5: the line stencils
              // of `rhs_packed.hxx` are of that order only
  theta_zero, // set_Theta_zero = yes: the header stores the RHS of Theta
  matter,     // a function is scheduled in TmunuBaseX_AddToTmunu
  stencils,   // the senders' line stencils do not match FiniteDiffX's
  build,      // `Z4C_BLOCK_RHS` is not defined: not an optimised CUDA build
  blocks,     // a launch of 128 threads does not map to blocks in order
  narrow      // fewer than 16 points in x or in y, or no point in z
};

// What the line on stderr says of a path
inline const char *path_name(const path_t path) {
  switch (path) {
  case path_t::lane:
    return "lane";
  case path_t::live:
    return "live";
  case path_t::order:
    return "stored order";
  case path_t::theta_zero:
    return "stored set_Theta_zero";
  case path_t::matter:
    return "stored not vacuum";
  case path_t::stencils:
    return "stored stencil check failed";
  case path_t::build:
    return "stored not a block build";
  case path_t::blocks:
    return "stored block check failed";
  case path_t::narrow:
    return "stored too narrow";
  }
  return "unknown";
}

// The conditions are the senders' for their block kernels, in the order the
// probe tests them: `fuse_dissipation && !calc_derivs_live && deriv_order ==
// 8 && diss_order == 5 && !set_Theta_zero` and `matches.fd` (`rhs.cxx` as
// sent, lines 160 to 163), then `blocks && vacuum && shared_ko && nx >= 16 &&
// nj >= 16` (`rhs_packed.hxx` as sent, line 431). Three differ:
//
// - `vacuum` is their parameter `vacuum_rhs`, which nothing tests. Here it is
//   the count above.
// - `blocks` is their check for 128 and for 256 threads. The kernel `lane`
//   launches 128 (`nt` in `rhs_block`), so 128 is checked.
// - `nx` is the length of a piece of the box in x of at most 200 points
//   (lines 411 to 415 as sent), which is 16 or more when the box is.
//
// Both checks launch a kernel the first time a call comes this far and are
// kept for the run, as theirs are.
inline path_t choose(const cGH *const cctkGH, const vect<int, 3> &begin,
                     const vect<int, 3> &end) {
  DECLARE_CCTK_PARAMETERS;
  if (calc_derivs_live)
    return path_t::live;
  if (deriv_order != 8 || diss_order != 5)
    return path_t::order;
  if (set_Theta_zero)
    return path_t::theta_zero;
  if (matter_functions != 0)
    return path_t::matter;
  static const Pack::stencil_match stencils = Pack::check_stencils(cctkGH);
  if (!stencils.fd || !stencils.ko)
    return path_t::stencils;
#ifdef Z4C_BLOCK_RHS
  static const bool blocks = check_linear_blocks<128>();
  if (!blocks)
    return path_t::blocks;
  if (end[0] - begin[0] < 16 || end[1] - begin[1] < 16 || end[2] - begin[2] < 1)
    return path_t::narrow;
  return path_t::lane;
#else
  return path_t::build;
#endif
}

// One line on stderr the first time this process sees a box shape on a path:
// the rank, the level of that call, the three lengths of the interior, and
// the path. It is in the manner of the line "packed-rhs kept" of the commit
// `848518b9`. Nothing is printed for a later call of the same shape and path.
// The driver may call the RHS for several boxes at once from several threads,
// so the shapes that were seen are behind a lock.
inline void say_once(const cGH *const cctkGH, const vect<int, 3> &begin,
                     const vect<int, 3> &end, const path_t path) {
  static std::mutex mutex;
  static std::set<std::array<int, 4>> seen;
  const int ni = end[0] - begin[0], nj = end[1] - begin[1],
            nk = end[2] - begin[2];
  {
    const std::lock_guard<std::mutex> lock(mutex);
    if (!seen.insert({ni, nj, nk, int(path)}).second)
      return;
  }
  fprintf(stderr, "lane-probe path %d %d %d %d %d %s\n", CCTK_MyProc(cctkGH),
          cctkGH->cctk_level, ni, nj, nk, path_name(path));
}

// The kernel on the interior of the box: one launch, which takes every
// derivative and the dissipation and stores the 22 right-hand sides with `=`
// (`Z4cowGPU_rhs_packed.hxx`, each `if (store) gf_dt... =`).
inline void launch(CCTK_ARGUMENTS, const vect<int, 3> &begin,
                   const vect<int, 3> &end) {
#ifdef Z4C_BLOCK_RHS
  const int nk = end[2] - begin[2];
  rhs_block<1>(CCTK_PASS_CTOC, begin, end, std::min(stripe_depth, nk));
#else
  CCTK_ERROR("The kernel of probe_rhs_lane is not in this build");
#endif
}

} // namespace LaneProbe

// Counts the functions that add to the stress-energy tensor, once, before
// anything is evolved. The traversal calls `count_matter_function` in place
// of each function of the group and runs none of them. It gives 0 also for a
// group with nothing scheduled in it, and 2 when the schedule has no such
// group (`CCTK_ScheduleTraverse` in the flesh's `ScheduleInterface.c`).
extern "C" void Z4cowGPU_ProbeRHSLane_CountMatter(CCTK_ARGUMENTS) {
  DECLARE_CCTK_ARGUMENTS_Z4cowGPU_ProbeRHSLane_CountMatter;

  LaneProbe::matter_functions = 0;
  const int ierr = CCTK_ScheduleTraverse("TmunuBaseX_AddToTmunu", cctkGH,
                                         LaneProbe::count_matter_function);
  if (ierr != 0)
    CCTK_VERROR("Z4cowGPU::probe_rhs_lane = yes cannot tell whether the run "
                "is in vacuum: traversing the schedule group "
                "TmunuBaseX_AddToTmunu gives the error %d",
                ierr);
}

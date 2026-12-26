#include <cctk.h>
#include <cctk_Arguments.h>
#include <cctk_Parameters.h>
#include <cctk_Schedule.h>

namespace Z4cowGPU {

namespace {

// The group of TmunuBaseX for whatever adds to the stress-energy tensor,
// which TmunuBaseX has set to zero before it (`TmunuBaseX/schedule.ccl`)
const char *const matter_group = "TmunuBaseX_AddToTmunu";

// The flesh calls this for a function that the schedule has in the group
int stop_at_function(void *, cFunctionData *const function, void *) {
  CCTK_VERROR("Z4cowGPU::vacuum_rhs = yes states that nothing adds to the "
              "stress-energy tensor, and %s::%s is scheduled in %s. Set "
              "vacuum_rhs = no, which also takes the RHS off the packed path "
              "of fuse_dissipation.",
              function->thorn, function->routine, matter_group);
  return 0;
}

} // namespace

// `vacuum_rhs` is the user's statement that nothing adds to the stress-energy
// tensor, and a kernel that is told so leaves the tensor out. The statement is
// held against the schedule here, once, before anything is evolved.
extern "C" void Z4cowGPU_CheckSpeedParameters(CCTK_ARGUMENTS) {
  DECLARE_CCTK_ARGUMENTS_Z4cowGPU_CheckSpeedParameters;
  DECLARE_CCTK_PARAMETERS;

  if (!vacuum_rhs)
    return;

  // The traversal calls `stop_at_function` in place of each function of the
  // group and runs none of them. It gives 0 for a group with nothing
  // scheduled in it, and another value when the schedule has no such group
  // (`CCTK_ScheduleTraverse` in the flesh's `ScheduleInterface.c`), in which
  // case the statement cannot be held against anything.
  const int ierr =
      CCTK_ScheduleTraverse(matter_group, cctkGH, stop_at_function);
  if (ierr != 0)
    CCTK_VERROR("Z4cowGPU::vacuum_rhs = yes cannot be checked: traversing "
                "the schedule group %s gives the error %d",
                matter_group, ierr);
}

} // namespace Z4cowGPU

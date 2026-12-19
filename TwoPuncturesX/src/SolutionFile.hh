/* TwoPuncturesX:  File  "SolutionFile.hh"*/

#ifndef TWOPUNCTURESX_SOLUTIONFILE_HH
#define TWOPUNCTURESX_SOLUTIONFILE_HH

#include <string>
#include <vector>

/* It brings in the headers of AMReX, so this file comes before
   TP_utilities.h, as SolveInputs.hh does */
#include "SolveInputs.hh"

namespace TwoPuncturesX {

/* The solution file is the file that TwoPuncturesX::solution_file names. It
   keeps what a solve gave, with the inputs it was solved for, so that a
   later run with the same inputs reads it and does not solve. This is what
   Solve.cc may do with one. The format is in SolutionFile.cc and nowhere
   else. */

/* A solution file as read: the inputs it was solved for, and what the solve
   gave */
struct StoredSolution {
  SolveInputs inputs;
  SolveResult result;
};

/* Whether the file is there. A name that is there and cannot be read as a
   file stops the run. */
bool solution_file_exists(const std::string &name);

/* The whole file, or the run stops: at a line that is not the one the format
   has next, and at an end before the last coefficient */
StoredSolution read_solution_file(const std::string &name);

/* One line for each input that differs, with the file's value and the run's.
   Empty when the file was solved for the run's inputs. Values are compared
   exactly. */
std::vector<std::string> differing_inputs(const SolveInputs &file,
                                          const SolveInputs &run);

/* The file a run is about to solve for, on process 0. Making it creates a
   temporary file beside the name, or stops the run. write puts the solution
   there and renames it to the name. There is no other way to write a
   solution file, so none is written whose directory was not tried first.
   The temporary file has a name no other run has, and one that is never
   written stays behind, as it does when a run dies in the solve. */
class PendingSolutionFile {
public:
  explicit PendingSolutionFile(const std::string &name);
  PendingSolutionFile(const PendingSolutionFile &) = delete;
  PendingSolutionFile &operator=(const PendingSolutionFile &) = delete;

  void write(const SolveInputs &inputs, const SolveResult &result);

private:
  std::string name, temporary;
};

} // namespace TwoPuncturesX

#endif

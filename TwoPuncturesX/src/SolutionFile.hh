/* TwoPuncturesX:  File  "SolutionFile.hh"*/

#ifndef TWOPUNCTURESX_SOLUTIONFILE_HH
#define TWOPUNCTURESX_SOLUTIONFILE_HH

#include <optional>
#include <string>

/* It brings in the headers of AMReX, so this file comes before
   TP_utilities.h, as SolveInputs.hh does */
#include "SolveInputs.hh"

namespace TwoPuncturesX {

/* The solution file is the file that TwoPuncturesX::solution_file names. It
   keeps what a solve gave, with the inputs it was solved for, so that a
   later run with the same inputs reads it and does not solve. This is what
   Solve.cc may do with one. The format is in SolutionFile.cc and nowhere
   else. */

/* What the file keeps for a run with these inputs, and none when the file is
   not there. There is no other way to read a solution file, so no result
   comes out of one that was not compared with the run. The run stops when
   the name is there and cannot be read as a file, at a line that is not the
   one the format has next, at an end before the last coefficient, and when
   the file was solved for other inputs: the message then has one line for
   each input that differs, with the file's value and the run's. Values are
   compared exactly. */
std::optional<SolveResult> read_solution_file(const std::string &name,
                                              const SolveInputs &run);

/* The file a run is about to solve for, on process 0. Making it makes the
   directory of the name when that is not there, with the directories above
   it, and creates a temporary file beside the name, or stops the run. write
   puts the solution there and renames it to the name. There is no other way
   to write a solution file, so none is written whose directory was not
   tried first. The temporary file has a name no other run has, and one that
   is never written stays behind, as it does when a run dies in the solve;
   so does a directory that was made. */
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

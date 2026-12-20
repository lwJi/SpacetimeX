/* TwoPuncturesX:  File  "SolutionFile.cc"*/

/* The format of the solution file. It is text, like the metadata file
   (Metadata.cc), and every real is written with the digits that give the
   number back:

     # TwoPuncturesX solution, format 1
     [inputs]
     npoints_A       = 16
     ...                                 the lines of each_input
     [masses]
     bare-mass-plus  = 0.45300000000000001
     ...                                 the lines of each_mass
     [coefficients]
     ...                                 n1 * n2 * n3 lines, one coefficient
                                         each, in the order of
                                         Solution::coeffs

   A name, the "=" and a value are separated by spaces. The writer writes
   these lines and the reader takes them in this order and nothing else: any
   other line stops the run, and so does a file that ends early or goes on
   after the last coefficient. The file does not say which code wrote it. */

#include <cctk.h>

#include <cerrno>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <limits>
#include <locale>
#include <optional>
#include <sstream>
#include <string>
#include <system_error>
#include <type_traits>
#include <variant>
#include <vector>

#include <sys/stat.h>
#include <unistd.h>

#include "SolutionFile.hh"

namespace TwoPuncturesX {

namespace {

const char *const first_line = "# TwoPuncturesX solution, format 1";
const char *const inputs_line = "[inputs]";
const char *const masses_line = "[masses]";
const char *const coefficients_line = "[coefficients]";

/* The longest name of a line, bare-mass-minus: the "=" are in one column */
const int name_width = 15;

/* What a message says to do about a file that cannot be used */
const char *const remedy =
    "Name another file in TwoPuncturesX::solution_file, or remove this one "
    "to solve again.";

/* -------------------------------------------------------------------*/
/* The lines of the file, for the writer, the reader and the comparison */

/* The three lines of a position, a momentum or a spin */
template <typename Real, typename Line>
void each_component(const std::string &name, Real (&v)[3], Line &&line) {
  for (int i = 0; i < 3; i++)
    line(name + "[" + std::to_string(i) + "]", v[i]);
}

/* The lines of the masses under [inputs], for each alternative of
   SolveInputs::masses. With target masses par_m_plus and par_m_minus are
   the first guesses of the search, as they are in a parameter file. */
template <typename Masses, typename Line>
void each_input_of_masses(Masses &masses, Line &&line) {
  if constexpr (std::is_same_v<std::remove_const_t<Masses>, BareMasses>) {
    auto &[mp, mm] = masses;
    line("par_m_plus", mp);
    line("par_m_minus", mm);
  } else {
    static_assert(std::is_same_v<std::remove_const_t<Masses>, TargetAdmMasses>,
                  "An alternative of SolveInputs::masses has no lines in the "
                  "solution file");
    auto &[mp_guess, mm_guess, M_plus, M_minus, adm_tol] = masses;
    line("par_m_plus", mp_guess);
    line("par_m_minus", mm_guess);
    line("target_M_plus", M_plus);
    line("target_M_minus", M_minus);
    line("adm_tol", adm_tol);
  }
}

/* Makes the masses hold the alternative that give_bare_mass names. The
   reader calls each_input on inputs it is filling: it has just read
   give_bare_mass, and the members of that alternative are the next lines. */
void hold_alternative(decltype(SolveInputs::masses) &masses,
                      bool give_bare_mass) {
  if (give_bare_mass)
    masses.emplace<BareMasses>();
  else
    masses.emplace<TargetAdmMasses>();
}

/* The writer and the comparison call each_input on inputs that are made:
   give_bare_mass was taken from the alternative they hold. */
void hold_alternative(const decltype(SolveInputs::masses) &, bool) {}

/* The lines under [inputs]: their names and their order. The writer, the
   reader and the comparison each call this with a `line` of their own and
   have no other list, so an input cannot be written and not compared. The
   structured bindings name every member of SolveInputs, of GridBinary and
   of the two alternatives of the masses: a member added to one of them does
   not compile until it has a line here. `line` is called with the name and
   the member itself, which the reader writes and the others read. */
template <typename Inputs, typename Line>
void each_input(Inputs &in, Line &&line) {
  auto &[n1, n2, n3, binary, masses, Newton_tol, Newton_maxit] = in;
  line("npoints_A", n1);
  line("npoints_B", n2);
  line("npoints_phi", n3);

  auto &[X_plus, X_minus, P_plus, P_minus, S_plus, S_minus] = binary;
  each_component("par_X_plus", X_plus.x, line);
  each_component("par_X_minus", X_minus.x, line);
  each_component("par_P_plus", P_plus.v, line);
  each_component("par_P_minus", P_minus.v, line);
  each_component("par_S_plus", S_plus.v, line);
  each_component("par_S_minus", S_minus.v, line);

  /* give_bare_mass, then the members of the alternative it names */
  bool give_bare_mass = std::holds_alternative<BareMasses>(masses);
  line("give_bare_mass", give_bare_mass);
  hold_alternative(masses, give_bare_mass);
  std::visit(
      [&line](auto &alternative) { each_input_of_masses(alternative, line); },
      masses);

  line("Newton_tol", Newton_tol);
  line("Newton_maxit", Newton_maxit);
}

/* The lines under [masses], for the writer and the reader. The coefficients
   are not among them: they have a section of their own. */
template <typename Result, typename Line>
void each_mass(Result &result, Line &&line) {
  auto &[coeffs, mp, mm, mp_adm, mm_adm, E] = result;
  (void)coeffs;
  line("bare-mass-plus", mp);
  line("bare-mass-minus", mm);
  line("adm-mass-plus", mp_adm);
  line("adm-mass-minus", mm_adm);
  line("adm-energy", E);
}

/* -------------------------------------------------------------------*/
/* A value as the file has it. A real has the digits that give the number
   back, so two reals with one text are one number. The comparison of the
   inputs compares these texts; 0 and -0 have two. */
std::string text(int value) { return std::to_string(value); }
std::string text(bool value) { return value ? "1" : "0"; }
std::string text(CCTK_REAL value) {
  std::ostringstream o;
  o.imbue(std::locale::classic());
  o << std::setprecision(std::numeric_limits<CCTK_REAL>::max_digits10) << value;
  return o.str();
}

/* The value that a word of the file stands for. False when the whole word
   is not a value of the type. */
bool value_of(const std::string &word, int &value) {
  char *end;
  errno = 0;
  const long v = std::strtol(word.c_str(), &end, 10);
  if (end == word.c_str() || *end != '\0' || errno == ERANGE || v < INT_MIN ||
      v > INT_MAX)
    return false;
  value = (int)v;
  return true;
}
bool value_of(const std::string &word, bool &value) {
  if (word != "0" && word != "1")
    return false;
  value = word == "1";
  return true;
}
float real_of(const char *word, char **end, float) {
  return std::strtof(word, end);
}
double real_of(const char *word, char **end, double) {
  return std::strtod(word, end);
}
long double real_of(const char *word, char **end, long double) {
  return std::strtold(word, end);
}
bool value_of(const std::string &word, CCTK_REAL &value) {
  char *end;
  value = real_of(word.c_str(), &end, CCTK_REAL());
  return end != word.c_str() && *end == '\0';
}

/* What stands for a value of each type in a message */
const char *kind_of(const int &) { return "<integer>"; }
const char *kind_of(const bool &) { return "<0 or 1>"; }
const char *kind_of(const CCTK_REAL &) { return "<number>"; }

/* The words of a line: what its spaces separate */
std::vector<std::string> words_of(const std::string &line) {
  std::istringstream in(line);
  std::vector<std::string> words;
  std::string word;
  while (in >> word)
    words.push_back(word);
  return words;
}

/* An input as the file has it: the name and the value of its line */
struct InputLine {
  std::string name, value;
};

/* The lines under [inputs] for these inputs, in order */
std::vector<InputLine> input_lines(const SolveInputs &inputs) {
  std::vector<InputLine> lines;
  each_input(inputs, [&lines](const std::string &name, const auto &value) {
    lines.push_back({name, text(value)});
  });
  return lines;
}

/* The line "name = value" */
std::string entry(const std::string &name, const std::string &value) {
  std::ostringstream o;
  o << std::left << std::setw(name_width) << name << " = " << value;
  return o.str();
}

/* -------------------------------------------------------------------*/
/* A solution file being read. Each member takes the next line and stops the
   run unless it is the line asked for; the message has the number of the
   line. */
class Reader {
public:
  explicit Reader(const std::string &file) : file(file), in(file) {
    if (!in)
      CCTK_VERROR("Cannot read the solution file %s: %s", file.c_str(),
                  strerror(errno));
  }

  /* This line, exactly */
  void header(const std::string &header) {
    const std::string expected = "the line \"" + header + "\"";
    const std::string line = next(expected);
    if (line != header)
      stop(line, expected);
  }

  /* The line "name = value" */
  template <typename Value> void entry(const std::string &name, Value &value) {
    const std::string expected =
        "the line \"" + name + " = " + kind_of(value) + "\"";
    const std::string line = next(expected);
    const std::vector<std::string> words = words_of(line);
    if (words.size() != 3 || words[0] != name || words[1] != "=" ||
        !value_of(words[2], value))
      stop(line, expected);
  }

  /* One coefficient */
  CCTK_REAL coefficient() {
    const std::string expected = "a line with one coefficient";
    const std::string line = next(expected);
    const std::vector<std::string> words = words_of(line);
    CCTK_REAL value;
    if (words.size() != 1 || !value_of(words[0], value))
      stop(line, expected);
    return value;
  }

  /* No line: the one before was the last */
  void end() {
    std::string line;
    if (std::getline(in, line)) {
      number++;
      stop(line, "its end, after the last coefficient");
    }
  }

private:
  /* The next line, without its end. The run stops when there is none, and
     when the file ends in the middle of it: a file that was cut within its
     last coefficient has a number there, and not the one that was
     written. */
  std::string next(const std::string &expected) {
    std::string line;
    if (!std::getline(in, line))
      CCTK_VERROR("%s ends after line %d, where a TwoPuncturesX solution "
                  "file of format 1 has %s. The file is not whole. %s",
                  file.c_str(), number, expected.c_str(), remedy);
    number++;
    if (in.eof())
      CCTK_VERROR("%s ends in the middle of line %d. The file is not whole. "
                  "%s",
                  file.c_str(), number, remedy);
    return line;
  }

  [[noreturn]] void stop(const std::string &line,
                         const std::string &expected) const {
    /* A file that is no solution file may have a line of any length */
    const std::size_t shown = 60;
    const std::string start =
        line.size() <= shown ? line : line.substr(0, shown) + "...";
    CCTK_VERROR("Line %d of %s is \"%s\", where a TwoPuncturesX solution "
                "file of format 1 has %s. %s",
                number, file.c_str(), start.c_str(), expected.c_str(), remedy);
  }

  /* The name of the file, for the messages */
  const std::string file;
  std::ifstream in;
  /* Of the last line taken, from 1 */
  int number = 0;
};

/* -------------------------------------------------------------------*/
/* Whether the file is there. A name that is there and cannot be read as a
   file stops the run. */
bool solution_file_exists(const std::string &name) {
  struct stat status;
  if (stat(name.c_str(), &status) != 0) {
    if (errno == ENOENT)
      return false;
    CCTK_VERROR("Cannot look for the solution file %s: %s", name.c_str(),
                strerror(errno));
  }
  if (!S_ISREG(status.st_mode))
    CCTK_VERROR("%s is there and is not a file. TwoPuncturesX::solution_file "
                "names the file that keeps the solution of the puncture "
                "equation, not its directory.",
                name.c_str());
  return true;
}

/* One line for each input that differs, with the file's value and the run's.
   Empty when the file was solved for the run's inputs. An input that one of
   the two has and the other has not is a member of an alternative of the
   masses. The two then differ in give_bare_mass, which both have, so the
   list is not empty. */
std::vector<std::string> differing_inputs(const SolveInputs &file,
                                          const SolveInputs &run) {
  /* Wide enough for a real at 17 digits with its sign and exponent */
  const int value_width = 24;

  const std::vector<InputLine> of_run = input_lines(run);
  std::vector<std::string> differing;
  for (const InputLine &f : input_lines(file))
    for (const InputLine &r : of_run)
      if (f.name == r.name && f.value != r.value) {
        std::ostringstream o;
        o << "  " << std::left << std::setw(name_width) << f.name << " file "
          << std::setw(value_width) << f.value << " this run " << r.value;
        differing.push_back(o.str());
      }
  return differing;
}

/* -------------------------------------------------------------------*/
/* The directory of the name, made with those above it when it is not there.
   A name with no directory is in the working directory, which is there. */
void make_directory_of(const std::string &name) {
  const std::filesystem::path file(name);

  /* A name that ends in one of these is the directory itself once that is
     made, and the solution could not be renamed to it after the solve */
  const std::string last = file.filename().string();
  if (last.empty() || last == "." || last == "..")
    CCTK_VERROR("%s names a directory. TwoPuncturesX::solution_file names "
                "the file that keeps the solution of the puncture equation, "
                "not its directory.",
                name.c_str());

  const std::filesystem::path directory = file.parent_path();
  if (directory.empty())
    return;

  /* With the permissions of a directory made in the usual way. Another run
     that makes it at the same time is no error. */
  std::error_code why;
  const bool made = std::filesystem::create_directories(directory, why);
  if (why)
    CCTK_VERROR("Cannot make the directory %s of the solution file %s: %s. "
                "TwoPuncturesX::solution_file names a file that is not "
                "there, so this run solves the puncture equation and then "
                "writes the file, and it makes the directory of the file "
                "before the solve. Name a file in a directory that this run "
                "can make.",
                directory.c_str(), name.c_str(), why.message().c_str());
  if (made)
    CCTK_VINFO("Made the directory %s for the solution file",
               directory.c_str());
}

} // namespace

/* -------------------------------------------------------------------*/
std::optional<SolveResult> read_solution_file(const std::string &name,
                                              const SolveInputs &run) {
  if (!solution_file_exists(name))
    return std::nullopt;

  Reader reader(name);
  /* The inputs the file was solved for, and what the solve gave */
  SolveInputs inputs{};
  SolveResult result{};

  reader.header(first_line);
  reader.header(inputs_line);
  each_input(inputs, [&reader](const std::string &line, auto &value) {
    reader.entry(line, value);
  });
  reader.header(masses_line);
  each_mass(result, [&reader](const std::string &line, auto &value) {
    reader.entry(line, value);
  });
  reader.header(coefficients_line);
  /* n1 * n2 * n3 of them, in the order of Solution::coeffs. They are counted
     by three loops, so no product is made of sizes that the file gives and
     nothing has checked. */
  for (int k = 0; k < inputs.n3; k++)
    for (int j = 0; j < inputs.n2; j++)
      for (int i = 0; i < inputs.n1; i++)
        result.coeffs.push_back(reader.coefficient());
  reader.end();

  /* The file is whole. Its result is the run's only when it was solved for
     the run's inputs; this is the one place a result leaves a file. */
  const std::vector<std::string> differing = differing_inputs(inputs, run);
  if (!differing.empty()) {
    std::string lines;
    for (const std::string &line : differing)
      lines += line + "\n";
    CCTK_VERROR("%s was solved for other inputs:\n%s%s", name.c_str(),
                lines.c_str(), remedy);
  }
  return result;
}

/* -------------------------------------------------------------------*/
PendingSolutionFile::PendingSolutionFile(const std::string &name)
    : name(name), temporary(name + ".tmp.XXXXXX") {
  make_directory_of(name);

  const int fd = mkstemp(temporary.data());
  if (fd < 0)
    CCTK_VERROR("Cannot create a file beside %s: %s. "
                "TwoPuncturesX::solution_file names a file that is not "
                "there, so this run solves the puncture equation and then "
                "writes the file, and it tries the directory before the "
                "solve. Name a file in a directory that this run can write "
                "to.",
                name.c_str(), strerror(errno));

  /* mkstemp makes a file that its owner alone can read. The solution file
     is for every run that can reach it, so it gets the permissions of a
     file made in the usual way. The mask can be read only by setting it. */
  const mode_t mask = umask(0);
  umask(mask);
  if (fchmod(fd, 0666 & ~mask) != 0)
    CCTK_VWARN(CCTK_WARN_ALERT,
               "Cannot set the permissions of %s: %s. The solution file will "
               "be one that its owner alone can read.",
               temporary.c_str(), strerror(errno));
  close(fd);
}

void PendingSolutionFile::write(const SolveInputs &inputs,
                                const SolveResult &result) {
  std::ofstream o(temporary);
  o.imbue(std::locale::classic());

  o << first_line << "\n";
  o << inputs_line << "\n";
  for (const InputLine &line : input_lines(inputs))
    o << entry(line.name, line.value) << "\n";
  o << masses_line << "\n";
  each_mass(result, [&o](const std::string &mass, const auto &value) {
    o << entry(mass, text(value)) << "\n";
  });
  o << coefficients_line << "\n";
  for (const CCTK_REAL coefficient : result.coeffs)
    o << text(coefficient) << "\n";

  o.close();
  if (!o) {
    std::remove(temporary.c_str());
    CCTK_VERROR("Cannot write the solution file %s: writing %s beside it "
                "failed.",
                name.c_str(), temporary.c_str());
  }

  /* The name gets the whole file at once: a run that reads meets the file
     that was there before, or none, or this one */
  if (std::rename(temporary.c_str(), name.c_str()) != 0) {
    const std::string why = strerror(errno);
    std::remove(temporary.c_str());
    CCTK_VERROR("Cannot write the solution file %s: renaming %s to it "
                "failed: %s",
                name.c_str(), temporary.c_str(), why.c_str());
  }
}

} // namespace TwoPuncturesX

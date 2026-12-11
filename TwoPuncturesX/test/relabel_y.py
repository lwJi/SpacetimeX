"""The reference data of the test twopunctures-y are those of the test
twopunctures-psin, relabelled. This script writes them, and checks that the
two directories still belong together.

twopunctures-y.par is the binary of twopunctures-psin.par turned a quarter
turn about z, which takes e_x to e_y, e_y to -e_x and e_z to e_z. Its data at
a point are therefore the data of twopunctures-psin at the point that the
turn carries there, in the turned components. So twopunctures-y/ is written
from twopunctures-psin/ and by no run, one rule for each kind of thing a
reference file holds:

  point, vector       (x, y, z)  <-  (-y, x, z) of twopunctures-psin
  symmetric tensor    xx <- yy,  yy <- xx,  xy <- -xy,
                      xz <- -yz, yz <- xz,  zz <- zz
  scalar              unchanged
  vertex index        (i, j, k)  <-  (n - j, i, k), the vertices of a
                      direction being numbered 0 to n
  line file           the x line <- the y line, its rows in reverse order
                      the y line <- the x line;  the z line <- the z line
  TwoPuncturesX.bbh   the positions, momenta, spins and the angular momentum
                      as vectors, every other line as it is

No digit is computed. A number is copied as text, and its negative is that
text with the sign changed; a zero is left as it is.

The rule for the vertex index takes vertex n - j to lie opposite vertex j,
which holds for the grid of the two tests: it is the same in x and in y and
symmetric about the origin. The coordinates of a row are relabelled as a
point, so they are those of the vertex of twopunctures-psin the row comes
from. The vertices of the grid mirror each other to rounding only, so a run
of twopunctures-y.par agrees with these files to rounding and not in every
digit.

Run with `python3 -I relabel_y.py`. It relabels twopunctures-psin/ and
compares the result with twopunctures-y/ file for file, as whole text; it
prints one line for each file, and exits 0 when all are the same and 1 when
one is not. `python3 -I relabel_y.py --write` writes twopunctures-y/ instead.
After the reference data of twopunctures-psin are made anew, those of
twopunctures-y are written anew with it, and never from a run.
"""

import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
SOURCE = HERE / "twopunctures-psin"
TARGET = HERE / "twopunctures-y"

# The quarter turn about z. The component of a turned vector along an axis is
# the sign times the original's component along the axis beside it: the
# first line says x <- -y. Every rule of the docstring is made from this.
TURN = {"x": (-1, "y"), "y": (+1, "x"), "z": (+1, "z")}

AXES = "xyz"
INDEX_OF_AXIS = {"x": "i", "y": "j", "z": "k"}
AXIS_OF_INDEX = {index: axis for axis, index in INDEX_OF_AXIS.items()}

# The columns of a line file that the turn leaves as they are
LINE_UNCHANGED = {"iteration", "time", "patch", "level", "alp", "puncture_u"}
# The symmetric tensors of a line file: the columns gxx to gzz and kxx to kzz
LINE_TENSORS = {"g", "k"}

# The keys of TwoPuncturesX.bbh that are the three components of a vector,
# without the axis they end in
BBH_VECTORS = {
    "initial-ADM-angular-momentum",
    "initial-bh-position1",
    "initial-bh-position2",
    "initial-bh-momentum1",
    "initial-bh-momentum2",
    "initial-bh-spin1",
    "initial-bh-spin2",
}
# The keys that the turn leaves as they are
BBH_UNCHANGED = {
    "initial-ADM-energy",
    "initial-separation",
    "initial-data-type",
    "initial-data-bibtex-keys",
    "initial-bh-puncture-adm-mass1",
    "initial-bh-puncture-adm-mass2",
    "initial-bh-puncture-bare-mass1",
    "initial-bh-puncture-bare-mass2",
}

LINE_FILE = re.compile(r"(?P<stem>.+\.it\d+)\.(?P<axis>[xyz])\.tsv")
NUMBER = re.compile(r"[-+]?(\d+\.?\d*|\.\d+)([eE][-+]?\d+)?")
BBH_ENTRY = re.compile(r"(?P<head>(?P<key>\S+)\s*=\s*)(?P<value>.*)")


class NoRule(Exception):
    """A reference file holds something the relabelling has no rule for."""


def times(sign, text):
    """The text of sign times the number that text is, with its digits kept."""
    if not NUMBER.fullmatch(text):
        raise NoRule(f"{text!r} is not a number")
    if sign > 0 or float(text) == 0:
        return text
    return text[1:] if text[0] == "-" else "-" + text.lstrip("+")


def turned_component(a, b, tensor):
    """The component ab of a turned symmetric tensor, of which tensor gives
    the original's component of a name: the two indices turn as two vectors."""
    (sign_a, from_a), (sign_b, from_b) = TURN[a], TURN[b]
    return times(sign_a * sign_b, tensor("".join(sorted(from_a + from_b))))


def turned_column(name, row, n):
    """The column of that name of the row that the row of twopunctures-psin
    becomes."""
    if name in LINE_UNCHANGED:
        return row[name]
    if name in AXIS_OF_INDEX:
        sign, source = TURN[AXIS_OF_INDEX[name]]
        index = int(row[INDEX_OF_AXIS[source]])
        return str(index if sign > 0 else n - index)
    if name in AXES:
        sign, source = TURN[name]
        return times(sign, row[source])
    if len(name) == 3 and name[0] in LINE_TENSORS and set(name[1:]) <= set(AXES):
        return turned_component(name[1], name[2], lambda ab: row[name[0] + ab])
    raise NoRule(f"column {name!r}")


def relabel_line_file(text, axis):
    """The text of the line file along axis that the text of a line file of
    twopunctures-psin becomes."""
    lines = text.split("\n")
    if lines[-1] != "" or not lines[0].startswith("# "):
        raise NoRule("a file that is not a header and rows, each ended by a newline")
    names = []
    for position, column in enumerate(lines[0][2:].split("\t"), start=1):
        number, _, name = column.partition(":")
        if number != str(position):
            raise NoRule(f"header column {column!r} at position {position}")
        names.append(name)

    # The line runs over all the vertices of its direction
    n = len(lines) - 3
    rows = []
    for line in lines[1:-1]:
        fields = line.split("\t")
        if len(fields) != len(names):
            raise NoRule(f"a row of {len(fields)} columns under {len(names)} names")
        old = dict(zip(names, fields))
        new = {name: turned_column(name, old, n) for name in names}
        rows.append((tuple(int(new[index]) for index in "kji"), new))
    rows.sort(key=lambda row: row[0])

    # The rows are now those of the line along axis, in its order
    along = [int(new[INDEX_OF_AXIS[axis]]) for _, new in rows]
    across = {
        tuple(new[INDEX_OF_AXIS[a]] for a in AXES if a != axis) for _, new in rows
    }
    if along != list(range(n + 1)) or len(across) != 1:
        raise NoRule(f"rows that are not the vertices 0 to {n} of one {axis} line")

    out = [lines[0]] + ["\t".join(new[name] for name in names) for _, new in rows]
    return "\n".join(out) + "\n"


def relabel_bbh(text):
    """The text of TwoPuncturesX.bbh that the text of that file of
    twopunctures-psin becomes."""
    lines = text.split("\n")
    entries = {}
    for line in lines:
        entry = BBH_ENTRY.fullmatch(line)
        if entry and not line.startswith("#"):
            entries[entry["key"]] = entry["value"]

    out = []
    for line in lines:
        entry = BBH_ENTRY.fullmatch(line)
        if line == "" or line.startswith("#") or line == "[metadata]":
            out.append(line)
        elif entry and entry["key"] in BBH_UNCHANGED:
            out.append(line)
        elif entry and entry["key"][:-1] in BBH_VECTORS and entry["key"][-1] in AXES:
            sign, source = TURN[entry["key"][-1]]
            out.append(entry["head"] + times(sign, entries[entry["key"][:-1] + source]))
        else:
            raise NoRule(f"line {line!r}")
    return "\n".join(out)


def relabelled():
    """The files of twopunctures-y/ as twopunctures-psin/ gives them: the
    text of each by its name."""
    files = {}
    for path in sorted(SOURCE.iterdir()):
        text = path.read_bytes().decode("ascii")
        line_file = LINE_FILE.fullmatch(path.name)
        try:
            if line_file:
                # The line along an axis becomes the line along the axis that
                # the turn takes it to
                axis = next(a for a in AXES if TURN[a][1] == line_file["axis"])
                name = f"{line_file['stem']}.{axis}.tsv"
                files[name] = relabel_line_file(text, axis)
            elif path.name == "TwoPuncturesX.bbh":
                files[path.name] = relabel_bbh(text)
            else:
                raise NoRule("a file of this name")
        except NoRule as no_rule:
            sys.exit(f"relabel_y: no rule for {no_rule}, in {SOURCE.name}/{path.name}")
    return files


def first_difference(want, have):
    """Where two texts first differ, as lines for a person to read."""
    want_lines, have_lines = want.split("\n"), have.split("\n")
    for number, (a, b) in enumerate(zip(want_lines, have_lines), start=1):
        if a != b:
            return [f"line {number}", f"relabelled:  {a}", f"in the file: {b}"]
    return [f"{len(want_lines) - 1} lines relabelled, {len(have_lines) - 1} in the file"]


def check(files):
    """Compares twopunctures-y/ with the files given, name by name and as
    whole text, and returns how many names are not the same in both."""
    present = {path.name for path in TARGET.iterdir()} if TARGET.is_dir() else set()
    failed = 0
    for name in sorted(set(files) | present):
        verdict, why = "ok", []
        if name not in present:
            verdict, why = "MISSING", ["relabel_y.py --write writes it"]
        elif name not in files:
            verdict, why = "EXTRA", [f"no file of {SOURCE.name}/ becomes it"]
        else:
            have = (TARGET / name).read_bytes().decode("ascii", errors="replace")
            if have != files[name]:
                verdict, why = "DIFFERS", first_difference(files[name], have)
        failed += verdict != "ok"
        print(f"  {verdict:7}  {TARGET.name}/{name}")
        for line in why:
            print(f"           {line}")
    return failed


def main(arguments):
    if arguments not in ([], ["--write"]):
        print("usage: python3 -I relabel_y.py [--write]", file=sys.stderr)
        return 2
    files = relabelled()
    if arguments:
        TARGET.mkdir(exist_ok=True)
        for name, text in files.items():
            (TARGET / name).write_bytes(text.encode("ascii"))
        print(f"relabel_y: wrote {len(files)} files of {TARGET.name}/ from {SOURCE.name}/")
        return 0
    failed = check(files)
    if failed:
        print(
            f"relabel_y: FAIL, {TARGET.name}/ is not {SOURCE.name}/, relabelled: "
            f"{failed} of the files above"
        )
        return 1
    print(
        f"relabel_y: the {len(files)} files of {TARGET.name}/ are those of "
        f"{SOURCE.name}/, relabelled"
    )
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

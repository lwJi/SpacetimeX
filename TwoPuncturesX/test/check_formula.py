"""The reference data of the test twopunctures-tilted are the output of a run.
This script holds them to what the answer must be.

twopunctures-tilted.par gives the two punctures by their positions, momenta
and spins in grid coordinates, along a direction that is no axis. Its
curvature has a formula in those coordinates, and its binary is that of
twopunctures-psin.par, turned. So of a directory of that test's output:

  curvature         At every point of the curvature and metric line files,
                    K sqrt(gxx) is the Bowen-York tensor of the two
                    punctures. The thorn writes K = A / psi^2 and the metric
                    psi^4 times the identity (the kernel of ../src/Fill.cc),
                    so K sqrt(gxx) is the A it computed. The formula is
                    written here in grid coordinates from the positions,
                    momenta and spins of twopunctures-tilted.par, and knows
                    of no turn. Each component agrees within 1e-12 of the
                    largest component of the formula at the point.
  metric            At every such point gxx, gyy and gzz are one number and
                    gxy, gxz and gyz are 0.
  angular momentum  That of TwoPuncturesX.bbh is the sum over the two
                    punctures of X x P + S, of the parameter file's numbers,
                    within 1e-12 of its largest component.
  written binary    The positions, momenta, spins and bare masses of
                    TwoPuncturesX.bbh are the numbers of the parameter file,
                    and its separation is the distance of the two positions
                    within 1e-12 of it.
  energy, masses    The energy and the two ADM masses of TwoPuncturesX.bbh
                    are those of twopunctures-psin/TwoPuncturesX.bbh, by the
                    criterion of the testsuite at 1e-9.
  the turn          The two parameter files have the same masses, and the
                    positions about their midpoint, the momenta and the spins
                    of twopunctures-tilted.par are those of
                    twopunctures-psin.par through the shortest turn that
                    takes e_x to the direction d from the minus puncture to
                    the plus puncture, each vector within 1e-12 of its
                    largest component. d has no component zero and a negative
                    x component.

The lapse and puncture_u line files of the directory are not read: the
testsuite alone holds them.

The formula does not hold the solved part of the conformal factor, so it
cannot say that the solve was given the momenta and spins that the fill was.
The last two checks say it. Of where the punctures are and how they move, the
solve sees the half-distance and the momenta and spins in a frame of its own,
which the thorn reaches by the shortest turn (place and shortest_turn in
../src/Placement.cc), and nothing else. A binary that is another binary
through that turn therefore gives the solve the same problem to rounding, and
its energy and ADM masses are the other's. The regularisation that
twopunctures-psin.par sets (TP_epsilon, TP_Tiny) is read in ../src/Fill.cc
and in no other file, so it does not change them. The last check is the one
place the turn is in this script, in a copy of its formula.

The two tolerances were fixed before the test was first run: 1e-12 for what
differs by rounding, 1e-9 for what differs by two solves.

Run with `python3 -I check_formula.py`, which checks twopunctures-tilted/
beside this script, or with `python3 -I check_formula.py <directory>` for
another directory of the test's output, that of a run of the built thorn say.
The parameter files and the metadata file of twopunctures-psin are always
those beside this script. It prints one line for each check, with the largest
difference, what is allowed and where it is, and exits 0 when every check
passes and 1 when one does not. Reference data made anew are checked in only
from a run whose output passes.
"""

import math
import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
PAR = HERE / "twopunctures-tilted.par"
PAR_OF_SOURCE = HERE / "twopunctures-psin.par"
BBH_OF_SOURCE = HERE / "twopunctures-psin" / "TwoPuncturesX.bbh"
DEFAULT_DIRECTORY = HERE / "twopunctures-tilted"

# What differs by rounding, and what differs by two solves
ROUNDING = 1e-12
SOLVES = 1e-9

AXES = "xyz"
COMPONENTS = ["xx", "xy", "xz", "yy", "yz", "zz"]
SIGNS = ["plus", "minus"]

# The entries of a parameter file that this script reads, in lower case: the
# vectors, and the scalars with the default that ../param.ccl gives each
VECTORS = [f"par_{kind}_{sign}" for kind in "xps" for sign in SIGNS]
SCALARS = {"par_m_plus": 1.0, "par_m_minus": 1.0, "tp_epsilon": 0.0, "tp_tiny": 0.0}

PAR_ENTRY = re.compile(
    r"\s*TwoPuncturesX::(?P<name>\w+)\s*(\[(?P<index>\d+)\])?"
    r"\s*=\s*(?P<value>\S+)\s*",
    re.IGNORECASE,
)
BBH_ENTRY = re.compile(r"(?P<key>\S+)\s*=\s*(?P<value>.*)")


class Unreadable(Exception):
    """A file is not there or does not hold what this script reads of it."""


def read_text(path):
    try:
        return path.read_bytes().decode("ascii")
    except OSError as error:
        raise Unreadable(f"{path}: {error.strerror}") from None
    except UnicodeDecodeError:
        raise Unreadable(f"{path}: not a text file") from None


def number(text, where):
    try:
        return float(text)
    except ValueError:
        raise Unreadable(f"{where}: {text!r} is not a number") from None


def read_par(path):
    """The binary of a parameter file: its six vectors and four scalars by
    name, an entry that the file does not set at its default."""
    values = {name: [0.0, 0.0, 0.0] for name in VECTORS}
    values.update(SCALARS)
    for line in read_text(path).split("\n"):
        entry = PAR_ENTRY.fullmatch(line.split("#")[0])
        if not entry or entry["name"].lower() not in values:
            continue
        name, where = entry["name"].lower(), f"{path.name}, {entry['name']}"
        if isinstance(values[name], list):
            if entry["index"] is None or int(entry["index"]) > 2:
                raise Unreadable(f"{where}: not one of its three components")
            values[name][int(entry["index"])] = number(entry["value"], where)
        else:
            values[name] = number(entry["value"], where)
    if values["par_x_plus"] == values["par_x_minus"]:
        raise Unreadable(f"{path.name}: the two positions coincide")
    return values


def read_bbh(path):
    """The entries of a metadata file: the text of each value by its key."""
    entries = {}
    for line in read_text(path).split("\n"):
        entry = BBH_ENTRY.fullmatch(line)
        if entry and not line.startswith("#"):
            entries[entry["key"]] = entry["value"]
    return entries


def bbh_number(entries, key, path):
    if key not in entries:
        raise Unreadable(f"{path}: no entry {key}")
    return number(entries[key], f"{path.name}, {key}")


def read_line_file(path):
    """The rows of a line file: the text of each column by its name."""
    lines = read_text(path).split("\n")
    if not lines[0].startswith("# ") or lines[-1] != "":
        raise Unreadable(f"{path}: not a header and rows, each ended by a newline")
    names = [column.partition(":")[2] for column in lines[0][2:].split("\t")]
    rows = []
    for line in lines[1:-1]:
        fields = line.split("\t")
        if len(fields) != len(names):
            raise Unreadable(
                f"{path}: a row of {len(fields)} columns under {len(names)} names"
            )
        rows.append(dict(zip(names, fields)))
    if not rows:
        raise Unreadable(f"{path}: no rows")
    return rows


def column(row, name, path):
    if name not in row:
        raise Unreadable(f"{path}: no column {name}")
    return number(row[name], f"{path.name}, column {name}")


def dot(a, b):
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def cross(a, b):
    return [
        a[1] * b[2] - a[2] * b[1],
        a[2] * b[0] - a[0] * b[2],
        a[0] * b[1] - a[1] * b[0],
    ]


def largest_of(v):
    """The largest size of a component of v, which must not be all zeros."""
    scale = max(abs(component) for component in v)
    if not scale > 0:
        raise Unreadable("a vector or a tensor that is zero where a scale is taken")
    return scale


def bowen_york(x, punctures):
    """The Bowen-York tensor at the point x of the punctures given, each a
    position X, a momentum P and a spin S, all in one frame: the sum over
    the punctures of

        3 / (2 r^2) (P_i n_j + P_j n_i - (delta_ij - n_i n_j) P.n)
      + 3 / r^3 ((S x n)_i n_j + (S x n)_j n_i)

    where r is the distance of x from X and n the unit vector from X to x
    (Bowen:1980yu and Brandt:1997tf, the keys that TwoPuncturesX.bbh names).
    Returned as its components xx, xy, xz, yy, yz, zz."""
    A = [0.0] * 6
    for X, P, S in punctures:
        rel = [x[i] - X[i] for i in range(3)]
        r = math.sqrt(dot(rel, rel))
        if not r > 0:
            raise Unreadable(f"a point of the output at a puncture, {x}")
        n = [component / r for component in rel]
        Pn = dot(P, n)
        Sxn = cross(S, n)
        for c, (i, j) in enumerate([(0, 0), (0, 1), (0, 2), (1, 1), (1, 2), (2, 2)]):
            delta = 1.0 if i == j else 0.0
            A[c] += (
                1.5 / r**2 * (P[i] * n[j] + P[j] * n[i] - (delta - n[i] * n[j]) * Pn)
            )
            A[c] += 3.0 / r**3 * (Sxn[i] * n[j] + Sxn[j] * n[i])
    return A


def shortest_turn(d):
    """The rotation that takes e_x to the unit vector d along the shortest
    arc, as the thorn makes it: a copy of the formula of shortest_turn in
    ../src/Placement.cc, with its rule that s below the smallest normal
    number counts as on the x axis."""
    d1, d2, d3 = d
    s = d2 * d2 + d3 * d3
    if s < sys.float_info.min:
        e = 1.0 if d1 > 0 else -1.0
        return [[e, 0.0, 0.0], [0.0, e, 0.0], [0.0, 0.0, 1.0]]
    # 1 / (1 + d1); for d1 < 0 from 1 + d1 = s / (1 - d1), where nothing cancels
    w = 1.0 / (1.0 + d1) if d1 >= 0 else (1.0 - d1) / s
    return [
        [d1, -d2, -d3],
        [d2, 1.0 - d2 * d2 * w, -d2 * d3 * w],
        [d3, -d2 * d3 * w, 1.0 - d3 * d3 * w],
    ]


class Largest:
    """Of the differences given, each with what is allowed for it: the one
    that is the largest part of what is allowed, with where it was, and how
    many are not less than what is allowed. A difference that is not a
    number is not less, and is larger than any."""

    def __init__(self):
        self.over_allowed, self.difference, self.where = -1.0, 0.0, ""
        self.count = self.failures = 0

    def add(self, difference, allowed, where):
        self.count += 1
        over_allowed = difference / allowed
        if not over_allowed < 1.0:
            self.failures += 1
        if not math.isnan(self.over_allowed) and not over_allowed <= self.over_allowed:
            self.over_allowed, self.difference = over_allowed, difference
            self.where = where

    def passes(self):
        return self.count > 0 and self.failures == 0


def check_curvature_and_metric(directory, binary):
    """The first two checks, which read the same files point by point."""
    punctures = [
        (binary[f"par_x_{sign}"], binary[f"par_p_{sign}"], binary[f"par_s_{sign}"])
        for sign in SIGNS
    ]
    curvature, points, not_identity = Largest(), 0, []
    for axis in AXES:
        curv_path = directory / f"admbasex-curv.it000000.{axis}.tsv"
        metric_path = directory / f"admbasex-metric.it000000.{axis}.tsv"
        curv_rows, metric_rows = read_line_file(curv_path), read_line_file(metric_path)
        if len(curv_rows) != len(metric_rows):
            raise Unreadable(f"{metric_path}: not the rows of {curv_path.name}")
        for curv, metric in zip(curv_rows, metric_rows):
            # The two rows are of one point
            for name in ["i", "j", "k", "x", "y", "z"]:
                if curv.get(name) is None or curv.get(name) != metric.get(name):
                    raise Unreadable(
                        f"{metric_path}: not the points of {curv_path.name}"
                    )
            point = f"the point i j k = {curv['i']} {curv['j']} {curv['k']}"
            x = [column(curv, a, curv_path) for a in AXES]
            g = {ab: column(metric, "g" + ab, metric_path) for ab in COMPONENTS}
            if not g["xx"] > 0:
                raise Unreadable(f"{metric_path}: gxx is not positive at {point}")
            points += 1

            diagonal = g["xx"] == g["yy"] == g["zz"]
            if not (diagonal and g["xy"] == g["xz"] == g["yz"] == 0):
                not_identity.append(f"{point} of {metric_path.name}")

            formula = bowen_york(x, punctures)
            scale = largest_of(formula)
            for ab, component in zip(COMPONENTS, formula):
                A = column(curv, "k" + ab, curv_path) * math.sqrt(g["xx"])
                curvature.add(
                    abs(A - component) / scale,
                    ROUNDING,
                    f"k{ab} at {point} of {curv_path.name}",
                )

    over = curvature.failures
    yield (
        curvature.passes(),
        f"curvature: K sqrt(gxx) is the Bowen-York tensor in grid coordinates at "
        f"{points} points; largest difference {curvature.difference:.1e} of the "
        f"largest component (allowed {ROUNDING:.0e}), {curvature.where}"
        + (f"; components over what is allowed: {over}" if over else ""),
    )
    yield (
        not not_identity,
        f"metric: gxx = gyy = gzz and gxy = gxz = gyz = 0 at "
        f"{points - len(not_identity)} of {points} points"
        + (f"; not at {not_identity[0]}" if not_identity else ""),
    )


def check_metadata(directory, binary):
    """The three checks of TwoPuncturesX.bbh."""
    path = directory / "TwoPuncturesX.bbh"
    bbh = read_bbh(path)

    J = [0.0, 0.0, 0.0]
    for sign in SIGNS:
        L = cross(binary[f"par_x_{sign}"], binary[f"par_p_{sign}"])
        J = [J[i] + L[i] + binary[f"par_s_{sign}"][i] for i in range(3)]
    angular = Largest()
    for i, axis in enumerate(AXES):
        have = bbh_number(bbh, f"initial-ADM-angular-momentum{axis}", path)
        angular.add(abs(have - J[i]) / largest_of(J), ROUNDING, f"its {axis} component")
    yield (
        angular.passes(),
        f"angular momentum: that of {path.name} is the sum of X x P + S; largest "
        f"difference {angular.difference:.1e} of the largest component (allowed "
        f"{ROUNDING:.0e}), {angular.where}",
    )

    # The numbers that the thorn writes as they were typed, by the key of each
    typed = {}
    for puncture, sign in enumerate(SIGNS, start=1):
        for kind, word in [("x", "position"), ("p", "momentum"), ("s", "spin")]:
            vector = binary[f"par_{kind}_{sign}"]
            for i, axis in enumerate(AXES):
                typed[f"initial-bh-{word}{puncture}{axis}"] = vector[i]
        typed[f"initial-bh-puncture-bare-mass{puncture}"] = binary[f"par_m_{sign}"]
    not_typed = [key for key in typed if bbh_number(bbh, key, path) != typed[key]]
    sep = [binary["par_x_plus"][i] - binary["par_x_minus"][i] for i in range(3)]
    distance = math.sqrt(dot(sep, sep))
    separation = abs(bbh_number(bbh, "initial-separation", path) - distance) / distance
    yield (
        not not_typed and separation < ROUNDING,
        f"written binary: {len(typed) - len(not_typed)} of the {len(typed)} positions, "
        f"momenta, spins and bare masses of {path.name} are the numbers of {PAR.name}"
        + (f", not {not_typed[0]}" if not_typed else "")
        + f"; its separation differs from the distance of the positions by "
        f"{separation:.1e} of it (allowed {ROUNDING:.0e})",
    )

    source = read_bbh(BBH_OF_SOURCE)
    solve = Largest()
    for key in [
        "initial-ADM-energy",
        "initial-bh-puncture-adm-mass1",
        "initial-bh-puncture-adm-mass2",
    ]:
        have, want = bbh_number(bbh, key, path), bbh_number(source, key, BBH_OF_SOURCE)
        # The criterion of the testsuite: absolute, and relative above 1
        solve.add(abs(have - want), SOLVES * max(1.0, abs(have), abs(want)), key)
    yield (
        solve.passes(),
        f"energy, masses: the energy and the ADM masses of {path.name} are those of "
        f"{BBH_OF_SOURCE.parent.name}/{BBH_OF_SOURCE.name}; largest difference "
        f"{solve.difference:.1e} (allowed {SOLVES:.0e}), {solve.where}",
    )


def check_turn(binary):
    """The last check, which reads the two parameter files and no output."""
    source = read_par(PAR_OF_SOURCE)
    same_masses = all(
        binary[f"par_m_{sign}"] == source[f"par_m_{sign}"] for sign in SIGNS
    )

    def about_midpoint(b, sign):
        mid = [0.5 * (b["par_x_plus"][i] + b["par_x_minus"][i]) for i in range(3)]
        return [b[f"par_x_{sign}"][i] - mid[i] for i in range(3)]

    sep = [binary["par_x_plus"][i] - binary["par_x_minus"][i] for i in range(3)]
    distance = math.sqrt(dot(sep, sep))
    d = [component / distance for component in sep]
    R = shortest_turn(d)

    turn = Largest()
    for sign in SIGNS:
        vectors = [
            (
                f"par_X_{sign} about the midpoint",
                about_midpoint(binary, sign),
                about_midpoint(source, sign),
            ),
            (f"par_P_{sign}", binary[f"par_p_{sign}"], source[f"par_p_{sign}"]),
            (f"par_S_{sign}", binary[f"par_s_{sign}"], source[f"par_s_{sign}"]),
        ]
        for name, have, of_source in vectors:
            want = [dot(R[i], of_source) for i in range(3)]
            for i, axis in enumerate(AXES):
                turn.add(
                    abs(have[i] - want[i]) / largest_of(want),
                    ROUNDING,
                    f"the {axis} component of {name}",
                )
    off_the_axes = d[0] < 0 and d[1] != 0 and d[2] != 0
    yield (
        same_masses and turn.passes() and off_the_axes,
        f"the turn: the binary of {PAR.name} is that of {PAR_OF_SOURCE.name} through "
        f"the shortest turn onto d = ({d[0]:.6f}, {d[1]:.6f}, {d[2]:.6f}); largest "
        f"difference {turn.difference:.1e} of the largest component of a vector "
        f"(allowed {ROUNDING:.0e}), {turn.where}"
        + ("" if same_masses else "; the masses differ")
        + ("" if off_the_axes else "; d has a component zero or its x not negative"),
    )


def main(arguments):
    if len(arguments) > 1 or (arguments and arguments[0].startswith("-")):
        print("usage: python3 -I check_formula.py [directory]", file=sys.stderr)
        return 2
    directory = Path(arguments[0]).resolve() if arguments else DEFAULT_DIRECTORY
    shown = f"{directory.name}/" if directory == DEFAULT_DIRECTORY else str(directory)

    failed = checks = 0
    try:
        binary = read_par(PAR)
        if binary["tp_epsilon"] != 0 or binary["tp_tiny"] != 0:
            raise Unreadable(
                f"{PAR.name}: TP_epsilon or TP_Tiny is set, and the formula has "
                f"no regularisation"
            )
        for check in (
            check_curvature_and_metric(directory, binary),
            check_metadata(directory, binary),
            check_turn(binary),
        ):
            for passed, line in check:
                checks += 1
                failed += not passed
                print(f"  {'ok' if passed else 'FAIL':4}  {line}")
    except Unreadable as unreadable:
        print(f"check_formula: FAIL, {unreadable}")
        return 1
    if failed:
        print(f"check_formula: FAIL on {shown}: {failed} of the {checks} checks above")
        return 1
    print(f"check_formula: {shown} passes the {checks} checks against {PAR.name}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

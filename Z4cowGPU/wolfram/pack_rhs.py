"""Specialize the scalar RHS for the derivative rows in src/rhs_packed.hxx."""
from pathlib import Path
import re
import textwrap

here = Path(__file__).resolve().parent
source = (here / "Z4cowGPU_set_rhs_GF3D5.hxx").read_text()
prefix, _, body = source.partition("const CCTK_REAL ceta = ")
ptr = dict(re.findall(r"const auto (\w+) = (gf_\w+(?:\[\d+\])?);", prefix))
eq = {}
for stmt in ("ceta = " + body.split("});")[0]).split(";"):
    if not stmt.strip():
        continue
    lhs, rhs = " ".join(stmt.split()).split(" = ")
    name = lhs.removeprefix("const auto ").removesuffix("[ijk]")
    eq[name] = re.sub(r"(p_\w+)\[ijk\]", lambda m: ptr[m[1]] + "[ijk]", rhs)

V = "123"
M = ("11", "12", "13", "22", "23", "33")


def sym(i, j):
    return min(i, j) + max(i, j)


def trace(x, y):
    return " + ".join(("" if a[0] == a[1] else "2*") + x + a + "*" + y + a
                      for a in M)


fields = [
    ("W", [""], "w", 10), ("gamt", M, "g", 5),
    ("exKh", [""], "kh", 4), ("exAt", M, "at", 1),
    ("trGt", V, "gt", 4), ("Theta", [""], "theta", 4),
    ("alpha", [""], "lapse", 10), ("beta", V, "shift", 6),
]
for var, components, base, width in fields:
    for n, a in enumerate(components):
        def row(r):
            return f"deriv[(Pack::{base} + {n * width + r}) * Pack::pitch]"

        if width == 1:
            eq["advKO" + a] = row(0)
            continue
        eq["ko" + var + a] = row(width - 1)
        for r, i in enumerate(V):
            eq["d" + var + i + a] = row(r)
        if width == 10:
            for r, ij in enumerate(M):
                eq["dd" + var + ij + a] = row(3 + r)
        if width == 5:
            eq["lap" + a] = row(3)
        if width == 6:
            eq["lapBeta" + a] = row(3)
            eq["dDivBeta" + a] = row(4)

# Consume all the metric derivatives before starting on the shift.
# Add the W-dependent part of (9) as soon as the scalar bundle arrives.
for a in M:
    off = a[0] != a[1]
    original = eq["Rt" + a]
    geometric, hess = re.split(r" - (?:0.5\*)?invgamt11\*ddgamt11" + a, original)
    _, tail = hess.split("ddgamt33" + a + " + ")
    # Sum over one leading index at a time instead of keeping all 27
    # GtDDU and all 18 GtDDD in registers until the last component.
    terms = geometric.removeprefix("0.5*(").split(" + ")
    for k in "0123":
        group = [t for t in terms if ("GtDDD" if k == "0" else "GtDDU" + k) in t]
        if off and k == "0":
            group = ["0.5*(" + " + ".join(group) + ")"]
        elif off:
            assert all(t.startswith(("2*", "4*")) for t in group)
            group = [t[2:] if t.startswith("2*") else "2*" + t[2:] for t in group]
        if k != "0":
            group.insert(0, f"geom{int(k)-1}{a}")
        eq[f"geom{k}{a}"] = " + ".join(group)
    eq["geom" + a] = f"geom3{a} - 0.5*lap{a}"
    eq["baseR" + a] = f"geom{a} + RtW{a}"
    eq["R" + a] = f"baseR{a} + " + ("0.5*(" if off else "") + tail
    adv, rest = eq["dtgamt" + a].split(" - 2*alpha")
    eq["advG" + a] = adv + f" + eps*kogamt{a}"
    eq["dtgamt" + a] = f"advG{a} - 2*alpha" + rest

# Contract the conformal change of connection with d(alpha) directly.
# invgamt in the generated equations is the adjugate, so g*invg = det*I.
eq["detg"] = "gamt11*invgamt11 + gamt12*invgamt12 + gamt13*invgamt13"
for i in V:
    eq["upW" + i] = " + ".join(f"invgamt{sym(i,k)}*dlnW{k}" for k in V)
eq["dWalpha"] = " + ".join(f"upW{k}*dalpha{k}" for k in V)
for a in M:
    i, j = a
    eq["tDtDa" + a] = (
        f"ddalpha{a} - " + " - ".join(f"Gt{k}{a}*dalpha{k}" for k in V))
    eq["DDalpha" + a] = (
        f"tDtDa{a} + detg*(dlnW{i}*dalpha{j} + dlnW{j}*dalpha{i}) - gamt{a}*dWalpha")

# Factor (4) as in wl/Z4c_rhs.wl, before expansion into components.
# The two A*A products share A_i^j, and the trace is common to all ij.
for i in V:
    for j in V:
        eq["Amix" + i + j] = " + ".join(
            f"exAt{sym(i,k)}*invgamt{sym(k,j)}" for k in V)
eq["trDDalpha"] = "Power(W,2)*(" + trace("DDalpha", "invgamt") + ")"
eq["trR"] = "Power(W,2)*(" + trace("R", "invgamt") + ")"
eq["traceSrc"] = "0.3333333333333333*(alpha*(trR - 8*cpi*trSs) - trDDalpha)"
eq["scaleA"] = "alpha*(exKh + 2*Theta) - 0.6666666666666666*(dbeta11 + dbeta22 + dbeta33)"
for a in M:
    i, j = a
    eq["exAtUU" + a] = " + ".join(f"invgamt{sym(i,k)}*Amix{k}{j}" for k in V)
    eq["Asq" + a] = " + ".join(f"Amix{i}{k}*exAt{sym(j,k)}" for k in V)
    lie = " + ".join(f"exAt{sym(i,k)}*dbeta{j}{k} + exAt{sym(j,k)}*dbeta{i}{k}"
                     for k in V)
    eq["LieA" + a] = f"scaleA*exAt{a} + {lie}"
    eq["baseA" + a] = f"LieA{a} - 2*alpha*Asq{a}"
    eq["lapseA" + a] = f"baseA{a} - Power(W,2)*DDalpha{a}"
    eq["srcA" + a] = (
        f"lapseA{a} + Power(W,2)*alpha*(R{a} - 8*cpi*Ss{a}) - gamt{a}*traceSrc")
    eq["dtexAt" + a] = f"srcA{a} + advKO{a}"

eq["dotA"] = trace("exAtUU", "exAt")
for out, scale in (("dtexKh", ""), ("dtTheta", "3*")):
    start, rest = eq[out].split("exAtUU11*exAt11")
    _, end = rest.split("exAtUU33*exAt33")
    assert start.endswith(scale)
    eq[out] = start + "dotA" + end

# The trace has already been taken for the trace-free source of A.
_, rest = eq["dtexKh"].split("DDalpha33*invgam33")
eq["dtexKh"] = "-trDDalpha" + rest

# Fold the shift Laplacians into (5) before preparing the scalar
# bundle. Only the three derivatives of div(beta) need to survive.
for k in V:
    eq["GtA" + k] = trace("exAtUU", "Gt" + k)
    eq["LieG" + k] = (
        f"0.6666666666666666*trGtd{k}*(dbeta11 + dbeta22 + dbeta33)"
        f" + 2*alpha*ckappa1*(trGtd{k} - trGt{k}) - "
        + " - ".join(f"trGtd{j}*dbeta{j}{k}" for j in V) + f" + lapBeta{k}")
    eq["daW" + k] = f"dalpha{k} + 3*alpha*dlnW{k}"
    eq["srcG" + k] = (f"LieG{k} + 2*(alpha*GtA{k} - "
                      + " - ".join(f"exAtUU{sym(k,j)}*daW{j}" for j in V) + ")")
    eq["advGt" + k] = f"srcG{k} + " + " + ".join(f"beta{j}*dtrGt{j}{k}" for j in V)
    eq["gradG" + k] = (
        f"0.3333333333333333*(dDivBeta{k} - 2*alpha*(2*dexKh{k} + dTheta{k} + 24*cpi*Sm{k}))")
    eq["dttrGt" + k] = f"advGt{k} + " + " + ".join(
        f"invgamt{sym(k,j)}*gradG{j}" for j in V)

for name in ["rho", "trSs", *("Ss" + a for a in M), *("Sm" + k for k in V)]:
    eq[name] = f"vacuum ? CCTK_REAL(0) : ({eq[name]})"

lines = ["// Generated by pack_rhs.py from Z4cowGPU_set_rhs_GF3D5.hxx."]
seen = set()
prepared = []


def emit(name):
    if name in seen:
        return
    seen.add(name)
    rhs = eq[name]
    if name in ptr:
        lhs = "if (store) " + ptr[name] + "[ijk]"
        if not name.startswith(("dtexAt", "dtgamt")):
            rhs = f"({rhs}) + eps*ko{name[2:]}"
    else:
        lhs = "const auto " + name
    for dep in re.findall(r"\b[A-Za-z]\w*", rhs):
        if dep in eq:
            emit(dep)
    row = re.fullmatch(r"deriv\[\(Pack::(\w+) \+ (\d+)\) \* Pack::pitch\]", rhs)
    if row:
        group = {"gt": "kh", "theta": "kh"}.get(row[1], row[1])
        if group not in prepared:
            lines.append(f"Pack::prepare<Pack::{group}>(deriv);")
            prepared.append(group)
        # The tiled producer reuses a row only after its last read.
        if group != prepared[-1]:
            assert group == "shift" and int(row[2]) % 6 == 4 and "at" not in prepared
    assert "ijk5" not in rhs
    lines.append(textwrap.fill(f"{lhs} = {rhs};", width=90, subsequent_indent="    ",
                               break_long_words=False, break_on_hyphens=False))


for prefix, indices in [
    ("advG", M), ("trGtd", V), ("geom0", M), ("geom1", M), ("geom2", M),
    ("geom", M), ("dtgamt", M), ("LieG", V), ("dtbeta", V),
    ("baseA", M), ("dotA", [""]),
    ("dtW", [""]), ("baseR", M), ("dtalpha", [""]), ("srcG", V),
    ("DDalpha", M), ("trDDalpha", [""]), ("lapseA", M),
    ("advGt", V), ("R", M), ("srcA", M), ("dtexKh", [""]), ("dtTheta", [""]),
    ("dttrGt", V), ("dtexAt", M),
]:
    lines.append("")
    for idx in indices:
        emit(prefix + idx)
assert len(seen.intersection(ptr)) == 22
assert prepared == ["g", "shift", "w", "lapse", "kh", "at"]
(here / "Z4cowGPU_rhs_packed.hxx").write_text("\n".join(lines) + "\n")

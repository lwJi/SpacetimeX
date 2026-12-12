(* ::Package:: *)

(* Z4cowGPU_set_constraint.wl *)

(* (c) Liwei Ji, 02/2025 *)

(******************)
(* Configurations *)
(******************)

Needs["xAct`xCoba`", FileNameJoin[{Environment["GENERATO"], "src/Generato.wl"}]]

SetVerbose[False];

SetPrintDate[False];

SetGridPointIndex["[[ijk]]"];

(*SetLetterIndices[True];*)

SetTempVariableType["auto"];

(* a rational coefficient is a factor, 0.3333333333333333*x for x/3: the two RHS scripts and the constraint script set it alike *)
SetRealCoefficients[True];

DefManifold[M3, 3, IndexRange[a, z]];

DefChart[cart, M3, {1, 2, 3}, {X[], Y[], Z[]}, ChartColor -> Blue];


(**********************************)
(* Define Variables and Equations *)
(**********************************)

<<wl/Z4c_vars.wl

EvolVarlist = GridTensors[EvolVars];

TmunuVarlist = GridTensors[TmunuVars];

ConstraintVarlist = GridTensors[ConstraintVars];

(* derivatives computed inline are locals *)
dEvolVarlist = TempTensors[dEvolVars];

ddEvolVarlist = TempTensors[ddEvolVars];

ReciprocalVarlist = TempTensors[ReciprocalVars];

IntermediateVarlist = TempTensors[IntermediateVars];

DDVarlist = TempTensors[DDVars];

RVarlist = TempTensors[RVars];

MatterVarlist = TempTensors[MatterVars];

dAtUUVarlist = TempTensors[dAtUUVars];

<<wl/Z4c_rhs.wl

Module[{Mat, invMat},
  Mat =
    Table[gamt[{ii, -cart}, {jj, -cart}] // ToValues, {ii, 1, 3}, {jj, 1, 3}];
  invMat = Inverse[Mat] /. {1 / Det[Mat] -> 1}; (* det(gamt) = 1 enforced *)
  (* SetEQNDelayed[detinvgamt[], 1 / Det[Mat] // Simplify]; *)
  SetEQNDelayed[invgamt[i_, j_], invMat[[i[[1]], j[[1]]]] // Simplify]
];


(******************)
(* Print to Files *)
(******************)

Generate["CarpetXGPU", "Z4cowGPU_set_constraint.hxx", {
  (* Initialize grid function names *)
  Load[Drop[ConstraintVarlist, {-2}], "Out"],
  Load[Drop[TmunuVarlist, 1], "In"],
  Load[Delete[EvolVarlist, {{1}, {-3}}], "In"],
  "",

  (* Loops *)
  "noinline([&]() __attribute__((__flatten__, __hot__)) {",
  "grid.loop_int_device<0, 0, 0>(",
  "  grid.nghostzones, [=] ARITH_DEVICE(const PointDesc &p) ARITH_INLINE {",
  "const int ijk = layout2.linear(p.i, p.j, p.k);",
  "",

  "if (ismasked(alpha[ijk], p.X)) {",
  Store[ConstraintVarlist, "Out", SuffixName -> "masked"],
  "return;",
  "}",
  "",

  Load[Drop[dEvolVarlist, -2], "Derivs"],
  Load[Drop[ddEvolVarlist, -2], "Derivs"],
  "",

  Store[ReciprocalVarlist, "Temp"],
  Store[Drop[Drop[IntermediateVarlist, {4}], {-4, -2}], "Temp"],
  Store[Drop[DDVarlist, -1], "Temp"],
  Store[RVarlist, "Temp"],
  Store[Drop[MatterVarlist, -2], "Temp"],
  Store[dAtUUVarlist, "Temp"],
  "",

  Store[ConstraintVarlist, "Out"],
  "",

  "});",
  "});"
}];

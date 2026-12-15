(* ::Package:: *)

(* Z4cowGPU_set_constraint_GF3D5.wl *)

(* (c) Liwei Ji, 02/2025 *)

(******************)
(* Configurations *)
(******************)

Needs["xAct`xCoba`", FileNameJoin[{Environment["GENERATO"], "src/Generato.wl"}]]

SetVerbose[False];

SetPrintDate[False];

SetGridPointIndex["[[ijk]]"];

SetTilePointIndex["[[ijk5]]"];

(*SetLetterIndices[True];*)

SetTempVariableType["auto"];

(* a rational coefficient is a factor, 0.3333333333333333*x for x/3: the two RHS scripts and the two constraint scripts set it alike *)
SetRealCoefficients[True];

DefManifold[M3, 3, IndexRange[a, z]];

DefChart[cart, M3, {1, 2, 3}, {X[], Y[], Z[]}, ChartColor -> Blue];


(**********************************)
(* Define Variables and Equations *)
(**********************************)

<<wl/Z4c_vars.wl

EvolVarlist = GridValues[EvolVars];

TmunuVarlist = GridValues[TmunuVars];

ConstraintVarlist = GridTensors[ConstraintVars];

(* derivatives are read from tiles *)
dEvolVarlist = TileValues[dEvolVars];

ddEvolVarlist = TileValues[ddEvolVars];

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

Generate["CarpetXGPU", "Z4cowGPU_set_constraint_GF3D5.hxx", {
  (* Initialize grid function names *)
  Load[Drop[ConstraintVarlist, {-2}], "Out"],
  Load[TmunuVarlist, "Pointer"],
  Load[EvolVarlist, "Pointer"],
  "",
  Load[Drop[dEvolVarlist, -2], "Pointer"],
  Load[Drop[ddEvolVarlist, -2], "Pointer"],
  "",

  (* Loops *)
  "noinline([&]() __attribute__((__flatten__, __hot__)) {",
  "grid.loop_int_device<0, 0, 0>(",
  "  grid.nghostzones, [=] ARITH_DEVICE(const PointDesc &p) ARITH_INLINE {",
  "const int ijk = layout2.linear(p.i, p.j, p.k);",
  "const int ijk5 = layout5.linear(p.i, p.j, p.k);",
  "",

  "if (ismasked(p_alpha[ijk], p.X)) {",
  Store[ConstraintVarlist, "Out", SuffixName -> "masked"],
  "return;",
  "}",
  "",

  Store[ReciprocalVarlist, "Temp"],
  Store[IntermediateVarlist, "Temp"],
  Store[DDVarlist, "Temp"],
  Store[RVarlist, "Temp"],
  Store[Drop[MatterVarlist, -2], "Temp"],
  Store[dAtUUVarlist, "Temp"],
  "",

  Store[ConstraintVarlist, "Out"],
  "",

  "});",
  "});"
}];

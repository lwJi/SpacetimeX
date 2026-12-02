(* ::Package:: *)

(* Z4cowGPU_initial2.wl *)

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

DefManifold[M3, 3, IndexRange[a, z]];

DefChart[cart, M3, {1, 2, 3}, {X[], Y[], Z[]}, ChartColor -> Blue];


(**********************************)
(* Define Variables and Equations *)
(**********************************)

<<wl/ADM_vars.wl

<<wl/Z4c_vars.wl

EvolVarlist = GridTensors[EvolVars];

(* derivatives computed inline are locals *)
dEvolVarlist = TempTensors[dEvolVars];

IntermediateVarlist = TempTensors[IntermediateVars];

<<wl/Z4c_rhs.wl

<<wl/Z4cInADM_vars.wl

<<wl/Z4cInADM_rhs.wl

Module[{Mat, invMat},
  Mat =
    Table[gamt[{ii, -cart}, {jj, -cart}] // ToValues, {ii, 1, 3}, {jj, 1, 3}];
  invMat = Inverse[Mat] /. {1 / Det[Mat] -> 1}; (* det(gamt) = 1 enforced *)
  (*SetEQNDelayed[invdetgamt[], 1 / Det[Mat] // Simplify];*)
  SetEQNDelayed[invgamt[i_, j_], invMat[[i[[1]], j[[1]]]] // Simplify]
];


(******************)
(* Print to Files *)
(******************)

Generate["CarpetXGPU", "Z4cowGPU_initial2.hxx", {
  (* Initialize grid function names *)
  Load[Take[EvolVarlist, {5}], "Out"],
  Load[Take[EvolVarlist, {2}], "In"],
  "",

  (* Loops *)
  "noinline([&]() __attribute__((__flatten__, __hot__)) {",
  "grid.loop_int_device<0, 0, 0>(",
  "  grid.nghostzones, [=] ARITH_DEVICE(const PointDesc &p) ARITH_INLINE {",
  "const int ijk = layout2.linear(p.i, p.j, p.k);",
  "",

  (* dgamt *)
  Load[Take[dEvolVarlist, {2}], "Derivs"],
  "",

  (* invgamt, GtDDD *)
  Store[Extract[IntermediateVarlist, {{2}, {5}}], "Temp"],
  "",

  (* trGt *)
  Store[Take[EvolVarlist, {5}], "Out"],
  "",

  "});",
  "});"
}];

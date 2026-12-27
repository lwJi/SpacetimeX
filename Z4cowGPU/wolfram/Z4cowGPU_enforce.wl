(* ::Package:: *)

(* Z4cowGPU_enforce.wl *)

(* (c) Liwei Ji, 07/2024 *)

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

<<wl/Z4c_vars.wl

EvolVarlist = GridTensors[EvolVars];

IntermediateVarlist = TempTensors[IntermediateVars];

<<wl/Enforce_vars.wl

EnforceVarlist = TempTensors[EnforceVars];

<<wl/Enforce_rhs.wl

<<wl/Enforce_program.wl


(******************)
(* Print to Files *)
(******************)

Generate["CarpetXGPU", "Z4cowGPU_enforce.hxx", {
  (* Initialize grid function names *)
  Load[Extract[EvolVarlist, {{2}, {4}, {-2}}], "Out"],
  "",

  (* Loops *)
  "noinline([&]() __attribute__((__flatten__, __hot__)) {",
  "grid.loop_all_device<0, 0, 0>(",
  "  grid.nghostzones, [=] ARITH_DEVICE(const PointDesc &p) ARITH_INLINE {",
  "const int ijk = layout2.linear(p.i, p.j, p.k);",
  "",

  EnforceProgram,

  "});",
  "});"
}];

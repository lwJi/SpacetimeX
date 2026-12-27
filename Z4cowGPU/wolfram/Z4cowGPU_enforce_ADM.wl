(* ::Package:: *)

(* Z4cowGPU_enforce_ADM.wl *)

(* (c) Liwei Ji, 12/2026 *)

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

<<wl/ADM_vars.wl

ADMVarlist = GridTensors[ADMVars];

<<wl/ADM_rhs.wl


(******************)
(* Print to Files *)
(******************)

(*
    One loop over all points: the enforcement, and then the ADM variables.
    An ADM statement reads W, gamt, exAt and alpha at the point after the
    enforcement has stored them there, so the ADM variables are those of
    the enforced state.
*)

Generate["CarpetXGPU", "Z4cowGPU_enforce_ADM.hxx", {
  (* Initialize grid function names *)
  (* gamt, exAt, alpha: enforced, then read *)
  Load[Extract[EvolVarlist, {{2}, {4}, {-2}}], "Out"],
  (* exKh, beta *)
  Load[Extract[EvolVarlist, {{3}, {-1}}], "In"],
  Load[ADMVarlist, "Out"],
  "",

  (* Loops *)
  "noinline([&]() __attribute__((__flatten__, __hot__)) {",
  "grid.loop_all_device<0, 0, 0>(",
  "  grid.nghostzones, [=] ARITH_DEVICE(const PointDesc &p) ARITH_INLINE {",
  "const int ijk = layout2.linear(p.i, p.j, p.k);",
  "",

  EnforceProgram,
  "",

  Store[ADMVarlist, "Out"],
  "",

  "});",
  "});"
}];

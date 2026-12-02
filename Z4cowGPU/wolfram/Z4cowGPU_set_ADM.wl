(* ::Package:: *)

(* Z4cowGPU_set_rhs.wl *)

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

<<wl/Z4c_vars.wl

EvolVarlist = GridTensors[EvolVars];

<<wl/ADM_vars.wl

ADMVarlist = GridTensors[ADMVars];

<<wl/ADM_rhs.wl


(******************)
(* Print to Files *)
(******************)

Generate["CarpetXGPU", "Z4cowGPU_set_ADM.hxx", {
  (* Initialize grid function names *)
  Load[ADMVarlist, "Out"],
  Load[Delete[EvolVarlist, {{1}, {5}, {-3}}], "In"],
  "",

  (* Loops *)
  "noinline([&]() __attribute__((__flatten__, __hot__)) {",
  "grid.loop_all_device<0, 0, 0>(",
  "  grid.nghostzones, [=] ARITH_DEVICE(const PointDesc &p) ARITH_INLINE {",
  "const int ijk = layout2.linear(p.i, p.j, p.k);",
  "",

  Store[ADMVarlist, "Out"],
  "",

  "});",
  "});"
}];

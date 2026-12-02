(* ::Package:: *)

(* Z4cowGPU_initial1.wl *)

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

ADMVarlist = GridTensors[ADMVars];

<<wl/Z4c_vars.wl

EvolVarlist = GridTensors[EvolVars];

<<wl/Z4cInADM_vars.wl

Z4cInADMTempVarlist = TempTensors[Z4cInADMTempVars];

<<wl/Z4cInADM_rhs.wl

Module[{Mat, invMat},
  Mat =
    Table[ADMgam[{ii, -cart}, {jj, -cart}] // ToValues, {ii, 1, 3}, {jj, 1, 3}];
  invMat = Inverse[Mat] /. {1 / Det[Mat] -> invdetgamma};
  SetEQNDelayed[invdetgamma[], 1 / Det[Mat] // Simplify];
  SetEQNDelayed[invgamma[i_, j_], invMat[[i[[1]], j[[1]]]] // Simplify]
];


(******************)
(* Print to Files *)
(******************)

Generate["CarpetXGPU", "Z4cowGPU_initial1.hxx", {
  (* Initialize grid function names *)
  Load[Delete[EvolVarlist, {{1}, {5}, {-3}}], "Out"],
  Load[ADMVarlist, "In"],
  "",

  (* Loops *)
  "noinline([&]() __attribute__((__flatten__, __hot__)) {",
  "grid.loop_int_device<0, 0, 0>(",
  "  grid.nghostzones, [=] ARITH_DEVICE(const PointDesc &p) ARITH_INLINE {",
  "const int ijk = layout2.linear(p.i, p.j, p.k);",
  "",

  (* invdetgamma, invgamma, trexK, tempTheta *)
  Store[Drop[Z4cInADMTempVarlist, -1], "Temp"],

  "const auto tempW = cbrt(sqrt(invdetgamma));",
  "",

  (* W, gamt, exKh, exAt, Theta, alpha, beta *)
  Store[Drop[EvolVarlist, {5}], "Out"],
  "",

  "});",
  "});"
}];

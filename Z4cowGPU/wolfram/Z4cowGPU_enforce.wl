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

Module[{Mat},
  Mat = Table[gamtold[{ii, -cart}, {jj, -cart}] // ToValues,
              {ii, 1, 3}, {jj, 1, 3}];
  SetEQNDelayed[invdetgamtold[], 1 / Det[Mat] // Simplify];
];

Module[{Mat, invMat},
  Mat =
    Table[gamt[{ii, -cart}, {jj, -cart}] // ToValues, {ii, 1, 3}, {jj, 1, 3}];
  invMat = Inverse[Mat] /. {1 / Det[Mat] -> 1}; (* det(gamt) = 1 enforced *)
  (* SetEQNDelayed[invdetgamt[], 1 / Det[Mat] // Simplify]; *)
  SetEQNDelayed[invgamt[i_, j_], invMat[[i[[1]], j[[1]]]] // Simplify]
];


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

  (* Wold, gamtold, exAtold, alphaold *)
  Store[Drop[EnforceVarlist, -3], "Temp"],

  "W[ijk] = fmax(cWfloor, Wold);",
  "alpha[ijk] = fmax(calphafloor, alphaold);",
  "",

  (* invdetgamtold *)
  Store[Take[EnforceVarlist, {-3}], "Temp"],

  "const auto Wfac = cbrt(sqrt(invdetgamtold));",
  "",

  (* gamt *)
  Store[Take[EvolVarlist, {2}], "Out"],
  "",

  (* invgamt *)
  Store[Take[IntermediateVarlist, {2}], "Temp"],
  (* trexAtold *)
  Store[Take[EnforceVarlist, {-1}], "Temp"],
  "",

  (* exAt *)
  Store[Take[EvolVarlist, {4}], "Out"],
  "",

  "});",
  "});"
}];

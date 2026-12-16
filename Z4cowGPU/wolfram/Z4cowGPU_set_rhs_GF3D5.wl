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

SetTilePointIndex["[[ijk5]]"];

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

dtEvolVarlist = GridTensors[dtEvolVars];

EvolVarlist = GridValues[EvolVars];

TmunuVarlist = GridValues[TmunuVars];

(* derivatives are read from tiles *)
dEvolVarlist = TileValues[dEvolVars];

ddEvolVarlist = TileValues[ddEvolVars];

ReciprocalVarlist = TempTensors[ReciprocalVars];

IntermediateVarlist = TempTensors[IntermediateVars];

DDVarlist = TempTensors[DDVars];

LapseVarlist = TempTensors[LapseVars];

RVarlist = TempTensors[RVars];

MatterVarlist = TempTensors[MatterVars];

exAtSrcVarlist = TempTensors[exAtSrcVars];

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

Generate["CarpetXGPU", "Z4cowGPU_set_rhs_GF3D5.hxx", {
  (* Initialize grid function names *)
  Load[dtEvolVarlist, "Out"],
  Load[TmunuVarlist, "Pointer"],
  Load[EvolVarlist, "Pointer"],
  "",
  Load[dEvolVarlist, "Pointer"],
  Load[ddEvolVarlist, "Pointer"],
  "",

  (* Loops *)
  "noinline([&]() __attribute__((__flatten__, __hot__)) {",
  "grid.loop_int_device<0, 0, 0>(",
  "  grid.nghostzones, [=] ARITH_DEVICE(const PointDesc &p) ARITH_INLINE {",
  "const int ijk = layout2.linear(p.i, p.j, p.k);",
  "const int ijk5 = layout5.linear(p.i, p.j, p.k);",
  "",

  "const CCTK_REAL ceta = calceta(p.x, p.y, p.z);",
  "",

  Store[ReciprocalVarlist, "Temp"],
  Store[IntermediateVarlist, "Temp"],
  Store[DDVarlist, "Temp"],
  Store[LapseVarlist, "Temp"],
  Store[RVarlist, "Temp"],
  Store[MatterVarlist, "Temp"],
  Store[exAtSrcVarlist, "Temp"],
  "",

  (* The kernels that store the first derivatives of exKh, exAt, trGt and
     Theta have stored the dissipation of these fields in their dt arrays
     (calcderivs1st in rhs.cxx), so their results are added. The dissipation
     of the other fields is added afterwards, by applydiss. The three stores
     keep the order of dtEvolVarlist. *)
  Store[dtEvolVarlist[[1 ;; 2]], "Out"],   (* dtW, dtgamt *)
  Store[dtEvolVarlist[[3 ;; 6]], "AddTo"], (* dtexKh, dtexAt, dttrGt, dtTheta *)
  Store[dtEvolVarlist[[7 ;; 8]], "Out"],   (* dtalpha, dtbeta *)
  "",

  "});",
  "});"
}];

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

(* the dissipation of a field is read from the field's dt array, where the
   kernels that store its derivatives stored it (calcderivs1st and
   calcderivs2nd in rhs.cxx, which names the arrays gf_diss<field>) *)
DissVarlist = GridValues[DissVars];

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

(* On this path the dissipation is an input of the kernel, and a term of
   each equation: the equations of Z4c_rhs.wl with it, under a name of
   their own. *)
SetEQN[{SuffixName -> "WithDiss"}, dtW[], RHSOf[dtW][] + dissW[]];

SetEQN[{SuffixName -> "WithDiss"}, dtgamt[i_, j_], RHSOf[dtgamt][i, j] + dissgamt[i, j]];

SetEQN[{SuffixName -> "WithDiss"}, dtexKh[], RHSOf[dtexKh][] + dissexKh[]];

SetEQN[{SuffixName -> "WithDiss"}, dtexAt[i_, j_], RHSOf[dtexAt][i, j] + dissexAt[i, j]];

SetEQN[{SuffixName -> "WithDiss"}, dttrGt[i_], RHSOf[dttrGt][i] + disstrGt[i]];

SetEQN[{SuffixName -> "WithDiss"}, dtTheta[], RHSOf[dtTheta][] + dissTheta[]];

SetEQN[{SuffixName -> "WithDiss"}, dtalpha[], RHSOf[dtalpha][] + dissalpha[]];

SetEQN[{SuffixName -> "WithDiss"}, dtbeta[i_], RHSOf[dtbeta][i] + dissbeta[i]];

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
  Load[DissVarlist, "Pointer"],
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

  (* The 22 dissipations are loaded here, together and before the first
     store. A dt array is read and then written, and the compiler cannot
     tell the dt arrays apart: a read that stands after a store stays after
     it. Read where each is first used, 7 of them stood alone between two
     stores, and the kernel waited for each (step 2, timed 2026-12-16). *)
  Load[DissVarlist, "In"],
  "",

  Store[dtEvolVarlist, "Out", SuffixName -> "WithDiss"],
  "",

  "});",
  "});"
}];

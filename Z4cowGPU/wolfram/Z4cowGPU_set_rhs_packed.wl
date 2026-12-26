(* ::Package:: *)

(* Z4cowGPU_set_rhs_packed.wl *)

(* (c) Liwei Ji, 12/2026 *)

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

(* a rational coefficient is a factor, 0.3333333333333333*x for x/3: the three RHS scripts and the two constraint scripts set it alike *)
SetRealCoefficients[True];

DefManifold[M3, 3, IndexRange[a, z]];

DefChart[cart, M3, {1, 2, 3}, {X[], Y[], Z[]}, ChartColor -> Blue];


(**********************************)
(* Define Variables and Equations *)
(**********************************)

<<wl/Z4c_vars.wl

dtEvolVarlist = GridTensors[dtEvolVars];

EvolVarlist = GridValues[EvolVars];

(* The kernel reads 94 rows of one scratch array, which the two row kernels
   of rhs_packed.hxx fill for each slab, and finds a row as a tile value of
   its name (PackedRows in rhs_packed.hxx). The rows are the four lists
   below. dexAt, ddgamt and ddbeta are no rows: they are declared and not
   bound, so an equation that still had one of them would stop the run. *)

(* the first derivatives of every field but exAt *)
dEvolVarlist = TileValues[Delete[dEvolVars, 4]];

(* the second derivatives of W and of alpha *)
ddEvolVarlist = TileValues[Part[ddEvolVars, {1, 3}]];

(* the dissipation of every field but exAt, which is in advexAt *)
DissVarlist = TileValues[Delete[DissVars, 4]];

(* the contractions of Packed_rhs.wl *)
PackedVarlist = TileValues[PackedVars];

ReciprocalVarlist = TempTensors[ReciprocalVars];

IntermediateVarlist = TempTensors[IntermediateVars];

DDVarlist = TempTensors[DDVars];

LapseVarlist = TempTensors[LapseVars];

RVarlist = TempTensors[RVars];

MatterVarlist = TempTensors[MatterVars];

exAtSrcVarlist = TempTensors[exAtSrcVars];

<<wl/Z4c_rhs.wl

<<wl/Packed_rhs.wl

(* A statement of Packed_rhs.wl as a rule from its right-hand side to its
   left, with every index of the statement, free or contracted, a pattern:
     invgamt[l_, m_] ddgamt[-l_, -m_, i_, j_] :> lapgamt[i, j]
   The statement is read from the store of the equations, so it is written
   once. *)
ContractionRule[row_] :=
  Module[{statement = RHSOf[Head[row]] @@ row, indices},
    indices = DeleteDuplicates[UpIndex /@ (List @@ IndicesOf[][statement])];
    With[{pattern = statement /. Thread[indices -> (Pattern[#, Blank[]]& /@ indices)]},
      pattern :> row
    ]
  ];

packed = ContractionRule /@ {lapgamt[i, j], lapbeta[i], ddivbeta[j], advexAt[i, j]};

(* The equations of Z4c_rhs.wl with the contractions in place of what they
   contract, under a name of their own. The dissipation is a term of each
   time derivative, as on the stored path (Z4cowGPU_set_rhs_GF3D5.wl); that
   of exAt goes into advexAt with the advection. *)
SetEQN[{SuffixName -> "Packed"}, Rt[i_, j_], RHSOf[Rt][i, j] /. packed];

SetEQN[{SuffixName -> "Packed"}, dtW[], RHSOf[dtW][] + dissW[]];

SetEQN[{SuffixName -> "Packed"}, dtgamt[i_, j_], RHSOf[dtgamt][i, j] + dissgamt[i, j]];

SetEQN[{SuffixName -> "Packed"}, dtexKh[], RHSOf[dtexKh][] + dissexKh[]];

SetEQN[{SuffixName -> "Packed"}, dtexAt[i_, j_], (RHSOf[dtexAt][i, j] + dissexAt[i, j]) /. packed];

SetEQN[{SuffixName -> "Packed"}, dttrGt[i_], (RHSOf[dttrGt][i] /. packed) + disstrGt[i]];

SetEQN[{SuffixName -> "Packed"}, dtTheta[], RHSOf[dtTheta][] + dissTheta[]];

SetEQN[{SuffixName -> "Packed"}, dtalpha[], RHSOf[dtalpha][] + dissalpha[]];

SetEQN[{SuffixName -> "Packed"}, dtbeta[i_], RHSOf[dtbeta][i] + dissbeta[i]];

(* Each rule took what it is for: a rule that matched nothing would leave
   the equation as it was stated. *)
TestEQN[FreeQ[RHSOf[Rt, "Packed"][i, j], ddgamt] && !FreeQ[RHSOf[Rt, "Packed"][i, j], lapgamt], "Rt has lapgamt for ddgamt"];

TestEQN[FreeQ[RHSOf[dttrGt, "Packed"][i], ddbeta] && !FreeQ[RHSOf[dttrGt, "Packed"][i], lapbeta] && !FreeQ[RHSOf[dttrGt, "Packed"][i], ddivbeta], "dttrGt has lapbeta and ddivbeta for ddbeta"];

TestEQN[FreeQ[RHSOf[dtexAt, "Packed"][i, j], dexAt | dissexAt] && !FreeQ[RHSOf[dtexAt, "Packed"][i, j], advexAt], "dtexAt has advexAt for dexAt and dissexAt"];

(* The packed path is for vacuum (the parameter vacuum_rhs): a matter term
   is zero, as a masked constraint is in Z4c_rhs.wl, and the stress-energy
   tensor is not loaded. *)
SetEQN[{SuffixName -> "Packed"}, rho[], 0];

SetEQN[{SuffixName -> "Packed"}, Sm[i_], 0];

SetEQN[{SuffixName -> "Packed"}, Ss[i_, j_], 0];

SetEQN[{SuffixName -> "Packed"}, trSs[], 0];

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

Generate["CarpetXGPU", "Z4cowGPU_set_rhs_packed.hxx", {
  (* Initialize grid function names *)
  Load[dtEvolVarlist, "Out"],
  Load[EvolVarlist, "Pointer"],
  "",
  Load[dEvolVarlist, "Pointer"],
  Load[ddEvolVarlist, "Pointer"],
  Load[DissVarlist, "Pointer"],
  Load[PackedVarlist, "Pointer"],
  "",

  (* Loops: over one piece of a slab, whose rows layout5 finds *)
  "noinline([&]() __attribute__((__flatten__, __hot__)) {",
  "grid.loop_box_device<0, 0, 0, 1, 1, packed_threads>(",
  "  bnd_min, bnd_max, piece_min, piece_max,",
  "  [=] ARITH_DEVICE(const PointDesc &p) ARITH_INLINE {",
  "const int ijk = layout2.linear(p.i, p.j, p.k);",
  "const int ijk5 = layout5.linear(p.i, p.j, p.k);",
  "",

  "const CCTK_REAL ceta = calceta(p.x, p.y, p.z);",
  "",

  Store[ReciprocalVarlist, "Temp"],
  Store[IntermediateVarlist, "Temp"],
  Store[DDVarlist, "Temp"],
  Store[LapseVarlist, "Temp"],
  (* RtW, Rt, and then R and trR *)
  Store[Take[RVarlist, {1}], "Temp"],
  Store[Take[RVarlist, {2}], "Temp", SuffixName -> "Packed"],
  Store[Drop[RVarlist, 2], "Temp"],
  Store[MatterVarlist, "Temp", SuffixName -> "Packed"],
  Store[exAtSrcVarlist, "Temp"],
  "",

  (* The 22 rows that hold a dissipation are loaded here, together and
     before the first store, as the stored kernel loads its 22
     (Z4cowGPU_set_rhs_GF3D5.wl): the compiler cannot tell the scratch
     array from the dt arrays, so a read that stands after a store stays
     after it. *)
  Load[DissVarlist, "In"],
  Load[Take[PackedVarlist, {-1}], "In"],
  "",

  Store[dtEvolVarlist, "Out", SuffixName -> "Packed"],
  "",

  "});",
  "});"
}];

(* ::Package:: *)

(* Z4cowGPU_set_rows.wl *)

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

(* a rational coefficient is a factor, as in Z4cowGPU_set_rhs_packed.wl *)
SetRealCoefficients[True];

DefManifold[M3, 3, IndexRange[a, z]];

DefChart[cart, M3, {1, 2, 3}, {X[], Y[], Z[]}, ChartColor -> Blue];


(**********************************)
(* Define Variables and Equations *)
(**********************************)

<<wl/Z4c_vars.wl

(* What the row kernels of rhs_packed.hxx store of one field where the
   packed path stores a contraction (Packed_rhs.wl). The kernel takes the
   derivatives of the field and has the state at the point; every name here
   is a local of the function the header is pasted into, `contract`, which
   says which of them a field has. *)

(* gamt and beta at the point *)
StateVarlist = TempTensors[Part[EvolVars, {2, 8}]];

(* the field: its derivatives, its dissipation, its direction *)
FieldVarlist = TempTensors[FieldVars];

(* invgamt *)
InvgamtVarlist = TempTensors[Part[IntermediateVars, {2}]];

FieldRowVarlist = TempTensors[FieldRowVars];

<<wl/Packed_rhs.wl

(* The statements of Packed_rhs.wl with the field in place of the variable
   it is a component of, so each contraction is written once, there.

   gamt[i, j] and beta[i] are the field, for the i and j of the statement.
   In the gradient of the divergence beta is summed over, so the field is
   its component along ef, and what the three fields of beta give is added
   up by the kernel. *)
SetEQN[lapf[], RHSOf[lapgamt][i, j] /. ddgamt[l_, m_, i, j] :> ddf[l, m]];

SetEQN[ddivf[j_], RHSOf[ddivbeta][j] /. ddbeta[l_, m_, k_] :> ddf[l, m] ef[k]];

SetEQN[advf[], RHSOf[advexAt][i, j] /. {dexAt[k_, i, j] :> df[k], dissexAt[i, j] :> dissf[]}];

(* Each statement is of the field alone, and a field of beta has the
   contraction of a field of gamt. *)
TestEQN[FreeQ[RHSOf[lapf][], ddgamt | i | j] && !FreeQ[RHSOf[lapf][], ddf], "lapf is lapgamt of one field"];

TestEQN[ToCanonical[(RHSOf[lapbeta][i] /. ddbeta[l_, m_, i] :> ddf[l, m]) - RHSOf[lapf][]] === 0, "lapf is lapbeta of one field"];

TestEQN[FreeQ[RHSOf[ddivf][j], ddbeta] && !FreeQ[RHSOf[ddivf][j], ddf] && !FreeQ[RHSOf[ddivf][j], ef], "ddivf is ddivbeta of one field along ef"];

TestEQN[FreeQ[RHSOf[advf][], dexAt | dissexAt | i | j] && !FreeQ[RHSOf[advf][], df] && !FreeQ[RHSOf[advf][], dissf], "advf is advexAt of one field"];

Module[{Mat, invMat},
  Mat =
    Table[gamt[{ii, -cart}, {jj, -cart}] // ToValues, {ii, 1, 3}, {jj, 1, 3}];
  invMat = Inverse[Mat] /. {1 / Det[Mat] -> 1}; (* det(gamt) = 1 enforced *)
  SetEQNDelayed[invgamt[i_, j_], invMat[[i[[1]], j[[1]]]] // Simplify]
];


(******************)
(* Print to Files *)
(******************)

Generate["CarpetXGPU", "Z4cowGPU_set_rows.hxx", {
  Store[InvgamtVarlist, "Temp"],
  Store[FieldRowVarlist, "Temp"]
}];

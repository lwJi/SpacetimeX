(* ::Package:: *)

(* Enforce_program.wl *)

(* (c) Liwei Ji, 12/2026 *)

(*
    The enforcement at one point: the two statements that are made by
    components, which add to those of Enforce_rhs.wl, and the part of a
    program that prints the enforcement inside a loop over points.
    Z4cowGPU_enforce.wl prints it alone and Z4cowGPU_enforce_ADM.wl prints
    the ADM variables after it, so both kernels enforce by the same
    statements.

    A script reads this file after Enforce_rhs.wl, with the chart cart
    defined, EvolVarlist bound to grid storage, and IntermediateVarlist and
    EnforceVarlist bound to temporaries.
*)

(****************************)

(* Statements by Components *)

(****************************)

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

(*************************)

(* The Part of a Program *)

(*************************)

(*
    The floors of W and alpha and the factor Wfac are lines of C, since
    fmax and cbrt are not in a tensor statement. Each statement after a
    store of W, gamt, exAt or alpha reads the stored value at the point.
*)

EnforceProgram = {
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
  ""
};

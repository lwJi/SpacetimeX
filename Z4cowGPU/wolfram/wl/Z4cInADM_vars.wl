(* ::Package:: *)

(* Z4cInADM_vars.wl *)

(* (c) Liwei Ji, 02/2025 *)

(*
    The file declares and names no storage. A script binds the lists it
    uses to the storage it keeps them in, say
      Z4cInADMTempVarlist = TempTensors[Z4cInADMTempVars];
*)

(************************************)

(* Temporary Variables for Z4cInADM *)

(************************************)

Z4cInADMTempVars =
  DefTensors[
    {invdetgamma [], PrintAs->"1/\[Gamma]"},
    {invgamma[i, j], Symmetric[{i, j}], PrintAs->"\[Gamma]"},
    {trexK       [], PrintAs -> "K"},
    {tempTheta   [], PrintAs -> "\[CapitalTheta]"},
    {tempW       [], PrintAs -> "W"}
  ];


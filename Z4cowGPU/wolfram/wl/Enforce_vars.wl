(* ::Package:: *)

(* Enforce_vars.wl *)

(* (c) Liwei Ji, 02/2025 *)

(*
    The file declares and names no storage. A script binds the lists it
    uses to the storage it keeps them in, say
      EnforceVarlist = TempTensors[EnforceVars];
*)

(*********************************************************)

(* Temporary Variable for Enforcing Algebric Constraints *)

(*********************************************************)

EnforceVars =
  DefTensors[
    {Wold[], PrintAs -> "\!\(\*SuperscriptBox[\(W\), \((old)\)]\)"},
    {gamtold[-i, -j], Symmetric[{-i, -j}], PrintAs -> "\!\(\*SuperscriptBox[OverscriptBox[\(\[Gamma]\), \(~\)], \((old)\)]\)"},
    {exAtold[-i, -j], Symmetric[{-i, -j}], PrintAs -> "\!\(\*SuperscriptBox[OverscriptBox[\(A\), \(~\)], \((old)\)]\)"},
    {alphaold[], PrintAs -> "\!\(\*SuperscriptBox[\(\[Alpha]\), \((old)\)]\)"},
    {invdetgamtold[], PrintAs -> "1/\!\(\*SuperscriptBox[OverscriptBox[\(\[Gamma]\), \(~\)], \((old)\)]\)"},
    {Wfac[], PrintAs -> "\!\(\*SuperscriptBox[\(W\), \((fac)\)]\)"},
    {trexAtold[], PrintAs -> "\!\(\*SuperscriptBox[OverscriptBox[\(A\), \(~\)], \((old)\)]\)"}
  ];


(* ::Package:: *)

(* ADM_vars.wl *)

(* (c) Liwei Ji, 07/2024 *)

(*
    The file declares and names no storage. A script binds the lists it
    uses to the storage it keeps them in, say
      ADMVarlist = TileTensors[ADMVars];
*)

(* ADM variables *)

(*******************)

(* Input Variables *)

(*******************)

ADMVars =
  DefTensors[
    {gam[-i, -j], Symmetric[{-i, -j}], PrintAs -> "\[Gamma]"},
    {exK[-i, -j], Symmetric[{-i, -j}], PrintAs -> "K"},
    {alpha[], PrintAs -> "\[Alpha]"},
    {beta[i], PrintAs -> "\[Beta]"}
  ];

dADMVars =
  DefTensors[
    {dgam[-k, -i, -j], Symmetric[{-i, -j}], DerivativeOf -> gam, PrintAs -> "\[PartialD]\[Gamma]"},
    {dexK[-k, -i, -j], Symmetric[{-i, -j}], DerivativeOf -> exK, PrintAs -> "\[PartialD]K"}
  ];

ddADMVars =
  DefTensors[
    {ddgam[-k, -l, -i, -j], GenSet[Cycles[{1, 2}], Cycles[{3, 4}]], DerivativeOf -> gam, PrintAs -> "\[PartialD]\[PartialD]\[Gamma]"}
  ];

TmunuVars =
  DefTensors[
    {eTtt[], PrintAs -> "\!\(\*SubscriptBox[\(T\), \(tt\)]\)"},
    {eTt[-i], PrintAs -> "\!\(\*SubscriptBox[\(T\), \(t\)]\)"},
    {eT[-i, -j], Symmetric[{-i, -j}], PrintAs -> "T"}
  ];

(**************************)

(* Intermediate Variables *)

(**************************)

IntermediateVars =
  DefTensors[
    {detinvgam[], PrintAs -> "1/\[Gamma]"},
    {invgam[i, j], Symmetric[{i, j}], PrintAs -> "\[Gamma]"},
    {GamDDD [-k, -i, -j], Symmetric[{-i, -j}], PrintAs -> "\[CapitalGamma]"},
    {Gam     [k, -i, -j], Symmetric[{-i, -j}], PrintAs -> "\[CapitalGamma]"},
    {tr1dGam[-i, -j], Symmetric[{-i, -j}], PrintAs -> "\[PartialD]\!\(\*SuperscriptBox[\(\[CapitalGamma]\), \((tr1)\)]\)"},
    {tr2dGam[-i, -j], Symmetric[{-i, -j}], PrintAs -> "\[PartialD]\!\(\*SuperscriptBox[\(\[CapitalGamma]\), \((tr2)\)]\)"},
    {R[-i, -j], Symmetric[{-i, -j}], PrintAs -> "R"},
    {trexK[], PrintAs -> "K"},
    {DexK[-k, -i, -j], Symmetric[{-i, -j}], PrintAs -> "DK"}
  ];

(* Matter *)

MatterVars =
  DefTensors[
    {rho[], PrintAs -> "\[Rho]"},
    {Sm[-i], PrintAs -> "S"}
  ];

(***************)

(* Constraints *)

(***************)

ConstraintVars =
  DefTensors[
    {HC[], PrintAs -> "H"},
    {MC[i], PrintAs -> "M"}
  ];

(************)

(* Constant *)

(************)

DefConstantSymbol[cpi, PrintAs -> "\[Pi]"];

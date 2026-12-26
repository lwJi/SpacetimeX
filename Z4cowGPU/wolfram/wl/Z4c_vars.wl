(* ::Package:: *)

(* Z4c_vars.wl *)

(* (c) Liwei Ji, 07/2024 *)

(*
    The file declares and names no storage. A script binds the lists it
    uses to the storage it keeps them in, say
      EvolVarlist = GridTensors[EvolVars];
*)

(***********************)

(* Evolution Variables *)

(***********************)

dtEvolVars =
  DefTensors[
    {dtW[], PrintAs -> "\!\(\*SubscriptBox[\(\[PartialD]\), \(t\)]\)W"},
    {dtgamt[-i, -j], Symmetric[{-i, -j}], PrintAs -> "\!\(\*SubscriptBox[\(\[PartialD]\), \(t\)]\)\!\(\*OverscriptBox[\(\[Gamma]\), \(~\)]\)"},
    {dtexKh[], PrintAs -> "\!\(\*SubscriptBox[\(\[PartialD]\), \(t\)]\)\!\(\*OverscriptBox[\(K\), \(^\)]\)"},
    {dtexAt[-i, -j], Symmetric[{-i, -j}], PrintAs -> "\!\(\*SubscriptBox[\(\[PartialD]\), \(t\)]\)\!\(\*OverscriptBox[\(A\), \(~\)]\)"},
    {dttrGt[i], PrintAs -> "\!\(\*SubscriptBox[\(\[PartialD]\), \(t\)]\)\!\(\*OverscriptBox[\(\[CapitalGamma]\), \(~\)]\)"},
    {dtTheta[], PrintAs -> "\!\(\*SubscriptBox[\(\[PartialD]\), \(t\)]\)\[CapitalTheta]"},
    {dtalpha[], PrintAs -> "\!\(\*SubscriptBox[\(\[PartialD]\), \(t\)]\)\[Alpha]"},
    {dtbeta[i], PrintAs -> "\!\(\*SubscriptBox[\(\[PartialD]\), \(t\)]\)\[Beta]"}
  ];

EvolVars =
  DefTensors[
    {W[], PrintAs -> "W"},
    {gamt[-i, -j], Symmetric[{-i, -j}], PrintAs -> "\!\(\*OverscriptBox[\(\[Gamma]\), \(~\)]\)"},
    {exKh[], PrintAs -> "\!\(\*OverscriptBox[\(K\), \(^\)]\)"},
    {exAt[-i, -j], Symmetric[{-i, -j}], PrintAs -> "\!\(\*OverscriptBox[\(A\), \(~\)]\)"},
    {trGt[i], PrintAs -> "\!\(\*OverscriptBox[\(\[CapitalGamma]\), \(~\)]\)"},
    {Theta[], PrintAs -> "\[CapitalTheta]"},
    {alpha[], PrintAs -> "\[Alpha]"},
    {beta[i], PrintAs -> "\[Beta]"}
  ];

(*************************)

(* Other Input Variables *)

(*************************)

dEvolVars =
  DefTensors[
    {dW[-k], DerivativeOf -> W, PrintAs -> "\[PartialD]W"},
    {dgamt[-k, -i, -j], Symmetric[{-i, -j}], DerivativeOf -> gamt, PrintAs -> "\[PartialD]\!\(\*OverscriptBox[\(\[Gamma]\), \(~\)]\)"},
    {dexKh[-k], DerivativeOf -> exKh, PrintAs -> "\[PartialD]\!\(\*OverscriptBox[\(K\), \(^\)]\)"},
    {dexAt[-k, -i, -j], Symmetric[{-i, -j}], DerivativeOf -> exAt, PrintAs -> "\[PartialD]\!\(\*OverscriptBox[\(A\), \(~\)]\)"},
    {dtrGt[-k, i], DerivativeOf -> trGt, PrintAs -> "\[PartialD]\!\(\*OverscriptBox[\(\[CapitalGamma]\), \(~\)]\)"},
    {dTheta[-k], DerivativeOf -> Theta, PrintAs -> "\[PartialD]\[CapitalTheta]"},
    {dalpha[-k], DerivativeOf -> alpha, PrintAs -> "\[PartialD]\[Alpha]"},
    {dbeta[-k, i], DerivativeOf -> beta, PrintAs -> "\[PartialD]\[Beta]"}
  ];

ddEvolVars =
  DefTensors[
    {ddW[-i, -j], Symmetric[{-i, -j}], DerivativeOf -> W, PrintAs -> "\[PartialD]\[PartialD]W"},
    {ddgamt[-l, -m, -i, -j], GenSet[Cycles[{1, 2}], Cycles[{3, 4}]], DerivativeOf -> gamt, PrintAs -> "\[PartialD]\[PartialD]\!\(\*OverscriptBox[\(\[Gamma]\), \(~\)]\)"},
    {ddalpha[-i, -j], Symmetric[{-i, -j}], DerivativeOf -> alpha, PrintAs -> "\[PartialD]\[PartialD]\[Alpha]"},
    {ddbeta[-i, -j, k], Symmetric[{-i, -j}], DerivativeOf -> beta, PrintAs -> "\[PartialD]\[PartialD]\[Beta]"}
  ];

(*
    The dissipation of each evolved field, as a kernel that is handed it
    reads it: a term of the field's time derivative.
*)

DissVars =
  DefTensors[
    {dissW[], PrintAs -> "diss W"},
    {dissgamt[-i, -j], Symmetric[{-i, -j}], PrintAs -> "diss \!\(\*OverscriptBox[\(\[Gamma]\), \(~\)]\)"},
    {dissexKh[], PrintAs -> "diss \!\(\*OverscriptBox[\(K\), \(^\)]\)"},
    {dissexAt[-i, -j], Symmetric[{-i, -j}], PrintAs -> "diss \!\(\*OverscriptBox[\(A\), \(~\)]\)"},
    {disstrGt[i], PrintAs -> "diss \!\(\*OverscriptBox[\(\[CapitalGamma]\), \(~\)]\)"},
    {dissTheta[], PrintAs -> "diss \[CapitalTheta]"},
    {dissalpha[], PrintAs -> "diss \[Alpha]"},
    {dissbeta[i], PrintAs -> "diss \[Beta]"}
  ];

(*
    What the packed path stores of ddgamt, ddbeta and dexAt: the
    contractions that Packed_rhs.wl states, one value for each component
    where the second and first derivatives are 6 and 3. advexAt has the
    dissipation of exAt in it.
*)

PackedVars =
  DefTensors[
    {lapgamt[-i, -j], Symmetric[{-i, -j}], PrintAs -> "\!\(\*OverscriptBox[\(\[Gamma]\), \(~\)]\)\[PartialD]\[PartialD]\!\(\*OverscriptBox[\(\[Gamma]\), \(~\)]\)"},
    {lapbeta[i], PrintAs -> "\!\(\*OverscriptBox[\(\[Gamma]\), \(~\)]\)\[PartialD]\[PartialD]\[Beta]"},
    {ddivbeta[-i], PrintAs -> "\[PartialD]\[PartialD]\[CenterDot]\[Beta]"},
    {advexAt[-i, -j], Symmetric[{-i, -j}], PrintAs -> "\[Beta]\[PartialD]\!\(\*OverscriptBox[\(A\), \(~\)]\)"}
  ];

(*
    One field f, which stands for a component of gamt, of beta or of exAt
    where the packed path takes the contractions above a field at a time
    (Z4cowGPU_set_rows.wl): its derivatives and its dissipation. ef is the
    direction a field of beta is the component along.
*)

FieldVars =
  DefTensors[
    {df[-k], PrintAs -> "\[PartialD]f"},
    {ddf[-i, -j], Symmetric[{-i, -j}], PrintAs -> "\[PartialD]\[PartialD]f"},
    {dissf[], PrintAs -> "diss f"},
    {ef[i], PrintAs -> "e"}
  ];

(* what the contractions above are of one field *)

FieldRowVars =
  DefTensors[
    {lapf[], PrintAs -> "\!\(\*OverscriptBox[\(\[Gamma]\), \(~\)]\)\[PartialD]\[PartialD]f"},
    {ddivf[-i], PrintAs -> "\[PartialD]\[PartialD]\[CenterDot]f"},
    {advf[], PrintAs -> "\[Beta]\[PartialD]f"}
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

(*
    The reciprocals are a list of their own. Where a statement of
    Z4c_rhs.wl would divide by W, alpha or their squares it multiplies by
    one of them, so a script that stores such a statement stores this list
    first.
*)

ReciprocalVars =
  DefTensors[
    {invW[], PrintAs -> "1/W"},
    {invalpha[], PrintAs -> "1/\[Alpha]"}
  ];

IntermediateVars =
  DefTensors[
    {dlnW[-k], PrintAs -> "\[PartialD]lnW"},
    (* {detinvgamt[], PrintAs -> "1/\!\(\*OverscriptBox[\(\[Gamma]\), \(~\)]\)"}, *)
    {invgamt[i, j], Symmetric[{i, j}], PrintAs -> "\!\(\*OverscriptBox[\(\[Gamma]\), \(~\)]\)"},
    {invgam[i, j], Symmetric[{i, j}], PrintAs -> "\[Gamma]"},
    {GtDDD[-k, -i, -j], Symmetric[{-i, -j}], PrintAs -> "\!\(\*OverscriptBox[\(\[CapitalGamma]\), \(~\)]\)"},
    {GtDDU[-k, -i, j], PrintAs -> "\!\(\*OverscriptBox[\(\[CapitalGamma]\), \(~\)]\)"},
    {Gt[k, -i, -j], Symmetric[{-i, -j}], PrintAs -> "\!\(\*OverscriptBox[\(\[CapitalGamma]\), \(~\)]\)"},
    {trGtd[i], PrintAs -> "(\!\(\*SubscriptBox[OverscriptBox[\(\[CapitalGamma]\), \(~\)], \(d\)]\))"},
    {exAtUD[i, -j]},
    {exAtUU[i, j], Symmetric[{i, j}], PrintAs -> "\!\(\*OverscriptBox[\(A\), \(~\)]\)"}
  ];

DDVars =
  DefTensors[
    {tDtDW[-i, -j], Symmetric[{-i, -j}], PrintAs -> "\!\(\*OverscriptBox[\(D\), \(~\)]\)\!\(\*OverscriptBox[\(D\), \(~\)]\)W"}
  ];

(* the second covariant derivative of the lapse, and the contraction its components share *)

LapseVars =
  DefTensors[
    {dlnWdalpha[]},
    {DDalpha[-i, -j], Symmetric[{-i, -j}], PrintAs -> "DD\[Alpha]"}
  ];

RVars =
  DefTensors[
    {RtW[-i, -j], Symmetric[{-i, -j}], PrintAs -> "\!\(\*SuperscriptBox[OverscriptBox[\(R\), \(~\)], \(W\)]\)"},
    {Rt[-i, -j], Symmetric[{-i, -j}], PrintAs -> "\!\(\*OverscriptBox[\(R\), \(~\)]\)"},
    {R[-i, -j], Symmetric[{-i, -j}]},
    {trR[], PrintAs -> "R"}
  ];

(* Matter *)

MatterVars =
  DefTensors[
    {rho[], PrintAs -> "\[Rho]"},
    {Sm[-i], PrintAs -> "S"},
    {Ss[-i, -j], Symmetric[{-i, -j}], PrintAs -> "S"},
    {trSs[], PrintAs -> "S"}
  ];

(* the bracket of (4) and its trace *)

exAtSrcVars =
  DefTensors[
    {exAtSrc[-i, -j], Symmetric[{-i, -j}]},
    {trexAtSrc[]}
  ];

(* Constraints *)

dAtUUVars =
  DefTensors[
    {trdexAtUU[i], PrintAs -> "\[PartialD]\!\(\*OverscriptBox[\(A\), \(~\)]\)"}
  ];

ConstraintVars =
  DefTensors[
    {ZtC[i], PrintAs -> "\!\(\*OverscriptBox[\(Z\), \(~\)]\)"},
    {HC[], PrintAs -> "H"},
    {MtC[i], PrintAs -> "\!\(\*OverscriptBox[\(M\), \(~\)]\)"}
  ];

(************)

(* Constant *)

(************)

DefConstantSymbol[cpi, PrintAs -> "\[Pi]"];

DefConstantSymbol[ckappa1, PrintAs -> "\!\(\*SubscriptBox[\(\[Kappa]\), \(1\)]\)"];

DefConstantSymbol[ckappa2, PrintAs -> "\!\(\*SubscriptBox[\(\[Kappa]\), \(2\)]\)"];

DefConstantSymbol[cmuL, PrintAs -> "\!\(\*SubscriptBox[\(\[Mu]\), \(L\)]\)"];

DefConstantSymbol[cmuS, PrintAs -> "\!\(\*SubscriptBox[\(\[Mu]\), \(S\)]\)"];

DefConstantSymbol[ceta, PrintAs -> "\[Eta]"];


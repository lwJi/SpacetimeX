(* ::Package:: *)

(* Z4cowGPU_derivs1st.wl *)

(* (c) Liwei Ji, 02/2025 *)

(******************)
(* Configurations *)
(******************)

Needs["xAct`xCoba`", FileNameJoin[{Environment["GENERATO"], "src/Generato.wl"}]]

SetVerbose[False];

SetPrintDate[False];

(* the header is pasted into more than one function of a file *)
SetHeaderGuard[False];


(******************)
(* Print to Files *)
(******************)

(* a first derivative, taken with the stencils of the function this is pasted
   into: that function defines stencils before the paste *)
Generate["CarpetXGPU", "Z4cowGPU_derivs1st.hxx",
  Table[
    "const FiniteDiffX::Deriv1<ORD, " <> ToString[iDir]
      <> ", decltype(stencils)> calcderivs1_" <> ToString[iDir]
      <> "{stencils};"
    ,
    {iDir, 1, 3}
  ]
];

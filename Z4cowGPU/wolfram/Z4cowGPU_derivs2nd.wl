(* ::Package:: *)

(* Z4cowGPU_derivs2nd.wl *)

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

(* a second derivative, taken with the stencils of the function this is pasted
   into: that function defines stencils before the paste *)
Generate["CarpetXGPU", "Z4cowGPU_derivs2nd.hxx",
  Table[
    "const FiniteDiffX::Deriv2<ORD, " <> ToString[iDir1] <> ", "
      <> ToString[iDir2] <> ", decltype(stencils)> calcderivs2_"
      <> ToString[iDir1] <> ToString[iDir2] <> "{stencils};"
    ,
    {iDir1, 1, 3}, {iDir2, iDir1, 3}
  ]
];

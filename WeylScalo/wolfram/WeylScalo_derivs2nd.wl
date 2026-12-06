(* ::Package:: *)

(* WeylScalo_derivs2nd.wl *)

(* (c) Liwei Ji, 02/2025 *)

(******************)
(* Configurations *)
(******************)

Needs["xAct`xCoba`", FileNameJoin[{Environment["GENERATO"], "src/Generato.wl"}]]

SetVerbose[False];

SetPrintDate[False];


(******************)
(* Print to Files *)
(******************)

Generate["CarpetXGPU", "WeylScalo_derivs2nd.hxx",
  Table[
    {
      "const auto calcderivs2_" <> ToString[iDir1] <> ToString[iDir2] <> " =",
      "    [=] CCTK_DEVICE(const CCTK_REAL *gf_, int i, int j, int k)",
      "        CCTK_ATTRIBUTE_ALWAYS_INLINE {",
      "  return fd_2nd<ORD, " <> ToString[iDir1] <> ", " <> ToString[iDir2]
                             <> ">(layout2, gf_, i, j, k, invDxyz);",
      "};",
      ""
    }
    ,
    {iDir1, 1, 3}, {iDir2, iDir1, 3}
  ]
];

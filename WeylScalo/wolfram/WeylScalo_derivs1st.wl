(* ::Package:: *)

(* WeylScalo_derivs1st.wl *)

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

Generate["CarpetXGPU", "WeylScalo_derivs1st.hxx",
  Table[
    {
      "const auto calcderivs1_" <> ToString[iDir] <> " =",
      "    [=] CCTK_DEVICE(const CCTK_REAL *gf_, int i, int j, int k)",
      "        CCTK_ATTRIBUTE_ALWAYS_INLINE {",
      "  return fd_1st<ORD, " <> ToString[iDir]
                             <> ">(layout2, gf_, i, j, k, invDxyz);",
      "};",
      ""
    }
    ,
    {iDir, 1, 3}
  ]
];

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
      "switch (deriv_order) {",
      Table[
        {
          "case " <> ToString[aOrd] <> ": {",
          "  return fd_1_o" <> ToString[aOrd] <> "<" <> ToString[iDir]
                           <> ">(layout2, gf_, i, j, k, invDxyz);",
          "  break;",
          "}"
        }
        ,
        {aOrd, 2, 8, 2}
      ],
      "default: {",
      "  assert(0);",
      "  return 0.;",
      "}",
      "}",
      "};",
      ""
    }
    ,
    {iDir, 1, 3}
  ]
];

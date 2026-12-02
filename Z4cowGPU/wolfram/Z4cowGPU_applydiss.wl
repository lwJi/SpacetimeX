(* ::Package:: *)

(* Z4cowGPU_applydiss.wl *)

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

Generate["CarpetXGPU", "Z4cowGPU_applydiss.hxx", {
  "const auto applydiss = "
  <> "[&](const CCTK_REAL *gf_, CCTK_REAL *gf_rhs_) {",
  "switch (diss_order) {",
  Table[
    {
      "case " <> ToString[aOrd + 1] <> ": {",
      "  grid.loop_int_device<0, 0, 0>(grid.nghostzones,",
      "    [=] CCTK_DEVICE(const PointDesc &p)"
      <> " CCTK_ATTRIBUTE_ALWAYS_INLINE {",
      "      const int ijk = layout2.linear(p.i, p.j, p.k);",
      "      const auto rhs_old = gf_rhs_[ijk];",
      "      const auto rhs_new =",
      "          rhs_old +",
      "          epsdiss * calc_diss<"
      <> ToString[aOrd]
      <> ">(layout2, gf_, p.i, p.j, p.k, invDxyz);",
      "      gf_rhs_[ijk] = rhs_new;",
      "    });",
      "  break;",
      "}"
    }
    ,
    {aOrd, 2, 8, 2}
  ],
  "default:",
  "  assert(0);",
  "}",
  "};",
  ""
}];

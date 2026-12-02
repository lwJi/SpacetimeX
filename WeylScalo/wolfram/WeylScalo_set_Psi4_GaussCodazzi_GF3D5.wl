(* ::Package:: *)

(* WeylScalo_set_Psi4.wl *)

(* (c) Liwei Ji, 05/2025 *)

(******************)
(* Configurations *)
(******************)

Needs["xAct`xCoba`", FileNameJoin[{Environment["GENERATO"], "src/Generato.wl"}]]

SetVerbose[False];

SetPrintDate[False];

SetGridPointIndex["[[ijk]]"];

SetTilePointIndex["[[ijk5]]"];

(*SetLetterIndices[True];*)

SetTempVariableType["auto"];

DefManifold[M3, 3, IndexRange[a, z]];

DefChart[cart, M3, {1, 2, 3}, {X[], Y[], Z[]}, ChartColor -> Blue];

DefMetric[1, gam[-i, -j], cd, SymbolOfCovD -> {"|", "D"}, PrintAs -> "\[Gamma]"];

DefConstantSymbol[coX];
DefConstantSymbol[coY];
DefConstantSymbol[coZ];

ComponentValue[X[], coX];
ComponentValue[Y[], coY];
ComponentValue[Z[], coZ];


(**********************************)
(* Define Variables and Equations *)
(**********************************)

<<wl/WeylScal_vars.wl

Psi4Varlist = GridTensors[Psi4Vars];

ADMVarlist = GridTensors[ADMVars];

(* derivatives are read from tiles *)
dADMVarlist = TileTensors[dADMVars];

ddADMVarlist = TileTensors[ddADMVars];

IntermediateVarlist = TempTensors[IntermediateVars];

GaussCodazziVarlist = TempTensors[GaussCodazziVars];

TetradVarlist = TempTensors[TetradVars];

(* the components of the metric are those of the grid function *)
MetricInBasis[gam, -cart,
  Table[gam$Upt[{ii, -cart}, {jj, -cart}] // ToValues, {ii, 1, 3}, {jj, 1, 3}]];

<<wl/WeylScal_rhs.wl


(******************)
(* Print to Files *)
(******************)

Generate["CarpetXGPU", "WeylScalo_set_Psi4_GaussCodazzi_GF3D5.hxx", {
  (* Initialize grid function names *)
  Load[Psi4Varlist, "Out"],
  Load[Drop[ADMVarlist, 1], "In"],
  "const auto &gam11 = gf_gam[0];",
  "const auto &gam12 = gf_gam[1];",
  "const auto &gam13 = gf_gam[2];",
  "const auto &gam22 = gf_gam[3];",
  "const auto &gam23 = gf_gam[4];",
  "const auto &gam33 = gf_gam[5];",
  "",
  Load[dADMVarlist, "In"],
  Load[ddADMVarlist, "In"],
  "",


  (* Loops *)
  "noinline([&]() __attribute__((__flatten__, __hot__)) {",
  "grid.loop_int_device<0, 0, 0>(",
  "  grid.nghostzones, [=] ARITH_DEVICE(const PointDesc &p) ARITH_INLINE {",
  "const int ijk = layout2.linear(p.i, p.j, p.k);",
  "const int ijk5 = layout5.linear(p.i, p.j, p.k);",
  "",
  "const auto coX = p.x;",
  "const auto coY = p.y;",
  "const auto coZ = p.z;",
  "",

  Store[IntermediateVarlist, "Temp"],
  "",
  Store[GaussCodazziVarlist, "Temp"],
  "",
  Store[TetradVarlist, "Temp"],
  "",
  Store[Psi4Varlist, "Out", SuffixName -> "GaussCodazzi"],
  "",
  "  });",
  "});"
}];

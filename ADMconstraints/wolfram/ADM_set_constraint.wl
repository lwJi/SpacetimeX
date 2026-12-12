(* ::Package:: *)

(* ADM_set_constraint.wl *)

(* (c) Liwei Ji, 07/2024 *)

Needs["xAct`xCoba`", FileNameJoin[{Environment["GENERATO"], "src/Generato.wl"}]]

SetVerbose[False];

SetPrintDate[False];

SetGridPointIndex["[[ijk]]"];

SetTempVariableType["auto"];

DefManifold[M3, 3, IndexRange[a, z]];

DefChart[cart, M3, {1, 2, 3}, {X[], Y[], Z[]}, ChartColor -> Blue];

(* Define Variables *)

<<wl/ADM_vars.wl

ConstraintVarlist = GridTensors[ConstraintVars];

TmunuVarlist = GridTensors[TmunuVars];

ADMVarlist = GridTensors[ADMVars];

(* derivatives computed inline are locals *)
dADMVarlist = TempTensors[dADMVars];

ddADMVarlist = TempTensors[ddADMVars];

IntermediateVarlist = TempTensors[IntermediateVars];

MatterVarlist = TempTensors[MatterVars];

<<wl/ADM_rhs.wl

Module[{Mat, invMat},
  Mat = Table[gam[{ii, -cart}, {jj, -cart}] // ToValues, {ii, 1, 3}, {jj, 1, 3}];
  invMat = Inverse[Mat] /. {1 / Det[Mat] -> detinvgam};
  SetEQNDelayed[detinvgam[], 1 / Det[Mat] // Simplify];
  SetEQNDelayed[invgam[i_, j_], invMat[[i[[1]], j[[1]]]] // Simplify]
];

(* The components of a tensor with three indices, symmetric in the last two, except the ones with all three equal *)
OffDiagonal[tensor_] :=
  Flatten[
    Table[
      If[ii != jj || ii != kk || jj != kk,
        tensor[{kk, -cart}, {ii, -cart}, {jj, -cart}]
        ,
        Nothing
      ]
      ,
      {kk, 1, 3}, {ii, 1, 3}, {jj, ii, 3}
    ]
  ];

Generate["CarpetXGPU", "ADM_set_constraint.hxx", {
  Load[Drop[ConstraintVarlist, 1], "Out"],
  Load[Drop[TmunuVarlist, 1], "In"],
  Load[ADMVarlist, "In"],
  "",
  "noinline([&]() __attribute__((__flatten__, __hot__)) {",
  "grid.loop_int_device<0, 0, 0>(",
  "  grid.nghostzones, [=] ARITH_DEVICE(const PointDesc &p) ARITH_INLINE {",
  "const int ijk = layout2.linear(p.i, p.j, p.k);",
  "",
  Load[Drop[dADMVarlist, {-1}], "Derivs"],
  (* MC multiplies DexK[-j,-k,-l] by a factor that is zero when j = k = l
     (wl/ADM_rhs.wl), so those three DexK and the three dexK they read are
     never used *)
  Load[#, "Derivs"]& /@ OffDiagonal[dexK],
  Load[ddADMVarlist, "Derivs"],
  "",
  Store[Drop[IntermediateVarlist, {-1}], "Temp"],
  "",
  (* the same components, for the same reason *)
  Store[#, "Temp"]& /@ OffDiagonal[DexK],
  "",
  Store[MatterVarlist, "Temp"],
  "",
  Store[ConstraintVarlist, "Out"],
  "",
  "});",
  "});"
}];

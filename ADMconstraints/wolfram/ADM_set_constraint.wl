(* ::Package:: *)

(* ADM_set_constraint.wl *)

(* (c) Liwei Ji, 07/2024 *)

Needs["xAct`xCoba`", FileNameJoin[{Environment["GENERATO"], "src/Generato.wl"}]]

SetVerbose[False];

SetPrintDate[False];

SetGridPointIndex[""];

SetTempVariableType["vreal"];

DefManifold[M3, 3, IndexRange[a, z]];

DefChart[cart, M3, {1, 2, 3}, {X[], Y[], Z[]}, ChartColor -> Blue];

(* Define Variables *)

<<wl/ADM_vars.wl

ConstraintVarlist = GridTensors[ConstraintVars];

TmunuVarlist = GridTensors[TmunuVars];

(* the ADM variables and their derivatives are read from tiles *)
ADMVarlist = TileTensors[ADMVars];

dADMVarlist = TileTensors[dADMVars];

ddADMVarlist = TileTensors[ddADMVars];

IntermediateVarlist = TempTensors[IntermediateVars];

MatterVarlist = TempTensors[MatterVars];

<<wl/ADM_rhs.wl

Module[{Mat, invMat},
  Mat = Table[gam[{ii, -cart}, {jj, -cart}] // ToValues, {ii, 1, 3}, {jj, 1, 3}];
  invMat = Inverse[Mat] /. {1 / Det[Mat] -> detinvgam};
  SetEQNDelayed[detinvgam[], 1 / Det[Mat] // Simplify];
  SetEQNDelayed[invgam[i_, j_], invMat[[i[[1]], j[[1]]]] // Simplify]
];

(*
    The backend of this script: CarpetX code with SIMD vectors. A formatter
    takes one statement and returns its lines.

      "Out" load     a grid function that is written is named local_<component>
      "In" load      a component is read from tmp_<variable>, the value of its
                     variable at the point, at its indices: tmp_gam(0,1)
      "Derivs" load  a derivative is read from tmp_<variable> at the indices
                     of the component it differentiates, then at its
                     directions: tmp_dgam(0,1)(2). It reads the relation, so
                     it is registered with Requires
      "Temp" store   a temporary is declared and assigned
      "Out" store    a grid function is stored under the mask
*)

With[
  {
    indexText =
      Function[indices,
        If[indices === {}, "", "(" <> StringRiffle[ToString /@ (indices - 1), ","] <> ")"]
      ]
  },
  DefineBackend["CarpetXSIMD", <|
    "Load" -> <|
      "Out" -> <|
        "Grid" ->
          Function[statement,
            {
              "const GF3D2<CCTK_REAL> &local_" <> statement["Component", "Name"]
              <> " = gf_" <> statement["Variable", "Name"]
              <> If[statement["Variable", "Slots"] === {}, "", "(" <> ToString[statement["Component", "Slot"]] <> ")"] <> ";"
            }
          ]
      |>,
      "In" -> <|
        All ->
          Function[statement,
            {
              "const " <> statement["Config", "TempVariableType"] <> " " <> statement["Component", "Name"]
              <> " = tmp_" <> statement["Variable", "Name"]
              <> indexText[statement["Component", "Indices"]] <> ";"
            }
          ]
      |>,
      "Derivs" -> <|
        All ->
          Requires["DerivativeOf",
            Function[statement,
              {
                "const " <> statement["Config", "TempVariableType"] <> " " <> statement["Component", "Name"]
                <> " = tmp_" <> statement["Variable", "Name"]
                <> indexText[BaseComponent[statement["Component"], statement["Base"]]["Indices"]]
                <> indexText[statement["Component", "Directions"]] <> ";"
              }
            ]
          ]
      |>
    |>,
    "Store" -> <|
      "Temp" -> <|
        All ->
          Function[statement,
            {
              statement["Config", "TempVariableType"] <> " " <> statement["Component", "Name"],
              "=",
              CText[statement["RHS"]],
              ";",
              ""
            }
          ]
      |>,
      "Out" -> <|
        "Grid" ->
          Function[statement,
            {
              "local_" <> statement["Component", "Name"] <> ".store(mask, index2,",
              CText[statement["RHS"]],
              ");",
              ""
            }
          ]
      |>
    |>
  |>]
];

(* The value of each variable of a varlist at the point, read from its storage *)
PointValues[varlist_, storage_, index_] :=
  Table[
    With[{name = ToString[VarHead[var]]},
      "const auto &tmp_" <> name <> " = " <> storage <> name <> "(mask, " <> index <> ");"
    ]
    ,
    {var, varlist}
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

Generate["CarpetXSIMD", "ADM_set_constraint.hxx", {
  Load[ConstraintVarlist, "Out"],
  "",

  "noinline([&]() __attribute__((__flatten__, __hot__)) {",
  "  grid.loop_int_device<0, 0, 0, vsize>(",
  "    grid.nghostzones, [=] ARITH_DEVICE(const PointDesc &p) ARITH_INLINE {",
  "    const vbool mask = mask_for_loop_tail<vbool>(p.i, p.imax);",
  "    const GF3D2index index2(layout2, p.I);",
  "    const GF3D5index index5(layout5, p.I);",
  "",

  PointValues[TmunuVarlist, "gf_", "index2"],
  PointValues[ADMVarlist, "tl_", "index5"],
  PointValues[dADMVarlist, "tl_", "index5"],
  PointValues[ddADMVarlist, "tl_", "index5"],
  "",

  Load[TmunuVarlist, "In"],
  Load[ADMVarlist, "In"],
  Load[Drop[dADMVarlist, {-1}], "Derivs"],

  (* treat dexK separately *)
  Load[#, "Derivs"]& /@ OffDiagonal[dexK],

  Load[ddADMVarlist, "Derivs"],
  "",
  Store[Drop[IntermediateVarlist, {-1}], "Temp"],
  "",

  (* treat DexK separately *)
  Store[#, "Temp"]& /@ OffDiagonal[DexK],

  "",
  Store[MatterVarlist, "Temp"],
  "",
  Store[ConstraintVarlist, "Out"],
  "",
  "  });",
  "});"
}];

(* ::Package:: *)

(* Z4cowGPU_store_derivs_GF3D5.wl *)

(* (c) Liwei Ji, 12/2026 *)

(******************)
(* Configurations *)
(******************)

Needs["xAct`xCoba`", FileNameJoin[{Environment["GENERATO"], "src/Generato.wl"}]]

SetVerbose[False];

SetPrintDate[False];

SetGridPointIndex["[[ijk]]"];

SetTilePointIndex["[[ijk5]]"];

SetTempVariableType["auto"];

(* a rational coefficient is a factor: the RHS scripts and the constraint script set it alike *)
SetRealCoefficients[True];

DefManifold[M3, 3, IndexRange[a, z]];

DefChart[cart, M3, {1, 2, 3}, {X[], Y[], Z[]}, ChartColor -> Blue];


(**********************************)
(* Define Variables and Equations *)
(**********************************)

<<wl/Z4c_vars.wl

EvolVarlist = GridTensors[EvolVars];

(* the derivatives are the arguments of a sink: the frame names them, and no node loads them *)
dEvolVarlist = TempTensors[dEvolVars];

ddEvolVarlist = TempTensors[ddEvolVars];

IntermediateVarlist = TempTensors[IntermediateVars];

(* the contractions are stored on tiles *)
ContractionVarlist = TileTensors[ContractionVars];

<<wl/Z4c_rhs.wl

Module[{Mat, invMat},
  Mat =
    Table[gamt[{ii, -cart}, {jj, -cart}] // ToValues, {ii, 1, 3}, {jj, 1, 3}];
  invMat = Inverse[Mat] /. {1 / Det[Mat] -> 1}; (* det(gamt) = 1 enforced *)
  SetEQNDelayed[invgamt[i_, j_], invMat[[i[[1]], j[[1]]]] // Simplify]
];

invgamtVarlist = Select[IntermediateVarlist, VarHead[#] === invgamt &];

s[n__] := StringJoin[ToString /@ {n}];

(* the components of a symmetric pair of indices, in the order the arrays hold them *)
pairs = {{1, 1}, {1, 2}, {1, 3}, {2, 2}, {2, 3}, {3, 3}};

(* a sink: the device lambda a launcher of FiniteDiffX calls with the derivatives of one field at the point *)
sinkHead[n_, arg_] := {
  "  [=] CCTK_DEVICE(const PointDesc &p,",
  "                  const std::array<std::array<CCTK_REAL, " <> s[n] <> ">, 1> &" <> arg <> ") CCTK_ATTRIBUTE_ALWAYS_INLINE {",
  "const int ijk = layout2.linear(p.i, p.j, p.k);",
  "const int ijk5 = layout5.linear(p.i, p.j, p.k);"
};


(******************)
(* Print to Files *)
(******************)

Generate["CarpetXGPU", "Z4cowGPU_store_derivs_GF3D5.hxx", {
  (* Initialize grid function names: what the statements read at the point, and what they store *)
  Load[Select[EvolVarlist, MemberQ[{gamt, beta}, VarHead[#]] &], "In"],
  Load[ContractionVarlist, "Out"],
  "",

  (* gamt: one kernel pair for each component, whose second kernel stores d_x and trddgamt *)
  Table[
    With[{i = pairs[[a, 1]], j = pairs[[a, 2]]},
      {
        "calc_derivs2nd<0, 0, 0>(grid, layout5, dgf1{tl_dgamt[" <> s[a - 1] <> "]}, layout2, gf1{gf_gamt[" <> s[a - 1] <> "]}, invDxyz, deriv_order,",
        sinkHead[6, "dd"],
        Table["const auto ddgamt" <> s[pairs[[c, 1]], pairs[[c, 2]], i, j] <> " = dd[0][" <> s[c - 1] <> "];", {c, 1, 6}],
        Store[invgamtVarlist, "Temp"],
        Store[trddgamt[{i, -cart}, {j, -cart}], "Out"],
        "});",
        ""
      }
    ],
    {a, 1, 6}
  ],

  (* The probe: the six kernels of exAt as they are today, a second time, under a timer of their own. On this branch only *)
  "profiler.start(PhaseProfiler::probe_exAt_whole);",
  "calcderivs1st(tl_dexAt, gf_exAt);",
  "",
  "profiler.start(PhaseProfiler::probe_exAt_contracted);",
  "",

  (* exAt: one kernel for each component, which stores betadexAt *)
  Table[
    With[{i = pairs[[a, 1]], j = pairs[[a, 2]]},
      {
        "calc_derivs1st<0, 0, 0>(grid, layout2, gf1{gf_exAt[" <> s[a - 1] <> "]}, invDxyz, deriv_order,",
        sinkHead[3, "d"],
        Table["const auto dexAt" <> s[k, i, j] <> " = d[0][" <> s[k - 1] <> "];", {k, 1, 3}],
        Store[betadexAt[{i, -cart}, {j, -cart}], "Out"],
        "});",
        ""
      }
    ],
    {a, 1, 6}
  ]
}];

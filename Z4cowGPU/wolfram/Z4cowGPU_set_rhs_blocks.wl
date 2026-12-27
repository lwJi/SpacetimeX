(* ::Package:: *)

(* Z4cowGPU_set_rhs_blocks.wl *)

(*
    The RHS at one point for the kernel of rhs_in_blocks, which takes the
    derivatives of a field where the statements first read them and stores
    none of them (src/rhs_blocks.hxx). The file is the body of that kernel
    and has no loop: rhs_blocks.hxx pastes it into the loop over the tiles
    of a device and into the loop over the points of a host.

    What the body finds in the function it is pasted into, besides the
    names of rhs_setup.hxx:
      ijk       the index of the point in a grid function
      p         the point, for its coordinates
      store     whether this thread stores what it computes
      stencils  the derivatives and the dissipation of one field at the
                point: stencils.first(pointer) has the members d1, d2, d3
                and diss, and stencils.second(pointer) those and dd11,
                dd12, dd13, dd22, dd23 and dd33

    The value of a field at the point is not kept across a barrier. On a
    device stencils.second ends with one, where the threads of a tile wait
    for each other, and the kernel has a thread's 255 registers nearly
    full there: with a value kept across it the compiler takes the
    stencils of the next field a few loads at a time, and a thread waits
    for memory more often. So the statements that follow a field with
    second derivatives load again what they read, and the first loads of a
    stage stand together after its stencils. Timed on Vista, the RHS took
    7% longer without this.
*)

(******************)
(* Configurations *)
(******************)

Needs["xAct`xCoba`", FileNameJoin[{Environment["GENERATO"], "src/Generato.wl"}]]

SetVerbose[False];

SetPrintDate[False];

(* the file is pasted into two loops *)
SetHeaderGuard[False];

SetGridPointIndex["[[ijk]]"];

SetTempVariableType["auto"];

(* a rational coefficient is a factor, 0.3333333333333333*x for x/3: the RHS scripts and the constraint script set it alike *)
SetRealCoefficients[True];

DefManifold[M3, 3, IndexRange[a, z]];

DefChart[cart, M3, {1, 2, 3}, {X[], Y[], Z[]}, ChartColor -> Blue];


(**********************************)
(* Define Variables and Equations *)
(**********************************)

<<wl/Z4c_vars.wl

dtEvolVarlist = GridTensors[dtEvolVars];

EvolVarlist = GridValues[EvolVars];

(* a derivative and a dissipation are locals, read from the stencils of their field *)
dEvolVarlist = TempTensors[dEvolVars];

ddEvolVarlist = TempTensors[ddEvolVars];

DissVarlist = TempTensors[DissVars];

PackedVarlist = TempTensors[PackedVars];

SumVarlist = TempTensors[SumVars];

ReciprocalVarlist = TempTensors[ReciprocalVars];

IntermediateVarlist = TempTensors[IntermediateVars];

DDVarlist = TempTensors[DDVars];

LapseVarlist = TempTensors[LapseVars];

RVarlist = TempTensors[RVars];

exAtSrcVarlist = TempTensors[exAtSrcVars];

(* The stress-energy tensor and the matter terms are declared and not
   bound: an equation that is printed and still had one of them would stop
   the run. *)

<<wl/Z4c_rhs.wl

<<wl/Packed_rhs.wl

(* A statement of Packed_rhs.wl as a rule from its right-hand side to its
   left, with every index of the statement, free or contracted, a pattern:
     invgamt[l_, m_] ddgamt[-l_, -m_, i_, j_] :> lapgamt[i, j]
   The statement is read from the store of the equations, so it is written
   once. *)
ContractionRule[row_] :=
  Module[{statement = RHSOf[Head[row]] @@ row, indices},
    indices = DeleteDuplicates[UpIndex /@ (List @@ IndicesOf[][statement])];
    With[{pattern = statement /. Thread[indices -> (Pattern[#, Blank[]]& /@ indices)]},
      pattern :> row
    ]
  ];

packed = ContractionRule /@ {lapgamt[i, j], lapbeta[i], ddivbeta[j], advexAt[i, j]};

(* The kernel is for vacuum (the parameter vacuum_rhs): a matter term is
   zero, as a masked constraint is in Z4c_rhs.wl. *)
vacuum = {rho[] -> 0, Sm[_] -> 0, Ss[_, _] -> 0, trSs[] -> 0};

(*
    The stages of the kernel, in its order, and what a statement can first
    read at each: the derivatives the stage takes, the values at the point
    that are loaded for it, and the values that are stored in it. The
    derivatives of a field are 4 or 10 values and are not kept: a term of an
    equation is added to a sum at the first stage that has everything the
    term reads, and what it read can be dropped. The six stages that take
    derivatives are the bundles of the kernel lane of the speed-up patch
    that was sent to us, which was timed on dev before this was written, and
    the fields of a stage are in its order. GtDDU and exAtUU are
    stages of their own, which take no derivative: GtDDD is dropped before
    all of GtDDU is held, and what only the derivatives of beta keep is
    dropped before exAtUU is held.
*)
readable = <|
  "gamt" -> {gamt, beta, dgamt, dissgamt, lapgamt, invgamt, GtDDD, Gt, trGtd},
  "GtDDU" -> {GtDDU},
  "beta" -> {alpha, exKh, exAt, trGt, Theta, dbeta, dissbeta, lapbeta, ddivbeta, exAtUD},
  "exAtUU" -> {exAtUU},
  "W" -> {W, dW, ddW, dissW, invW, dlnW, tDtDW, RtW},
  "alpha" -> {dalpha, ddalpha, dissalpha, dlnWdalpha, DDalpha},
  "Kh" -> {dexKh, dissexKh, dtrGt, disstrGt, dTheta, dissTheta, R, invgam, trR, exAtSrc, trexAtSrc},
  "At" -> {advexAt}
|>;

stages = Keys[readable];

stageof = Association[MapIndexed[Function[{heads, at}, Thread[heads -> First[at]]], Values[readable]]];

TensorsOf[expr_] :=
  DeleteDuplicates[Cases[expr, head_Symbol[___] /; xTensorQ[head] :> head, {0, Infinity}]];

(* The terms of an equation by the stage each is added at: the last of the
   stages of what the term reads. A tensor without a stage is one the
   kernel has no value for, so the script stops there. *)
Staged[name_String, expr_] :=
  Module[{expanded = Expand[expr], terms},
    TestEQN[SubsetQ[Keys[stageof], TensorsOf[expanded]], "every tensor of " <> name <> " has a stage"];
    terms = If[Head[expanded] === Plus, List @@ expanded, {expanded}];
    KeySortBy[
      GroupBy[terms, Function[term, stages[[Max[1, Lookup[stageof, TensorsOf[term]]]]]] -> Identity, Total],
      Function[stage, First[FirstPosition[stages, stage]]]
    ]
  ];

(* The equations of Z4c_rhs.wl with the contractions in place of what they
   contract and with the dissipation, which is a term of each time
   derivative as on the stored path (Z4cowGPU_set_rhs_GF3D5.wl); that of
   exAt goes into advexAt with the advection. R is taken with Rt in it, so
   that the terms of Rt are added where they can be. *)
partsR = Staged["R", RHSOf[R][i, j] /. Rt[k_, l_] :> RHSOf[Rt][k, l] /. packed];

partsgamt = Staged["dtgamt", RHSOf[dtgamt][i, j] + dissgamt[i, j]];

partsexKh = Staged["dtexKh", RHSOf[dtexKh][] + dissexKh[] /. vacuum];

partsexAt = Staged["dtexAt", (RHSOf[dtexAt][i, j] + dissexAt[i, j]) /. packed];

partstrGt = Staged["dttrGt", (RHSOf[dttrGt][i] /. packed) + disstrGt[i] /. vacuum];

partsTheta = Staged["dtTheta", RHSOf[dtTheta][] + dissTheta[] /. vacuum];

(* Each rule took what it is for: a rule that matched nothing would leave
   the equation as it was stated. *)
TestEQN[FreeQ[partsR, ddgamt | Rt] && !FreeQ[partsR, lapgamt], "R has the terms of Rt, with lapgamt for ddgamt"];

TestEQN[FreeQ[partstrGt, ddbeta] && !FreeQ[partstrGt, lapbeta] && !FreeQ[partstrGt, ddivbeta], "dttrGt has lapbeta and ddivbeta for ddbeta"];

TestEQN[FreeQ[partsexAt, dexAt | dissexAt] && !FreeQ[partsexAt, advexAt], "dtexAt has advexAt for dexAt and dissexAt"];

TestEQN[FreeQ[{partsexKh, partstrGt, partsTheta}, rho | Sm | Ss | trSs], "no sum has a matter term"];

(* The stages the program below prints for each sum are the ones that have
   terms: a stage with terms that is not printed would lose them. *)
TestEQN[Keys[partsR] === {"gamt", "GtDDU", "W", "Kh"}, "R is summed at gamt, GtDDU, W and Kh"];

TestEQN[Keys[partsgamt] === {"gamt", "beta"}, "dtgamt is summed at gamt and beta"];

TestEQN[Keys[partsexKh] === {"beta", "exAtUU", "Kh"}, "dtexKh is summed at beta, exAtUU and Kh"];

TestEQN[Keys[partsexAt] === {"beta", "Kh", "At"}, "dtexAt is summed at beta, Kh and At"];

TestEQN[Keys[partstrGt] === {"beta", "exAtUU", "W", "alpha", "Kh"}, "dttrGt is summed at beta, exAtUU, W, alpha and Kh"];

TestEQN[Keys[partsTheta] === {"beta", "exAtUU", "Kh"}, "dtTheta is summed at beta, exAtUU and Kh"];

(* A sum under the name of each stage that adds to it, and the time
   derivative under the name of the last stage, where it is the sum and the
   last terms. R is its own sum. *)
Scan[Function[stage, SetEQN[{SuffixName -> stage}, R[i_, j_], partsR[stage]]], Keys[partsR]];

SetEQN[{SuffixName -> "gamt"}, sumgamt[i_, j_], partsgamt["gamt"]];

SetEQN[{SuffixName -> "beta"}, dtgamt[i_, j_], sumgamt[i, j] + partsgamt["beta"]];

Scan[Function[stage, SetEQN[{SuffixName -> stage}, sumexKh[], partsexKh[stage]]], {"beta", "exAtUU"}];

SetEQN[{SuffixName -> "Kh"}, dtexKh[], sumexKh[] + partsexKh["Kh"]];

Scan[Function[stage, SetEQN[{SuffixName -> stage}, sumexAt[i_, j_], partsexAt[stage]]], {"beta", "Kh"}];

SetEQN[{SuffixName -> "At"}, dtexAt[i_, j_], sumexAt[i, j] + partsexAt["At"]];

Scan[Function[stage, SetEQN[{SuffixName -> stage}, sumtrGt[i_], partstrGt[stage]]], {"beta", "exAtUU", "W", "alpha"}];

SetEQN[{SuffixName -> "Kh"}, dttrGt[i_], sumtrGt[i] + partstrGt["Kh"]];

Scan[Function[stage, SetEQN[{SuffixName -> stage}, sumTheta[], partsTheta[stage]]], {"beta", "exAtUU"}];

SetEQN[{SuffixName -> "Kh"}, dtTheta[], sumTheta[] + partsTheta["Kh"]];

(* The three time derivatives that are stored at the stage of their own
   field, whole *)
SetEQN[{SuffixName -> "WithDiss"}, dtW[], RHSOf[dtW][] + dissW[]];

SetEQN[{SuffixName -> "WithDiss"}, dtalpha[], RHSOf[dtalpha][] + dissalpha[]];

SetEQN[{SuffixName -> "WithDiss"}, dtbeta[i_], RHSOf[dtbeta][i] + dissbeta[i]];

SetEQN[{SuffixName -> "Vacuum"}, exAtSrc[i_, j_], RHSOf[exAtSrc][i, j] /. vacuum];

Module[{Mat, invMat},
  Mat =
    Table[gamt[{ii, -cart}, {jj, -cart}] // ToValues, {ii, 1, 3}, {jj, 1, 3}];
  invMat = Inverse[Mat] /. {1 / Det[Mat] -> 1}; (* det(gamt) = 1 enforced *)
  (* SetEQNDelayed[detinvgamt[], 1 / Det[Mat] // Simplify]; *)
  SetEQNDelayed[invgamt[i_, j_], invMat[[i[[1]], j[[1]]]] // Simplify]
];


(***************)
(* The backend *)
(***************)

(*
    CarpetXGPU, and what this kernel has that no other has:

      "First", "Second"   the stencils of one component of a field at the
                          point, as a local st_<component>. The handwritten
                          kernel takes them; "Second" has the second
                          derivatives too
      "Stencil"           a derivative, read from the stencils of the
                          component it differentiates, which its variable
                          declares
      "In"                the value of a field at the point. It is not
                          const for a field of $LoadedAgain
      "Again"             the value of such a field, loaded again
      "Begin"             a sum is declared with its first terms; "AddTo"
                          adds to it
      "Out"               a store is under `store`: on a device a thread of
                          a tile that reaches past the box computes a point
                          that another tile stores
*)
(* The fields whose value at the point a stage loads again, by the name of
   their variable. A load with "Again" of any other field does not compile:
   its value is const. *)
$LoadedAgain = {"W", "gamt", "exKh", "Theta", "alpha", "beta"};

With[
  {
    stencilsOf =
      Function[kind,
        Function[statement,
          {
            "const auto st_" <> statement["Component", "Name"]
            <> " = stencils." <> kind <> "(p_" <> statement["Component", "Name"] <> " + ijk);"
          }
        ]
      ],
    fromStencils =
      Function[statement,
        {
          "const auto " <> statement["Component", "Name"]
          <> " = st_" <> BaseComponent[statement["Component"], statement["Base"]]["Name"]
          <> "." <> StringRepeat["d", statement["Variable", "Order"]]
          <> StringJoin[ToString /@ statement["Component", "Directions"]] <> ";"
        }
      ],
    valueFirst =
      Function[statement,
        {
          If[MemberQ[$LoadedAgain, statement["Variable", "Name"]], "", "const "]
          <> "auto " <> statement["Component", "Name"]
          <> " = p_" <> CText[statement["Component", "Expr"]] <> ";"
        }
      ],
    valueAgain =
      Function[statement,
        {statement["Component", "Name"] <> " = p_" <> CText[statement["Component", "Expr"]] <> ";"}
      ],
    storeIf =
      Function[statement,
        {"if (store)", CText[statement["Component", "Expr"]], "=", RHSText[statement], ";", ""}
      ]
  },
  DefineBackend["Z4cowGPUBlocks", <|
    "Extends" -> "CarpetXGPU",
    "Load" -> <|
      "In" -> <|"GridValue" -> valueFirst|>,
      "Again" -> <|"GridValue" -> valueAgain|>,
      "First" -> <|"GridValue" -> stencilsOf["first"]|>,
      "Second" -> <|"GridValue" -> stencilsOf["second"]|>,
      "Stencil" -> <|"Temp" -> Requires["DerivativeOf", fromStencils]|>
    |>,
    "Store" -> <|
      "Out" -> <|"Grid" -> storeIf|>,
      "Begin" -> <|"Temp" -> DeclareAssignPlain|>
    |>
  |>]
];


(******************)
(* Print to Files *)
(******************)

gamtAtPoint = Take[EvolVarlist, {2}];

betaAtPoint = Take[EvolVarlist, {8}];

NameOf[component_] :=
  FindComponent[DeclaredVariable[Head[component]], component]["Name"];

(* One component of a field: its stencils, its derivatives and its
   dissipation. The variable of a dissipation declares no relation to its
   field, so the two are paired here, as rhs.cxx pairs them on the stored
   path. ddfield is None for a field whose second derivatives no equation
   reads. atPoint is the loads of values at the point that stand right after
   the stencils: what the statements up to the next field read. *)
Field[field_, dfield_, ddfield_, dissfield_, indices_List, atPoint_List: {}] :=
  {
    Load[field @@ indices, If[ddfield === None, "First", "Second"]],
    atPoint,
    Table[Load[dfield @@ Prepend[indices, {k, -cart}], "Stencil"], {k, 3}],
    If[ddfield === None,
      {}
      ,
      Table[Load[ddfield @@ Join[{{l, -cart}, {m, -cart}}, indices], "Stencil"], {l, 3}, {m, l, 3}]
    ],
    "const auto " <> NameOf[dissfield @@ indices] <> " = st_" <> NameOf[field @@ indices] <> ".diss;"
  };

Generate["Z4cowGPUBlocks", "Z4cowGPU_set_rhs_blocks.hxx", {
  Load[dtEvolVarlist, "Out"],
  Load[EvolVarlist, "Pointer"],
  "",

  (* The stage gamt. The second derivatives of a component are contracted
     and the advection of the component is taken before the next component
     has its stencils. *)
  (* invgamt *)
  Store[Take[IntermediateVarlist, {2}], "Temp"],
  Table[
    {
      (* beta, for the advection *)
      Field[gamt, dgamt, ddgamt, dissgamt, {{a, -cart}, {b, -cart}},
        {Load[betaAtPoint, If[a == 1 && b == 1, "In", "Again"]]}
      ],
      Store[lapgamt[{a, -cart}, {b, -cart}], "Temp"],
      Store[sumgamt[{a, -cart}, {b, -cart}], "Begin", SuffixName -> "gamt"]
    },
    {a, 3}, {b, a, 3}
  ],
  (* GtDDD, and then Gt and trGtd *)
  Store[Take[IntermediateVarlist, {4}], "Temp"],
  Store[Take[IntermediateVarlist, {6, 7}], "Temp"],
  Store[Take[RVarlist, {3}], "Begin", SuffixName -> "gamt"],
  "",

  (* The stage GtDDU *)
  Store[Take[IntermediateVarlist, {5}], "Temp"],
  Store[Take[RVarlist, {3}], "AddTo", SuffixName -> "GtDDU"],
  "",

  (* The stage beta *)
  Table[
    {
      (* After the last component come the statements up to the stage W.
         Their first loads are in the order the statements read them. *)
      Field[beta, dbeta, ddbeta, dissbeta, {{a, cart}},
        If[a == 3,
          {
            Load[exAt[{1, -cart}, {1, -cart}], "In"],
            Load[alpha[], "In"],
            Table[Load[exAt[{b, -cart}, {c, -cart}], "In"], {b, 3}, {c, If[b == 1, 2, b], 3}],
            Table[Load[trGt[{b, cart}], "In"], {b, 3}],
            Load[exKh[], "In"],
            Load[Theta[], "In"],
            Load[gamtAtPoint, "Again"],
            Load[betaAtPoint, "Again"]
          }
          ,
          {}
        ]
      ],
      Store[lapbeta[{a, cart}], "Temp"]
    },
    {a, 3}
  ],
  (* ddivbeta *)
  Store[Take[PackedVarlist, {3}], "Temp"],
  (* dtgamt *)
  Store[Take[dtEvolVarlist, {2}], "Out", SuffixName -> "beta"],
  "const CCTK_REAL ceta = calceta(p.x, p.y, p.z);",
  "",
  (* dtbeta *)
  Store[Take[dtEvolVarlist, {8}], "Out", SuffixName -> "WithDiss"],
  (* sumtrGt, sumexKh and sumTheta *)
  Store[Take[SumVarlist, {4}], "Begin", SuffixName -> "beta"],
  Store[Take[SumVarlist, {2}], "Begin", SuffixName -> "beta"],
  Store[Take[SumVarlist, {5}], "Begin", SuffixName -> "beta"],
  (* exAtUD, and sumexAt *)
  Store[Take[IntermediateVarlist, {8}], "Temp"],
  Store[Take[SumVarlist, {3}], "Begin", SuffixName -> "beta"],
  "",

  (* The stage exAtUU *)
  Store[Take[IntermediateVarlist, {9}], "Temp"],
  Store[Take[SumVarlist, {2}], "AddTo", SuffixName -> "exAtUU"],
  Store[Take[SumVarlist, {5}], "AddTo", SuffixName -> "exAtUU"],
  Store[Take[SumVarlist, {4}], "AddTo", SuffixName -> "exAtUU"],
  "",

  (* The stage W *)
  Field[W, dW, ddW, dissW, {},
    {
      Load[W[], "In"],
      Load[betaAtPoint, "Again"],
      Load[alpha[], "Again"],
      Load[exKh[], "Again"],
      Load[Theta[], "Again"],
      Load[gamtAtPoint, "Again"]
    }
  ],
  (* dtW *)
  Store[Take[dtEvolVarlist, {1}], "Out", SuffixName -> "WithDiss"],
  (* invW, dlnW, tDtDW and RtW *)
  Store[Take[ReciprocalVarlist, {1}], "Temp"],
  Store[Take[IntermediateVarlist, {1}], "Temp"],
  Store[DDVarlist, "Temp"],
  Store[Take[RVarlist, {1}], "Temp"],
  Store[Take[RVarlist, {3}], "AddTo", SuffixName -> "W"],
  Store[Take[SumVarlist, {4}], "AddTo", SuffixName -> "W"],
  "",

  (* The stage alpha *)
  Field[alpha, dalpha, ddalpha, dissalpha, {},
    {
      Load[betaAtPoint, "Again"],
      Load[alpha[], "Again"],
      Load[exKh[], "Again"],
      Load[gamtAtPoint, "Again"]
    }
  ],
  (* dtalpha *)
  Store[Take[dtEvolVarlist, {7}], "Out", SuffixName -> "WithDiss"],
  (* dlnWdalpha and DDalpha *)
  Store[LapseVarlist, "Temp"],
  Store[Take[SumVarlist, {4}], "AddTo", SuffixName -> "alpha"],
  "",

  (* The stage Kh: the fields exKh, trGt and Theta *)
  Field[exKh, dexKh, None, dissexKh, {}],
  Table[Field[trGt, dtrGt, None, disstrGt, {{a, cart}}], {a, 3}],
  (* W was last loaded before the barrier of alpha *)
  Field[Theta, dTheta, None, dissTheta, {}, {Load[W[], "Again"]}],
  Store[Take[RVarlist, {3}], "AddTo", SuffixName -> "Kh"],
  (* invgam and trR *)
  Store[Take[IntermediateVarlist, {3}], "Temp"],
  Store[Take[RVarlist, {4}], "Temp"],
  (* exAtSrc and trexAtSrc *)
  Store[Take[exAtSrcVarlist, {1}], "Temp", SuffixName -> "Vacuum"],
  Store[Take[exAtSrcVarlist, {2}], "Temp"],
  (* dtexKh, dtTheta and dttrGt *)
  Store[Take[dtEvolVarlist, {3}], "Out", SuffixName -> "Kh"],
  Store[Take[dtEvolVarlist, {6}], "Out", SuffixName -> "Kh"],
  Store[Take[dtEvolVarlist, {5}], "Out", SuffixName -> "Kh"],
  Store[Take[SumVarlist, {3}], "AddTo", SuffixName -> "Kh"],
  "",

  (* The stage At. The six components have their stencils before the first
     of them is stored. With a store between two components the compiled
     kernel had the loads of the second behind the store, and so the
     stencils of one component at a time on their way from memory. *)
  Table[Field[exAt, dexAt, None, dissexAt, {{a, -cart}, {b, -cart}}], {a, 3}, {b, a, 3}],
  Table[
    {
      Store[advexAt[{a, -cart}, {b, -cart}], "Temp"],
      Store[dtexAt[{a, -cart}, {b, -cart}], "Out", SuffixName -> "At"]
    },
    {a, 3}, {b, a, 3}
  ]
}];

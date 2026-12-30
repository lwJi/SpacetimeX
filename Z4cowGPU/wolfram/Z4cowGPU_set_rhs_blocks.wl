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

    The value of a field at the point is loaded once and kept to its last
    read, across the barriers between. On a device stencils.second ends
    with a barrier, where the threads of a tile wait for each other, and
    the kernel has a thread's 255 registers nearly full there: the
    compiler takes the stencils of a field in several groups of loads, and
    a thread waits for memory once a group. Loading a value again after a
    barrier does not take it out of the registers: the compiled kernel
    then keeps the address of the load across the barrier, which is as
    large as the value. Timed on Vista, the RHS took 2% longer with gamt,
    beta, alpha, exKh and Theta loaded again after the barriers they are
    kept across here. W is still loaded again where the stencils of Theta
    are taken: timed without that load, the RHS took 0.6% longer. The
    first loads of a stage stand together after its stencils. The script
    stops when the fields kept across a barrier are not those of
    $KeptAcrossBarriers below, which are those of the kernel that was
    timed.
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

(* Derivatives and dissipation are locals, read from the stencils of their field. *)
temporaries = TempTensors[Join[
  dEvolVars, ddEvolVars, DissVars, PackedVars, SumVars, ReciprocalVars,
  IntermediateVars, DDVars, LapseVars, RVars, exAtSrcVars
]];

(* Refer to tensors by name, independently of declaration order. *)
specs = Association[(VarHead[#] -> #)& /@ Join[EvolVarlist, dtEvolVarlist, temporaries]];
Vars[heads__] := Lookup[specs, {heads}];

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
  Module[{expanded = Expand[expr], terms, stageNumber},
    TestEQN[SubsetQ[Keys[stageof], TensorsOf[expanded]], "every tensor of " <> name <> " has a stage"];
    terms = If[Head[expanded] === Plus, List @@ expanded, {expanded}];
    stageNumber[term_] := Max[1, Lookup[stageof, TensorsOf[term]]];
    KeyMap[stages[[#]]&, KeySort[GroupBy[terms, stageNumber, Total]]]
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

(* Each component has one ordered sequence of contributions. PlanSum
   defines their equations and gives each a Store. Only a time derivative
   writes its final contribution to the grid. R stays in its temporary. *)
ComponentsOf[head_] := Lookup[DeclaredVariable[head]["Components"], "Comp"];

PlanSum[result_, sum_, parts_] :=
  Module[{out = Head[result], order = Keys[parts], indices, lhs, step},
    indices = List @@ result;
    lhs = Pattern[#, Blank[]]& /@ indices;
    step[stage_] :=
      Module[{write = out =!= sum && stage === Last[order], target, mode, rhs},
        target = If[write, out, sum];
        mode = Which[write, "Out", stage === First[order], "Begin", True, "AddTo"];
        rhs = parts[stage] + If[write && stage =!= First[order], sum @@ indices, 0];
        SetEQN[{SuffixName -> stage}, target @@ lhs, rhs];
        Map[Function[component,
          Contribution[component, stage] -> Store[target @@ component, mode, SuffixName -> stage]
        ], ComponentsOf[out]]
      ];
    Catenate[step /@ order]
  ];

plan = Join[
  PlanSum[R[i, j], R, partsR],
  PlanSum[dtgamt[i, j], sumgamt, partsgamt],
  PlanSum[dtexKh[], sumexKh, partsexKh],
  PlanSum[dtexAt[i, j], sumexAt, partsexAt],
  PlanSum[dttrGt[i], sumtrGt, partstrGt],
  PlanSum[dtTheta[], sumTheta, partsTheta]
];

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
$LoadedAgain = {"W"};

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

(* A whole tensor contributes in component order unless its components
   are interleaved with the stencils, as for gamt and exAt. *)
Contribution[head_Symbol, stage_] := Contribution[#, stage]& /@ ComponentsOf[head];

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

program = {
  Load[dtEvolVarlist, "Out"],
  Load[EvolVarlist, "Pointer"],
  "",

  (* The stage gamt. The second derivatives of a component are contracted
     before the next component has its stencils. The advection of the six
     is taken after the last, with one load of beta, as the kernel lane of
     the patch takes it. *)
  Store[Vars[invgamt], "Temp"],
  Table[
    {
      Field[gamt, dgamt, ddgamt, dissgamt, {{a, -cart}, {b, -cart}}],
      Store[lapgamt[{a, -cart}, {b, -cart}], "Temp"]
    },
    {a, 3}, {b, a, 3}
  ],
  Load[Vars[beta], "In"],
  Contribution[dtgamt, "gamt"],
  Store[Vars[GtDDD, Gt, trGtd], "Temp"],
  Contribution[R, "gamt"],
  "",

  (* The stage GtDDU *)
  Store[Vars[GtDDU], "Temp"],
  Contribution[R, "GtDDU"],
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
            Load[Vars[trGt, exKh, Theta], "In"]
          }
          ,
          {}
        ]
      ],
      Store[lapbeta[{a, cart}], "Temp"]
    },
    {a, 3}
  ],
  Store[Vars[ddivbeta], "Temp"],
  Contribution[dtgamt, "beta"],
  "const CCTK_REAL ceta = calceta(p.x, p.y, p.z);",
  "",
  Store[Vars[dtbeta], "Out", SuffixName -> "WithDiss"],
  Contribution[dttrGt, "beta"],
  Contribution[dtexKh, "beta"],
  Contribution[dtTheta, "beta"],
  Store[Vars[exAtUD], "Temp"],
  Contribution[dtexAt, "beta"],
  "",

  (* The stage exAtUU *)
  Store[Vars[exAtUU], "Temp"],
  Contribution[dtexKh, "exAtUU"],
  Contribution[dtTheta, "exAtUU"],
  Contribution[dttrGt, "exAtUU"],
  "",

  (* The stage W *)
  Field[W, dW, ddW, dissW, {}, {Load[W[], "In"]}],
  Store[Vars[dtW], "Out", SuffixName -> "WithDiss"],
  Store[Vars[invW, dlnW, tDtDW, RtW], "Temp"],
  Contribution[R, "W"],
  Contribution[dttrGt, "W"],
  "",

  (* The stage alpha *)
  Field[alpha, dalpha, ddalpha, dissalpha, {}],
  Store[Vars[dtalpha], "Out", SuffixName -> "WithDiss"],
  Store[Vars[dlnWdalpha, DDalpha], "Temp"],
  Contribution[dttrGt, "alpha"],
  "",

  (* The stage Kh: the fields exKh, trGt and Theta *)
  Field[exKh, dexKh, None, dissexKh, {}],
  Table[Field[trGt, dtrGt, None, disstrGt, {{a, cart}}], {a, 3}],
  (* W was last loaded before the barrier of alpha *)
  Field[Theta, dTheta, None, dissTheta, {}, {Load[W[], "Again"]}],
  Contribution[R, "Kh"],
  Store[Vars[invgam, trR], "Temp"],
  Store[Vars[exAtSrc], "Temp", SuffixName -> "Vacuum"],
  Store[Vars[trexAtSrc], "Temp"],
  Contribution[dtexKh, "Kh"],
  Contribution[dtTheta, "Kh"],
  Contribution[dttrGt, "Kh"],
  Contribution[dtexAt, "Kh"],
  "",

  (* The stage At. The six components have their stencils before the first
     of them is stored. With a store between two components the compiled
     kernel had the loads of the second behind the store, and so the
     stencils of one component at a time on their way from memory. *)
  Table[Field[exAt, dexAt, None, dissexAt, {{a, -cart}, {b, -cart}}], {a, 3}, {b, a, 3}],
  Table[
    {
      Store[advexAt[{a, -cart}, {b, -cart}], "Temp"],
      Contribution[dtexAt[{a, -cart}, {b, -cart}], "At"]
    },
    {a, 3}, {b, a, 3}
  ]
};

(* The kernel may interleave different sums freely. Within a component
   it must use each contribution exactly once, in the order of Staged. *)
expected = GroupBy[First /@ plan, First -> Last];
scheduled = GroupBy[Cases[program, _Contribution, Infinity], First -> Last];

Scan[Function[component,
  TestEQN[scheduled[component] === expected[component],
    "stages of " <> ToString[component, InputForm] <> " match its equation"]
], Union[Keys[expected], Keys[scheduled]]];

nodes = Flatten[program /. plan];

(* The components a node is about, as Generate reads its subject: every
   component of each variable of a varlist, or the one component. *)
ComponentsIn[varlist_List] := Catenate[ComponentsOf[VarHead[#]]& /@ varlist];

ComponentsIn[component_] := {component};

(* The values at the point that a statement reads: the ones Generate would
   load for it, asked of the right-hand side as Generate evaluates it
   (PlaceValueLoads in Generato's Program.wl). *)
pointValues = Catenate[DeclaredVariable[VarHead[#]]["Components"]& /@ EvolVarlist];

ReadsOf[component_, suffix_String] :=
  With[{value = ComputeRHSValue[cart, component, suffix, GetSimplifyEquation[]]},
    Lookup[Select[pointValues, !FreeQ[value, Verbatim[#["Expr"]]]&], "Comp", {}]
  ];

(* The fields whose value at the point is in a register across the barriers
   of a field, by the field whose stencils end with the barrier: a value is
   kept across a barrier when it was loaded or read before it and is read
   after it with no load between. These are the ones of the kernel that
   was timed. A statement that reads one more value after a barrier, or a
   load "Again" more or less, changes what the registers hold where the
   stencils are taken, and no build without a device can tell: there the
   statements give the same numbers either way. *)
$KeptAcrossBarriers = <|
  gamt -> {gamt},
  beta -> {gamt, beta},
  W -> {gamt, beta, alpha, exKh, Theta},
  alpha -> {gamt, beta, alpha, exKh}
|>;

(* What the program keeps, in the form of $KeptAcrossBarriers. A "Second"
   ends with the barrier, an "In" or an "Again" loads, and a statement that
   reads a value nothing has loaded gets its load from Generate, where it
   stands. *)
KeptAcrossBarriers[program_List] :=
  Module[{events, held, read, kept},
    events = Catenate[Replace[program, {
      Load[subject_, "Second"] :> {{"Barrier", ComponentsIn[subject]}},
      Load[subject_, "In" | "Again"] :> {{"Load", ComponentsIn[subject]}},
      Store[subject_, _String, options___] :>
        Map[
          {"Read", ReadsOf[#, OptionValue[Store, {options}, SuffixName]]}&,
          ComponentsIn[subject]
        ],
      _ :> {}
    }, {1}]];
    (* held[[k]]: the values loaded or read before event k *)
    held = FoldList[
      Function[{values, event}, If[First[event] === "Barrier", values, Union[values, Last[event]]]],
      {}, events
    ];
    (* read[[k]]: the values that are read, at event k or after it, before
       they are loaded *)
    read = Reverse[FoldList[
      Function[{values, event},
        Switch[First[event],
          "Read", Union[values, Last[event]],
          "Load", Complement[values, Last[event]],
          _, values
        ]
      ],
      {}, Reverse[events]
    ]];
    kept = MapIndexed[
      Function[{event, at},
        If[First[event] === "Barrier",
          Head[First[Last[event]]] -> Intersection[held[[First[at]]], read[[First[at] + 1]]]
          ,
          Nothing
        ]
      ],
      events
    ];
    Merge[kept, Union[Head /@ Catenate[#]]&]
  ];

kept = KeptAcrossBarriers[nodes];

TestEQN[KeySort[kept] === KeySort[Union /@ $KeptAcrossBarriers],
  "the fields kept across a barrier are those of $KeptAcrossBarriers"
  <> If[KeySort[kept] === KeySort[Union /@ $KeptAcrossBarriers],
    ""
    ,
    " (kept: "
    <> StringRiffle[
      KeyValueMap[
        Function[{field, values},
          If[values === {}, "nothing", StringRiffle[ToString /@ values, ", "]] <> " across " <> ToString[field]
        ],
        kept
      ],
      "; "
    ]
    <> ")"
  ]
];

Generate["Z4cowGPUBlocks", "Z4cowGPU_set_rhs_blocks.hxx", nodes];

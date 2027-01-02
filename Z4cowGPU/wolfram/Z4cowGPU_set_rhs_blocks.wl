(* ::Package:: *)

(* Z4cowGPU_set_rhs_blocks.wl *)

(*
    The RHS at one point for the kernel of rhs_in_blocks, which takes the
    derivatives of a field where the statements first read them and stores
    none of them. The file has no loop: it is the body of the lambda that
    Z4cowGPU_RHS (src/rhs.cxx) hands to Blocks::loop of FiniteDiffX, which
    calls it over the tiles of a device or over the points of a host.

    The body reads ijk, p, store and stencils, which are the parameters of
    that lambda. The head of finitediffx_blocks.hxx (FiniteDiffX) says what
    stands behind each of the four and what the statements must hold to.
    What only this script adds to them:
      the names in Z4cowGPU_RHS   the pointers gf_<variable> to the grid
                                  functions, the constants ckappa1,
                                  ckappa2, cmuL and cmuS, and calceta,
                                  which the line of ceta below calls with
                                  the coordinates of p
      Power                       of CFormX, which rhs.cxx has in scope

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
    first loads of a stage stand together after its stencils. Generate
    stops when the fields kept across a barrier are not those of
    KeptAcrossBarriers below, which are those of the kernel that was
    timed.
*)

(******************)
(* Configurations *)
(******************)

Needs["xAct`xCoba`", FileNameJoin[{Environment["GENERATO"], "src/Generato.wl"}]]

SetVerbose[False];

SetPrintDate[False];

(* the file is the body of a lambda *)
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

(* The stress-energy tensor and the matter terms are declared and not
   bound: an equation that is printed and still had one of them would stop
   the run. *)

<<wl/Z4c_rhs.wl

<<wl/Packed_rhs.wl

(* Each statement of Packed_rhs.wl as a rule from its right-hand side to
   its left, which puts the contracted value where an equation has the
   contraction:
     invgamt[l_, m_] ddgamt[-l_, -m_, i_, j_] :> lapgamt[i, j]
   The statement is read from the store of the equations, so it is written
   once. *)
packed = ContractionRule /@ {lapgamt[i, j], lapbeta[i], ddivbeta[j], advexAt[i, j]};

(* The kernel is for vacuum (the parameter vacuum_rhs): a matter term is
   zero, as a masked constraint is in Z4c_rhs.wl. *)
vacuum = {rho[] -> 0, Sm[_] -> 0, Ss[_, _] -> 0, trSs[] -> 0};

(*
    The stages of the kernel, each a block of nodes under its name: a list
    of rules, which keeps two stages of one name for OrderedStages to stop
    at, where an association would keep the later and say nothing. The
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

(* A Contribution node is one part of an equation that is stored in parts,
   the part at the stage of its block: of a whole tensor, in component
   order, or of one component where the components are interleaved with
   the stencils, as for exAt. Different sums are interleaved freely. Within
   a component Generate stops unless each part is stored once, in the order
   of the stages.
   A Field node is one component of a field: its stencils, its derivatives
   and its dissipation, which Generate finds from their declarations in
   wl/Z4c_vars.wl. The stencils have the second derivatives where one of
   the field is bound, which is where an equation reads one. The loads a
   node is handed are those of values at the point that stand right after
   the stencils: what the statements up to the next field read. *)
stages = {
  (* The stage gamt. The second derivatives of a component are contracted
     before the next component has its stencils. The advection of the six
     is taken after the last, with one load of beta, as the kernel lane of
     the patch takes it. *)
  "gamt" -> {
    Store[invgamt, "Temp"],
    Table[
      {
        Field[gamt[{a, -cart}, {b, -cart}]],
        Store[lapgamt[{a, -cart}, {b, -cart}], "Temp"]
      },
      {a, 3}, {b, a, 3}
    ],
    Load[beta, "In"],
    Contribution[dtgamt],
    Store[{GtDDD, Gt, trGtd}, "Temp"],
    Contribution[R],
    ""
  },

  (* The stage GtDDU *)
  "GtDDU" -> {
    Store[GtDDU, "Temp"],
    Contribution[R],
    ""
  },

  (* The stage beta *)
  "beta" -> {
    Table[
      {
        (* After the last component come the statements up to the stage W.
           Their first loads are in the order the statements read them. *)
        Field[beta[{a, cart}],
          If[a == 3,
            {
              Load[exAt[{1, -cart}, {1, -cart}], "In"],
              Load[alpha[], "In"],
              Table[Load[exAt[{b, -cart}, {c, -cart}], "In"], {b, 3}, {c, If[b == 1, 2, b], 3}],
              Load[{trGt, exKh, Theta}, "In"]
            }
            ,
            {}
          ]
        ],
        Store[lapbeta[{a, cart}], "Temp"]
      },
      {a, 3}
    ],
    Store[ddivbeta, "Temp"],
    Contribution[dtgamt],
    "const CCTK_REAL ceta = calceta(p.x, p.y, p.z);",
    "",
    Store[dtbeta, "Out", SuffixName -> "WithDiss"],
    Contribution[dttrGt],
    Contribution[dtexKh],
    Contribution[dtTheta],
    Store[exAtUD, "Temp"],
    Contribution[dtexAt],
    ""
  },

  (* The stage exAtUU *)
  "exAtUU" -> {
    Store[exAtUU, "Temp"],
    Contribution[dtexKh],
    Contribution[dtTheta],
    Contribution[dttrGt],
    ""
  },

  (* The stage W *)
  "W" -> {
    Field[W[], {Load[W[], "InAgain"]}],
    Store[dtW, "Out", SuffixName -> "WithDiss"],
    Store[{invW, dlnW, tDtDW, RtW}, "Temp"],
    Contribution[R],
    Contribution[dttrGt],
    ""
  },

  (* The stage alpha *)
  "alpha" -> {
    Field[alpha[]],
    Store[dtalpha, "Out", SuffixName -> "WithDiss"],
    Store[{dlnWdalpha, DDalpha}, "Temp"],
    Contribution[dttrGt],
    ""
  },

  (* The stage Kh: the fields exKh, trGt and Theta *)
  "Kh" -> {
    Field[exKh[]],
    Table[Field[trGt[{a, cart}]], {a, 3}],
    (* W was last loaded before the barrier of alpha *)
    Field[Theta[], {Load[W[], "Again"]}],
    Contribution[R],
    Store[{invgam, trR}, "Temp"],
    Store[exAtSrc, "Temp", SuffixName -> "Vacuum"],
    Store[trexAtSrc, "Temp"],
    Contribution[dtexKh],
    Contribution[dtTheta],
    Contribution[dttrGt],
    Contribution[dtexAt],
    ""
  },

  (* The stage At. The six components have their stencils before the first
     of them is stored. With a store between two components the compiled
     kernel had the loads of the second behind the store, and so the
     stencils of one component at a time on their way from memory. *)
  "At" -> {
    Table[Field[exAt[{a, -cart}, {b, -cart}]], {a, 3}, {b, a, 3}],
    Table[
      {
        Store[advexAt[{a, -cart}, {b, -cart}], "Temp"],
        Contribution[dtexAt[{a, -cart}, {b, -cart}]]
      },
      {a, 3}, {b, a, 3}
    ]
  }
};

(* The order of the stages, stated once: the program has the blocks in it,
   and the stage table follows the program. It is the order of the kernel
   that was timed. *)
order = {"gamt", "GtDDU", "beta", "exAtUU", "W", "alpha", "Kh", "At"};

program = {
  Load[dtEvolVarlist, "Out"],
  Load[EvolVarlist, "Pointer"],
  "",
  (* the stages in that order: OrderedStages stops unless order names
     every stage once, and at two stages of one name *)
  OrderedStages[stages, order]
};

(*
    What a statement can first read at each stage: the derivatives the
    stage takes, the values at the point that are loaded for it, and the
    values that are stored in it. StageTable reads it from the blocks, so
    it is written nowhere. gamt is loaded by no node, so it is there from
    the first stage on.
    The second derivatives of gamt and of beta and the derivative and the
    dissipation of exAt are dropped: the stencils of their field bring them
    into scope, and they are in no stage. Each is contracted in the stage
    that takes those stencils, into lapgamt, lapbeta, ddivbeta and advexAt
    (packed above), and is not kept.
*)
readable = StageTable["CarpetXGPUBlocks", program, Dropped -> {ddgamt, ddbeta, dexAt, dissexAt}];

(* The six equations that are stored in parts: a term is added at the last
   of the stages of what it reads, and a tensor that is in no stage stops
   the run here, since the kernel has no value for it. That is also what a
   rule of packed or of vacuum that matched nothing leaves behind: the four
   that are dropped above, Rt and the matter terms are in no stage.
   They are the equations of Z4c_rhs.wl with the contractions in place of
   what they contract and with the dissipation, which is a term of each
   time derivative as on the stored path (Z4cowGPU_set_rhs_GF3D5.wl); that
   of exAt goes into advexAt with the advection. R is taken with Rt in it,
   so that the terms of Rt are added where they can be.
   A time derivative is summed in the temporary that declares SumOf of it
   (wl/Z4c_vars.wl) and written to the grid with its last part. R is
   summed in itself. *)
SetEQN[{Stages -> readable}, R[i_, j_], RHSOf[R][i, j] /. Rt[k_, l_] :> RHSOf[Rt][k, l] /. packed];

SetEQN[{Stages -> readable}, dtgamt[i_, j_], RHSOf[dtgamt][i, j] + dissgamt[i, j]];

SetEQN[{Stages -> readable}, dtexKh[], RHSOf[dtexKh][] + dissexKh[] /. vacuum];

SetEQN[{Stages -> readable}, dtexAt[i_, j_], (RHSOf[dtexAt][i, j] + dissexAt[i, j]) /. packed];

SetEQN[{Stages -> readable}, dttrGt[i_], (RHSOf[dttrGt][i] /. packed) + disstrGt[i] /. vacuum];

SetEQN[{Stages -> readable}, dtTheta[], RHSOf[dtTheta][] + dissTheta[] /. vacuum];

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


(******************)
(* Print to Files *)
(******************)

(* The fields whose value at the point is in a register across the barriers
   of a field, by the field whose stencils end with the barrier: a value is
   kept across a barrier when it was loaded or read before it and is read
   after it with no load between. These are the ones of the kernel that
   was timed. A statement that reads one more value after a barrier, or a
   load "Again" more or less, changes what the registers hold where the
   stencils are taken, and no build without a device can tell: there the
   statements give the same numbers either way. *)
Generate["CarpetXGPUBlocks", "Z4cowGPU_set_rhs_blocks.hxx", program,
  KeptAcrossBarriers -> <|
    gamt -> {gamt},
    beta -> {gamt, beta},
    W -> {gamt, beta, alpha, exKh, Theta},
    alpha -> {gamt, beta, alpha, exKh}
  |>
];

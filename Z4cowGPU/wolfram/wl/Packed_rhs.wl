(* ::Package:: *)

(* Packed_rhs.wl *)

(*
    What the contracted values of the kernel of rhs_in_blocks stand for.
    Each is a contraction that the equations of Z4c_rhs.wl have in them as
    it is written here: the first in Rt, the second and third in dttrGt,
    and the fourth in dtexAt once its dissipation is added. A script reads
    a statement twice: as the equation it stores, and as the rule that puts
    the left-hand side where an equation has the right-hand side.
*)

SetEQN[lapgamt[i_, j_], invgamt[l, m] ddgamt[-l, -m, i, j]];

SetEQN[lapbeta[i_], invgamt[j, k] ddbeta[-j, -k, i]];

SetEQN[ddivbeta[j_], ddbeta[j, -k, k]];

SetEQN[advexAt[i_, j_], beta[k] dexAt[-k, i, j] + dissexAt[i, j]];

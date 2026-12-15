/* Z4cowGPU_set_constraint_GF3D5.hxx */
/* Produced with Generato */

#ifndef Z4COWGPU_SET_CONSTRAINT_GF3D5_HXX
#define Z4COWGPU_SET_CONSTRAINT_GF3D5_HXX

const auto ZtC1 = gf_ZtC[0];
const auto ZtC2 = gf_ZtC[1];
const auto ZtC3 = gf_ZtC[2];
const auto MtC1 = gf_MtC[0];
const auto MtC2 = gf_MtC[1];
const auto MtC3 = gf_MtC[2];
const auto p_eTtt = gf_eTtt;
const auto p_eTt1 = gf_eTt[0];
const auto p_eTt2 = gf_eTt[1];
const auto p_eTt3 = gf_eTt[2];
const auto p_eT11 = gf_eT[0];
const auto p_eT12 = gf_eT[1];
const auto p_eT13 = gf_eT[2];
const auto p_eT22 = gf_eT[3];
const auto p_eT23 = gf_eT[4];
const auto p_eT33 = gf_eT[5];
const auto p_W = gf_W;
const auto p_gamt11 = gf_gamt[0];
const auto p_gamt12 = gf_gamt[1];
const auto p_gamt13 = gf_gamt[2];
const auto p_gamt22 = gf_gamt[3];
const auto p_gamt23 = gf_gamt[4];
const auto p_gamt33 = gf_gamt[5];
const auto p_exKh = gf_exKh;
const auto p_exAt11 = gf_exAt[0];
const auto p_exAt12 = gf_exAt[1];
const auto p_exAt13 = gf_exAt[2];
const auto p_exAt22 = gf_exAt[3];
const auto p_exAt23 = gf_exAt[4];
const auto p_exAt33 = gf_exAt[5];
const auto p_trGt1 = gf_trGt[0];
const auto p_trGt2 = gf_trGt[1];
const auto p_trGt3 = gf_trGt[2];
const auto p_Theta = gf_Theta;
const auto p_alpha = gf_alpha;
const auto p_beta1 = gf_beta[0];
const auto p_beta2 = gf_beta[1];
const auto p_beta3 = gf_beta[2];

const auto p_dW1 = tl_dW[0].ptr;
const auto p_dW2 = tl_dW[1].ptr;
const auto p_dW3 = tl_dW[2].ptr;
const auto p_dgamt111 = tl_dgamt[0][0].ptr;
const auto p_dgamt112 = tl_dgamt[1][0].ptr;
const auto p_dgamt113 = tl_dgamt[2][0].ptr;
const auto p_dgamt122 = tl_dgamt[3][0].ptr;
const auto p_dgamt123 = tl_dgamt[4][0].ptr;
const auto p_dgamt133 = tl_dgamt[5][0].ptr;
const auto p_dgamt211 = tl_dgamt[0][1].ptr;
const auto p_dgamt212 = tl_dgamt[1][1].ptr;
const auto p_dgamt213 = tl_dgamt[2][1].ptr;
const auto p_dgamt222 = tl_dgamt[3][1].ptr;
const auto p_dgamt223 = tl_dgamt[4][1].ptr;
const auto p_dgamt233 = tl_dgamt[5][1].ptr;
const auto p_dgamt311 = tl_dgamt[0][2].ptr;
const auto p_dgamt312 = tl_dgamt[1][2].ptr;
const auto p_dgamt313 = tl_dgamt[2][2].ptr;
const auto p_dgamt322 = tl_dgamt[3][2].ptr;
const auto p_dgamt323 = tl_dgamt[4][2].ptr;
const auto p_dgamt333 = tl_dgamt[5][2].ptr;
const auto p_dexKh1 = tl_dexKh[0].ptr;
const auto p_dexKh2 = tl_dexKh[1].ptr;
const auto p_dexKh3 = tl_dexKh[2].ptr;
const auto p_dexAt111 = tl_dexAt[0][0].ptr;
const auto p_dexAt112 = tl_dexAt[1][0].ptr;
const auto p_dexAt113 = tl_dexAt[2][0].ptr;
const auto p_dexAt122 = tl_dexAt[3][0].ptr;
const auto p_dexAt123 = tl_dexAt[4][0].ptr;
const auto p_dexAt133 = tl_dexAt[5][0].ptr;
const auto p_dexAt211 = tl_dexAt[0][1].ptr;
const auto p_dexAt212 = tl_dexAt[1][1].ptr;
const auto p_dexAt213 = tl_dexAt[2][1].ptr;
const auto p_dexAt222 = tl_dexAt[3][1].ptr;
const auto p_dexAt223 = tl_dexAt[4][1].ptr;
const auto p_dexAt233 = tl_dexAt[5][1].ptr;
const auto p_dexAt311 = tl_dexAt[0][2].ptr;
const auto p_dexAt312 = tl_dexAt[1][2].ptr;
const auto p_dexAt313 = tl_dexAt[2][2].ptr;
const auto p_dexAt322 = tl_dexAt[3][2].ptr;
const auto p_dexAt323 = tl_dexAt[4][2].ptr;
const auto p_dexAt333 = tl_dexAt[5][2].ptr;
const auto p_dtrGt11 = tl_dtrGt[0][0].ptr;
const auto p_dtrGt12 = tl_dtrGt[1][0].ptr;
const auto p_dtrGt13 = tl_dtrGt[2][0].ptr;
const auto p_dtrGt21 = tl_dtrGt[0][1].ptr;
const auto p_dtrGt22 = tl_dtrGt[1][1].ptr;
const auto p_dtrGt23 = tl_dtrGt[2][1].ptr;
const auto p_dtrGt31 = tl_dtrGt[0][2].ptr;
const auto p_dtrGt32 = tl_dtrGt[1][2].ptr;
const auto p_dtrGt33 = tl_dtrGt[2][2].ptr;
const auto p_dTheta1 = tl_dTheta[0].ptr;
const auto p_dTheta2 = tl_dTheta[1].ptr;
const auto p_dTheta3 = tl_dTheta[2].ptr;
const auto p_ddW11 = tl_ddW[0].ptr;
const auto p_ddW12 = tl_ddW[1].ptr;
const auto p_ddW13 = tl_ddW[2].ptr;
const auto p_ddW22 = tl_ddW[3].ptr;
const auto p_ddW23 = tl_ddW[4].ptr;
const auto p_ddW33 = tl_ddW[5].ptr;
const auto p_ddgamt1111 = tl_ddgamt[0][0].ptr;
const auto p_ddgamt1112 = tl_ddgamt[1][0].ptr;
const auto p_ddgamt1113 = tl_ddgamt[2][0].ptr;
const auto p_ddgamt1122 = tl_ddgamt[3][0].ptr;
const auto p_ddgamt1123 = tl_ddgamt[4][0].ptr;
const auto p_ddgamt1133 = tl_ddgamt[5][0].ptr;
const auto p_ddgamt1211 = tl_ddgamt[0][1].ptr;
const auto p_ddgamt1212 = tl_ddgamt[1][1].ptr;
const auto p_ddgamt1213 = tl_ddgamt[2][1].ptr;
const auto p_ddgamt1222 = tl_ddgamt[3][1].ptr;
const auto p_ddgamt1223 = tl_ddgamt[4][1].ptr;
const auto p_ddgamt1233 = tl_ddgamt[5][1].ptr;
const auto p_ddgamt1311 = tl_ddgamt[0][2].ptr;
const auto p_ddgamt1312 = tl_ddgamt[1][2].ptr;
const auto p_ddgamt1313 = tl_ddgamt[2][2].ptr;
const auto p_ddgamt1322 = tl_ddgamt[3][2].ptr;
const auto p_ddgamt1323 = tl_ddgamt[4][2].ptr;
const auto p_ddgamt1333 = tl_ddgamt[5][2].ptr;
const auto p_ddgamt2211 = tl_ddgamt[0][3].ptr;
const auto p_ddgamt2212 = tl_ddgamt[1][3].ptr;
const auto p_ddgamt2213 = tl_ddgamt[2][3].ptr;
const auto p_ddgamt2222 = tl_ddgamt[3][3].ptr;
const auto p_ddgamt2223 = tl_ddgamt[4][3].ptr;
const auto p_ddgamt2233 = tl_ddgamt[5][3].ptr;
const auto p_ddgamt2311 = tl_ddgamt[0][4].ptr;
const auto p_ddgamt2312 = tl_ddgamt[1][4].ptr;
const auto p_ddgamt2313 = tl_ddgamt[2][4].ptr;
const auto p_ddgamt2322 = tl_ddgamt[3][4].ptr;
const auto p_ddgamt2323 = tl_ddgamt[4][4].ptr;
const auto p_ddgamt2333 = tl_ddgamt[5][4].ptr;
const auto p_ddgamt3311 = tl_ddgamt[0][5].ptr;
const auto p_ddgamt3312 = tl_ddgamt[1][5].ptr;
const auto p_ddgamt3313 = tl_ddgamt[2][5].ptr;
const auto p_ddgamt3322 = tl_ddgamt[3][5].ptr;
const auto p_ddgamt3323 = tl_ddgamt[4][5].ptr;
const auto p_ddgamt3333 = tl_ddgamt[5][5].ptr;

noinline([&]() __attribute__((__flatten__, __hot__)) {
grid.loop_int_device<0, 0, 0>(
  grid.nghostzones, [=] ARITH_DEVICE(const PointDesc &p) ARITH_INLINE {
const int ijk = layout2.linear(p.i, p.j, p.k);
const int ijk5 = layout5.linear(p.i, p.j, p.k);

if (ismasked(p_alpha[ijk], p.X)) {
ZtC1[ijk]
=
0
;

ZtC2[ijk]
=
0
;

ZtC3[ijk]
=
0
;

HC[ijk]
=
0
;

MtC1[ijk]
=
0
;

MtC2[ijk]
=
0
;

MtC3[ijk]
=
0
;

return;
}

const auto W = p_W[ijk];
const auto
invW
=
1/W
;

const auto alpha = p_alpha[ijk];
const auto
invalpha
=
1/alpha
;

const auto dW1 = p_dW1[ijk5];
const auto
dlnW1
=
invW*dW1
;

const auto dW2 = p_dW2[ijk5];
const auto
dlnW2
=
invW*dW2
;

const auto dW3 = p_dW3[ijk5];
const auto
dlnW3
=
invW*dW3
;

const auto gamt22 = p_gamt22[ijk];
const auto gamt23 = p_gamt23[ijk];
const auto gamt33 = p_gamt33[ijk];
const auto
invgamt11
=
-Power(gamt23,2) + gamt22*gamt33
;

const auto gamt12 = p_gamt12[ijk];
const auto gamt13 = p_gamt13[ijk];
const auto
invgamt12
=
gamt13*gamt23 - gamt12*gamt33
;

const auto
invgamt13
=
-(gamt13*gamt22) + gamt12*gamt23
;

const auto gamt11 = p_gamt11[ijk];
const auto
invgamt22
=
-Power(gamt13,2) + gamt11*gamt33
;

const auto
invgamt23
=
gamt12*gamt13 - gamt11*gamt23
;

const auto
invgamt33
=
-Power(gamt12,2) + gamt11*gamt22
;

const auto
invgam11
=
invgamt11*Power(W,2)
;

const auto
invgam12
=
invgamt12*Power(W,2)
;

const auto
invgam13
=
invgamt13*Power(W,2)
;

const auto
invgam22
=
invgamt22*Power(W,2)
;

const auto
invgam23
=
invgamt23*Power(W,2)
;

const auto
invgam33
=
invgamt33*Power(W,2)
;

const auto dgamt111 = p_dgamt111[ijk5];
const auto
GtDDD111
=
0.5*dgamt111
;

const auto dgamt211 = p_dgamt211[ijk5];
const auto
GtDDD112
=
0.5*dgamt211
;

const auto dgamt311 = p_dgamt311[ijk5];
const auto
GtDDD113
=
0.5*dgamt311
;

const auto dgamt122 = p_dgamt122[ijk5];
const auto dgamt212 = p_dgamt212[ijk5];
const auto
GtDDD122
=
-0.5*dgamt122 + dgamt212
;

const auto dgamt123 = p_dgamt123[ijk5];
const auto dgamt213 = p_dgamt213[ijk5];
const auto dgamt312 = p_dgamt312[ijk5];
const auto
GtDDD123
=
0.5*(-dgamt123 + dgamt213 + dgamt312)
;

const auto dgamt133 = p_dgamt133[ijk5];
const auto dgamt313 = p_dgamt313[ijk5];
const auto
GtDDD133
=
-0.5*dgamt133 + dgamt313
;

const auto dgamt112 = p_dgamt112[ijk5];
const auto
GtDDD211
=
dgamt112 - 0.5*dgamt211
;

const auto
GtDDD212
=
0.5*dgamt122
;

const auto
GtDDD213
=
0.5*(dgamt123 - dgamt213 + dgamt312)
;

const auto dgamt222 = p_dgamt222[ijk5];
const auto
GtDDD222
=
0.5*dgamt222
;

const auto dgamt322 = p_dgamt322[ijk5];
const auto
GtDDD223
=
0.5*dgamt322
;

const auto dgamt233 = p_dgamt233[ijk5];
const auto dgamt323 = p_dgamt323[ijk5];
const auto
GtDDD233
=
-0.5*dgamt233 + dgamt323
;

const auto dgamt113 = p_dgamt113[ijk5];
const auto
GtDDD311
=
dgamt113 - 0.5*dgamt311
;

const auto
GtDDD312
=
0.5*(dgamt123 + dgamt213 - dgamt312)
;

const auto
GtDDD313
=
0.5*dgamt133
;

const auto dgamt223 = p_dgamt223[ijk5];
const auto
GtDDD322
=
dgamt223 - 0.5*dgamt322
;

const auto
GtDDD323
=
0.5*dgamt233
;

const auto dgamt333 = p_dgamt333[ijk5];
const auto
GtDDD333
=
0.5*dgamt333
;

const auto
GtDDU111
=
GtDDD111*invgamt11 + GtDDD112*invgamt12 + GtDDD113*invgamt13
;

const auto
GtDDU112
=
GtDDD111*invgamt12 + GtDDD112*invgamt22 + GtDDD113*invgamt23
;

const auto
GtDDU113
=
GtDDD111*invgamt13 + GtDDD112*invgamt23 + GtDDD113*invgamt33
;

const auto
GtDDU121
=
GtDDD112*invgamt11 + GtDDD122*invgamt12 + GtDDD123*invgamt13
;

const auto
GtDDU122
=
GtDDD112*invgamt12 + GtDDD122*invgamt22 + GtDDD123*invgamt23
;

const auto
GtDDU123
=
GtDDD112*invgamt13 + GtDDD122*invgamt23 + GtDDD123*invgamt33
;

const auto
GtDDU131
=
GtDDD113*invgamt11 + GtDDD123*invgamt12 + GtDDD133*invgamt13
;

const auto
GtDDU132
=
GtDDD113*invgamt12 + GtDDD123*invgamt22 + GtDDD133*invgamt23
;

const auto
GtDDU133
=
GtDDD113*invgamt13 + GtDDD123*invgamt23 + GtDDD133*invgamt33
;

const auto
GtDDU211
=
GtDDD211*invgamt11 + GtDDD212*invgamt12 + GtDDD213*invgamt13
;

const auto
GtDDU212
=
GtDDD211*invgamt12 + GtDDD212*invgamt22 + GtDDD213*invgamt23
;

const auto
GtDDU213
=
GtDDD211*invgamt13 + GtDDD212*invgamt23 + GtDDD213*invgamt33
;

const auto
GtDDU221
=
GtDDD212*invgamt11 + GtDDD222*invgamt12 + GtDDD223*invgamt13
;

const auto
GtDDU222
=
GtDDD212*invgamt12 + GtDDD222*invgamt22 + GtDDD223*invgamt23
;

const auto
GtDDU223
=
GtDDD212*invgamt13 + GtDDD222*invgamt23 + GtDDD223*invgamt33
;

const auto
GtDDU231
=
GtDDD213*invgamt11 + GtDDD223*invgamt12 + GtDDD233*invgamt13
;

const auto
GtDDU232
=
GtDDD213*invgamt12 + GtDDD223*invgamt22 + GtDDD233*invgamt23
;

const auto
GtDDU233
=
GtDDD213*invgamt13 + GtDDD223*invgamt23 + GtDDD233*invgamt33
;

const auto
GtDDU311
=
GtDDD311*invgamt11 + GtDDD312*invgamt12 + GtDDD313*invgamt13
;

const auto
GtDDU312
=
GtDDD311*invgamt12 + GtDDD312*invgamt22 + GtDDD313*invgamt23
;

const auto
GtDDU313
=
GtDDD311*invgamt13 + GtDDD312*invgamt23 + GtDDD313*invgamt33
;

const auto
GtDDU321
=
GtDDD312*invgamt11 + GtDDD322*invgamt12 + GtDDD323*invgamt13
;

const auto
GtDDU322
=
GtDDD312*invgamt12 + GtDDD322*invgamt22 + GtDDD323*invgamt23
;

const auto
GtDDU323
=
GtDDD312*invgamt13 + GtDDD322*invgamt23 + GtDDD323*invgamt33
;

const auto
GtDDU331
=
GtDDD313*invgamt11 + GtDDD323*invgamt12 + GtDDD333*invgamt13
;

const auto
GtDDU332
=
GtDDD313*invgamt12 + GtDDD323*invgamt22 + GtDDD333*invgamt23
;

const auto
GtDDU333
=
GtDDD313*invgamt13 + GtDDD323*invgamt23 + GtDDD333*invgamt33
;

const auto
Gt111
=
GtDDD111*invgamt11 + GtDDD211*invgamt12 + GtDDD311*invgamt13
;

const auto
Gt112
=
GtDDD112*invgamt11 + GtDDD212*invgamt12 + GtDDD312*invgamt13
;

const auto
Gt113
=
GtDDD113*invgamt11 + GtDDD213*invgamt12 + GtDDD313*invgamt13
;

const auto
Gt122
=
GtDDD122*invgamt11 + GtDDD222*invgamt12 + GtDDD322*invgamt13
;

const auto
Gt123
=
GtDDD123*invgamt11 + GtDDD223*invgamt12 + GtDDD323*invgamt13
;

const auto
Gt133
=
GtDDD133*invgamt11 + GtDDD233*invgamt12 + GtDDD333*invgamt13
;

const auto
Gt211
=
GtDDD111*invgamt12 + GtDDD211*invgamt22 + GtDDD311*invgamt23
;

const auto
Gt212
=
GtDDD112*invgamt12 + GtDDD212*invgamt22 + GtDDD312*invgamt23
;

const auto
Gt213
=
GtDDD113*invgamt12 + GtDDD213*invgamt22 + GtDDD313*invgamt23
;

const auto
Gt222
=
GtDDD122*invgamt12 + GtDDD222*invgamt22 + GtDDD322*invgamt23
;

const auto
Gt223
=
GtDDD123*invgamt12 + GtDDD223*invgamt22 + GtDDD323*invgamt23
;

const auto
Gt233
=
GtDDD133*invgamt12 + GtDDD233*invgamt22 + GtDDD333*invgamt23
;

const auto
Gt311
=
GtDDD111*invgamt13 + GtDDD211*invgamt23 + GtDDD311*invgamt33
;

const auto
Gt312
=
GtDDD112*invgamt13 + GtDDD212*invgamt23 + GtDDD312*invgamt33
;

const auto
Gt313
=
GtDDD113*invgamt13 + GtDDD213*invgamt23 + GtDDD313*invgamt33
;

const auto
Gt322
=
GtDDD122*invgamt13 + GtDDD222*invgamt23 + GtDDD322*invgamt33
;

const auto
Gt323
=
GtDDD123*invgamt13 + GtDDD223*invgamt23 + GtDDD323*invgamt33
;

const auto
Gt333
=
GtDDD133*invgamt13 + GtDDD233*invgamt23 + GtDDD333*invgamt33
;

const auto
trGtd1
=
Gt111*invgamt11 + 2*Gt112*invgamt12 + 2*Gt113*invgamt13 + Gt122*invgamt22 +
  2*Gt123*invgamt23 + Gt133*invgamt33
;

const auto
trGtd2
=
Gt211*invgamt11 + 2*Gt212*invgamt12 + 2*Gt213*invgamt13 + Gt222*invgamt22 +
  2*Gt223*invgamt23 + Gt233*invgamt33
;

const auto
trGtd3
=
Gt311*invgamt11 + 2*Gt312*invgamt12 + 2*Gt313*invgamt13 + Gt322*invgamt22 +
  2*Gt323*invgamt23 + Gt333*invgamt33
;

const auto exAt11 = p_exAt11[ijk];
const auto exAt12 = p_exAt12[ijk];
const auto exAt13 = p_exAt13[ijk];
const auto
exAtUD11
=
invgamt11*exAt11 + invgamt12*exAt12 + invgamt13*exAt13
;

const auto exAt22 = p_exAt22[ijk];
const auto exAt23 = p_exAt23[ijk];
const auto
exAtUD12
=
invgamt11*exAt12 + invgamt12*exAt22 + invgamt13*exAt23
;

const auto exAt33 = p_exAt33[ijk];
const auto
exAtUD13
=
invgamt11*exAt13 + invgamt12*exAt23 + invgamt13*exAt33
;

const auto
exAtUD21
=
invgamt12*exAt11 + invgamt22*exAt12 + invgamt23*exAt13
;

const auto
exAtUD22
=
invgamt12*exAt12 + invgamt22*exAt22 + invgamt23*exAt23
;

const auto
exAtUD23
=
invgamt12*exAt13 + invgamt22*exAt23 + invgamt23*exAt33
;

const auto
exAtUD31
=
invgamt13*exAt11 + invgamt23*exAt12 + invgamt33*exAt13
;

const auto
exAtUD32
=
invgamt13*exAt12 + invgamt23*exAt22 + invgamt33*exAt23
;

const auto
exAtUD33
=
invgamt13*exAt13 + invgamt23*exAt23 + invgamt33*exAt33
;

const auto
exAtUU11
=
exAtUD11*invgamt11 + exAtUD12*invgamt12 + exAtUD13*invgamt13
;

const auto
exAtUU12
=
exAtUD11*invgamt12 + exAtUD12*invgamt22 + exAtUD13*invgamt23
;

const auto
exAtUU13
=
exAtUD11*invgamt13 + exAtUD12*invgamt23 + exAtUD13*invgamt33
;

const auto
exAtUU22
=
exAtUD21*invgamt12 + exAtUD22*invgamt22 + exAtUD23*invgamt23
;

const auto
exAtUU23
=
exAtUD21*invgamt13 + exAtUD22*invgamt23 + exAtUD23*invgamt33
;

const auto
exAtUU33
=
exAtUD31*invgamt13 + exAtUD32*invgamt23 + exAtUD33*invgamt33
;

const auto ddW11 = p_ddW11[ijk5];
const auto
tDtDW11
=
ddW11 - Gt111*dW1 - Gt211*dW2 - Gt311*dW3
;

const auto ddW12 = p_ddW12[ijk5];
const auto
tDtDW12
=
ddW12 - Gt112*dW1 - Gt212*dW2 - Gt312*dW3
;

const auto ddW13 = p_ddW13[ijk5];
const auto
tDtDW13
=
ddW13 - Gt113*dW1 - Gt213*dW2 - Gt313*dW3
;

const auto ddW22 = p_ddW22[ijk5];
const auto
tDtDW22
=
ddW22 - Gt122*dW1 - Gt222*dW2 - Gt322*dW3
;

const auto ddW23 = p_ddW23[ijk5];
const auto
tDtDW23
=
ddW23 - Gt123*dW1 - Gt223*dW2 - Gt323*dW3
;

const auto ddW33 = p_ddW33[ijk5];
const auto
tDtDW33
=
ddW33 - Gt133*dW1 - Gt233*dW2 - Gt333*dW3
;

const auto
RtW11
=
invW*tDtDW11 + (-2*Power(dlnW1,2)*invgamt11 -
     4*dlnW1*(dlnW2*invgamt12 + dlnW3*invgamt13) -
     2*Power(dlnW2,2)*invgamt22 - 4*dlnW2*dlnW3*invgamt23 -
     2*Power(dlnW3,2)*invgamt33 + invgamt11*invW*tDtDW11 +
     2*invgamt12*invW*tDtDW12 + 2*invgamt13*invW*tDtDW13 +
     invgamt22*invW*tDtDW22 + 2*invgamt23*invW*tDtDW23 +
     invgamt33*invW*tDtDW33)*gamt11
;

const auto
RtW12
=
invW*tDtDW12 + (-2*Power(dlnW1,2)*invgamt11 -
     4*dlnW1*(dlnW2*invgamt12 + dlnW3*invgamt13) -
     2*Power(dlnW2,2)*invgamt22 - 4*dlnW2*dlnW3*invgamt23 -
     2*Power(dlnW3,2)*invgamt33 + invgamt11*invW*tDtDW11 +
     2*invgamt12*invW*tDtDW12 + 2*invgamt13*invW*tDtDW13 +
     invgamt22*invW*tDtDW22 + 2*invgamt23*invW*tDtDW23 +
     invgamt33*invW*tDtDW33)*gamt12
;

const auto
RtW13
=
invW*tDtDW13 + (-2*Power(dlnW1,2)*invgamt11 -
     4*dlnW1*(dlnW2*invgamt12 + dlnW3*invgamt13) -
     2*Power(dlnW2,2)*invgamt22 - 4*dlnW2*dlnW3*invgamt23 -
     2*Power(dlnW3,2)*invgamt33 + invgamt11*invW*tDtDW11 +
     2*invgamt12*invW*tDtDW12 + 2*invgamt13*invW*tDtDW13 +
     invgamt22*invW*tDtDW22 + 2*invgamt23*invW*tDtDW23 +
     invgamt33*invW*tDtDW33)*gamt13
;

const auto
RtW22
=
invW*tDtDW22 + (-2*Power(dlnW1,2)*invgamt11 -
     4*dlnW1*(dlnW2*invgamt12 + dlnW3*invgamt13) -
     2*Power(dlnW2,2)*invgamt22 - 4*dlnW2*dlnW3*invgamt23 -
     2*Power(dlnW3,2)*invgamt33 + invgamt11*invW*tDtDW11 +
     2*invgamt12*invW*tDtDW12 + 2*invgamt13*invW*tDtDW13 +
     invgamt22*invW*tDtDW22 + 2*invgamt23*invW*tDtDW23 +
     invgamt33*invW*tDtDW33)*gamt22
;

const auto
RtW23
=
invW*tDtDW23 + (-2*Power(dlnW1,2)*invgamt11 -
     4*dlnW1*(dlnW2*invgamt12 + dlnW3*invgamt13) -
     2*Power(dlnW2,2)*invgamt22 - 4*dlnW2*dlnW3*invgamt23 -
     2*Power(dlnW3,2)*invgamt33 + invgamt11*invW*tDtDW11 +
     2*invgamt12*invW*tDtDW12 + 2*invgamt13*invW*tDtDW13 +
     invgamt22*invW*tDtDW22 + 2*invgamt23*invW*tDtDW23 +
     invgamt33*invW*tDtDW33)*gamt23
;

const auto
RtW33
=
invW*tDtDW33 + (-2*Power(dlnW1,2)*invgamt11 -
     4*dlnW1*(dlnW2*invgamt12 + dlnW3*invgamt13) -
     2*Power(dlnW2,2)*invgamt22 - 4*dlnW2*dlnW3*invgamt23 -
     2*Power(dlnW3,2)*invgamt33 + invgamt11*invW*tDtDW11 +
     2*invgamt12*invW*tDtDW12 + 2*invgamt13*invW*tDtDW13 +
     invgamt22*invW*tDtDW22 + 2*invgamt23*invW*tDtDW23 +
     invgamt33*invW*tDtDW33)*gamt33
;

const auto dtrGt11 = p_dtrGt11[ijk5];
const auto dtrGt12 = p_dtrGt12[ijk5];
const auto dtrGt13 = p_dtrGt13[ijk5];
const auto ddgamt1111 = p_ddgamt1111[ijk5];
const auto ddgamt1211 = p_ddgamt1211[ijk5];
const auto ddgamt1311 = p_ddgamt1311[ijk5];
const auto ddgamt2211 = p_ddgamt2211[ijk5];
const auto ddgamt2311 = p_ddgamt2311[ijk5];
const auto ddgamt3311 = p_ddgamt3311[ijk5];
const auto
Rt11
=
3*Gt111*GtDDU111 + 3*Gt112*GtDDU112 + 3*Gt113*GtDDU113 + 2*Gt211*GtDDU121 +
  2*Gt212*GtDDU122 + 2*Gt213*GtDDU123 + 2*Gt311*GtDDU131 +
  2*Gt312*GtDDU132 + 2*Gt313*GtDDU133 + Gt211*GtDDU211 + Gt212*GtDDU212 +
  Gt213*GtDDU213 + Gt311*GtDDU311 + Gt312*GtDDU312 + Gt313*GtDDU313 +
  GtDDD111*trGtd1 + GtDDD112*trGtd2 + GtDDD113*trGtd3 -
  0.5*invgamt11*ddgamt1111 - invgamt12*ddgamt1211 - invgamt13*ddgamt1311 -
  0.5*invgamt22*ddgamt2211 - invgamt23*ddgamt2311 -
  0.5*invgamt33*ddgamt3311 + dtrGt11*gamt11 + dtrGt12*gamt12 + dtrGt13*gamt13
;

const auto dtrGt21 = p_dtrGt21[ijk5];
const auto dtrGt22 = p_dtrGt22[ijk5];
const auto dtrGt23 = p_dtrGt23[ijk5];
const auto ddgamt1112 = p_ddgamt1112[ijk5];
const auto ddgamt1212 = p_ddgamt1212[ijk5];
const auto ddgamt1312 = p_ddgamt1312[ijk5];
const auto ddgamt2212 = p_ddgamt2212[ijk5];
const auto ddgamt2312 = p_ddgamt2312[ijk5];
const auto ddgamt3312 = p_ddgamt3312[ijk5];
const auto
Rt12
=
0.5*(2*Gt112*GtDDU111 + 2*Gt122*GtDDU112 + 2*Gt123*GtDDU113 +
    2*Gt111*GtDDU121 + 2*Gt212*GtDDU121 + 2*Gt112*GtDDU122 +
    2*Gt222*GtDDU122 + 2*Gt113*GtDDU123 + 2*Gt223*GtDDU123 +
    2*Gt312*GtDDU131 + 2*Gt322*GtDDU132 + 2*Gt323*GtDDU133 +
    2*Gt111*GtDDU211 + 2*Gt112*GtDDU212 + 2*Gt113*GtDDU213 +
    4*Gt211*GtDDU221 + 4*Gt212*GtDDU222 + 4*Gt213*GtDDU223 +
    2*Gt311*GtDDU231 + 2*Gt312*GtDDU232 + 2*Gt313*GtDDU233 +
    2*Gt311*GtDDU321 + 2*Gt312*GtDDU322 + 2*Gt313*GtDDU323 +
    GtDDD112*trGtd1 + GtDDD211*trGtd1 + GtDDD122*trGtd2 + GtDDD212*trGtd2 +
    GtDDD123*trGtd3 + GtDDD213*trGtd3 - invgamt11*ddgamt1112 -
    2*invgamt12*ddgamt1212 - 2*invgamt13*ddgamt1312 - invgamt22*ddgamt2212 -
    2*invgamt23*ddgamt2312 - invgamt33*ddgamt3312 + dtrGt21*gamt11 +
    dtrGt11*gamt12 + dtrGt22*gamt12 + dtrGt23*gamt13 + dtrGt12*gamt22 +
    dtrGt13*gamt23)
;

const auto dtrGt31 = p_dtrGt31[ijk5];
const auto dtrGt32 = p_dtrGt32[ijk5];
const auto dtrGt33 = p_dtrGt33[ijk5];
const auto ddgamt1113 = p_ddgamt1113[ijk5];
const auto ddgamt1213 = p_ddgamt1213[ijk5];
const auto ddgamt1313 = p_ddgamt1313[ijk5];
const auto ddgamt2213 = p_ddgamt2213[ijk5];
const auto ddgamt2313 = p_ddgamt2313[ijk5];
const auto ddgamt3313 = p_ddgamt3313[ijk5];
const auto
Rt13
=
0.5*(2*Gt113*GtDDU111 + 2*Gt123*GtDDU112 + 2*Gt133*GtDDU113 +
    2*Gt213*GtDDU121 + 2*Gt223*GtDDU122 + 2*Gt233*GtDDU123 +
    2*Gt111*GtDDU131 + 2*Gt313*GtDDU131 + 2*Gt112*GtDDU132 +
    2*Gt323*GtDDU132 + 2*Gt113*GtDDU133 + 2*Gt333*GtDDU133 +
    2*Gt211*GtDDU231 + 2*Gt212*GtDDU232 + 2*Gt213*GtDDU233 +
    2*Gt111*GtDDU311 + 2*Gt112*GtDDU312 + 2*Gt113*GtDDU313 +
    2*Gt211*GtDDU321 + 2*Gt212*GtDDU322 + 2*Gt213*GtDDU323 +
    4*Gt311*GtDDU331 + 4*Gt312*GtDDU332 + 4*Gt313*GtDDU333 +
    GtDDD113*trGtd1 + GtDDD311*trGtd1 + GtDDD123*trGtd2 + GtDDD312*trGtd2 +
    GtDDD133*trGtd3 + GtDDD313*trGtd3 - invgamt11*ddgamt1113 -
    2*invgamt12*ddgamt1213 - 2*invgamt13*ddgamt1313 - invgamt22*ddgamt2213 -
    2*invgamt23*ddgamt2313 - invgamt33*ddgamt3313 + dtrGt31*gamt11 +
    dtrGt32*gamt12 + dtrGt11*gamt13 + dtrGt33*gamt13 + dtrGt12*gamt23 +
    dtrGt13*gamt33)
;

const auto ddgamt1122 = p_ddgamt1122[ijk5];
const auto ddgamt1222 = p_ddgamt1222[ijk5];
const auto ddgamt1322 = p_ddgamt1322[ijk5];
const auto ddgamt2222 = p_ddgamt2222[ijk5];
const auto ddgamt2322 = p_ddgamt2322[ijk5];
const auto ddgamt3322 = p_ddgamt3322[ijk5];
const auto
Rt22
=
Gt112*GtDDU121 + Gt122*GtDDU122 + Gt123*GtDDU123 + 2*Gt112*GtDDU211 +
  2*Gt122*GtDDU212 + 2*Gt123*GtDDU213 + 3*Gt212*GtDDU221 +
  3*Gt222*GtDDU222 + 3*Gt223*GtDDU223 + 2*Gt312*GtDDU231 +
  2*Gt322*GtDDU232 + 2*Gt323*GtDDU233 + Gt312*GtDDU321 + Gt322*GtDDU322 +
  Gt323*GtDDU323 + GtDDD212*trGtd1 + GtDDD222*trGtd2 + GtDDD223*trGtd3 -
  0.5*invgamt11*ddgamt1122 - invgamt12*ddgamt1222 - invgamt13*ddgamt1322 -
  0.5*invgamt22*ddgamt2222 - invgamt23*ddgamt2322 -
  0.5*invgamt33*ddgamt3322 + dtrGt21*gamt12 + dtrGt22*gamt22 + dtrGt23*gamt23
;

const auto ddgamt1123 = p_ddgamt1123[ijk5];
const auto ddgamt1223 = p_ddgamt1223[ijk5];
const auto ddgamt1323 = p_ddgamt1323[ijk5];
const auto ddgamt2223 = p_ddgamt2223[ijk5];
const auto ddgamt2323 = p_ddgamt2323[ijk5];
const auto ddgamt3323 = p_ddgamt3323[ijk5];
const auto
Rt23
=
0.5*(2*Gt112*GtDDU131 + 2*Gt122*GtDDU132 + 2*Gt123*GtDDU133 +
    2*Gt113*GtDDU211 + 2*Gt123*GtDDU212 + 2*Gt133*GtDDU213 +
    2*Gt213*GtDDU221 + 2*Gt223*GtDDU222 + 2*Gt233*GtDDU223 +
    2*Gt212*GtDDU231 + 2*Gt313*GtDDU231 + 2*Gt222*GtDDU232 +
    2*Gt323*GtDDU232 + 2*Gt223*GtDDU233 + 2*Gt333*GtDDU233 +
    2*Gt112*GtDDU311 + 2*Gt122*GtDDU312 + 2*Gt123*GtDDU313 +
    2*Gt212*GtDDU321 + 2*Gt222*GtDDU322 + 2*Gt223*GtDDU323 +
    4*Gt312*GtDDU331 + 4*Gt322*GtDDU332 + 4*Gt323*GtDDU333 +
    GtDDD213*trGtd1 + GtDDD312*trGtd1 + GtDDD223*trGtd2 + GtDDD322*trGtd2 +
    GtDDD233*trGtd3 + GtDDD323*trGtd3 - invgamt11*ddgamt1123 -
    2*invgamt12*ddgamt1223 - 2*invgamt13*ddgamt1323 - invgamt22*ddgamt2223 -
    2*invgamt23*ddgamt2323 - invgamt33*ddgamt3323 + dtrGt31*gamt12 +
    dtrGt21*gamt13 + dtrGt32*gamt22 + dtrGt22*gamt23 + dtrGt33*gamt23 +
    dtrGt23*gamt33)
;

const auto ddgamt1133 = p_ddgamt1133[ijk5];
const auto ddgamt1233 = p_ddgamt1233[ijk5];
const auto ddgamt1333 = p_ddgamt1333[ijk5];
const auto ddgamt2233 = p_ddgamt2233[ijk5];
const auto ddgamt2333 = p_ddgamt2333[ijk5];
const auto ddgamt3333 = p_ddgamt3333[ijk5];
const auto
Rt33
=
Gt113*GtDDU131 + Gt123*GtDDU132 + Gt133*GtDDU133 + Gt213*GtDDU231 +
  Gt223*GtDDU232 + Gt233*GtDDU233 + 2*Gt113*GtDDU311 + 2*Gt123*GtDDU312 +
  2*Gt133*GtDDU313 + 2*Gt213*GtDDU321 + 2*Gt223*GtDDU322 +
  2*Gt233*GtDDU323 + 3*Gt313*GtDDU331 + 3*Gt323*GtDDU332 +
  3*Gt333*GtDDU333 + GtDDD313*trGtd1 + GtDDD323*trGtd2 + GtDDD333*trGtd3 -
  0.5*invgamt11*ddgamt1133 - invgamt12*ddgamt1233 - invgamt13*ddgamt1333 -
  0.5*invgamt22*ddgamt2233 - invgamt23*ddgamt2333 -
  0.5*invgamt33*ddgamt3333 + dtrGt31*gamt13 + dtrGt32*gamt23 + dtrGt33*gamt33
;

const auto
R11
=
Rt11 + RtW11
;

const auto
R12
=
Rt12 + RtW12
;

const auto
R13
=
Rt13 + RtW13
;

const auto
R22
=
Rt22 + RtW22
;

const auto
R23
=
Rt23 + RtW23
;

const auto
R33
=
Rt33 + RtW33
;

const auto
trR
=
invgam11*R11 + 2*invgam12*R12 + 2*invgam13*R13 + invgam22*R22 +
  2*invgam23*R23 + invgam33*R33
;

const auto beta1 = p_beta1[ijk];
const auto beta2 = p_beta2[ijk];
const auto beta3 = p_beta3[ijk];
const auto eTtt = p_eTtt[ijk];
const auto eTt1 = p_eTt1[ijk];
const auto eTt2 = p_eTt2[ijk];
const auto eTt3 = p_eTt3[ijk];
const auto eT11 = p_eT11[ijk];
const auto eT12 = p_eT12[ijk];
const auto eT13 = p_eT13[ijk];
const auto eT22 = p_eT22[ijk];
const auto eT23 = p_eT23[ijk];
const auto eT33 = p_eT33[ijk];
const auto
rho
=
Power(invalpha,2)*(Power(beta1,2)*eT11 + Power(beta2,2)*eT22 +
    Power(beta3,2)*eT33 + 2*beta1*(beta2*eT12 + beta3*eT13 - eTt1) +
    2*beta2*(beta3*eT23 - eTt2) - 2*beta3*eTt3 + eTtt)
;

const auto
Sm1
=
invalpha*(beta1*eT11 + beta2*eT12 + beta3*eT13 - eTt1)
;

const auto
Sm2
=
invalpha*(beta1*eT12 + beta2*eT22 + beta3*eT23 - eTt2)
;

const auto
Sm3
=
invalpha*(beta1*eT13 + beta2*eT23 + beta3*eT33 - eTt3)
;

const auto dexAt111 = p_dexAt111[ijk5];
const auto dexAt112 = p_dexAt112[ijk5];
const auto dexAt113 = p_dexAt113[ijk5];
const auto dexAt122 = p_dexAt122[ijk5];
const auto dexAt123 = p_dexAt123[ijk5];
const auto dexAt133 = p_dexAt133[ijk5];
const auto dexAt211 = p_dexAt211[ijk5];
const auto dexAt212 = p_dexAt212[ijk5];
const auto dexAt213 = p_dexAt213[ijk5];
const auto dexAt222 = p_dexAt222[ijk5];
const auto dexAt223 = p_dexAt223[ijk5];
const auto dexAt233 = p_dexAt233[ijk5];
const auto dexAt311 = p_dexAt311[ijk5];
const auto dexAt312 = p_dexAt312[ijk5];
const auto dexAt313 = p_dexAt313[ijk5];
const auto dexAt322 = p_dexAt322[ijk5];
const auto dexAt323 = p_dexAt323[ijk5];
const auto dexAt333 = p_dexAt333[ijk5];
const auto
trdexAtUU1
=
Power(invgamt11,2)*dexAt111 + 2*invgamt11*invgamt12*dexAt112 +
  2*invgamt11*invgamt13*dexAt113 + Power(invgamt12,2)*dexAt122 +
  2*invgamt12*invgamt13*dexAt123 + Power(invgamt13,2)*dexAt133 +
  invgamt11*invgamt12*dexAt211 + Power(invgamt12,2)*dexAt212 +
  invgamt11*invgamt22*dexAt212 + invgamt12*invgamt13*dexAt213 +
  invgamt11*invgamt23*dexAt213 + invgamt12*invgamt22*dexAt222 +
  invgamt13*invgamt22*dexAt223 + invgamt12*invgamt23*dexAt223 +
  invgamt13*invgamt23*dexAt233 + invgamt11*invgamt13*dexAt311 +
  invgamt12*invgamt13*dexAt312 + invgamt11*invgamt23*dexAt312 +
  Power(invgamt13,2)*dexAt313 + invgamt11*invgamt33*dexAt313 +
  invgamt12*invgamt23*dexAt322 + invgamt13*invgamt23*dexAt323 +
  invgamt12*invgamt33*dexAt323 + invgamt13*invgamt33*dexAt333 -
  2*exAtUU11*invgamt11*dgamt111 - 2*exAtUU12*invgamt11*dgamt112 -
  2*exAtUU11*invgamt12*dgamt112 - 2*exAtUU13*invgamt11*dgamt113 -
  2*exAtUU11*invgamt13*dgamt113 - 2*exAtUU12*invgamt12*dgamt122 -
  2*exAtUU13*invgamt12*dgamt123 - 2*exAtUU12*invgamt13*dgamt123 -
  2*exAtUU13*invgamt13*dgamt133 - exAtUU12*invgamt11*dgamt211 -
  exAtUU11*invgamt12*dgamt211 - exAtUU22*invgamt11*dgamt212 -
  2*exAtUU12*invgamt12*dgamt212 - exAtUU11*invgamt22*dgamt212 -
  exAtUU23*invgamt11*dgamt213 - exAtUU13*invgamt12*dgamt213 -
  exAtUU12*invgamt13*dgamt213 - exAtUU11*invgamt23*dgamt213 -
  exAtUU22*invgamt12*dgamt222 - exAtUU12*invgamt22*dgamt222 -
  exAtUU23*invgamt12*dgamt223 - exAtUU22*invgamt13*dgamt223 -
  exAtUU13*invgamt22*dgamt223 - exAtUU12*invgamt23*dgamt223 -
  exAtUU23*invgamt13*dgamt233 - exAtUU13*invgamt23*dgamt233 -
  exAtUU13*invgamt11*dgamt311 - exAtUU11*invgamt13*dgamt311 -
  exAtUU23*invgamt11*dgamt312 - exAtUU13*invgamt12*dgamt312 -
  exAtUU12*invgamt13*dgamt312 - exAtUU11*invgamt23*dgamt312 -
  exAtUU33*invgamt11*dgamt313 - 2*exAtUU13*invgamt13*dgamt313 -
  exAtUU11*invgamt33*dgamt313 - exAtUU23*invgamt12*dgamt322 -
  exAtUU12*invgamt23*dgamt322 - exAtUU33*invgamt12*dgamt323 -
  exAtUU23*invgamt13*dgamt323 - exAtUU13*invgamt23*dgamt323 -
  exAtUU12*invgamt33*dgamt323 - exAtUU33*invgamt13*dgamt333 -
  exAtUU13*invgamt33*dgamt333
;

const auto
trdexAtUU2
=
invgamt11*invgamt12*dexAt111 +
  (Power(invgamt12,2) + invgamt11*invgamt22)*dexAt112 +
  invgamt12*invgamt13*dexAt113 + invgamt11*invgamt23*dexAt113 +
  invgamt12*invgamt22*dexAt122 + invgamt13*invgamt22*dexAt123 +
  invgamt12*invgamt23*dexAt123 + invgamt13*invgamt23*dexAt133 +
  Power(invgamt12,2)*dexAt211 + 2*invgamt12*invgamt22*dexAt212 +
  2*invgamt12*invgamt23*dexAt213 + Power(invgamt22,2)*dexAt222 +
  2*invgamt22*invgamt23*dexAt223 + Power(invgamt23,2)*dexAt233 +
  invgamt12*invgamt13*dexAt311 + invgamt13*invgamt22*dexAt312 +
  invgamt12*invgamt23*dexAt312 + invgamt13*invgamt23*dexAt313 +
  invgamt12*invgamt33*dexAt313 + invgamt22*invgamt23*dexAt322 +
  Power(invgamt23,2)*dexAt323 + invgamt22*invgamt33*dexAt323 +
  invgamt23*invgamt33*dexAt333 - exAtUU12*invgamt11*dgamt111 -
  exAtUU11*invgamt12*dgamt111 - exAtUU22*invgamt11*dgamt112 -
  2*exAtUU12*invgamt12*dgamt112 - exAtUU11*invgamt22*dgamt112 -
  exAtUU23*invgamt11*dgamt113 - exAtUU13*invgamt12*dgamt113 -
  exAtUU12*invgamt13*dgamt113 - exAtUU11*invgamt23*dgamt113 -
  exAtUU22*invgamt12*dgamt122 - exAtUU12*invgamt22*dgamt122 -
  exAtUU23*invgamt12*dgamt123 - exAtUU22*invgamt13*dgamt123 -
  exAtUU13*invgamt22*dgamt123 - exAtUU12*invgamt23*dgamt123 -
  exAtUU23*invgamt13*dgamt133 - exAtUU13*invgamt23*dgamt133 -
  2*exAtUU12*invgamt12*dgamt211 - 2*exAtUU22*invgamt12*dgamt212 -
  2*exAtUU12*invgamt22*dgamt212 - 2*exAtUU23*invgamt12*dgamt213 -
  2*exAtUU12*invgamt23*dgamt213 - 2*exAtUU22*invgamt22*dgamt222 -
  2*exAtUU23*invgamt22*dgamt223 - 2*exAtUU22*invgamt23*dgamt223 -
  2*exAtUU23*invgamt23*dgamt233 - exAtUU13*invgamt12*dgamt311 -
  exAtUU12*invgamt13*dgamt311 - exAtUU23*invgamt12*dgamt312 -
  exAtUU22*invgamt13*dgamt312 - exAtUU13*invgamt22*dgamt312 -
  exAtUU12*invgamt23*dgamt312 - exAtUU33*invgamt12*dgamt313 -
  exAtUU23*invgamt13*dgamt313 - exAtUU13*invgamt23*dgamt313 -
  exAtUU12*invgamt33*dgamt313 - exAtUU23*invgamt22*dgamt322 -
  exAtUU22*invgamt23*dgamt322 - exAtUU33*invgamt22*dgamt323 -
  2*exAtUU23*invgamt23*dgamt323 - exAtUU22*invgamt33*dgamt323 -
  exAtUU33*invgamt23*dgamt333 - exAtUU23*invgamt33*dgamt333
;

const auto
trdexAtUU3
=
invgamt11*invgamt13*dexAt111 +
  (invgamt12*invgamt13 + invgamt11*invgamt23)*dexAt112 +
  Power(invgamt13,2)*dexAt113 + invgamt11*invgamt33*dexAt113 +
  invgamt12*invgamt23*dexAt122 + invgamt13*invgamt23*dexAt123 +
  invgamt12*invgamt33*dexAt123 + invgamt13*invgamt33*dexAt133 +
  invgamt12*invgamt13*dexAt211 + invgamt13*invgamt22*dexAt212 +
  invgamt12*invgamt23*dexAt212 + invgamt13*invgamt23*dexAt213 +
  invgamt12*invgamt33*dexAt213 + invgamt22*invgamt23*dexAt222 +
  Power(invgamt23,2)*dexAt223 + invgamt22*invgamt33*dexAt223 +
  invgamt23*invgamt33*dexAt233 + Power(invgamt13,2)*dexAt311 +
  2*invgamt13*invgamt23*dexAt312 + 2*invgamt13*invgamt33*dexAt313 +
  Power(invgamt23,2)*dexAt322 + 2*invgamt23*invgamt33*dexAt323 +
  Power(invgamt33,2)*dexAt333 - exAtUU13*invgamt11*dgamt111 -
  exAtUU11*invgamt13*dgamt111 - exAtUU23*invgamt11*dgamt112 -
  exAtUU13*invgamt12*dgamt112 - exAtUU12*invgamt13*dgamt112 -
  exAtUU11*invgamt23*dgamt112 - exAtUU33*invgamt11*dgamt113 -
  2*exAtUU13*invgamt13*dgamt113 - exAtUU11*invgamt33*dgamt113 -
  exAtUU23*invgamt12*dgamt122 - exAtUU12*invgamt23*dgamt122 -
  exAtUU33*invgamt12*dgamt123 - exAtUU23*invgamt13*dgamt123 -
  exAtUU13*invgamt23*dgamt123 - exAtUU12*invgamt33*dgamt123 -
  exAtUU33*invgamt13*dgamt133 - exAtUU13*invgamt33*dgamt133 -
  exAtUU13*invgamt12*dgamt211 - exAtUU12*invgamt13*dgamt211 -
  exAtUU23*invgamt12*dgamt212 - exAtUU22*invgamt13*dgamt212 -
  exAtUU13*invgamt22*dgamt212 - exAtUU12*invgamt23*dgamt212 -
  exAtUU33*invgamt12*dgamt213 - exAtUU23*invgamt13*dgamt213 -
  exAtUU13*invgamt23*dgamt213 - exAtUU12*invgamt33*dgamt213 -
  exAtUU23*invgamt22*dgamt222 - exAtUU22*invgamt23*dgamt222 -
  exAtUU33*invgamt22*dgamt223 - 2*exAtUU23*invgamt23*dgamt223 -
  exAtUU22*invgamt33*dgamt223 - exAtUU33*invgamt23*dgamt233 -
  exAtUU23*invgamt33*dgamt233 - 2*exAtUU13*invgamt13*dgamt311 -
  2*exAtUU23*invgamt13*dgamt312 - 2*exAtUU13*invgamt23*dgamt312 -
  2*exAtUU33*invgamt13*dgamt313 - 2*exAtUU13*invgamt33*dgamt313 -
  2*exAtUU23*invgamt23*dgamt322 - 2*exAtUU33*invgamt23*dgamt323 -
  2*exAtUU23*invgamt33*dgamt323 - 2*exAtUU33*invgamt33*dgamt333
;


const auto trGt1 = p_trGt1[ijk];
ZtC1[ijk]
=
0.5*(-trGtd1 + trGt1)
;

const auto trGt2 = p_trGt2[ijk];
ZtC2[ijk]
=
0.5*(-trGtd2 + trGt2)
;

const auto trGt3 = p_trGt3[ijk];
ZtC3[ijk]
=
0.5*(-trGtd3 + trGt3)
;

const auto exKh = p_exKh[ijk];
const auto Theta = p_Theta[ijk];
HC[ijk]
=
0.3333333333333333*(-48*cpi*rho + 3*trR - 3*exAtUU11*exAt11 -
    6*exAtUU12*exAt12 - 6*exAtUU13*exAt13 - 3*exAtUU22*exAt22 -
    6*exAtUU23*exAt23 - 3*exAtUU33*exAt33 + 2*Power(exKh,2) + 8*exKh*Theta +
    8*Power(Theta,2))
;

const auto dexKh1 = p_dexKh1[ijk5];
const auto dexKh2 = p_dexKh2[ijk5];
const auto dexKh3 = p_dexKh3[ijk5];
const auto dTheta1 = p_dTheta1[ijk5];
const auto dTheta2 = p_dTheta2[ijk5];
const auto dTheta3 = p_dTheta3[ijk5];
MtC1[ijk]
=
0.3333333333333333*(-9*dlnW1*exAtUU11 - 9*dlnW2*exAtUU12 -
    9*dlnW3*exAtUU13 + 3*exAtUU11*Gt111 + 6*exAtUU12*Gt112 +
    6*exAtUU13*Gt113 + 3*exAtUU22*Gt122 + 6*exAtUU23*Gt123 +
    3*exAtUU33*Gt133 - 24*cpi*invgamt11*Sm1 - 24*cpi*invgamt12*Sm2 -
    24*cpi*invgamt13*Sm3 + 3*trdexAtUU1 - 2*invgamt11*dexKh1 -
    2*invgamt12*dexKh2 - 2*invgamt13*dexKh3 - 4*invgamt11*dTheta1 -
    4*invgamt12*dTheta2 - 4*invgamt13*dTheta3)
;

MtC2[ijk]
=
0.3333333333333333*(-9*dlnW1*exAtUU12 - 9*dlnW2*exAtUU22 -
    9*dlnW3*exAtUU23 + 3*exAtUU11*Gt211 + 6*exAtUU12*Gt212 +
    6*exAtUU13*Gt213 + 3*exAtUU22*Gt222 + 6*exAtUU23*Gt223 +
    3*exAtUU33*Gt233 - 24*cpi*invgamt12*Sm1 - 24*cpi*invgamt22*Sm2 -
    24*cpi*invgamt23*Sm3 + 3*trdexAtUU2 - 2*invgamt12*dexKh1 -
    2*invgamt22*dexKh2 - 2*invgamt23*dexKh3 - 4*invgamt12*dTheta1 -
    4*invgamt22*dTheta2 - 4*invgamt23*dTheta3)
;

MtC3[ijk]
=
0.3333333333333333*(-9*dlnW1*exAtUU13 - 9*dlnW2*exAtUU23 -
    9*dlnW3*exAtUU33 + 3*exAtUU11*Gt311 + 6*exAtUU12*Gt312 +
    6*exAtUU13*Gt313 + 3*exAtUU22*Gt322 + 6*exAtUU23*Gt323 +
    3*exAtUU33*Gt333 - 24*cpi*invgamt13*Sm1 - 24*cpi*invgamt23*Sm2 -
    24*cpi*invgamt33*Sm3 + 3*trdexAtUU3 - 2*invgamt13*dexKh1 -
    2*invgamt23*dexKh2 - 2*invgamt33*dexKh3 - 4*invgamt13*dTheta1 -
    4*invgamt23*dTheta2 - 4*invgamt33*dTheta3)
;


});
});

#endif // #ifndef Z4COWGPU_SET_CONSTRAINT_GF3D5_HXX

/* Z4cowGPU_set_constraint_GF3D5.hxx */

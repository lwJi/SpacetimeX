/* Z4cowGPU_set_rhs_blocks.hxx */
/* A variant for a probe: made from the generated header by reload_centres.py and hoist_loads.py, not by Generato */

const auto dtW = gf_dtW;
const auto dtgamt11 = gf_dtgamt[0];
const auto dtgamt12 = gf_dtgamt[1];
const auto dtgamt13 = gf_dtgamt[2];
const auto dtgamt22 = gf_dtgamt[3];
const auto dtgamt23 = gf_dtgamt[4];
const auto dtgamt33 = gf_dtgamt[5];
const auto dtexKh = gf_dtexKh;
const auto dtexAt11 = gf_dtexAt[0];
const auto dtexAt12 = gf_dtexAt[1];
const auto dtexAt13 = gf_dtexAt[2];
const auto dtexAt22 = gf_dtexAt[3];
const auto dtexAt23 = gf_dtexAt[4];
const auto dtexAt33 = gf_dtexAt[5];
const auto dttrGt1 = gf_dttrGt[0];
const auto dttrGt2 = gf_dttrGt[1];
const auto dttrGt3 = gf_dttrGt[2];
const auto dtTheta = gf_dtTheta;
const auto dtalpha = gf_dtalpha;
const auto dtbeta1 = gf_dtbeta[0];
const auto dtbeta2 = gf_dtbeta[1];
const auto dtbeta3 = gf_dtbeta[2];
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

auto gamt22 = p_gamt22[ijk];
auto gamt23 = p_gamt23[ijk];
auto gamt33 = p_gamt33[ijk];
const auto
invgamt11
=
-Power(gamt23,2) + gamt22*gamt33
;

auto gamt12 = p_gamt12[ijk];
auto gamt13 = p_gamt13[ijk];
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

auto gamt11 = p_gamt11[ijk];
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

const auto st_gamt11 = stencils.second(p_gamt11 + ijk);
auto beta1 = p_beta1[ijk];
auto beta2 = p_beta2[ijk];
auto beta3 = p_beta3[ijk];
const auto dgamt111 = st_gamt11.d1;
const auto dgamt211 = st_gamt11.d2;
const auto dgamt311 = st_gamt11.d3;
const auto ddgamt1111 = st_gamt11.dd11;
const auto ddgamt1211 = st_gamt11.dd12;
const auto ddgamt1311 = st_gamt11.dd13;
const auto ddgamt2211 = st_gamt11.dd22;
const auto ddgamt2311 = st_gamt11.dd23;
const auto ddgamt3311 = st_gamt11.dd33;
const auto dissgamt11 = st_gamt11.diss;
const auto
lapgamt11
=
ddgamt1111*invgamt11 + 2*ddgamt1211*invgamt12 + 2*ddgamt1311*invgamt13 +
  ddgamt2211*invgamt22 + 2*ddgamt2311*invgamt23 + ddgamt3311*invgamt33
;

auto
sumgamt11
=
dissgamt11 + dgamt111*beta1 + dgamt211*beta2 + dgamt311*beta3
;

const auto st_gamt12 = stencils.second(p_gamt12 + ijk);
beta1 = p_beta1[ijk];
beta2 = p_beta2[ijk];
beta3 = p_beta3[ijk];
const auto dgamt112 = st_gamt12.d1;
const auto dgamt212 = st_gamt12.d2;
const auto dgamt312 = st_gamt12.d3;
const auto ddgamt1112 = st_gamt12.dd11;
const auto ddgamt1212 = st_gamt12.dd12;
const auto ddgamt1312 = st_gamt12.dd13;
const auto ddgamt2212 = st_gamt12.dd22;
const auto ddgamt2312 = st_gamt12.dd23;
const auto ddgamt3312 = st_gamt12.dd33;
const auto dissgamt12 = st_gamt12.diss;
const auto
lapgamt12
=
ddgamt1112*invgamt11 + 2*ddgamt1212*invgamt12 + 2*ddgamt1312*invgamt13 +
  ddgamt2212*invgamt22 + 2*ddgamt2312*invgamt23 + ddgamt3312*invgamt33
;

auto
sumgamt12
=
dissgamt12 + dgamt112*beta1 + dgamt212*beta2 + dgamt312*beta3
;

const auto st_gamt13 = stencils.second(p_gamt13 + ijk);
beta1 = p_beta1[ijk];
beta2 = p_beta2[ijk];
beta3 = p_beta3[ijk];
const auto dgamt113 = st_gamt13.d1;
const auto dgamt213 = st_gamt13.d2;
const auto dgamt313 = st_gamt13.d3;
const auto ddgamt1113 = st_gamt13.dd11;
const auto ddgamt1213 = st_gamt13.dd12;
const auto ddgamt1313 = st_gamt13.dd13;
const auto ddgamt2213 = st_gamt13.dd22;
const auto ddgamt2313 = st_gamt13.dd23;
const auto ddgamt3313 = st_gamt13.dd33;
const auto dissgamt13 = st_gamt13.diss;
const auto
lapgamt13
=
ddgamt1113*invgamt11 + 2*ddgamt1213*invgamt12 + 2*ddgamt1313*invgamt13 +
  ddgamt2213*invgamt22 + 2*ddgamt2313*invgamt23 + ddgamt3313*invgamt33
;

auto
sumgamt13
=
dissgamt13 + dgamt113*beta1 + dgamt213*beta2 + dgamt313*beta3
;

const auto st_gamt22 = stencils.second(p_gamt22 + ijk);
beta1 = p_beta1[ijk];
beta2 = p_beta2[ijk];
beta3 = p_beta3[ijk];
const auto dgamt122 = st_gamt22.d1;
const auto dgamt222 = st_gamt22.d2;
const auto dgamt322 = st_gamt22.d3;
const auto ddgamt1122 = st_gamt22.dd11;
const auto ddgamt1222 = st_gamt22.dd12;
const auto ddgamt1322 = st_gamt22.dd13;
const auto ddgamt2222 = st_gamt22.dd22;
const auto ddgamt2322 = st_gamt22.dd23;
const auto ddgamt3322 = st_gamt22.dd33;
const auto dissgamt22 = st_gamt22.diss;
const auto
lapgamt22
=
ddgamt1122*invgamt11 + 2*ddgamt1222*invgamt12 + 2*ddgamt1322*invgamt13 +
  ddgamt2222*invgamt22 + 2*ddgamt2322*invgamt23 + ddgamt3322*invgamt33
;

auto
sumgamt22
=
dissgamt22 + dgamt122*beta1 + dgamt222*beta2 + dgamt322*beta3
;

const auto st_gamt23 = stencils.second(p_gamt23 + ijk);
beta1 = p_beta1[ijk];
beta2 = p_beta2[ijk];
beta3 = p_beta3[ijk];
const auto dgamt123 = st_gamt23.d1;
const auto dgamt223 = st_gamt23.d2;
const auto dgamt323 = st_gamt23.d3;
const auto ddgamt1123 = st_gamt23.dd11;
const auto ddgamt1223 = st_gamt23.dd12;
const auto ddgamt1323 = st_gamt23.dd13;
const auto ddgamt2223 = st_gamt23.dd22;
const auto ddgamt2323 = st_gamt23.dd23;
const auto ddgamt3323 = st_gamt23.dd33;
const auto dissgamt23 = st_gamt23.diss;
const auto
lapgamt23
=
ddgamt1123*invgamt11 + 2*ddgamt1223*invgamt12 + 2*ddgamt1323*invgamt13 +
  ddgamt2223*invgamt22 + 2*ddgamt2323*invgamt23 + ddgamt3323*invgamt33
;

auto
sumgamt23
=
dissgamt23 + dgamt123*beta1 + dgamt223*beta2 + dgamt323*beta3
;

const auto st_gamt33 = stencils.second(p_gamt33 + ijk);
beta1 = p_beta1[ijk];
beta2 = p_beta2[ijk];
beta3 = p_beta3[ijk];
const auto dgamt133 = st_gamt33.d1;
const auto dgamt233 = st_gamt33.d2;
const auto dgamt333 = st_gamt33.d3;
const auto ddgamt1133 = st_gamt33.dd11;
const auto ddgamt1233 = st_gamt33.dd12;
const auto ddgamt1333 = st_gamt33.dd13;
const auto ddgamt2233 = st_gamt33.dd22;
const auto ddgamt2333 = st_gamt33.dd23;
const auto ddgamt3333 = st_gamt33.dd33;
const auto dissgamt33 = st_gamt33.diss;
const auto
lapgamt33
=
ddgamt1133*invgamt11 + 2*ddgamt1233*invgamt12 + 2*ddgamt1333*invgamt13 +
  ddgamt2233*invgamt22 + 2*ddgamt2333*invgamt23 + ddgamt3333*invgamt33
;

auto
sumgamt33
=
dissgamt33 + dgamt133*beta1 + dgamt233*beta2 + dgamt333*beta3
;

const auto
GtDDD111
=
0.5*dgamt111
;

const auto
GtDDD112
=
0.5*dgamt211
;

const auto
GtDDD113
=
0.5*dgamt311
;

const auto
GtDDD122
=
-0.5*dgamt122 + dgamt212
;

const auto
GtDDD123
=
0.5*(-dgamt123 + dgamt213 + dgamt312)
;

const auto
GtDDD133
=
-0.5*dgamt133 + dgamt313
;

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

const auto
GtDDD222
=
0.5*dgamt222
;

const auto
GtDDD223
=
0.5*dgamt322
;

const auto
GtDDD233
=
-0.5*dgamt233 + dgamt323
;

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

const auto
GtDDD333
=
0.5*dgamt333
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

auto
R11
=
-0.5*lapgamt11 + GtDDD111*trGtd1 + GtDDD112*trGtd2 + GtDDD113*trGtd3
;

auto
R12
=
0.5*(-lapgamt12 + GtDDD112*trGtd1 + GtDDD211*trGtd1 + GtDDD122*trGtd2 +
    GtDDD212*trGtd2 + GtDDD123*trGtd3 + GtDDD213*trGtd3)
;

auto
R13
=
0.5*(-lapgamt13 + GtDDD113*trGtd1 + GtDDD311*trGtd1 + GtDDD123*trGtd2 +
    GtDDD312*trGtd2 + GtDDD133*trGtd3 + GtDDD313*trGtd3)
;

auto
R22
=
-0.5*lapgamt22 + GtDDD212*trGtd1 + GtDDD222*trGtd2 + GtDDD223*trGtd3
;

auto
R23
=
0.5*(-lapgamt23 + GtDDD213*trGtd1 + GtDDD312*trGtd1 + GtDDD223*trGtd2 +
    GtDDD322*trGtd2 + GtDDD233*trGtd3 + GtDDD323*trGtd3)
;

auto
R33
=
-0.5*lapgamt33 + GtDDD313*trGtd1 + GtDDD323*trGtd2 + GtDDD333*trGtd3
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

R11
+=
3*Gt111*GtDDU111 + 3*Gt112*GtDDU112 + 3*Gt113*GtDDU113 + 2*Gt211*GtDDU121 +
  2*Gt212*GtDDU122 + 2*Gt213*GtDDU123 + 2*Gt311*GtDDU131 +
  2*Gt312*GtDDU132 + 2*Gt313*GtDDU133 + Gt211*GtDDU211 + Gt212*GtDDU212 +
  Gt213*GtDDU213 + Gt311*GtDDU311 + Gt312*GtDDU312 + Gt313*GtDDU313
;

R12
+=
Gt122*GtDDU112 + Gt123*GtDDU113 + Gt111*GtDDU121 + Gt212*GtDDU121 +
  Gt222*GtDDU122 + Gt113*GtDDU123 + Gt223*GtDDU123 + Gt312*GtDDU131 +
  Gt322*GtDDU132 + Gt323*GtDDU133 + Gt111*GtDDU211 +
  Gt112*(GtDDU111 + GtDDU122 + GtDDU212) + Gt113*GtDDU213 +
  2*Gt211*GtDDU221 + 2*Gt212*GtDDU222 + 2*Gt213*GtDDU223 + Gt311*GtDDU231 +
  Gt312*GtDDU232 + Gt313*GtDDU233 + Gt311*GtDDU321 + Gt312*GtDDU322 +
  Gt313*GtDDU323
;

R13
+=
Gt123*GtDDU112 + Gt133*GtDDU113 + Gt213*GtDDU121 + Gt223*GtDDU122 +
  Gt233*GtDDU123 + Gt111*GtDDU131 + Gt313*GtDDU131 + Gt112*GtDDU132 +
  Gt323*GtDDU132 + Gt333*GtDDU133 + Gt211*GtDDU231 + Gt212*GtDDU232 +
  Gt213*GtDDU233 + Gt111*GtDDU311 + Gt112*GtDDU312 +
  Gt113*(GtDDU111 + GtDDU133 + GtDDU313) + Gt211*GtDDU321 + Gt212*GtDDU322 +
  Gt213*GtDDU323 + 2*Gt311*GtDDU331 + 2*Gt312*GtDDU332 + 2*Gt313*GtDDU333
;

R22
+=
Gt123*GtDDU123 + Gt112*(GtDDU121 + 2*GtDDU211) +
  Gt122*(GtDDU122 + 2*GtDDU212) + 2*Gt123*GtDDU213 + 3*Gt212*GtDDU221 +
  3*Gt222*GtDDU222 + 3*Gt223*GtDDU223 + 2*Gt312*GtDDU231 +
  2*Gt322*GtDDU232 + 2*Gt323*GtDDU233 + Gt312*GtDDU321 + Gt322*GtDDU322 +
  Gt323*GtDDU323
;

R23
+=
Gt123*GtDDU133 + Gt113*GtDDU211 + Gt123*GtDDU212 + Gt133*GtDDU213 +
  Gt213*GtDDU221 + Gt223*GtDDU222 + Gt233*GtDDU223 + Gt212*GtDDU231 +
  Gt313*GtDDU231 + Gt222*GtDDU232 + Gt323*GtDDU232 + Gt223*GtDDU233 +
  Gt333*GtDDU233 + Gt112*(GtDDU131 + GtDDU311) +
  Gt122*(GtDDU132 + GtDDU312) + Gt123*GtDDU313 + Gt212*GtDDU321 +
  Gt222*GtDDU322 + Gt223*GtDDU323 + 2*Gt312*GtDDU331 + 2*Gt322*GtDDU332 +
  2*Gt323*GtDDU333
;

R33
+=
Gt133*GtDDU133 + Gt213*GtDDU231 + Gt223*GtDDU232 + Gt233*GtDDU233 +
  Gt113*(GtDDU131 + 2*GtDDU311) + Gt123*(GtDDU132 + 2*GtDDU312) +
  2*Gt133*GtDDU313 + 2*Gt213*GtDDU321 + 2*Gt223*GtDDU322 +
  2*Gt233*GtDDU323 + 3*Gt313*GtDDU331 + 3*Gt323*GtDDU332 + 3*Gt333*GtDDU333
;


const auto st_beta1 = stencils.second(p_beta1 + ijk);
const auto dbeta11 = st_beta1.d1;
const auto dbeta21 = st_beta1.d2;
const auto dbeta31 = st_beta1.d3;
const auto ddbeta111 = st_beta1.dd11;
const auto ddbeta121 = st_beta1.dd12;
const auto ddbeta131 = st_beta1.dd13;
const auto ddbeta221 = st_beta1.dd22;
const auto ddbeta231 = st_beta1.dd23;
const auto ddbeta331 = st_beta1.dd33;
const auto dissbeta1 = st_beta1.diss;
const auto
lapbeta1
=
ddbeta111*invgamt11 + 2*ddbeta121*invgamt12 + 2*ddbeta131*invgamt13 +
  ddbeta221*invgamt22 + 2*ddbeta231*invgamt23 + ddbeta331*invgamt33
;

const auto st_beta2 = stencils.second(p_beta2 + ijk);
const auto dbeta12 = st_beta2.d1;
const auto dbeta22 = st_beta2.d2;
const auto dbeta32 = st_beta2.d3;
const auto ddbeta112 = st_beta2.dd11;
const auto ddbeta122 = st_beta2.dd12;
const auto ddbeta132 = st_beta2.dd13;
const auto ddbeta222 = st_beta2.dd22;
const auto ddbeta232 = st_beta2.dd23;
const auto ddbeta332 = st_beta2.dd33;
const auto dissbeta2 = st_beta2.diss;
const auto
lapbeta2
=
ddbeta112*invgamt11 + 2*ddbeta122*invgamt12 + 2*ddbeta132*invgamt13 +
  ddbeta222*invgamt22 + 2*ddbeta232*invgamt23 + ddbeta332*invgamt33
;

const auto st_beta3 = stencils.second(p_beta3 + ijk);
const auto exAt11 = p_exAt11[ijk];
auto alpha = p_alpha[ijk];
const auto exAt12 = p_exAt12[ijk];
const auto exAt13 = p_exAt13[ijk];
const auto exAt22 = p_exAt22[ijk];
const auto exAt23 = p_exAt23[ijk];
const auto exAt33 = p_exAt33[ijk];
const auto trGt1 = p_trGt1[ijk];
const auto trGt2 = p_trGt2[ijk];
const auto trGt3 = p_trGt3[ijk];
auto exKh = p_exKh[ijk];
auto Theta = p_Theta[ijk];
gamt11 = p_gamt11[ijk];
gamt12 = p_gamt12[ijk];
gamt13 = p_gamt13[ijk];
gamt22 = p_gamt22[ijk];
gamt23 = p_gamt23[ijk];
gamt33 = p_gamt33[ijk];
beta1 = p_beta1[ijk];
beta2 = p_beta2[ijk];
beta3 = p_beta3[ijk];
const auto dbeta13 = st_beta3.d1;
const auto dbeta23 = st_beta3.d2;
const auto dbeta33 = st_beta3.d3;
const auto ddbeta113 = st_beta3.dd11;
const auto ddbeta123 = st_beta3.dd12;
const auto ddbeta133 = st_beta3.dd13;
const auto ddbeta223 = st_beta3.dd22;
const auto ddbeta233 = st_beta3.dd23;
const auto ddbeta333 = st_beta3.dd33;
const auto dissbeta3 = st_beta3.diss;
const auto
lapbeta3
=
ddbeta113*invgamt11 + 2*ddbeta123*invgamt12 + 2*ddbeta133*invgamt13 +
  ddbeta223*invgamt22 + 2*ddbeta233*invgamt23 + ddbeta333*invgamt33
;

const auto
ddivbeta1
=
ddbeta111 + ddbeta122 + ddbeta133
;

const auto
ddivbeta2
=
ddbeta121 + ddbeta222 + ddbeta233
;

const auto
ddivbeta3
=
ddbeta131 + ddbeta232 + ddbeta333
;

if (store)
dtgamt11[ijk]
=
sumgamt11 - 2*alpha*exAt11 + 0.3333333333333333*
   (4*dbeta11 - 2*(dbeta22 + dbeta33))*gamt11 + 2*dbeta12*gamt12 +
  2*dbeta13*gamt13
;

if (store)
dtgamt12[ijk]
=
sumgamt12 - 2*alpha*exAt12 + dbeta21*gamt11 + dbeta11*gamt12 +
  dbeta22*gamt12 - 0.6666666666666666*(dbeta11 + dbeta22 + dbeta33)*gamt12 +
  dbeta23*gamt13 + dbeta12*gamt22 + dbeta13*gamt23
;

if (store)
dtgamt13[ijk]
=
sumgamt13 - 2*alpha*exAt13 + dbeta31*gamt11 + dbeta32*gamt12 +
  dbeta11*gamt13 + dbeta33*gamt13 -
  0.6666666666666666*(dbeta11 + dbeta22 + dbeta33)*gamt13 + dbeta12*gamt23 +
  dbeta13*gamt33
;

if (store)
dtgamt22[ijk]
=
sumgamt22 - 2*alpha*exAt22 + 2*dbeta21*gamt12 + 2*dbeta22*gamt22 -
  0.6666666666666666*(dbeta11 + dbeta22 + dbeta33)*gamt22 + 2*dbeta23*gamt23
;

if (store)
dtgamt23[ijk]
=
sumgamt23 - 2*alpha*exAt23 + dbeta31*gamt12 + dbeta21*gamt13 +
  dbeta32*gamt22 + dbeta22*gamt23 + dbeta33*gamt23 -
  0.6666666666666666*(dbeta11 + dbeta22 + dbeta33)*gamt23 + dbeta23*gamt33
;

if (store)
dtgamt33[ijk]
=
sumgamt33 - 2*alpha*exAt33 + 2*dbeta31*gamt13 + 2*dbeta32*gamt23 +
  2*dbeta33*gamt33 - 0.6666666666666666*(dbeta11 + dbeta22 + dbeta33)*gamt33
;

const CCTK_REAL ceta = calceta(p.x, p.y, p.z);

if (store)
dtbeta1[ijk]
=
dissbeta1 + (-ceta + dbeta11)*beta1 + dbeta21*beta2 + dbeta31*beta3 +
  cmuS*trGt1
;

if (store)
dtbeta2[ijk]
=
dissbeta2 + dbeta12*beta1 + (-ceta + dbeta22)*beta2 + dbeta32*beta3 +
  cmuS*trGt2
;

if (store)
dtbeta3[ijk]
=
dissbeta3 + dbeta13*beta1 + dbeta23*beta2 - ceta*beta3 + dbeta33*beta3 +
  cmuS*trGt3
;

auto
sumtrGt1
=
0.3333333333333333*(ddivbeta1*invgamt11 + ddivbeta2*invgamt12 +
    ddivbeta3*invgamt13 + 3*lapbeta1 - dbeta11*trGtd1 + 2*dbeta22*trGtd1 +
    2*dbeta33*trGtd1 - 3*dbeta21*trGtd2 - 3*dbeta31*trGtd3 +
    6*ckappa1*alpha*(trGtd1 - trGt1))
;

auto
sumtrGt2
=
0.3333333333333333*(ddivbeta1*invgamt12 + ddivbeta2*invgamt22 +
    ddivbeta3*invgamt23 + 3*lapbeta2 - 3*dbeta12*trGtd1 + 2*dbeta11*trGtd2 -
    dbeta22*trGtd2 + 2*dbeta33*trGtd2 - 3*dbeta32*trGtd3 +
    6*ckappa1*alpha*(trGtd2 - trGt2))
;

auto
sumtrGt3
=
0.3333333333333333*(ddivbeta1*invgamt13 + ddivbeta2*invgamt23 +
    ddivbeta3*invgamt33 + 3*lapbeta3 - 3*dbeta13*trGtd1 - 3*dbeta23*trGtd2 +
    2*dbeta11*trGtd3 + 2*dbeta22*trGtd3 - dbeta33*trGtd3 +
    6*ckappa1*alpha*(trGtd3 - trGt3))
;

auto
sumexKh
=
0.3333333333333333*alpha*(Power(exKh,2) + 4*exKh*Theta +
    Theta*(-3*ckappa1*(-1 + ckappa2) + 4*Theta))
;

auto
sumTheta
=
0.3333333333333333*alpha*(Power(exKh,2) + 4*exKh*Theta +
    Theta*(-3*ckappa1*(2 + ckappa2) + 4*Theta))
;

const auto
exAtUD11
=
invgamt11*exAt11 + invgamt12*exAt12 + invgamt13*exAt13
;

const auto
exAtUD12
=
invgamt11*exAt12 + invgamt12*exAt22 + invgamt13*exAt23
;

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

auto
sumexAt11
=
2*((dbeta12 - exAtUD21*alpha)*exAt12 + (dbeta13 - exAtUD31*alpha)*exAt13) +
  0.3333333333333333*exAt11*(4*dbeta11 - 2*(dbeta22 + dbeta33) +
     alpha*(-6*exAtUD11 + 3*exKh + 6*Theta))
;

auto
sumexAt12
=
(dbeta21 - 2*exAtUD12*alpha)*exAt11 + (dbeta23 - 2*exAtUD32*alpha)*exAt13 +
  dbeta12*exAt22 + dbeta13*exAt23 +
  0.3333333333333333*exAt12*(dbeta11 + dbeta22 - 2*dbeta33 +
     alpha*(-6*exAtUD22 + 3*exKh + 6*Theta))
;

auto
sumexAt13
=
(dbeta31 - 2*exAtUD13*alpha)*exAt11 + (dbeta32 - 2*exAtUD23*alpha)*exAt12 +
  0.3333333333333333*dbeta11*exAt13 - 0.6666666666666666*dbeta22*exAt13 +
  0.3333333333333333*dbeta33*exAt13 - 2*exAtUD33*alpha*exAt13 +
  dbeta12*exAt23 + dbeta13*exAt33 + alpha*exAt13*exKh + 2*alpha*exAt13*Theta
;

auto
sumexAt22
=
2*(dbeta21 - exAtUD12*alpha)*exAt12 + 2*(dbeta23 - exAtUD32*alpha)*exAt23 +
  0.3333333333333333*exAt22*(-2*(dbeta11 - 2*dbeta22 + dbeta33) +
     alpha*(-6*exAtUD22 + 3*exKh + 6*Theta))
;

auto
sumexAt23
=
dbeta31*exAt12 - 2*exAtUD13*alpha*exAt12 + dbeta21*exAt13 + dbeta32*exAt22 -
  2*exAtUD23*alpha*exAt22 + dbeta22*exAt23 + dbeta33*exAt23 -
  0.6666666666666666*(dbeta11 + dbeta22 + dbeta33)*exAt23 -
  2*exAtUD33*alpha*exAt23 + dbeta23*exAt33 + alpha*exAt23*exKh +
  2*alpha*exAt23*Theta
;

auto
sumexAt33
=
2*(dbeta31 - exAtUD13*alpha)*exAt13 + 2*(dbeta32 - exAtUD23*alpha)*exAt23 +
  0.3333333333333333*exAt33*(-2*(dbeta11 + dbeta22 - 2*dbeta33) +
     alpha*(-6*exAtUD33 + 3*exKh + 6*Theta))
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

sumexKh
+=
alpha*(exAtUU11*exAt11 + 2*exAtUU12*exAt12 + 2*exAtUU13*exAt13 +
    exAtUU22*exAt22 + 2*exAtUU23*exAt23 + exAtUU33*exAt33)
;

sumTheta
+=
-0.5*alpha*(exAtUU11*exAt11 + 2*exAtUU12*exAt12 + 2*exAtUU13*exAt13 +
    exAtUU22*exAt22 + 2*exAtUU23*exAt23 + exAtUU33*exAt33)
;

sumtrGt1
+=
2*(exAtUU11*Gt111 + 2*exAtUU12*Gt112 + 2*exAtUU13*Gt113 + exAtUU22*Gt122 +
    2*exAtUU23*Gt123 + exAtUU33*Gt133)*alpha
;

sumtrGt2
+=
2*(exAtUU11*Gt211 + 2*exAtUU12*Gt212 + 2*exAtUU13*Gt213 + exAtUU22*Gt222 +
    2*exAtUU23*Gt223 + exAtUU33*Gt233)*alpha
;

sumtrGt3
+=
2*(exAtUU11*Gt311 + 2*exAtUU12*Gt312 + 2*exAtUU13*Gt313 + exAtUU22*Gt322 +
    2*exAtUU23*Gt323 + exAtUU33*Gt333)*alpha
;


const auto st_W = stencils.second(p_W + ijk);
auto W = p_W[ijk];
beta1 = p_beta1[ijk];
beta2 = p_beta2[ijk];
beta3 = p_beta3[ijk];
alpha = p_alpha[ijk];
exKh = p_exKh[ijk];
Theta = p_Theta[ijk];
gamt11 = p_gamt11[ijk];
gamt12 = p_gamt12[ijk];
gamt13 = p_gamt13[ijk];
gamt22 = p_gamt22[ijk];
gamt23 = p_gamt23[ijk];
gamt33 = p_gamt33[ijk];
const auto dW1 = st_W.d1;
const auto dW2 = st_W.d2;
const auto dW3 = st_W.d3;
const auto ddW11 = st_W.dd11;
const auto ddW12 = st_W.dd12;
const auto ddW13 = st_W.dd13;
const auto ddW22 = st_W.dd22;
const auto ddW23 = st_W.dd23;
const auto ddW33 = st_W.dd33;
const auto dissW = st_W.diss;
if (store)
dtW[ijk]
=
dissW + dW1*beta1 + dW2*beta2 + dW3*beta3 -
  0.3333333333333333*(dbeta11 + dbeta22 + dbeta33)*W +
  0.3333333333333333*alpha*exKh*W + 0.6666666666666666*alpha*Theta*W
;

const auto
invW
=
1/W
;

const auto
dlnW1
=
dW1*invW
;

const auto
dlnW2
=
dW2*invW
;

const auto
dlnW3
=
dW3*invW
;

const auto
tDtDW11
=
ddW11 - dW1*Gt111 - dW2*Gt211 - dW3*Gt311
;

const auto
tDtDW12
=
ddW12 - dW1*Gt112 - dW2*Gt212 - dW3*Gt312
;

const auto
tDtDW13
=
ddW13 - dW1*Gt113 - dW2*Gt213 - dW3*Gt313
;

const auto
tDtDW22
=
ddW22 - dW1*Gt122 - dW2*Gt222 - dW3*Gt322
;

const auto
tDtDW23
=
ddW23 - dW1*Gt123 - dW2*Gt223 - dW3*Gt323
;

const auto
tDtDW33
=
ddW33 - dW1*Gt133 - dW2*Gt233 - dW3*Gt333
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

R11
+=
RtW11
;

R12
+=
RtW12
;

R13
+=
RtW13
;

R22
+=
RtW22
;

R23
+=
RtW23
;

R33
+=
RtW33
;

sumtrGt1
+=
-6*(dlnW1*exAtUU11 + dlnW2*exAtUU12 + dlnW3*exAtUU13)*alpha
;

sumtrGt2
+=
-6*(dlnW1*exAtUU12 + dlnW2*exAtUU22 + dlnW3*exAtUU23)*alpha
;

sumtrGt3
+=
-6*(dlnW1*exAtUU13 + dlnW2*exAtUU23 + dlnW3*exAtUU33)*alpha
;


const auto st_alpha = stencils.second(p_alpha + ijk);
beta1 = p_beta1[ijk];
beta2 = p_beta2[ijk];
beta3 = p_beta3[ijk];
alpha = p_alpha[ijk];
exKh = p_exKh[ijk];
gamt11 = p_gamt11[ijk];
gamt12 = p_gamt12[ijk];
gamt13 = p_gamt13[ijk];
gamt22 = p_gamt22[ijk];
gamt23 = p_gamt23[ijk];
gamt33 = p_gamt33[ijk];
const auto dalpha1 = st_alpha.d1;
const auto dalpha2 = st_alpha.d2;
const auto dalpha3 = st_alpha.d3;
const auto ddalpha11 = st_alpha.dd11;
const auto ddalpha12 = st_alpha.dd12;
const auto ddalpha13 = st_alpha.dd13;
const auto ddalpha22 = st_alpha.dd22;
const auto ddalpha23 = st_alpha.dd23;
const auto ddalpha33 = st_alpha.dd33;
const auto dissalpha = st_alpha.diss;
if (store)
dtalpha[ijk]
=
dissalpha + dalpha1*beta1 + dalpha2*beta2 + dalpha3*beta3 - cmuL*alpha*exKh
;

const auto
dlnWdalpha
=
dalpha1*(dlnW1*invgamt11 + dlnW2*invgamt12 + dlnW3*invgamt13) +
  dalpha2*(dlnW1*invgamt12 + dlnW2*invgamt22 + dlnW3*invgamt23) +
  dalpha3*(dlnW1*invgamt13 + dlnW2*invgamt23 + dlnW3*invgamt33)
;

const auto
DDalpha11
=
ddalpha11 + 2*dalpha1*dlnW1 - dalpha1*Gt111 - dalpha2*Gt211 -
  dalpha3*Gt311 - dlnWdalpha*gamt11
;

const auto
DDalpha12
=
ddalpha12 + dalpha2*dlnW1 + dalpha1*dlnW2 - dalpha1*Gt112 - dalpha2*Gt212 -
  dalpha3*Gt312 - dlnWdalpha*gamt12
;

const auto
DDalpha13
=
ddalpha13 + dalpha3*dlnW1 + dalpha1*dlnW3 - dalpha1*Gt113 - dalpha2*Gt213 -
  dalpha3*Gt313 - dlnWdalpha*gamt13
;

const auto
DDalpha22
=
ddalpha22 + 2*dalpha2*dlnW2 - dalpha1*Gt122 - dalpha2*Gt222 -
  dalpha3*Gt322 - dlnWdalpha*gamt22
;

const auto
DDalpha23
=
ddalpha23 + dalpha3*dlnW2 + dalpha2*dlnW3 - dalpha1*Gt123 - dalpha2*Gt223 -
  dalpha3*Gt323 - dlnWdalpha*gamt23
;

const auto
DDalpha33
=
ddalpha33 + 2*dalpha3*dlnW3 - dalpha1*Gt133 - dalpha2*Gt233 -
  dalpha3*Gt333 - dlnWdalpha*gamt33
;

sumtrGt1
+=
-2*(dalpha1*exAtUU11 + dalpha2*exAtUU12 + dalpha3*exAtUU13)
;

sumtrGt2
+=
-2*(dalpha1*exAtUU12 + dalpha2*exAtUU22 + dalpha3*exAtUU23)
;

sumtrGt3
+=
-2*(dalpha1*exAtUU13 + dalpha2*exAtUU23 + dalpha3*exAtUU33)
;


const auto st_exKh = stencils.first(p_exKh + ijk);
const auto dexKh1 = st_exKh.d1;
const auto dexKh2 = st_exKh.d2;
const auto dexKh3 = st_exKh.d3;
const auto dissexKh = st_exKh.diss;
const auto st_trGt1 = stencils.first(p_trGt1 + ijk);
const auto dtrGt11 = st_trGt1.d1;
const auto dtrGt21 = st_trGt1.d2;
const auto dtrGt31 = st_trGt1.d3;
const auto disstrGt1 = st_trGt1.diss;
const auto st_trGt2 = stencils.first(p_trGt2 + ijk);
const auto dtrGt12 = st_trGt2.d1;
const auto dtrGt22 = st_trGt2.d2;
const auto dtrGt32 = st_trGt2.d3;
const auto disstrGt2 = st_trGt2.diss;
const auto st_trGt3 = stencils.first(p_trGt3 + ijk);
const auto dtrGt13 = st_trGt3.d1;
const auto dtrGt23 = st_trGt3.d2;
const auto dtrGt33 = st_trGt3.d3;
const auto disstrGt3 = st_trGt3.diss;
const auto st_Theta = stencils.first(p_Theta + ijk);
W = p_W[ijk];
const auto dTheta1 = st_Theta.d1;
const auto dTheta2 = st_Theta.d2;
const auto dTheta3 = st_Theta.d3;
const auto dissTheta = st_Theta.diss;
R11
+=
dtrGt11*gamt11 + dtrGt12*gamt12 + dtrGt13*gamt13
;

R12
+=
0.5*(dtrGt21*gamt11 + (dtrGt11 + dtrGt22)*gamt12 + dtrGt23*gamt13 +
    dtrGt12*gamt22 + dtrGt13*gamt23)
;

R13
+=
0.5*(dtrGt31*gamt11 + dtrGt32*gamt12 + dtrGt11*gamt13 + dtrGt33*gamt13 +
    dtrGt12*gamt23 + dtrGt13*gamt33)
;

R22
+=
dtrGt21*gamt12 + dtrGt22*gamt22 + dtrGt23*gamt23
;

R23
+=
0.5*(dtrGt31*gamt12 + dtrGt21*gamt13 + dtrGt32*gamt22 + dtrGt22*gamt23 +
    dtrGt33*gamt23 + dtrGt23*gamt33)
;

R33
+=
dtrGt31*gamt13 + dtrGt32*gamt23 + dtrGt33*gamt33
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

const auto
trR
=
invgam11*R11 + 2*invgam12*R12 + 2*invgam13*R13 + invgam22*R22 +
  2*invgam23*R23 + invgam33*R33
;

const auto
exAtSrc11
=
-DDalpha11 + R11*alpha
;

const auto
exAtSrc12
=
-DDalpha12 + R12*alpha
;

const auto
exAtSrc13
=
-DDalpha13 + R13*alpha
;

const auto
exAtSrc22
=
-DDalpha22 + R22*alpha
;

const auto
exAtSrc23
=
-DDalpha23 + R23*alpha
;

const auto
exAtSrc33
=
-DDalpha33 + R33*alpha
;

const auto
trexAtSrc
=
exAtSrc11*invgamt11 + 2*exAtSrc12*invgamt12 + 2*exAtSrc13*invgamt13 +
  exAtSrc22*invgamt22 + 2*exAtSrc23*invgamt23 + exAtSrc33*invgamt33
;

if (store)
dtexKh[ijk]
=
dissexKh - DDalpha11*invgam11 - 2*DDalpha12*invgam12 -
  2*DDalpha13*invgam13 - DDalpha22*invgam22 - 2*DDalpha23*invgam23 -
  DDalpha33*invgam33 + sumexKh + dexKh1*beta1 + dexKh2*beta2 + dexKh3*beta3
;

if (store)
dtTheta[ijk]
=
dissTheta + sumTheta + 0.5*trR*alpha + dTheta1*beta1 + dTheta2*beta2 +
  dTheta3*beta3
;

if (store)
dttrGt1[ijk]
=
disstrGt1 + sumtrGt1 - 0.6666666666666666*
   (2*dexKh1*invgamt11 + dTheta1*invgamt11 + 2*dexKh2*invgamt12 +
     dTheta2*invgamt12 + 2*dexKh3*invgamt13 + dTheta3*invgamt13)*alpha +
  dtrGt11*beta1 + dtrGt21*beta2 + dtrGt31*beta3
;

if (store)
dttrGt2[ijk]
=
disstrGt2 + sumtrGt2 - 0.6666666666666666*
   (2*dexKh1*invgamt12 + dTheta1*invgamt12 + 2*dexKh2*invgamt22 +
     dTheta2*invgamt22 + 2*dexKh3*invgamt23 + dTheta3*invgamt23)*alpha +
  dtrGt12*beta1 + dtrGt22*beta2 + dtrGt32*beta3
;

if (store)
dttrGt3[ijk]
=
disstrGt3 + sumtrGt3 - 0.6666666666666666*
   (2*dexKh1*invgamt13 + dTheta1*invgamt13 + 2*dexKh2*invgamt23 +
     dTheta2*invgamt23 + 2*dexKh3*invgamt33 + dTheta3*invgamt33)*alpha +
  dtrGt13*beta1 + dtrGt23*beta2 + dtrGt33*beta3
;

sumexAt11
+=
0.3333333333333333*(3*exAtSrc11 - trexAtSrc*gamt11)*Power(W,2)
;

sumexAt12
+=
0.3333333333333333*(3*exAtSrc12 - trexAtSrc*gamt12)*Power(W,2)
;

sumexAt13
+=
0.3333333333333333*(3*exAtSrc13 - trexAtSrc*gamt13)*Power(W,2)
;

sumexAt22
+=
0.3333333333333333*(3*exAtSrc22 - trexAtSrc*gamt22)*Power(W,2)
;

sumexAt23
+=
0.3333333333333333*(3*exAtSrc23 - trexAtSrc*gamt23)*Power(W,2)
;

sumexAt33
+=
0.3333333333333333*(3*exAtSrc33 - trexAtSrc*gamt33)*Power(W,2)
;


const auto st_exAt11 = stencils.first(p_exAt11 + ijk);
const auto dexAt111 = st_exAt11.d1;
const auto dexAt211 = st_exAt11.d2;
const auto dexAt311 = st_exAt11.d3;
const auto dissexAt11 = st_exAt11.diss;
const auto
advexAt11
=
dissexAt11 + dexAt111*beta1 + dexAt211*beta2 + dexAt311*beta3
;

if (store)
dtexAt11[ijk]
=
advexAt11 + sumexAt11
;

const auto st_exAt12 = stencils.first(p_exAt12 + ijk);
const auto dexAt112 = st_exAt12.d1;
const auto dexAt212 = st_exAt12.d2;
const auto dexAt312 = st_exAt12.d3;
const auto dissexAt12 = st_exAt12.diss;
const auto
advexAt12
=
dissexAt12 + dexAt112*beta1 + dexAt212*beta2 + dexAt312*beta3
;

if (store)
dtexAt12[ijk]
=
advexAt12 + sumexAt12
;

const auto st_exAt13 = stencils.first(p_exAt13 + ijk);
const auto dexAt113 = st_exAt13.d1;
const auto dexAt213 = st_exAt13.d2;
const auto dexAt313 = st_exAt13.d3;
const auto dissexAt13 = st_exAt13.diss;
const auto
advexAt13
=
dissexAt13 + dexAt113*beta1 + dexAt213*beta2 + dexAt313*beta3
;

if (store)
dtexAt13[ijk]
=
advexAt13 + sumexAt13
;

const auto st_exAt22 = stencils.first(p_exAt22 + ijk);
const auto dexAt122 = st_exAt22.d1;
const auto dexAt222 = st_exAt22.d2;
const auto dexAt322 = st_exAt22.d3;
const auto dissexAt22 = st_exAt22.diss;
const auto
advexAt22
=
dissexAt22 + dexAt122*beta1 + dexAt222*beta2 + dexAt322*beta3
;

if (store)
dtexAt22[ijk]
=
advexAt22 + sumexAt22
;

const auto st_exAt23 = stencils.first(p_exAt23 + ijk);
const auto dexAt123 = st_exAt23.d1;
const auto dexAt223 = st_exAt23.d2;
const auto dexAt323 = st_exAt23.d3;
const auto dissexAt23 = st_exAt23.diss;
const auto
advexAt23
=
dissexAt23 + dexAt123*beta1 + dexAt223*beta2 + dexAt323*beta3
;

if (store)
dtexAt23[ijk]
=
advexAt23 + sumexAt23
;

const auto st_exAt33 = stencils.first(p_exAt33 + ijk);
const auto dexAt133 = st_exAt33.d1;
const auto dexAt233 = st_exAt33.d2;
const auto dexAt333 = st_exAt33.d3;
const auto dissexAt33 = st_exAt33.diss;
const auto
advexAt33
=
dissexAt33 + dexAt133*beta1 + dexAt233*beta2 + dexAt333*beta3
;

if (store)
dtexAt33[ijk]
=
advexAt33 + sumexAt33
;


/* Z4cowGPU_set_rhs_blocks.hxx */

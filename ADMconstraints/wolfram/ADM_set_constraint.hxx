/* ADM_set_constraint.hxx */
/* Produced with Generato */

#ifndef ADM_SET_CONSTRAINT_HXX
#define ADM_SET_CONSTRAINT_HXX

const auto MC1 = gf_MC[0];
const auto MC2 = gf_MC[1];
const auto MC3 = gf_MC[2];
const auto eTt1 = gf_eTt[0];
const auto eTt2 = gf_eTt[1];
const auto eTt3 = gf_eTt[2];
const auto eT11 = gf_eT[0];
const auto eT12 = gf_eT[1];
const auto eT13 = gf_eT[2];
const auto eT22 = gf_eT[3];
const auto eT23 = gf_eT[4];
const auto eT33 = gf_eT[5];
const auto gam11 = gf_gam[0];
const auto gam12 = gf_gam[1];
const auto gam13 = gf_gam[2];
const auto gam22 = gf_gam[3];
const auto gam23 = gf_gam[4];
const auto gam33 = gf_gam[5];
const auto exK11 = gf_exK[0];
const auto exK12 = gf_exK[1];
const auto exK13 = gf_exK[2];
const auto exK22 = gf_exK[3];
const auto exK23 = gf_exK[4];
const auto exK33 = gf_exK[5];
const auto alpha = gf_alpha;
const auto beta1 = gf_beta[0];
const auto beta2 = gf_beta[1];
const auto beta3 = gf_beta[2];

noinline([&]() __attribute__((__flatten__, __hot__)) {
grid.loop_int_device<0, 0, 0>(
  grid.nghostzones, [=] ARITH_DEVICE(const PointDesc &p) ARITH_INLINE {
const int ijk = layout2.linear(p.i, p.j, p.k);

const auto dgam111 = calcderivs1_1(gam11, p.i, p.j, p.k);
const auto dgam112 = calcderivs1_1(gam12, p.i, p.j, p.k);
const auto dgam113 = calcderivs1_1(gam13, p.i, p.j, p.k);
const auto dgam122 = calcderivs1_1(gam22, p.i, p.j, p.k);
const auto dgam123 = calcderivs1_1(gam23, p.i, p.j, p.k);
const auto dgam133 = calcderivs1_1(gam33, p.i, p.j, p.k);
const auto dgam211 = calcderivs1_2(gam11, p.i, p.j, p.k);
const auto dgam212 = calcderivs1_2(gam12, p.i, p.j, p.k);
const auto dgam213 = calcderivs1_2(gam13, p.i, p.j, p.k);
const auto dgam222 = calcderivs1_2(gam22, p.i, p.j, p.k);
const auto dgam223 = calcderivs1_2(gam23, p.i, p.j, p.k);
const auto dgam233 = calcderivs1_2(gam33, p.i, p.j, p.k);
const auto dgam311 = calcderivs1_3(gam11, p.i, p.j, p.k);
const auto dgam312 = calcderivs1_3(gam12, p.i, p.j, p.k);
const auto dgam313 = calcderivs1_3(gam13, p.i, p.j, p.k);
const auto dgam322 = calcderivs1_3(gam22, p.i, p.j, p.k);
const auto dgam323 = calcderivs1_3(gam23, p.i, p.j, p.k);
const auto dgam333 = calcderivs1_3(gam33, p.i, p.j, p.k);
const auto dexK112 = calcderivs1_1(exK12, p.i, p.j, p.k);
const auto dexK113 = calcderivs1_1(exK13, p.i, p.j, p.k);
const auto dexK122 = calcderivs1_1(exK22, p.i, p.j, p.k);
const auto dexK123 = calcderivs1_1(exK23, p.i, p.j, p.k);
const auto dexK133 = calcderivs1_1(exK33, p.i, p.j, p.k);
const auto dexK211 = calcderivs1_2(exK11, p.i, p.j, p.k);
const auto dexK212 = calcderivs1_2(exK12, p.i, p.j, p.k);
const auto dexK213 = calcderivs1_2(exK13, p.i, p.j, p.k);
const auto dexK223 = calcderivs1_2(exK23, p.i, p.j, p.k);
const auto dexK233 = calcderivs1_2(exK33, p.i, p.j, p.k);
const auto dexK311 = calcderivs1_3(exK11, p.i, p.j, p.k);
const auto dexK312 = calcderivs1_3(exK12, p.i, p.j, p.k);
const auto dexK313 = calcderivs1_3(exK13, p.i, p.j, p.k);
const auto dexK322 = calcderivs1_3(exK22, p.i, p.j, p.k);
const auto dexK323 = calcderivs1_3(exK23, p.i, p.j, p.k);
const auto ddgam1111 = calcderivs2_11(gam11, p.i, p.j, p.k);
const auto ddgam1112 = calcderivs2_11(gam12, p.i, p.j, p.k);
const auto ddgam1113 = calcderivs2_11(gam13, p.i, p.j, p.k);
const auto ddgam1122 = calcderivs2_11(gam22, p.i, p.j, p.k);
const auto ddgam1123 = calcderivs2_11(gam23, p.i, p.j, p.k);
const auto ddgam1133 = calcderivs2_11(gam33, p.i, p.j, p.k);
const auto ddgam1211 = calcderivs2_12(gam11, p.i, p.j, p.k);
const auto ddgam1212 = calcderivs2_12(gam12, p.i, p.j, p.k);
const auto ddgam1213 = calcderivs2_12(gam13, p.i, p.j, p.k);
const auto ddgam1222 = calcderivs2_12(gam22, p.i, p.j, p.k);
const auto ddgam1223 = calcderivs2_12(gam23, p.i, p.j, p.k);
const auto ddgam1233 = calcderivs2_12(gam33, p.i, p.j, p.k);
const auto ddgam1311 = calcderivs2_13(gam11, p.i, p.j, p.k);
const auto ddgam1312 = calcderivs2_13(gam12, p.i, p.j, p.k);
const auto ddgam1313 = calcderivs2_13(gam13, p.i, p.j, p.k);
const auto ddgam1322 = calcderivs2_13(gam22, p.i, p.j, p.k);
const auto ddgam1323 = calcderivs2_13(gam23, p.i, p.j, p.k);
const auto ddgam1333 = calcderivs2_13(gam33, p.i, p.j, p.k);
const auto ddgam2211 = calcderivs2_22(gam11, p.i, p.j, p.k);
const auto ddgam2212 = calcderivs2_22(gam12, p.i, p.j, p.k);
const auto ddgam2213 = calcderivs2_22(gam13, p.i, p.j, p.k);
const auto ddgam2222 = calcderivs2_22(gam22, p.i, p.j, p.k);
const auto ddgam2223 = calcderivs2_22(gam23, p.i, p.j, p.k);
const auto ddgam2233 = calcderivs2_22(gam33, p.i, p.j, p.k);
const auto ddgam2311 = calcderivs2_23(gam11, p.i, p.j, p.k);
const auto ddgam2312 = calcderivs2_23(gam12, p.i, p.j, p.k);
const auto ddgam2313 = calcderivs2_23(gam13, p.i, p.j, p.k);
const auto ddgam2322 = calcderivs2_23(gam22, p.i, p.j, p.k);
const auto ddgam2323 = calcderivs2_23(gam23, p.i, p.j, p.k);
const auto ddgam2333 = calcderivs2_23(gam33, p.i, p.j, p.k);
const auto ddgam3311 = calcderivs2_33(gam11, p.i, p.j, p.k);
const auto ddgam3312 = calcderivs2_33(gam12, p.i, p.j, p.k);
const auto ddgam3313 = calcderivs2_33(gam13, p.i, p.j, p.k);
const auto ddgam3322 = calcderivs2_33(gam22, p.i, p.j, p.k);
const auto ddgam3323 = calcderivs2_33(gam23, p.i, p.j, p.k);
const auto ddgam3333 = calcderivs2_33(gam33, p.i, p.j, p.k);

const auto
detinvgam
=
-(1/(Power(gam13[ijk],2)*gam22[ijk] - 2*gam12[ijk]*gam13[ijk]*gam23[ijk] +
      Power(gam12[ijk],2)*gam33[ijk] +
      gam11[ijk]*(Power(gam23[ijk],2) - gam22[ijk]*gam33[ijk])))
;

const auto
invgam11
=
detinvgam*(-Power(gam23[ijk],2) + gam22[ijk]*gam33[ijk])
;

const auto
invgam12
=
detinvgam*(gam13[ijk]*gam23[ijk] - gam12[ijk]*gam33[ijk])
;

const auto
invgam13
=
detinvgam*(-(gam13[ijk]*gam22[ijk]) + gam12[ijk]*gam23[ijk])
;

const auto
invgam22
=
detinvgam*(-Power(gam13[ijk],2) + gam11[ijk]*gam33[ijk])
;

const auto
invgam23
=
detinvgam*(gam12[ijk]*gam13[ijk] - gam11[ijk]*gam23[ijk])
;

const auto
invgam33
=
detinvgam*(-Power(gam12[ijk],2) + gam11[ijk]*gam22[ijk])
;

const auto
GamDDD111
=
dgam111/2.
;

const auto
GamDDD112
=
dgam211/2.
;

const auto
GamDDD113
=
dgam311/2.
;

const auto
GamDDD122
=
-0.5*dgam122 + dgam212
;

const auto
GamDDD123
=
(-dgam123 + dgam213 + dgam312)/2.
;

const auto
GamDDD133
=
-0.5*dgam133 + dgam313
;

const auto
GamDDD211
=
dgam112 - dgam211/2.
;

const auto
GamDDD212
=
dgam122/2.
;

const auto
GamDDD213
=
(dgam123 - dgam213 + dgam312)/2.
;

const auto
GamDDD222
=
dgam222/2.
;

const auto
GamDDD223
=
dgam322/2.
;

const auto
GamDDD233
=
-0.5*dgam233 + dgam323
;

const auto
GamDDD311
=
dgam113 - dgam311/2.
;

const auto
GamDDD312
=
(dgam123 + dgam213 - dgam312)/2.
;

const auto
GamDDD313
=
dgam133/2.
;

const auto
GamDDD322
=
dgam223 - dgam322/2.
;

const auto
GamDDD323
=
dgam233/2.
;

const auto
GamDDD333
=
dgam333/2.
;

const auto
Gam111
=
GamDDD111*invgam11 + GamDDD211*invgam12 + GamDDD311*invgam13
;

const auto
Gam112
=
GamDDD112*invgam11 + GamDDD212*invgam12 + GamDDD312*invgam13
;

const auto
Gam113
=
GamDDD113*invgam11 + GamDDD213*invgam12 + GamDDD313*invgam13
;

const auto
Gam122
=
GamDDD122*invgam11 + GamDDD222*invgam12 + GamDDD322*invgam13
;

const auto
Gam123
=
GamDDD123*invgam11 + GamDDD223*invgam12 + GamDDD323*invgam13
;

const auto
Gam133
=
GamDDD133*invgam11 + GamDDD233*invgam12 + GamDDD333*invgam13
;

const auto
Gam211
=
GamDDD111*invgam12 + GamDDD211*invgam22 + GamDDD311*invgam23
;

const auto
Gam212
=
GamDDD112*invgam12 + GamDDD212*invgam22 + GamDDD312*invgam23
;

const auto
Gam213
=
GamDDD113*invgam12 + GamDDD213*invgam22 + GamDDD313*invgam23
;

const auto
Gam222
=
GamDDD122*invgam12 + GamDDD222*invgam22 + GamDDD322*invgam23
;

const auto
Gam223
=
GamDDD123*invgam12 + GamDDD223*invgam22 + GamDDD323*invgam23
;

const auto
Gam233
=
GamDDD133*invgam12 + GamDDD233*invgam22 + GamDDD333*invgam23
;

const auto
Gam311
=
GamDDD111*invgam13 + GamDDD211*invgam23 + GamDDD311*invgam33
;

const auto
Gam312
=
GamDDD112*invgam13 + GamDDD212*invgam23 + GamDDD312*invgam33
;

const auto
Gam313
=
GamDDD113*invgam13 + GamDDD213*invgam23 + GamDDD313*invgam33
;

const auto
Gam322
=
GamDDD122*invgam13 + GamDDD222*invgam23 + GamDDD322*invgam33
;

const auto
Gam323
=
GamDDD123*invgam13 + GamDDD223*invgam23 + GamDDD323*invgam33
;

const auto
Gam333
=
GamDDD133*invgam13 + GamDDD233*invgam23 + GamDDD333*invgam33
;

const auto
tr1dGam11
=
(ddgam1111*invgam11)/2. + ddgam1112*invgam12 -
  2*dgam112*GamDDD111*invgam11*invgam12 -
  dgam211*GamDDD111*invgam11*invgam12 -
  dgam122*GamDDD111*Power(invgam12,2) -
  dgam212*GamDDD111*Power(invgam12,2) -
  dgam112*GamDDD211*Power(invgam12,2) -
  dgam211*GamDDD211*Power(invgam12,2) + ddgam1113*invgam13 -
  2*dgam113*GamDDD111*invgam11*invgam13 -
  dgam311*GamDDD111*invgam11*invgam13 -
  2*dgam123*GamDDD111*invgam12*invgam13 -
  dgam213*GamDDD111*invgam12*invgam13 -
  dgam312*GamDDD111*invgam12*invgam13 -
  dgam113*GamDDD211*invgam12*invgam13 -
  dgam311*GamDDD211*invgam12*invgam13 -
  dgam112*GamDDD311*invgam12*invgam13 -
  dgam211*GamDDD311*invgam12*invgam13 -
  dgam133*GamDDD111*Power(invgam13,2) -
  dgam313*GamDDD111*Power(invgam13,2) -
  dgam113*GamDDD311*Power(invgam13,2) -
  dgam311*GamDDD311*Power(invgam13,2) -
  dgam111*invgam11*(GamDDD111*invgam11 + GamDDD211*invgam12 +
     GamDDD311*invgam13) + ddgam1212*invgam22 - (ddgam2211*invgam22)/2. -
  dgam212*GamDDD111*invgam11*invgam22 -
  dgam112*GamDDD211*invgam11*invgam22 -
  dgam222*GamDDD111*invgam12*invgam22 -
  dgam122*GamDDD211*invgam12*invgam22 -
  2*dgam212*GamDDD211*invgam12*invgam22 -
  dgam223*GamDDD111*invgam13*invgam22 -
  dgam123*GamDDD211*invgam13*invgam22 -
  dgam312*GamDDD211*invgam13*invgam22 -
  dgam212*GamDDD311*invgam13*invgam22 -
  dgam222*GamDDD211*Power(invgam22,2) + ddgam1213*invgam23 +
  ddgam1312*invgam23 - ddgam2311*invgam23 -
  dgam213*GamDDD111*invgam11*invgam23 -
  dgam312*GamDDD111*invgam11*invgam23 -
  dgam113*GamDDD211*invgam11*invgam23 -
  dgam112*GamDDD311*invgam11*invgam23 -
  dgam223*GamDDD111*invgam12*invgam23 -
  dgam322*GamDDD111*invgam12*invgam23 -
  dgam123*GamDDD211*invgam12*invgam23 -
  2*dgam213*GamDDD211*invgam12*invgam23 -
  dgam312*GamDDD211*invgam12*invgam23 -
  dgam122*GamDDD311*invgam12*invgam23 -
  dgam212*GamDDD311*invgam12*invgam23 -
  dgam233*GamDDD111*invgam13*invgam23 -
  dgam323*GamDDD111*invgam13*invgam23 -
  dgam133*GamDDD211*invgam13*invgam23 -
  dgam313*GamDDD211*invgam13*invgam23 -
  dgam123*GamDDD311*invgam13*invgam23 -
  dgam213*GamDDD311*invgam13*invgam23 -
  2*dgam312*GamDDD311*invgam13*invgam23 -
  2*dgam223*GamDDD211*invgam22*invgam23 -
  dgam322*GamDDD211*invgam22*invgam23 -
  dgam222*GamDDD311*invgam22*invgam23 -
  dgam233*GamDDD211*Power(invgam23,2) -
  dgam323*GamDDD211*Power(invgam23,2) -
  dgam223*GamDDD311*Power(invgam23,2) -
  dgam322*GamDDD311*Power(invgam23,2) + ddgam1313*invgam33 -
  (ddgam3311*invgam33)/2. - dgam313*GamDDD111*invgam11*invgam33 -
  dgam113*GamDDD311*invgam11*invgam33 -
  dgam323*GamDDD111*invgam12*invgam33 -
  dgam313*GamDDD211*invgam12*invgam33 -
  dgam123*GamDDD311*invgam12*invgam33 -
  dgam213*GamDDD311*invgam12*invgam33 -
  dgam333*GamDDD111*invgam13*invgam33 -
  dgam133*GamDDD311*invgam13*invgam33 -
  2*dgam313*GamDDD311*invgam13*invgam33 -
  dgam323*GamDDD211*invgam22*invgam33 -
  dgam223*GamDDD311*invgam22*invgam33 -
  dgam333*GamDDD211*invgam23*invgam33 -
  dgam233*GamDDD311*invgam23*invgam33 -
  2*dgam323*GamDDD311*invgam23*invgam33 - dgam333*GamDDD311*Power(invgam33,2)
;

const auto
tr1dGam12
=
(ddgam1211*invgam11 + ddgam1122*invgam12 + ddgam2211*invgam12 -
    4*dgam112*GamDDD112*invgam11*invgam12 -
    2*dgam211*GamDDD112*invgam11*invgam12 -
    2*dgam122*GamDDD112*Power(invgam12,2) -
    2*dgam212*GamDDD112*Power(invgam12,2) -
    2*dgam112*GamDDD212*Power(invgam12,2) -
    2*dgam211*GamDDD212*Power(invgam12,2) + ddgam1123*invgam13 +
    ddgam1213*invgam13 - ddgam1312*invgam13 + ddgam2311*invgam13 -
    4*dgam113*GamDDD112*invgam11*invgam13 -
    2*dgam311*GamDDD112*invgam11*invgam13 -
    4*dgam123*GamDDD112*invgam12*invgam13 -
    2*dgam213*GamDDD112*invgam12*invgam13 -
    2*dgam312*GamDDD112*invgam12*invgam13 -
    2*dgam113*GamDDD212*invgam12*invgam13 -
    2*dgam311*GamDDD212*invgam12*invgam13 -
    2*dgam112*GamDDD312*invgam12*invgam13 -
    2*dgam211*GamDDD312*invgam12*invgam13 -
    2*dgam133*GamDDD112*Power(invgam13,2) -
    2*dgam313*GamDDD112*Power(invgam13,2) -
    2*dgam113*GamDDD312*Power(invgam13,2) -
    2*dgam311*GamDDD312*Power(invgam13,2) -
    2*dgam111*invgam11*(GamDDD112*invgam11 + GamDDD212*invgam12 +
       GamDDD312*invgam13) + ddgam1222*invgam22 -
    2*dgam212*GamDDD112*invgam11*invgam22 -
    2*dgam112*GamDDD212*invgam11*invgam22 -
    2*dgam222*GamDDD112*invgam12*invgam22 -
    2*dgam122*GamDDD212*invgam12*invgam22 -
    4*dgam212*GamDDD212*invgam12*invgam22 -
    2*dgam223*GamDDD112*invgam13*invgam22 -
    2*dgam123*GamDDD212*invgam13*invgam22 -
    2*dgam312*GamDDD212*invgam13*invgam22 -
    2*dgam212*GamDDD312*invgam13*invgam22 -
    2*dgam222*GamDDD212*Power(invgam22,2) + ddgam1223*invgam23 +
    ddgam1322*invgam23 + ddgam2213*invgam23 - ddgam2312*invgam23 -
    2*dgam213*GamDDD112*invgam11*invgam23 -
    2*dgam312*GamDDD112*invgam11*invgam23 -
    2*dgam113*GamDDD212*invgam11*invgam23 -
    2*dgam112*GamDDD312*invgam11*invgam23 -
    2*dgam223*GamDDD112*invgam12*invgam23 -
    2*dgam322*GamDDD112*invgam12*invgam23 -
    2*dgam123*GamDDD212*invgam12*invgam23 -
    4*dgam213*GamDDD212*invgam12*invgam23 -
    2*dgam312*GamDDD212*invgam12*invgam23 -
    2*dgam122*GamDDD312*invgam12*invgam23 -
    2*dgam212*GamDDD312*invgam12*invgam23 -
    2*dgam233*GamDDD112*invgam13*invgam23 -
    2*dgam323*GamDDD112*invgam13*invgam23 -
    2*dgam133*GamDDD212*invgam13*invgam23 -
    2*dgam313*GamDDD212*invgam13*invgam23 -
    2*dgam123*GamDDD312*invgam13*invgam23 -
    2*dgam213*GamDDD312*invgam13*invgam23 -
    4*dgam312*GamDDD312*invgam13*invgam23 -
    4*dgam223*GamDDD212*invgam22*invgam23 -
    2*dgam322*GamDDD212*invgam22*invgam23 -
    2*dgam222*GamDDD312*invgam22*invgam23 -
    2*dgam233*GamDDD212*Power(invgam23,2) -
    2*dgam323*GamDDD212*Power(invgam23,2) -
    2*dgam223*GamDDD312*Power(invgam23,2) -
    2*dgam322*GamDDD312*Power(invgam23,2) + ddgam1323*invgam33 +
    ddgam2313*invgam33 - ddgam3312*invgam33 -
    2*dgam313*GamDDD112*invgam11*invgam33 -
    2*dgam113*GamDDD312*invgam11*invgam33 -
    2*dgam323*GamDDD112*invgam12*invgam33 -
    2*dgam313*GamDDD212*invgam12*invgam33 -
    2*dgam123*GamDDD312*invgam12*invgam33 -
    2*dgam213*GamDDD312*invgam12*invgam33 -
    2*dgam333*GamDDD112*invgam13*invgam33 -
    2*dgam133*GamDDD312*invgam13*invgam33 -
    4*dgam313*GamDDD312*invgam13*invgam33 -
    2*dgam323*GamDDD212*invgam22*invgam33 -
    2*dgam223*GamDDD312*invgam22*invgam33 -
    2*dgam333*GamDDD212*invgam23*invgam33 -
    2*dgam233*GamDDD312*invgam23*invgam33 -
    4*dgam323*GamDDD312*invgam23*invgam33 -
    2*dgam333*GamDDD312*Power(invgam33,2))/2.
;

const auto
tr1dGam13
=
(ddgam1311*invgam11 + ddgam1123*invgam12 - ddgam1213*invgam12 +
    ddgam1312*invgam12 + ddgam2311*invgam12 -
    4*dgam112*GamDDD113*invgam11*invgam12 -
    2*dgam211*GamDDD113*invgam11*invgam12 -
    2*dgam122*GamDDD113*Power(invgam12,2) -
    2*dgam212*GamDDD113*Power(invgam12,2) -
    2*dgam112*GamDDD213*Power(invgam12,2) -
    2*dgam211*GamDDD213*Power(invgam12,2) + ddgam1133*invgam13 +
    ddgam3311*invgam13 - 4*dgam113*GamDDD113*invgam11*invgam13 -
    2*dgam311*GamDDD113*invgam11*invgam13 -
    4*dgam123*GamDDD113*invgam12*invgam13 -
    2*dgam213*GamDDD113*invgam12*invgam13 -
    2*dgam312*GamDDD113*invgam12*invgam13 -
    2*dgam113*GamDDD213*invgam12*invgam13 -
    2*dgam311*GamDDD213*invgam12*invgam13 -
    2*dgam112*GamDDD313*invgam12*invgam13 -
    2*dgam211*GamDDD313*invgam12*invgam13 -
    2*dgam133*GamDDD113*Power(invgam13,2) -
    2*dgam313*GamDDD113*Power(invgam13,2) -
    2*dgam113*GamDDD313*Power(invgam13,2) -
    2*dgam311*GamDDD313*Power(invgam13,2) -
    2*dgam111*invgam11*(GamDDD113*invgam11 + GamDDD213*invgam12 +
       GamDDD313*invgam13) + ddgam1223*invgam22 - ddgam2213*invgam22 +
    ddgam2312*invgam22 - 2*dgam212*GamDDD113*invgam11*invgam22 -
    2*dgam112*GamDDD213*invgam11*invgam22 -
    2*dgam222*GamDDD113*invgam12*invgam22 -
    2*dgam122*GamDDD213*invgam12*invgam22 -
    4*dgam212*GamDDD213*invgam12*invgam22 -
    2*dgam223*GamDDD113*invgam13*invgam22 -
    2*dgam123*GamDDD213*invgam13*invgam22 -
    2*dgam312*GamDDD213*invgam13*invgam22 -
    2*dgam212*GamDDD313*invgam13*invgam22 -
    2*dgam222*GamDDD213*Power(invgam22,2) + ddgam1233*invgam23 +
    ddgam1323*invgam23 - ddgam2313*invgam23 + ddgam3312*invgam23 -
    2*dgam213*GamDDD113*invgam11*invgam23 -
    2*dgam312*GamDDD113*invgam11*invgam23 -
    2*dgam113*GamDDD213*invgam11*invgam23 -
    2*dgam112*GamDDD313*invgam11*invgam23 -
    2*dgam223*GamDDD113*invgam12*invgam23 -
    2*dgam322*GamDDD113*invgam12*invgam23 -
    2*dgam123*GamDDD213*invgam12*invgam23 -
    4*dgam213*GamDDD213*invgam12*invgam23 -
    2*dgam312*GamDDD213*invgam12*invgam23 -
    2*dgam122*GamDDD313*invgam12*invgam23 -
    2*dgam212*GamDDD313*invgam12*invgam23 -
    2*dgam233*GamDDD113*invgam13*invgam23 -
    2*dgam323*GamDDD113*invgam13*invgam23 -
    2*dgam133*GamDDD213*invgam13*invgam23 -
    2*dgam313*GamDDD213*invgam13*invgam23 -
    2*dgam123*GamDDD313*invgam13*invgam23 -
    2*dgam213*GamDDD313*invgam13*invgam23 -
    4*dgam312*GamDDD313*invgam13*invgam23 -
    4*dgam223*GamDDD213*invgam22*invgam23 -
    2*dgam322*GamDDD213*invgam22*invgam23 -
    2*dgam222*GamDDD313*invgam22*invgam23 -
    2*dgam233*GamDDD213*Power(invgam23,2) -
    2*dgam323*GamDDD213*Power(invgam23,2) -
    2*dgam223*GamDDD313*Power(invgam23,2) -
    2*dgam322*GamDDD313*Power(invgam23,2) + ddgam1333*invgam33 -
    2*dgam313*GamDDD113*invgam11*invgam33 -
    2*dgam113*GamDDD313*invgam11*invgam33 -
    2*dgam323*GamDDD113*invgam12*invgam33 -
    2*dgam313*GamDDD213*invgam12*invgam33 -
    2*dgam123*GamDDD313*invgam12*invgam33 -
    2*dgam213*GamDDD313*invgam12*invgam33 -
    2*dgam333*GamDDD113*invgam13*invgam33 -
    2*dgam133*GamDDD313*invgam13*invgam33 -
    4*dgam313*GamDDD313*invgam13*invgam33 -
    2*dgam323*GamDDD213*invgam22*invgam33 -
    2*dgam223*GamDDD313*invgam22*invgam33 -
    2*dgam333*GamDDD213*invgam23*invgam33 -
    2*dgam233*GamDDD313*invgam23*invgam33 -
    4*dgam323*GamDDD313*invgam23*invgam33 -
    2*dgam333*GamDDD313*Power(invgam33,2))/2.
;

const auto
tr1dGam22
=
-0.5*(ddgam1122*invgam11) + ddgam1212*invgam11 -
  dgam111*GamDDD122*Power(invgam11,2) + ddgam2212*invgam12 -
  2*dgam112*GamDDD122*invgam11*invgam12 -
  dgam211*GamDDD122*invgam11*invgam12 -
  dgam111*GamDDD222*invgam11*invgam12 -
  dgam122*GamDDD122*Power(invgam12,2) -
  dgam212*GamDDD122*Power(invgam12,2) -
  dgam112*GamDDD222*Power(invgam12,2) -
  dgam211*GamDDD222*Power(invgam12,2) + ddgam1223*invgam13 -
  ddgam1322*invgam13 + ddgam2312*invgam13 -
  2*dgam113*GamDDD122*invgam11*invgam13 -
  dgam311*GamDDD122*invgam11*invgam13 -
  dgam111*GamDDD322*invgam11*invgam13 -
  2*dgam123*GamDDD122*invgam12*invgam13 -
  dgam213*GamDDD122*invgam12*invgam13 -
  dgam312*GamDDD122*invgam12*invgam13 -
  dgam113*GamDDD222*invgam12*invgam13 -
  dgam311*GamDDD222*invgam12*invgam13 -
  dgam112*GamDDD322*invgam12*invgam13 -
  dgam211*GamDDD322*invgam12*invgam13 -
  dgam133*GamDDD122*Power(invgam13,2) -
  dgam313*GamDDD122*Power(invgam13,2) -
  dgam113*GamDDD322*Power(invgam13,2) -
  dgam311*GamDDD322*Power(invgam13,2) + (ddgam2222*invgam22)/2. -
  dgam212*GamDDD122*invgam11*invgam22 -
  dgam112*GamDDD222*invgam11*invgam22 -
  dgam222*GamDDD122*invgam12*invgam22 -
  dgam122*GamDDD222*invgam12*invgam22 -
  2*dgam212*GamDDD222*invgam12*invgam22 -
  dgam223*GamDDD122*invgam13*invgam22 -
  dgam123*GamDDD222*invgam13*invgam22 -
  dgam312*GamDDD222*invgam13*invgam22 -
  dgam212*GamDDD322*invgam13*invgam22 -
  dgam222*GamDDD222*Power(invgam22,2) + ddgam2223*invgam23 -
  dgam213*GamDDD122*invgam11*invgam23 -
  dgam312*GamDDD122*invgam11*invgam23 -
  dgam113*GamDDD222*invgam11*invgam23 -
  dgam112*GamDDD322*invgam11*invgam23 -
  dgam223*GamDDD122*invgam12*invgam23 -
  dgam322*GamDDD122*invgam12*invgam23 -
  dgam123*GamDDD222*invgam12*invgam23 -
  2*dgam213*GamDDD222*invgam12*invgam23 -
  dgam312*GamDDD222*invgam12*invgam23 -
  dgam122*GamDDD322*invgam12*invgam23 -
  dgam212*GamDDD322*invgam12*invgam23 -
  dgam233*GamDDD122*invgam13*invgam23 -
  dgam323*GamDDD122*invgam13*invgam23 -
  dgam133*GamDDD222*invgam13*invgam23 -
  dgam313*GamDDD222*invgam13*invgam23 -
  dgam123*GamDDD322*invgam13*invgam23 -
  dgam213*GamDDD322*invgam13*invgam23 -
  2*dgam312*GamDDD322*invgam13*invgam23 -
  2*dgam223*GamDDD222*invgam22*invgam23 -
  dgam322*GamDDD222*invgam22*invgam23 -
  dgam222*GamDDD322*invgam22*invgam23 -
  dgam233*GamDDD222*Power(invgam23,2) -
  dgam323*GamDDD222*Power(invgam23,2) -
  dgam223*GamDDD322*Power(invgam23,2) -
  dgam322*GamDDD322*Power(invgam23,2) + ddgam2323*invgam33 -
  (ddgam3322*invgam33)/2. - dgam313*GamDDD122*invgam11*invgam33 -
  dgam113*GamDDD322*invgam11*invgam33 -
  dgam323*GamDDD122*invgam12*invgam33 -
  dgam313*GamDDD222*invgam12*invgam33 -
  dgam123*GamDDD322*invgam12*invgam33 -
  dgam213*GamDDD322*invgam12*invgam33 -
  dgam333*GamDDD122*invgam13*invgam33 -
  dgam133*GamDDD322*invgam13*invgam33 -
  2*dgam313*GamDDD322*invgam13*invgam33 -
  dgam323*GamDDD222*invgam22*invgam33 -
  dgam223*GamDDD322*invgam22*invgam33 -
  dgam333*GamDDD222*invgam23*invgam33 -
  dgam233*GamDDD322*invgam23*invgam33 -
  2*dgam323*GamDDD322*invgam23*invgam33 - dgam333*GamDDD322*Power(invgam33,2)
;

const auto
tr1dGam23
=
(-(ddgam1123*invgam11) + ddgam1213*invgam11 + ddgam1312*invgam11 -
    2*dgam111*GamDDD123*Power(invgam11,2) - ddgam1223*invgam12 +
    ddgam1322*invgam12 + ddgam2213*invgam12 + ddgam2312*invgam12 -
    4*dgam112*GamDDD123*invgam11*invgam12 -
    2*dgam211*GamDDD123*invgam11*invgam12 -
    2*dgam111*GamDDD223*invgam11*invgam12 -
    2*dgam122*GamDDD123*Power(invgam12,2) -
    2*dgam212*GamDDD123*Power(invgam12,2) -
    2*dgam112*GamDDD223*Power(invgam12,2) -
    2*dgam211*GamDDD223*Power(invgam12,2) + ddgam1233*invgam13 -
    ddgam1323*invgam13 + ddgam2313*invgam13 + ddgam3312*invgam13 -
    4*dgam113*GamDDD123*invgam11*invgam13 -
    2*dgam311*GamDDD123*invgam11*invgam13 -
    2*dgam111*GamDDD323*invgam11*invgam13 -
    4*dgam123*GamDDD123*invgam12*invgam13 -
    2*dgam213*GamDDD123*invgam12*invgam13 -
    2*dgam312*GamDDD123*invgam12*invgam13 -
    2*dgam113*GamDDD223*invgam12*invgam13 -
    2*dgam311*GamDDD223*invgam12*invgam13 -
    2*dgam112*GamDDD323*invgam12*invgam13 -
    2*dgam211*GamDDD323*invgam12*invgam13 -
    2*dgam133*GamDDD123*Power(invgam13,2) -
    2*dgam313*GamDDD123*Power(invgam13,2) -
    2*dgam113*GamDDD323*Power(invgam13,2) -
    2*dgam311*GamDDD323*Power(invgam13,2) + ddgam2322*invgam22 -
    2*dgam212*GamDDD123*invgam11*invgam22 -
    2*dgam112*GamDDD223*invgam11*invgam22 -
    2*dgam222*GamDDD123*invgam12*invgam22 -
    2*dgam122*GamDDD223*invgam12*invgam22 -
    4*dgam212*GamDDD223*invgam12*invgam22 -
    2*dgam223*GamDDD123*invgam13*invgam22 -
    2*dgam123*GamDDD223*invgam13*invgam22 -
    2*dgam312*GamDDD223*invgam13*invgam22 -
    2*dgam212*GamDDD323*invgam13*invgam22 -
    2*dgam222*GamDDD223*Power(invgam22,2) + ddgam2233*invgam23 +
    ddgam3322*invgam23 - 2*dgam213*GamDDD123*invgam11*invgam23 -
    2*dgam312*GamDDD123*invgam11*invgam23 -
    2*dgam113*GamDDD223*invgam11*invgam23 -
    2*dgam112*GamDDD323*invgam11*invgam23 -
    2*dgam223*GamDDD123*invgam12*invgam23 -
    2*dgam322*GamDDD123*invgam12*invgam23 -
    2*dgam123*GamDDD223*invgam12*invgam23 -
    4*dgam213*GamDDD223*invgam12*invgam23 -
    2*dgam312*GamDDD223*invgam12*invgam23 -
    2*dgam122*GamDDD323*invgam12*invgam23 -
    2*dgam212*GamDDD323*invgam12*invgam23 -
    2*dgam233*GamDDD123*invgam13*invgam23 -
    2*dgam323*GamDDD123*invgam13*invgam23 -
    2*dgam133*GamDDD223*invgam13*invgam23 -
    2*dgam313*GamDDD223*invgam13*invgam23 -
    2*dgam123*GamDDD323*invgam13*invgam23 -
    2*dgam213*GamDDD323*invgam13*invgam23 -
    4*dgam312*GamDDD323*invgam13*invgam23 -
    4*dgam223*GamDDD223*invgam22*invgam23 -
    2*dgam322*GamDDD223*invgam22*invgam23 -
    2*dgam222*GamDDD323*invgam22*invgam23 -
    2*dgam233*GamDDD223*Power(invgam23,2) -
    2*dgam323*GamDDD223*Power(invgam23,2) -
    2*dgam223*GamDDD323*Power(invgam23,2) -
    2*dgam322*GamDDD323*Power(invgam23,2) + ddgam2333*invgam33 -
    2*dgam313*GamDDD123*invgam11*invgam33 -
    2*dgam113*GamDDD323*invgam11*invgam33 -
    2*dgam323*GamDDD123*invgam12*invgam33 -
    2*dgam313*GamDDD223*invgam12*invgam33 -
    2*dgam123*GamDDD323*invgam12*invgam33 -
    2*dgam213*GamDDD323*invgam12*invgam33 -
    2*dgam333*GamDDD123*invgam13*invgam33 -
    2*dgam133*GamDDD323*invgam13*invgam33 -
    4*dgam313*GamDDD323*invgam13*invgam33 -
    2*dgam323*GamDDD223*invgam22*invgam33 -
    2*dgam223*GamDDD323*invgam22*invgam33 -
    2*dgam333*GamDDD223*invgam23*invgam33 -
    2*dgam233*GamDDD323*invgam23*invgam33 -
    4*dgam323*GamDDD323*invgam23*invgam33 -
    2*dgam333*GamDDD323*Power(invgam33,2))/2.
;

const auto
tr1dGam33
=
-0.5*(ddgam1133*invgam11) + ddgam1313*invgam11 -
  dgam111*GamDDD133*Power(invgam11,2) - ddgam1233*invgam12 +
  ddgam1323*invgam12 + ddgam2313*invgam12 -
  2*dgam112*GamDDD133*invgam11*invgam12 -
  dgam211*GamDDD133*invgam11*invgam12 -
  dgam111*GamDDD233*invgam11*invgam12 -
  dgam122*GamDDD133*Power(invgam12,2) -
  dgam212*GamDDD133*Power(invgam12,2) -
  dgam112*GamDDD233*Power(invgam12,2) -
  dgam211*GamDDD233*Power(invgam12,2) + ddgam3313*invgam13 -
  2*dgam113*GamDDD133*invgam11*invgam13 -
  dgam311*GamDDD133*invgam11*invgam13 -
  dgam111*GamDDD333*invgam11*invgam13 -
  2*dgam123*GamDDD133*invgam12*invgam13 -
  dgam213*GamDDD133*invgam12*invgam13 -
  dgam312*GamDDD133*invgam12*invgam13 -
  dgam113*GamDDD233*invgam12*invgam13 -
  dgam311*GamDDD233*invgam12*invgam13 -
  dgam112*GamDDD333*invgam12*invgam13 -
  dgam211*GamDDD333*invgam12*invgam13 -
  dgam133*GamDDD133*Power(invgam13,2) -
  dgam313*GamDDD133*Power(invgam13,2) -
  dgam113*GamDDD333*Power(invgam13,2) -
  dgam311*GamDDD333*Power(invgam13,2) - (ddgam2233*invgam22)/2. +
  ddgam2323*invgam22 - dgam212*GamDDD133*invgam11*invgam22 -
  dgam112*GamDDD233*invgam11*invgam22 -
  dgam222*GamDDD133*invgam12*invgam22 -
  dgam122*GamDDD233*invgam12*invgam22 -
  2*dgam212*GamDDD233*invgam12*invgam22 -
  dgam223*GamDDD133*invgam13*invgam22 -
  dgam123*GamDDD233*invgam13*invgam22 -
  dgam312*GamDDD233*invgam13*invgam22 -
  dgam212*GamDDD333*invgam13*invgam22 -
  dgam222*GamDDD233*Power(invgam22,2) + ddgam3323*invgam23 -
  dgam213*GamDDD133*invgam11*invgam23 -
  dgam312*GamDDD133*invgam11*invgam23 -
  dgam113*GamDDD233*invgam11*invgam23 -
  dgam112*GamDDD333*invgam11*invgam23 -
  dgam223*GamDDD133*invgam12*invgam23 -
  dgam322*GamDDD133*invgam12*invgam23 -
  dgam123*GamDDD233*invgam12*invgam23 -
  2*dgam213*GamDDD233*invgam12*invgam23 -
  dgam312*GamDDD233*invgam12*invgam23 -
  dgam122*GamDDD333*invgam12*invgam23 -
  dgam212*GamDDD333*invgam12*invgam23 -
  dgam233*GamDDD133*invgam13*invgam23 -
  dgam323*GamDDD133*invgam13*invgam23 -
  dgam133*GamDDD233*invgam13*invgam23 -
  dgam313*GamDDD233*invgam13*invgam23 -
  dgam123*GamDDD333*invgam13*invgam23 -
  dgam213*GamDDD333*invgam13*invgam23 -
  2*dgam312*GamDDD333*invgam13*invgam23 -
  2*dgam223*GamDDD233*invgam22*invgam23 -
  dgam322*GamDDD233*invgam22*invgam23 -
  dgam222*GamDDD333*invgam22*invgam23 -
  dgam233*GamDDD233*Power(invgam23,2) -
  dgam323*GamDDD233*Power(invgam23,2) -
  dgam223*GamDDD333*Power(invgam23,2) -
  dgam322*GamDDD333*Power(invgam23,2) + (ddgam3333*invgam33)/2. -
  dgam313*GamDDD133*invgam11*invgam33 -
  dgam113*GamDDD333*invgam11*invgam33 -
  dgam323*GamDDD133*invgam12*invgam33 -
  dgam313*GamDDD233*invgam12*invgam33 -
  dgam123*GamDDD333*invgam12*invgam33 -
  dgam213*GamDDD333*invgam12*invgam33 -
  dgam333*GamDDD133*invgam13*invgam33 -
  dgam133*GamDDD333*invgam13*invgam33 -
  2*dgam313*GamDDD333*invgam13*invgam33 -
  dgam323*GamDDD233*invgam22*invgam33 -
  dgam223*GamDDD333*invgam22*invgam33 -
  dgam333*GamDDD233*invgam23*invgam33 -
  dgam233*GamDDD333*invgam23*invgam33 -
  2*dgam323*GamDDD333*invgam23*invgam33 - dgam333*GamDDD333*Power(invgam33,2)
;

const auto
tr2dGam11
=
(ddgam1111*invgam11 - Power(dgam111,2)*Power(invgam11,2) +
    2*ddgam1112*invgam12 - 2*Power(dgam112,2)*Power(invgam12,2) +
    2*ddgam1113*invgam13 - 4*dgam112*dgam113*invgam12*invgam13 -
    2*Power(dgam113,2)*Power(invgam13,2) -
    2*dgam111*(2*dgam112*invgam11*invgam12 + dgam122*Power(invgam12,2) +
       invgam13*(2*dgam113*invgam11 + 2*dgam123*invgam12 +
          dgam133*invgam13)) + ddgam1122*invgam22 -
    2*Power(dgam112,2)*invgam11*invgam22 -
    4*dgam112*dgam122*invgam12*invgam22 -
    4*dgam112*dgam123*invgam13*invgam22 -
    Power(dgam122,2)*Power(invgam22,2) + 2*ddgam1123*invgam23 -
    4*dgam112*dgam113*invgam11*invgam23 -
    4*dgam113*dgam122*invgam12*invgam23 -
    4*dgam112*dgam123*invgam12*invgam23 -
    4*dgam113*dgam123*invgam13*invgam23 -
    4*dgam112*dgam133*invgam13*invgam23 -
    4*dgam122*dgam123*invgam22*invgam23 -
    2*Power(dgam123,2)*Power(invgam23,2) -
    2*dgam122*dgam133*Power(invgam23,2) + ddgam1133*invgam33 -
    2*Power(dgam113,2)*invgam11*invgam33 -
    4*dgam113*dgam123*invgam12*invgam33 -
    4*dgam113*dgam133*invgam13*invgam33 -
    2*Power(dgam123,2)*invgam22*invgam33 -
    4*dgam123*dgam133*invgam23*invgam33 - Power(dgam133,2)*Power(invgam33,2))/2.
;

const auto
tr2dGam12
=
(ddgam1211*invgam11 + 2*ddgam1212*invgam12 -
    2*dgam112*dgam211*invgam11*invgam12 -
    dgam122*dgam211*Power(invgam12,2) -
    2*dgam112*dgam212*Power(invgam12,2) + 2*ddgam1213*invgam13 -
    2*dgam113*dgam211*invgam11*invgam13 -
    2*dgam123*dgam211*invgam12*invgam13 -
    2*dgam113*dgam212*invgam12*invgam13 -
    2*dgam112*dgam213*invgam12*invgam13 -
    dgam133*dgam211*Power(invgam13,2) -
    2*dgam113*dgam213*Power(invgam13,2) -
    dgam111*(dgam211*Power(invgam11,2) + 2*dgam212*invgam11*invgam12 +
       dgam222*Power(invgam12,2) + 2*dgam213*invgam11*invgam13 +
       2*dgam223*invgam12*invgam13 + dgam233*Power(invgam13,2)) +
    ddgam1222*invgam22 - 2*dgam112*dgam212*invgam11*invgam22 -
    2*dgam122*dgam212*invgam12*invgam22 -
    2*dgam112*dgam222*invgam12*invgam22 -
    2*dgam123*dgam212*invgam13*invgam22 -
    2*dgam112*dgam223*invgam13*invgam22 -
    dgam122*dgam222*Power(invgam22,2) + 2*ddgam1223*invgam23 -
    2*dgam113*dgam212*invgam11*invgam23 -
    2*dgam112*dgam213*invgam11*invgam23 -
    2*dgam123*dgam212*invgam12*invgam23 -
    2*dgam122*dgam213*invgam12*invgam23 -
    2*dgam113*dgam222*invgam12*invgam23 -
    2*dgam112*dgam223*invgam12*invgam23 -
    2*dgam133*dgam212*invgam13*invgam23 -
    2*dgam123*dgam213*invgam13*invgam23 -
    2*dgam113*dgam223*invgam13*invgam23 -
    2*dgam112*dgam233*invgam13*invgam23 -
    2*dgam123*dgam222*invgam22*invgam23 -
    2*dgam122*dgam223*invgam22*invgam23 -
    dgam133*dgam222*Power(invgam23,2) -
    2*dgam123*dgam223*Power(invgam23,2) -
    dgam122*dgam233*Power(invgam23,2) + ddgam1233*invgam33 -
    2*dgam113*dgam213*invgam11*invgam33 -
    2*dgam123*dgam213*invgam12*invgam33 -
    2*dgam113*dgam223*invgam12*invgam33 -
    2*dgam133*dgam213*invgam13*invgam33 -
    2*dgam113*dgam233*invgam13*invgam33 -
    2*dgam123*dgam223*invgam22*invgam33 -
    2*dgam133*dgam223*invgam23*invgam33 -
    2*dgam123*dgam233*invgam23*invgam33 - dgam133*dgam233*Power(invgam33,2))/
  2.
;

const auto
tr2dGam13
=
(ddgam1311*invgam11 + 2*ddgam1312*invgam12 -
    2*dgam112*dgam311*invgam11*invgam12 -
    dgam122*dgam311*Power(invgam12,2) -
    2*dgam112*dgam312*Power(invgam12,2) + 2*ddgam1313*invgam13 -
    2*dgam113*dgam311*invgam11*invgam13 -
    2*dgam123*dgam311*invgam12*invgam13 -
    2*dgam113*dgam312*invgam12*invgam13 -
    2*dgam112*dgam313*invgam12*invgam13 -
    dgam133*dgam311*Power(invgam13,2) -
    2*dgam113*dgam313*Power(invgam13,2) -
    dgam111*(dgam311*Power(invgam11,2) + 2*dgam312*invgam11*invgam12 +
       dgam322*Power(invgam12,2) + 2*dgam313*invgam11*invgam13 +
       2*dgam323*invgam12*invgam13 + dgam333*Power(invgam13,2)) +
    ddgam1322*invgam22 - 2*dgam112*dgam312*invgam11*invgam22 -
    2*dgam122*dgam312*invgam12*invgam22 -
    2*dgam112*dgam322*invgam12*invgam22 -
    2*dgam123*dgam312*invgam13*invgam22 -
    2*dgam112*dgam323*invgam13*invgam22 -
    dgam122*dgam322*Power(invgam22,2) + 2*ddgam1323*invgam23 -
    2*dgam113*dgam312*invgam11*invgam23 -
    2*dgam112*dgam313*invgam11*invgam23 -
    2*dgam123*dgam312*invgam12*invgam23 -
    2*dgam122*dgam313*invgam12*invgam23 -
    2*dgam113*dgam322*invgam12*invgam23 -
    2*dgam112*dgam323*invgam12*invgam23 -
    2*dgam133*dgam312*invgam13*invgam23 -
    2*dgam123*dgam313*invgam13*invgam23 -
    2*dgam113*dgam323*invgam13*invgam23 -
    2*dgam112*dgam333*invgam13*invgam23 -
    2*dgam123*dgam322*invgam22*invgam23 -
    2*dgam122*dgam323*invgam22*invgam23 -
    dgam133*dgam322*Power(invgam23,2) -
    2*dgam123*dgam323*Power(invgam23,2) -
    dgam122*dgam333*Power(invgam23,2) + ddgam1333*invgam33 -
    2*dgam113*dgam313*invgam11*invgam33 -
    2*dgam123*dgam313*invgam12*invgam33 -
    2*dgam113*dgam323*invgam12*invgam33 -
    2*dgam133*dgam313*invgam13*invgam33 -
    2*dgam113*dgam333*invgam13*invgam33 -
    2*dgam123*dgam323*invgam22*invgam33 -
    2*dgam133*dgam323*invgam23*invgam33 -
    2*dgam123*dgam333*invgam23*invgam33 - dgam133*dgam333*Power(invgam33,2))/
  2.
;

const auto
tr2dGam22
=
(ddgam2211*invgam11 - Power(dgam211,2)*Power(invgam11,2) +
    2*ddgam2212*invgam12 - 2*Power(dgam212,2)*Power(invgam12,2) +
    2*ddgam2213*invgam13 - 4*dgam212*dgam213*invgam12*invgam13 -
    2*Power(dgam213,2)*Power(invgam13,2) -
    2*dgam211*(2*dgam212*invgam11*invgam12 + dgam222*Power(invgam12,2) +
       invgam13*(2*dgam213*invgam11 + 2*dgam223*invgam12 +
          dgam233*invgam13)) + ddgam2222*invgam22 -
    2*Power(dgam212,2)*invgam11*invgam22 -
    4*dgam212*dgam222*invgam12*invgam22 -
    4*dgam212*dgam223*invgam13*invgam22 -
    Power(dgam222,2)*Power(invgam22,2) + 2*ddgam2223*invgam23 -
    4*dgam212*dgam213*invgam11*invgam23 -
    4*dgam213*dgam222*invgam12*invgam23 -
    4*dgam212*dgam223*invgam12*invgam23 -
    4*dgam213*dgam223*invgam13*invgam23 -
    4*dgam212*dgam233*invgam13*invgam23 -
    4*dgam222*dgam223*invgam22*invgam23 -
    2*Power(dgam223,2)*Power(invgam23,2) -
    2*dgam222*dgam233*Power(invgam23,2) + ddgam2233*invgam33 -
    2*Power(dgam213,2)*invgam11*invgam33 -
    4*dgam213*dgam223*invgam12*invgam33 -
    4*dgam213*dgam233*invgam13*invgam33 -
    2*Power(dgam223,2)*invgam22*invgam33 -
    4*dgam223*dgam233*invgam23*invgam33 - Power(dgam233,2)*Power(invgam33,2))/2.
;

const auto
tr2dGam23
=
(ddgam2311*invgam11 + 2*ddgam2312*invgam12 -
    2*dgam212*dgam311*invgam11*invgam12 -
    dgam222*dgam311*Power(invgam12,2) -
    2*dgam212*dgam312*Power(invgam12,2) + 2*ddgam2313*invgam13 -
    2*dgam213*dgam311*invgam11*invgam13 -
    2*dgam223*dgam311*invgam12*invgam13 -
    2*dgam213*dgam312*invgam12*invgam13 -
    2*dgam212*dgam313*invgam12*invgam13 -
    dgam233*dgam311*Power(invgam13,2) -
    2*dgam213*dgam313*Power(invgam13,2) -
    dgam211*(dgam311*Power(invgam11,2) + 2*dgam312*invgam11*invgam12 +
       dgam322*Power(invgam12,2) + 2*dgam313*invgam11*invgam13 +
       2*dgam323*invgam12*invgam13 + dgam333*Power(invgam13,2)) +
    ddgam2322*invgam22 - 2*dgam212*dgam312*invgam11*invgam22 -
    2*dgam222*dgam312*invgam12*invgam22 -
    2*dgam212*dgam322*invgam12*invgam22 -
    2*dgam223*dgam312*invgam13*invgam22 -
    2*dgam212*dgam323*invgam13*invgam22 -
    dgam222*dgam322*Power(invgam22,2) + 2*ddgam2323*invgam23 -
    2*dgam213*dgam312*invgam11*invgam23 -
    2*dgam212*dgam313*invgam11*invgam23 -
    2*dgam223*dgam312*invgam12*invgam23 -
    2*dgam222*dgam313*invgam12*invgam23 -
    2*dgam213*dgam322*invgam12*invgam23 -
    2*dgam212*dgam323*invgam12*invgam23 -
    2*dgam233*dgam312*invgam13*invgam23 -
    2*dgam223*dgam313*invgam13*invgam23 -
    2*dgam213*dgam323*invgam13*invgam23 -
    2*dgam212*dgam333*invgam13*invgam23 -
    2*dgam223*dgam322*invgam22*invgam23 -
    2*dgam222*dgam323*invgam22*invgam23 -
    dgam233*dgam322*Power(invgam23,2) -
    2*dgam223*dgam323*Power(invgam23,2) -
    dgam222*dgam333*Power(invgam23,2) + ddgam2333*invgam33 -
    2*dgam213*dgam313*invgam11*invgam33 -
    2*dgam223*dgam313*invgam12*invgam33 -
    2*dgam213*dgam323*invgam12*invgam33 -
    2*dgam233*dgam313*invgam13*invgam33 -
    2*dgam213*dgam333*invgam13*invgam33 -
    2*dgam223*dgam323*invgam22*invgam33 -
    2*dgam233*dgam323*invgam23*invgam33 -
    2*dgam223*dgam333*invgam23*invgam33 - dgam233*dgam333*Power(invgam33,2))/
  2.
;

const auto
tr2dGam33
=
(ddgam3311*invgam11 - Power(dgam311,2)*Power(invgam11,2) +
    2*ddgam3312*invgam12 - 2*Power(dgam312,2)*Power(invgam12,2) +
    2*ddgam3313*invgam13 - 4*dgam312*dgam313*invgam12*invgam13 -
    2*Power(dgam313,2)*Power(invgam13,2) -
    2*dgam311*(2*dgam312*invgam11*invgam12 + dgam322*Power(invgam12,2) +
       invgam13*(2*dgam313*invgam11 + 2*dgam323*invgam12 +
          dgam333*invgam13)) + ddgam3322*invgam22 -
    2*Power(dgam312,2)*invgam11*invgam22 -
    4*dgam312*dgam322*invgam12*invgam22 -
    4*dgam312*dgam323*invgam13*invgam22 -
    Power(dgam322,2)*Power(invgam22,2) + 2*ddgam3323*invgam23 -
    4*dgam312*dgam313*invgam11*invgam23 -
    4*dgam313*dgam322*invgam12*invgam23 -
    4*dgam312*dgam323*invgam12*invgam23 -
    4*dgam313*dgam323*invgam13*invgam23 -
    4*dgam312*dgam333*invgam13*invgam23 -
    4*dgam322*dgam323*invgam22*invgam23 -
    2*Power(dgam323,2)*Power(invgam23,2) -
    2*dgam322*dgam333*Power(invgam23,2) + ddgam3333*invgam33 -
    2*Power(dgam313,2)*invgam11*invgam33 -
    4*dgam313*dgam323*invgam12*invgam33 -
    4*dgam313*dgam333*invgam13*invgam33 -
    2*Power(dgam323,2)*invgam22*invgam33 -
    4*dgam323*dgam333*invgam23*invgam33 - Power(dgam333,2)*Power(invgam33,2))/2.
;

const auto
R11
=
-(Gam112*Gam211) - Power(Gam212,2) + Gam211*Gam222 - Gam113*Gam311 +
  Gam223*Gam311 - 2*Gam213*Gam312 - Power(Gam313,2) +
  Gam111*(Gam212 + Gam313) + Gam211*Gam323 + Gam311*Gam333 + tr1dGam11 -
  tr2dGam11
;

const auto
R12
=
-(Gam122*Gam211) - Gam123*Gam311 + Gam112*(Gam212 + Gam313) -
  Gam213*Gam322 + Gam212*Gam323 - Gam313*Gam323 + Gam312*Gam333 +
  tr1dGam12 - tr2dGam12
;

const auto
R13
=
-(Gam123*Gam211) + Gam213*Gam222 - Gam212*Gam223 - Gam133*Gam311 -
  Gam233*Gam312 + Gam223*Gam313 + Gam113*(Gam212 + Gam313) + tr1dGam13 -
  tr2dGam13
;

const auto
R22
=
-Power(Gam112,2) + Gam111*Gam122 - Gam122*Gam212 + Gam112*Gam222 -
  2*Gam123*Gam312 + Gam122*Gam313 + Gam113*Gam322 - Gam223*Gam322 +
  Gam222*Gam323 - Power(Gam323,2) + Gam322*Gam333 + tr1dGam22 - tr2dGam22
;

const auto
R23
=
Gam111*Gam123 - Gam122*Gam213 + Gam112*(-Gam113 + Gam223) - Gam133*Gam312 -
  Gam233*Gam322 + Gam113*Gam323 + Gam223*Gam323 + tr1dGam23 - tr2dGam23
;

const auto
R33
=
-Power(Gam113,2) + Gam111*Gam133 + Gam133*Gam212 - 2*Gam123*Gam213 -
  Power(Gam223,2) + Gam112*Gam233 + Gam222*Gam233 - Gam133*Gam313 -
  Gam233*Gam323 + Gam113*Gam333 + Gam223*Gam333 + tr1dGam33 - tr2dGam33
;

const auto
trexK
=
invgam11*exK11[ijk] + 2*invgam12*exK12[ijk] + 2*invgam13*exK13[ijk] +
  invgam22*exK22[ijk] + 2*invgam23*exK23[ijk] + invgam33*exK33[ijk]
;


const auto
DexK112
=
dexK112 - Gam112*exK11[ijk] - (Gam111 + Gam212)*exK12[ijk] -
  Gam312*exK13[ijk] - Gam211*exK22[ijk] - Gam311*exK23[ijk]
;

const auto
DexK113
=
dexK113 - Gam113*exK11[ijk] - Gam213*exK12[ijk] - Gam111*exK13[ijk] -
  Gam313*exK13[ijk] - Gam211*exK23[ijk] - Gam311*exK33[ijk]
;

const auto
DexK122
=
dexK122 - 2*Gam112*exK12[ijk] - 2*Gam212*exK22[ijk] - 2*Gam312*exK23[ijk]
;

const auto
DexK123
=
dexK123 - Gam113*exK12[ijk] - Gam112*exK13[ijk] - Gam213*exK22[ijk] -
  Gam212*exK23[ijk] - Gam313*exK23[ijk] - Gam312*exK33[ijk]
;

const auto
DexK133
=
dexK133 - 2*Gam113*exK13[ijk] - 2*Gam213*exK23[ijk] - 2*Gam313*exK33[ijk]
;

const auto
DexK211
=
dexK211 - 2*Gam112*exK11[ijk] - 2*Gam212*exK12[ijk] - 2*Gam312*exK13[ijk]
;

const auto
DexK212
=
dexK212 - Gam122*exK11[ijk] - (Gam112 + Gam222)*exK12[ijk] -
  Gam322*exK13[ijk] - Gam212*exK22[ijk] - Gam312*exK23[ijk]
;

const auto
DexK213
=
dexK213 - Gam123*exK11[ijk] - Gam223*exK12[ijk] - Gam112*exK13[ijk] -
  Gam323*exK13[ijk] - Gam212*exK23[ijk] - Gam312*exK33[ijk]
;

const auto
DexK223
=
dexK223 - Gam123*exK12[ijk] - Gam122*exK13[ijk] - Gam223*exK22[ijk] -
  Gam222*exK23[ijk] - Gam323*exK23[ijk] - Gam322*exK33[ijk]
;

const auto
DexK233
=
dexK233 - 2*Gam123*exK13[ijk] - 2*Gam223*exK23[ijk] - 2*Gam323*exK33[ijk]
;

const auto
DexK311
=
dexK311 - 2*Gam113*exK11[ijk] - 2*Gam213*exK12[ijk] - 2*Gam313*exK13[ijk]
;

const auto
DexK312
=
dexK312 - Gam123*exK11[ijk] - (Gam113 + Gam223)*exK12[ijk] -
  Gam323*exK13[ijk] - Gam213*exK22[ijk] - Gam313*exK23[ijk]
;

const auto
DexK313
=
dexK313 - Gam133*exK11[ijk] - Gam233*exK12[ijk] - Gam113*exK13[ijk] -
  Gam333*exK13[ijk] - Gam213*exK23[ijk] - Gam313*exK33[ijk]
;

const auto
DexK322
=
dexK322 - 2*Gam123*exK12[ijk] - 2*Gam223*exK22[ijk] - 2*Gam323*exK23[ijk]
;

const auto
DexK323
=
dexK323 - Gam133*exK12[ijk] - Gam123*exK13[ijk] - Gam233*exK22[ijk] -
  Gam223*exK23[ijk] - Gam333*exK23[ijk] - Gam323*exK33[ijk]
;


const auto
rho
=
(Power(beta1[ijk],2)*eT11[ijk] + Power(beta2[ijk],2)*eT22[ijk] +
    Power(beta3[ijk],2)*eT33[ijk] +
    2*beta1[ijk]*(beta2[ijk]*eT12[ijk] + beta3[ijk]*eT13[ijk] -
       eTt1[ijk]) + 2*beta2[ijk]*(beta3[ijk]*eT23[ijk] - eTt2[ijk]) -
    2*beta3[ijk]*eTt3[ijk] + eTtt[ijk])/Power(alpha[ijk],2)
;

const auto
Sm1
=
(beta1[ijk]*eT11[ijk] + beta2[ijk]*eT12[ijk] + beta3[ijk]*eT13[ijk] -
    eTt1[ijk])/alpha[ijk]
;

const auto
Sm2
=
(beta1[ijk]*eT12[ijk] + beta2[ijk]*eT22[ijk] + beta3[ijk]*eT23[ijk] -
    eTt2[ijk])/alpha[ijk]
;

const auto
Sm3
=
(beta1[ijk]*eT13[ijk] + beta2[ijk]*eT23[ijk] + beta3[ijk]*eT33[ijk] -
    eTt3[ijk])/alpha[ijk]
;


HC[ijk]
=
invgam11*R11 + 2*invgam12*R12 + 2*invgam13*R13 + invgam22*R22 +
  2*invgam23*R23 + invgam33*R33 - 16*cpi*rho + Power(trexK,2) -
  Power(invgam11,2)*Power(exK11[ijk],2) -
  2*(Power(invgam12,2) + invgam11*invgam22)*Power(exK12[ijk],2) -
  2*Power(invgam13,2)*Power(exK13[ijk],2) -
  2*invgam11*invgam33*Power(exK13[ijk],2) -
  4*invgam12*invgam23*exK13[ijk]*exK22[ijk] -
  Power(invgam22,2)*Power(exK22[ijk],2) -
  4*invgam13*invgam23*exK13[ijk]*exK23[ijk] -
  4*invgam12*invgam33*exK13[ijk]*exK23[ijk] -
  4*invgam22*invgam23*exK22[ijk]*exK23[ijk] -
  2*Power(invgam23,2)*Power(exK23[ijk],2) -
  2*invgam22*invgam33*Power(exK23[ijk],2) -
  4*invgam13*invgam33*exK13[ijk]*exK33[ijk] -
  2*Power(invgam23,2)*exK22[ijk]*exK33[ijk] -
  4*invgam23*invgam33*exK23[ijk]*exK33[ijk] -
  Power(invgam33,2)*Power(exK33[ijk],2) -
  2*exK11[ijk]*(2*invgam11*invgam12*exK12[ijk] +
     2*invgam11*invgam13*exK13[ijk] + Power(invgam12,2)*exK22[ijk] +
     2*invgam12*invgam13*exK23[ijk] + Power(invgam13,2)*exK33[ijk]) -
  4*exK12[ijk]*((invgam12*invgam13 + invgam11*invgam23)*exK13[ijk] +
     invgam12*invgam22*exK22[ijk] + invgam13*invgam22*exK23[ijk] +
     invgam12*invgam23*exK23[ijk] + invgam13*invgam23*exK33[ijk])
;

MC1[ijk]
=
-(DexK212*Power(invgam12,2)) + 2*DexK123*invgam12*invgam13 -
  DexK213*invgam12*invgam13 - DexK312*invgam12*invgam13 +
  DexK133*Power(invgam13,2) - DexK313*Power(invgam13,2) +
  DexK212*invgam11*invgam22 + DexK223*invgam13*invgam22 -
  DexK322*invgam13*invgam22 + DexK122*
   (Power(invgam12,2) - invgam11*invgam22) - 2*DexK123*invgam11*invgam23 +
  DexK213*invgam11*invgam23 + DexK312*invgam11*invgam23 -
  DexK223*invgam12*invgam23 + DexK322*invgam12*invgam23 +
  DexK233*invgam13*invgam23 - DexK323*invgam13*invgam23 -
  DexK133*invgam11*invgam33 + DexK313*invgam11*invgam33 -
  DexK233*invgam12*invgam33 + DexK323*invgam12*invgam33 -
  8*cpi*invgam11*Sm1 - 8*cpi*invgam12*Sm2 - 8*cpi*invgam13*Sm3
;

MC2[ijk]
=
-(DexK112*Power(invgam12,2)) + DexK211*Power(invgam12,2) -
  DexK113*invgam12*invgam13 + DexK311*invgam12*invgam13 +
  DexK112*invgam11*invgam22 - DexK211*invgam11*invgam22 +
  DexK123*invgam13*invgam22 - 2*DexK213*invgam13*invgam22 +
  DexK312*invgam13*invgam22 + DexK113*invgam11*invgam23 -
  DexK311*invgam11*invgam23 - DexK123*invgam12*invgam23 +
  2*DexK213*invgam12*invgam23 - DexK312*invgam12*invgam23 +
  DexK133*invgam13*invgam23 - DexK313*invgam13*invgam23 +
  DexK233*Power(invgam23,2) - DexK323*Power(invgam23,2) -
  DexK133*invgam12*invgam33 + DexK313*invgam12*invgam33 -
  DexK233*invgam22*invgam33 + DexK323*invgam22*invgam33 -
  8*cpi*invgam12*Sm1 - 8*cpi*invgam22*Sm2 - 8*cpi*invgam23*Sm3
;

MC3[ijk]
=
-(DexK112*invgam12*invgam13) + DexK211*invgam12*invgam13 -
  DexK113*Power(invgam13,2) + DexK311*Power(invgam13,2) -
  DexK122*invgam13*invgam22 + DexK212*invgam13*invgam22 +
  DexK112*invgam11*invgam23 - DexK211*invgam11*invgam23 +
  DexK122*invgam12*invgam23 - DexK212*invgam12*invgam23 -
  DexK123*invgam13*invgam23 - DexK213*invgam13*invgam23 +
  2*DexK312*invgam13*invgam23 - DexK223*Power(invgam23,2) +
  DexK322*Power(invgam23,2) + DexK113*invgam11*invgam33 -
  DexK311*invgam11*invgam33 + DexK123*invgam12*invgam33 +
  DexK213*invgam12*invgam33 - 2*DexK312*invgam12*invgam33 +
  DexK223*invgam22*invgam33 - DexK322*invgam22*invgam33 -
  8*cpi*invgam13*Sm1 - 8*cpi*invgam23*Sm2 - 8*cpi*invgam33*Sm3
;


});
});

#endif // #ifndef ADM_SET_CONSTRAINT_HXX

/* ADM_set_constraint.hxx */

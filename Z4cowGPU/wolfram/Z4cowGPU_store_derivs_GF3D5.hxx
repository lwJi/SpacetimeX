/* Z4cowGPU_store_derivs_GF3D5.hxx */
/* Produced with Generato */

#ifndef Z4COWGPU_STORE_DERIVS_GF3D5_HXX
#define Z4COWGPU_STORE_DERIVS_GF3D5_HXX

const auto gamt11 = gf_gamt[0];
const auto gamt12 = gf_gamt[1];
const auto gamt13 = gf_gamt[2];
const auto gamt22 = gf_gamt[3];
const auto gamt23 = gf_gamt[4];
const auto gamt33 = gf_gamt[5];
const auto beta1 = gf_beta[0];
const auto beta2 = gf_beta[1];
const auto beta3 = gf_beta[2];
const auto trddgamt11 = tl_trddgamt[0].ptr;
const auto trddgamt12 = tl_trddgamt[1].ptr;
const auto trddgamt13 = tl_trddgamt[2].ptr;
const auto trddgamt22 = tl_trddgamt[3].ptr;
const auto trddgamt23 = tl_trddgamt[4].ptr;
const auto trddgamt33 = tl_trddgamt[5].ptr;
const auto betadexAt11 = tl_betadexAt[0].ptr;
const auto betadexAt12 = tl_betadexAt[1].ptr;
const auto betadexAt13 = tl_betadexAt[2].ptr;
const auto betadexAt22 = tl_betadexAt[3].ptr;
const auto betadexAt23 = tl_betadexAt[4].ptr;
const auto betadexAt33 = tl_betadexAt[5].ptr;

calc_derivs2nd<0, 0, 0>(grid, layout5, dgf1{tl_dgamt[0]}, layout2, gf1{gf_gamt[0]}, invDxyz, deriv_order,
  [=] CCTK_DEVICE(const PointDesc &p,
                  const std::array<std::array<CCTK_REAL, 6>, 1> &dd) CCTK_ATTRIBUTE_ALWAYS_INLINE {
const int ijk = layout2.linear(p.i, p.j, p.k);
const int ijk5 = layout5.linear(p.i, p.j, p.k);
const auto ddgamt1111 = dd[0][0];
const auto ddgamt1211 = dd[0][1];
const auto ddgamt1311 = dd[0][2];
const auto ddgamt2211 = dd[0][3];
const auto ddgamt2311 = dd[0][4];
const auto ddgamt3311 = dd[0][5];
const auto
invgamt11
=
-Power(gamt23[ijk],2) + gamt22[ijk]*gamt33[ijk]
;

const auto
invgamt12
=
gamt13[ijk]*gamt23[ijk] - gamt12[ijk]*gamt33[ijk]
;

const auto
invgamt13
=
-(gamt13[ijk]*gamt22[ijk]) + gamt12[ijk]*gamt23[ijk]
;

const auto
invgamt22
=
-Power(gamt13[ijk],2) + gamt11[ijk]*gamt33[ijk]
;

const auto
invgamt23
=
gamt12[ijk]*gamt13[ijk] - gamt11[ijk]*gamt23[ijk]
;

const auto
invgamt33
=
-Power(gamt12[ijk],2) + gamt11[ijk]*gamt22[ijk]
;

trddgamt11[ijk5]
=
ddgamt1111*invgamt11 + 2*ddgamt1211*invgamt12 + 2*ddgamt1311*invgamt13 +
  ddgamt2211*invgamt22 + 2*ddgamt2311*invgamt23 + ddgamt3311*invgamt33
;

});

calc_derivs2nd<0, 0, 0>(grid, layout5, dgf1{tl_dgamt[1]}, layout2, gf1{gf_gamt[1]}, invDxyz, deriv_order,
  [=] CCTK_DEVICE(const PointDesc &p,
                  const std::array<std::array<CCTK_REAL, 6>, 1> &dd) CCTK_ATTRIBUTE_ALWAYS_INLINE {
const int ijk = layout2.linear(p.i, p.j, p.k);
const int ijk5 = layout5.linear(p.i, p.j, p.k);
const auto ddgamt1112 = dd[0][0];
const auto ddgamt1212 = dd[0][1];
const auto ddgamt1312 = dd[0][2];
const auto ddgamt2212 = dd[0][3];
const auto ddgamt2312 = dd[0][4];
const auto ddgamt3312 = dd[0][5];
const auto
invgamt11
=
-Power(gamt23[ijk],2) + gamt22[ijk]*gamt33[ijk]
;

const auto
invgamt12
=
gamt13[ijk]*gamt23[ijk] - gamt12[ijk]*gamt33[ijk]
;

const auto
invgamt13
=
-(gamt13[ijk]*gamt22[ijk]) + gamt12[ijk]*gamt23[ijk]
;

const auto
invgamt22
=
-Power(gamt13[ijk],2) + gamt11[ijk]*gamt33[ijk]
;

const auto
invgamt23
=
gamt12[ijk]*gamt13[ijk] - gamt11[ijk]*gamt23[ijk]
;

const auto
invgamt33
=
-Power(gamt12[ijk],2) + gamt11[ijk]*gamt22[ijk]
;

trddgamt12[ijk5]
=
ddgamt1112*invgamt11 + 2*ddgamt1212*invgamt12 + 2*ddgamt1312*invgamt13 +
  ddgamt2212*invgamt22 + 2*ddgamt2312*invgamt23 + ddgamt3312*invgamt33
;

});

calc_derivs2nd<0, 0, 0>(grid, layout5, dgf1{tl_dgamt[2]}, layout2, gf1{gf_gamt[2]}, invDxyz, deriv_order,
  [=] CCTK_DEVICE(const PointDesc &p,
                  const std::array<std::array<CCTK_REAL, 6>, 1> &dd) CCTK_ATTRIBUTE_ALWAYS_INLINE {
const int ijk = layout2.linear(p.i, p.j, p.k);
const int ijk5 = layout5.linear(p.i, p.j, p.k);
const auto ddgamt1113 = dd[0][0];
const auto ddgamt1213 = dd[0][1];
const auto ddgamt1313 = dd[0][2];
const auto ddgamt2213 = dd[0][3];
const auto ddgamt2313 = dd[0][4];
const auto ddgamt3313 = dd[0][5];
const auto
invgamt11
=
-Power(gamt23[ijk],2) + gamt22[ijk]*gamt33[ijk]
;

const auto
invgamt12
=
gamt13[ijk]*gamt23[ijk] - gamt12[ijk]*gamt33[ijk]
;

const auto
invgamt13
=
-(gamt13[ijk]*gamt22[ijk]) + gamt12[ijk]*gamt23[ijk]
;

const auto
invgamt22
=
-Power(gamt13[ijk],2) + gamt11[ijk]*gamt33[ijk]
;

const auto
invgamt23
=
gamt12[ijk]*gamt13[ijk] - gamt11[ijk]*gamt23[ijk]
;

const auto
invgamt33
=
-Power(gamt12[ijk],2) + gamt11[ijk]*gamt22[ijk]
;

trddgamt13[ijk5]
=
ddgamt1113*invgamt11 + 2*ddgamt1213*invgamt12 + 2*ddgamt1313*invgamt13 +
  ddgamt2213*invgamt22 + 2*ddgamt2313*invgamt23 + ddgamt3313*invgamt33
;

});

calc_derivs2nd<0, 0, 0>(grid, layout5, dgf1{tl_dgamt[3]}, layout2, gf1{gf_gamt[3]}, invDxyz, deriv_order,
  [=] CCTK_DEVICE(const PointDesc &p,
                  const std::array<std::array<CCTK_REAL, 6>, 1> &dd) CCTK_ATTRIBUTE_ALWAYS_INLINE {
const int ijk = layout2.linear(p.i, p.j, p.k);
const int ijk5 = layout5.linear(p.i, p.j, p.k);
const auto ddgamt1122 = dd[0][0];
const auto ddgamt1222 = dd[0][1];
const auto ddgamt1322 = dd[0][2];
const auto ddgamt2222 = dd[0][3];
const auto ddgamt2322 = dd[0][4];
const auto ddgamt3322 = dd[0][5];
const auto
invgamt11
=
-Power(gamt23[ijk],2) + gamt22[ijk]*gamt33[ijk]
;

const auto
invgamt12
=
gamt13[ijk]*gamt23[ijk] - gamt12[ijk]*gamt33[ijk]
;

const auto
invgamt13
=
-(gamt13[ijk]*gamt22[ijk]) + gamt12[ijk]*gamt23[ijk]
;

const auto
invgamt22
=
-Power(gamt13[ijk],2) + gamt11[ijk]*gamt33[ijk]
;

const auto
invgamt23
=
gamt12[ijk]*gamt13[ijk] - gamt11[ijk]*gamt23[ijk]
;

const auto
invgamt33
=
-Power(gamt12[ijk],2) + gamt11[ijk]*gamt22[ijk]
;

trddgamt22[ijk5]
=
ddgamt1122*invgamt11 + 2*ddgamt1222*invgamt12 + 2*ddgamt1322*invgamt13 +
  ddgamt2222*invgamt22 + 2*ddgamt2322*invgamt23 + ddgamt3322*invgamt33
;

});

calc_derivs2nd<0, 0, 0>(grid, layout5, dgf1{tl_dgamt[4]}, layout2, gf1{gf_gamt[4]}, invDxyz, deriv_order,
  [=] CCTK_DEVICE(const PointDesc &p,
                  const std::array<std::array<CCTK_REAL, 6>, 1> &dd) CCTK_ATTRIBUTE_ALWAYS_INLINE {
const int ijk = layout2.linear(p.i, p.j, p.k);
const int ijk5 = layout5.linear(p.i, p.j, p.k);
const auto ddgamt1123 = dd[0][0];
const auto ddgamt1223 = dd[0][1];
const auto ddgamt1323 = dd[0][2];
const auto ddgamt2223 = dd[0][3];
const auto ddgamt2323 = dd[0][4];
const auto ddgamt3323 = dd[0][5];
const auto
invgamt11
=
-Power(gamt23[ijk],2) + gamt22[ijk]*gamt33[ijk]
;

const auto
invgamt12
=
gamt13[ijk]*gamt23[ijk] - gamt12[ijk]*gamt33[ijk]
;

const auto
invgamt13
=
-(gamt13[ijk]*gamt22[ijk]) + gamt12[ijk]*gamt23[ijk]
;

const auto
invgamt22
=
-Power(gamt13[ijk],2) + gamt11[ijk]*gamt33[ijk]
;

const auto
invgamt23
=
gamt12[ijk]*gamt13[ijk] - gamt11[ijk]*gamt23[ijk]
;

const auto
invgamt33
=
-Power(gamt12[ijk],2) + gamt11[ijk]*gamt22[ijk]
;

trddgamt23[ijk5]
=
ddgamt1123*invgamt11 + 2*ddgamt1223*invgamt12 + 2*ddgamt1323*invgamt13 +
  ddgamt2223*invgamt22 + 2*ddgamt2323*invgamt23 + ddgamt3323*invgamt33
;

});

calc_derivs2nd<0, 0, 0>(grid, layout5, dgf1{tl_dgamt[5]}, layout2, gf1{gf_gamt[5]}, invDxyz, deriv_order,
  [=] CCTK_DEVICE(const PointDesc &p,
                  const std::array<std::array<CCTK_REAL, 6>, 1> &dd) CCTK_ATTRIBUTE_ALWAYS_INLINE {
const int ijk = layout2.linear(p.i, p.j, p.k);
const int ijk5 = layout5.linear(p.i, p.j, p.k);
const auto ddgamt1133 = dd[0][0];
const auto ddgamt1233 = dd[0][1];
const auto ddgamt1333 = dd[0][2];
const auto ddgamt2233 = dd[0][3];
const auto ddgamt2333 = dd[0][4];
const auto ddgamt3333 = dd[0][5];
const auto
invgamt11
=
-Power(gamt23[ijk],2) + gamt22[ijk]*gamt33[ijk]
;

const auto
invgamt12
=
gamt13[ijk]*gamt23[ijk] - gamt12[ijk]*gamt33[ijk]
;

const auto
invgamt13
=
-(gamt13[ijk]*gamt22[ijk]) + gamt12[ijk]*gamt23[ijk]
;

const auto
invgamt22
=
-Power(gamt13[ijk],2) + gamt11[ijk]*gamt33[ijk]
;

const auto
invgamt23
=
gamt12[ijk]*gamt13[ijk] - gamt11[ijk]*gamt23[ijk]
;

const auto
invgamt33
=
-Power(gamt12[ijk],2) + gamt11[ijk]*gamt22[ijk]
;

trddgamt33[ijk5]
=
ddgamt1133*invgamt11 + 2*ddgamt1233*invgamt12 + 2*ddgamt1333*invgamt13 +
  ddgamt2233*invgamt22 + 2*ddgamt2333*invgamt23 + ddgamt3333*invgamt33
;

});

profiler.start(PhaseProfiler::probe_exAt_whole);
calcderivs1st(tl_dexAt, gf_exAt);

profiler.start(PhaseProfiler::probe_exAt_contracted);

calc_derivs1st<0, 0, 0>(grid, layout2, gf1{gf_exAt[0]}, invDxyz, deriv_order,
  [=] CCTK_DEVICE(const PointDesc &p,
                  const std::array<std::array<CCTK_REAL, 3>, 1> &d) CCTK_ATTRIBUTE_ALWAYS_INLINE {
const int ijk = layout2.linear(p.i, p.j, p.k);
const int ijk5 = layout5.linear(p.i, p.j, p.k);
const auto dexAt111 = d[0][0];
const auto dexAt211 = d[0][1];
const auto dexAt311 = d[0][2];
betadexAt11[ijk5]
=
dexAt111*beta1[ijk] + dexAt211*beta2[ijk] + dexAt311*beta3[ijk]
;

});

calc_derivs1st<0, 0, 0>(grid, layout2, gf1{gf_exAt[1]}, invDxyz, deriv_order,
  [=] CCTK_DEVICE(const PointDesc &p,
                  const std::array<std::array<CCTK_REAL, 3>, 1> &d) CCTK_ATTRIBUTE_ALWAYS_INLINE {
const int ijk = layout2.linear(p.i, p.j, p.k);
const int ijk5 = layout5.linear(p.i, p.j, p.k);
const auto dexAt112 = d[0][0];
const auto dexAt212 = d[0][1];
const auto dexAt312 = d[0][2];
betadexAt12[ijk5]
=
dexAt112*beta1[ijk] + dexAt212*beta2[ijk] + dexAt312*beta3[ijk]
;

});

calc_derivs1st<0, 0, 0>(grid, layout2, gf1{gf_exAt[2]}, invDxyz, deriv_order,
  [=] CCTK_DEVICE(const PointDesc &p,
                  const std::array<std::array<CCTK_REAL, 3>, 1> &d) CCTK_ATTRIBUTE_ALWAYS_INLINE {
const int ijk = layout2.linear(p.i, p.j, p.k);
const int ijk5 = layout5.linear(p.i, p.j, p.k);
const auto dexAt113 = d[0][0];
const auto dexAt213 = d[0][1];
const auto dexAt313 = d[0][2];
betadexAt13[ijk5]
=
dexAt113*beta1[ijk] + dexAt213*beta2[ijk] + dexAt313*beta3[ijk]
;

});

calc_derivs1st<0, 0, 0>(grid, layout2, gf1{gf_exAt[3]}, invDxyz, deriv_order,
  [=] CCTK_DEVICE(const PointDesc &p,
                  const std::array<std::array<CCTK_REAL, 3>, 1> &d) CCTK_ATTRIBUTE_ALWAYS_INLINE {
const int ijk = layout2.linear(p.i, p.j, p.k);
const int ijk5 = layout5.linear(p.i, p.j, p.k);
const auto dexAt122 = d[0][0];
const auto dexAt222 = d[0][1];
const auto dexAt322 = d[0][2];
betadexAt22[ijk5]
=
dexAt122*beta1[ijk] + dexAt222*beta2[ijk] + dexAt322*beta3[ijk]
;

});

calc_derivs1st<0, 0, 0>(grid, layout2, gf1{gf_exAt[4]}, invDxyz, deriv_order,
  [=] CCTK_DEVICE(const PointDesc &p,
                  const std::array<std::array<CCTK_REAL, 3>, 1> &d) CCTK_ATTRIBUTE_ALWAYS_INLINE {
const int ijk = layout2.linear(p.i, p.j, p.k);
const int ijk5 = layout5.linear(p.i, p.j, p.k);
const auto dexAt123 = d[0][0];
const auto dexAt223 = d[0][1];
const auto dexAt323 = d[0][2];
betadexAt23[ijk5]
=
dexAt123*beta1[ijk] + dexAt223*beta2[ijk] + dexAt323*beta3[ijk]
;

});

calc_derivs1st<0, 0, 0>(grid, layout2, gf1{gf_exAt[5]}, invDxyz, deriv_order,
  [=] CCTK_DEVICE(const PointDesc &p,
                  const std::array<std::array<CCTK_REAL, 3>, 1> &d) CCTK_ATTRIBUTE_ALWAYS_INLINE {
const int ijk = layout2.linear(p.i, p.j, p.k);
const int ijk5 = layout5.linear(p.i, p.j, p.k);
const auto dexAt133 = d[0][0];
const auto dexAt233 = d[0][1];
const auto dexAt333 = d[0][2];
betadexAt33[ijk5]
=
dexAt133*beta1[ijk] + dexAt233*beta2[ijk] + dexAt333*beta3[ijk]
;

});


#endif // #ifndef Z4COWGPU_STORE_DERIVS_GF3D5_HXX

/* Z4cowGPU_store_derivs_GF3D5.hxx */

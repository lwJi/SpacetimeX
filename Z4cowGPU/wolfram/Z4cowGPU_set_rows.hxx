/* Z4cowGPU_set_rows.hxx */
/* Produced with Generato */

#ifndef Z4COWGPU_SET_ROWS_HXX
#define Z4COWGPU_SET_ROWS_HXX

const auto
invgamt11
=
-Power(gamt23,2) + gamt22*gamt33
;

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
lapf
=
ddf11*invgamt11 + 2*ddf12*invgamt12 + 2*ddf13*invgamt13 + ddf22*invgamt22 +
  2*ddf23*invgamt23 + ddf33*invgamt33
;

const auto
ddivf1
=
ddf11*ef1 + ddf12*ef2 + ddf13*ef3
;

const auto
ddivf2
=
ddf12*ef1 + ddf22*ef2 + ddf23*ef3
;

const auto
ddivf3
=
ddf13*ef1 + ddf23*ef2 + ddf33*ef3
;

const auto
advf
=
beta1*df1 + beta2*df2 + beta3*df3 + dissf
;


#endif // #ifndef Z4COWGPU_SET_ROWS_HXX

/* Z4cowGPU_set_rows.hxx */

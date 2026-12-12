/* ADM_derivs1st.hxx */
/* Produced with Generato */

#ifndef ADM_DERIVS1ST_HXX
#define ADM_DERIVS1ST_HXX

const auto calcderivs1_1 =
    [=] CCTK_DEVICE(const CCTK_REAL *gf_, int i, int j, int k)
        CCTK_ATTRIBUTE_ALWAYS_INLINE {
  return fd_1st<ORD, 1>(layout2, gf_, i, j, k, invDxyz);
};

const auto calcderivs1_2 =
    [=] CCTK_DEVICE(const CCTK_REAL *gf_, int i, int j, int k)
        CCTK_ATTRIBUTE_ALWAYS_INLINE {
  return fd_1st<ORD, 2>(layout2, gf_, i, j, k, invDxyz);
};

const auto calcderivs1_3 =
    [=] CCTK_DEVICE(const CCTK_REAL *gf_, int i, int j, int k)
        CCTK_ATTRIBUTE_ALWAYS_INLINE {
  return fd_1st<ORD, 3>(layout2, gf_, i, j, k, invDxyz);
};


#endif // #ifndef ADM_DERIVS1ST_HXX

/* ADM_derivs1st.hxx */

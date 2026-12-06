/* WeylScalo_derivs2nd.hxx */
/* Produced with Generato */

#ifndef WEYLSCALO_DERIVS2ND_HXX
#define WEYLSCALO_DERIVS2ND_HXX

const auto calcderivs2_11 =
    [=] CCTK_DEVICE(const CCTK_REAL *gf_, int i, int j, int k)
        CCTK_ATTRIBUTE_ALWAYS_INLINE {
  return fd_2nd<ORD, 1, 1>(layout2, gf_, i, j, k, invDxyz);
};

const auto calcderivs2_12 =
    [=] CCTK_DEVICE(const CCTK_REAL *gf_, int i, int j, int k)
        CCTK_ATTRIBUTE_ALWAYS_INLINE {
  return fd_2nd<ORD, 1, 2>(layout2, gf_, i, j, k, invDxyz);
};

const auto calcderivs2_13 =
    [=] CCTK_DEVICE(const CCTK_REAL *gf_, int i, int j, int k)
        CCTK_ATTRIBUTE_ALWAYS_INLINE {
  return fd_2nd<ORD, 1, 3>(layout2, gf_, i, j, k, invDxyz);
};

const auto calcderivs2_22 =
    [=] CCTK_DEVICE(const CCTK_REAL *gf_, int i, int j, int k)
        CCTK_ATTRIBUTE_ALWAYS_INLINE {
  return fd_2nd<ORD, 2, 2>(layout2, gf_, i, j, k, invDxyz);
};

const auto calcderivs2_23 =
    [=] CCTK_DEVICE(const CCTK_REAL *gf_, int i, int j, int k)
        CCTK_ATTRIBUTE_ALWAYS_INLINE {
  return fd_2nd<ORD, 2, 3>(layout2, gf_, i, j, k, invDxyz);
};

const auto calcderivs2_33 =
    [=] CCTK_DEVICE(const CCTK_REAL *gf_, int i, int j, int k)
        CCTK_ATTRIBUTE_ALWAYS_INLINE {
  return fd_2nd<ORD, 3, 3>(layout2, gf_, i, j, k, invDxyz);
};


#endif // #ifndef WEYLSCALO_DERIVS2ND_HXX

/* WeylScalo_derivs2nd.hxx */

/* TwoPuncturesX:  File  "Fill.cc"*/

#include <loop_device.hxx>

#include <cctk.h>
#include <cctk_Arguments.h>
#include <cctk_Parameters.h>

#include <cmath>
#include <type_traits>

#include "Placement.hh"
#include "Solution.hh"
/* For Pi and Piq. It defines macros with short names (Pi, TINY, SWAP, norm1
   and others), so it comes after the headers of Loop and AMReX. */
#include "TP_utilities.h"

namespace TwoPuncturesX {

/* All that the kernel and its helpers have of the host. It is captured by
   value, so nothing in it may point to host memory: the frame and the binary
   are copied, the keywords are tested on the host, and the one pointer is to
   the coefficients on the device. */
struct FillParams {
  CCTK_REAL TP_epsilon, TP_Tiny, TP_Extend_Radius, initial_lapse_psi_exponent;
  /* the frame and the solver's binary, from the placement of the solution */
  Frame frame;
  SolverBinary binary;
  /* the bare masses, from the solution */
  CCTK_REAL mp, mm;
  /* the coefficients cf[i + n1 * (j + n2 * k)] on the device and their
     sizes, from the solution */
  const CCTK_REAL *cf;
  int n1, n2, n3;
  bool antisymmetric_lapse, averaged_lapse, pmn_lapse, W_lapse,
      brownsville_lapse;
};
static_assert(std::is_trivially_copyable_v<FillParams>);

/* The spectral sum is three nested functions, each the text of the evaluator
   it stands for in TP_utilities.cc, with each coefficient computed when the
   sum asks for it. */

/* chebev(-1, 1, c, n1, A) with c[i] = cf[i + n1 * (j + n2 * k)] read in
   place. A stands where chebev has y: its rescaling
   y = 2 * (x - 0.5 * (b + a)) / (b - a) is x in every digit for a = -1,
   b = 1. */
static CCTK_DEVICE CCTK_REAL cheb_A(const CCTK_REAL *const cf, const int n1,
                                    const int n2, const int j, const int k,
                                    const CCTK_REAL A) {
  const CCTK_REAL *const c = cf + n1 * (j + n2 * k);
  CCTK_REAL djp2, djp1 = 0, dj = 0; /* d_{j+2}, d_{j+1} and d_j */

  for (int i = n1 - 1; i >= 1; i--) {
    /* advance the coefficients */
    djp2 = djp1;
    djp1 = dj;
    dj = 2 * A * djp1 - djp2 + c[i];
  }

  return A * dj - djp1 + 0.5 * c[0];
}

/* chebev(-1, 1, c, n2, B) with c[j] = cheb_A(cf, n1, n2, j, k, A) */
static CCTK_DEVICE CCTK_REAL cheb_B(const CCTK_REAL *const cf, const int n1,
                                    const int n2, const int k,
                                    const CCTK_REAL A, const CCTK_REAL B) {
  CCTK_REAL djp2, djp1 = 0, dj = 0; /* d_{j+2}, d_{j+1} and d_j */

  for (int j = n2 - 1; j >= 1; j--) {
    /* advance the coefficients */
    djp2 = djp1;
    djp1 = dj;
    dj = 2 * B * djp1 - djp2 + cheb_A(cf, n1, n2, j, k, A);
  }

  return B * dj - djp1 + 0.5 * cheb_A(cf, n1, n2, 0, k, A);
}

/* fourev(u, n3, phi) with u[k] = cheb_B(cf, n1, n2, k, A, B): the value at
   (A, B, phi) of the series whose coefficients are cf */
static CCTK_DEVICE CCTK_REAL eval_u(const CCTK_REAL *const cf, const int n1,
                                    const int n2, const int n3,
                                    const CCTK_REAL A, const CCTK_REAL B,
                                    const CCTK_REAL phi) {
  using std::cos, std::sin;

  const int M = n3 / 2;
  CCTK_REAL result;

  /* Each term's two coefficients are taken first, and the term is then
     written as fourev has it. With the calls inside the term, g++ under
     -ffp-contract=fast contracts u[M + l] * sin(xl) into the sum where in
     fourev it contracts u[l] * cos(xl), and the last digit of some points
     moves. */
  const CCTK_REAL u0 = cheb_B(cf, n1, n2, 0, A, B);
  const CCTK_REAL uM = cheb_B(cf, n1, n2, M, A, B);
  result = 0.5 * (u0 + uM * cos(phi * M));
  for (int l = 1; l < M; l++) {
    const CCTK_REAL xl = phi * l;
    const CCTK_REAL ul = cheb_B(cf, n1, n2, l, A, B);
    const CCTK_REAL uMl = cheb_B(cf, n1, n2, M + l, A, B);
    result += ul * cos(xl) + uMl * sin(xl);
  }
  return result;
}

/* The spectral coordinates (A, B, phi) of the point xi of the solver's
   frame, where the punctures are at (+b, 0, 0) and (-b, 0, 0) */
static CCTK_DEVICE void to_ABphi(const CCTK_REAL b, const Point<Solver> &xi,
                                 CCTK_REAL &A, CCTK_REAL &B, CCTK_REAL &phi) {
  using std::asin, std::asinh, std::atan2, std::sqrt, std::tan, std::tanh;

  const CCTK_REAL x = xi.x[0], y = xi.x[1], z = xi.x[2];
  CCTK_REAL xs, ys, zs, rs2, X, R, aux1, aux2, aux3;

  xs = x / b;
  ys = y / b;
  zs = z / b;
  rs2 = ys * ys + zs * zs;
  phi = atan2(z, y);
  if (phi < 0)
    phi += 2 * Pi;

  aux1 = 0.5 * (xs * xs + rs2 - 1);
  aux2 = sqrt(aux1 * aux1 + rs2);
  X = asinh(sqrt(aux1 + aux2));
  /* the smaller of 1 and the root */
  aux3 = sqrt(-aux1 + aux2);
  R = asin(1.0 < aux3 ? 1.0 : aux3);
  if (x < 0)
    R = Pi - R;

  A = 2 * tanh(0.5 * X) - 1;
  B = tan(0.5 * R - Piq);
}

/* The Bowen-York curvature of the two punctures at the point xi, in the
   solver's frame */
static CCTK_DEVICE Sym<Solver> bowen_york_Aij(const FillParams &q,
                                              const Point<Solver> &xi) {
  using std::pow, std::sqrt;

  const CCTK_REAL b = q.binary.b;
  const CCTK_REAL x = xi.x[0], y = xi.x[1], z = xi.x[2];
  const Vec<Solver> &P_plus = q.binary.P_plus, &P_minus = q.binary.P_minus;
  int i, j;
  CCTK_REAL r_plus, r2_plus, r3_plus, r_minus, r2_minus, r3_minus, np_Pp, nm_Pm,
      Aij[3][3];
  Vec<Solver> n_plus, n_minus, np_Sp, nm_Sm;

  r2_plus = (x - b) * (x - b) + y * y + z * z;
  r2_minus = (x + b) * (x + b) + y * y + z * z;
  r2_plus = sqrt(pow(r2_plus, 2) + pow(q.TP_epsilon, 4));
  r2_minus = sqrt(pow(r2_minus, 2) + pow(q.TP_epsilon, 4));
  if (r2_plus < pow(q.TP_Tiny, 2))
    r2_plus = pow(q.TP_Tiny, 2);
  if (r2_minus < pow(q.TP_Tiny, 2))
    r2_minus = pow(q.TP_Tiny, 2);
  r_plus = sqrt(r2_plus);
  r_minus = sqrt(r2_minus);
  r3_plus = r_plus * r2_plus;
  r3_minus = r_minus * r2_minus;

  n_plus.v[0] = (x - b) / r_plus;
  n_minus.v[0] = (x + b) / r_minus;
  n_plus.v[1] = y / r_plus;
  n_minus.v[1] = y / r_minus;
  n_plus.v[2] = z / r_plus;
  n_minus.v[2] = z / r_minus;

  /* dot product: np_Pp = (n_+).(P_+); nm_Pm = (n_-).(P_-) */
  np_Pp = dot(n_plus, P_plus);
  nm_Pm = dot(n_minus, P_minus);
  /* cross product: np_Sp[i] = [(n_+) x (S_+)]_i; nm_Sm[i] = [(n_-) x (S_-)]_i*/
  np_Sp = cross(n_plus, q.binary.S_plus);
  nm_Sm = cross(n_minus, q.binary.S_minus);
  /* the six components i <= j that a symmetric tensor has */
  for (i = 0; i < 3; i++) {
    for (j = i; j < 3; j++) { /* Bowen-York-Curvature :*/
      Aij[i][j] =
          +1.5 *
              (P_plus.v[i] * n_plus.v[j] + P_plus.v[j] * n_plus.v[i] +
               np_Pp * n_plus.v[i] * n_plus.v[j]) /
              r2_plus +
          1.5 *
              (P_minus.v[i] * n_minus.v[j] + P_minus.v[j] * n_minus.v[i] +
               nm_Pm * n_minus.v[i] * n_minus.v[j]) /
              r2_minus -
          3.0 * (np_Sp.v[i] * n_plus.v[j] + np_Sp.v[j] * n_plus.v[i]) /
              r3_plus -
          3.0 * (nm_Sm.v[i] * n_minus.v[j] + nm_Sm.v[j] * n_minus.v[i]) /
              r3_minus;
      if (i == j)
        Aij[i][j] -= +1.5 * (np_Pp / r2_plus + nm_Pm / r2_minus);
    }
  }

  return Sym<Solver>{Aij[0][0], Aij[0][1], Aij[0][2],
                     Aij[1][1], Aij[1][2], Aij[2][2]};
}

/* M / r continued to r < TP_Extend_Radius by a polynomial in r */
static CCTK_DEVICE CCTK_REAL extend(const FillParams &q, const CCTK_REAL M,
                                    const CCTK_REAL r) {
  using std::pow;

  return (M * (3. / 8 * pow(r, 4) / pow(q.TP_Extend_Radius, 5) -
               5. / 4 * pow(r, 2) / pow(q.TP_Extend_Radius, 3) +
               15. / 8 / q.TP_Extend_Radius));
}

/* On the host: the parameters and the solution as the kernel takes them */
static FillParams fill_params(const Solution &s, const CCTK_REAL TP_epsilon,
                              const CCTK_REAL TP_Tiny,
                              const CCTK_REAL TP_Extend_Radius,
                              const CCTK_REAL initial_lapse_psi_exponent,
                              const char *const initial_lapse) {
  FillParams q;

  q.TP_epsilon = TP_epsilon;
  q.TP_Tiny = TP_Tiny;
  q.TP_Extend_Radius = TP_Extend_Radius;
  q.initial_lapse_psi_exponent = initial_lapse_psi_exponent;

  q.frame = s.placement.frame;
  q.binary = s.placement.solver;
  q.mp = s.mp;
  q.mm = s.mm;
  q.cf = s.coeffs.data();
  q.n1 = s.n1;
  q.n2 = s.n2;
  q.n3 = s.n3;

  /* The five values of initial_lapse for which the schedule declares the
     lapse as written */
  q.antisymmetric_lapse =
      CCTK_EQUALS(initial_lapse, "twopunctures-antisymmetric");
  q.averaged_lapse = CCTK_EQUALS(initial_lapse, "twopunctures-averaged");
  q.pmn_lapse = CCTK_EQUALS(initial_lapse, "psi^n");
  q.W_lapse = CCTK_EQUALS(initial_lapse, "W");
  q.brownsville_lapse = CCTK_EQUALS(initial_lapse, "brownsville");

  return q;
}

/* -------------------------------------------------------------------*/
extern "C" void TwoPuncturesX_Fill(CCTK_ARGUMENTS);
void TwoPuncturesX_Fill(CCTK_ARGUMENTS) {
  DECLARE_CCTK_ARGUMENTSX_TwoPuncturesX_Fill;
  DECLARE_CCTK_PARAMETERS;

  /* From here on the parameters and the solution are used through q alone */
  const FillParams q =
      fill_params(solution(), TP_epsilon, TP_Tiny, TP_Extend_Radius,
                  initial_lapse_psi_exponent, initial_lapse);

  if (q.pmn_lapse) {
    CCTK_VInfo(CCTK_THORNSTRING, "Setting initial lapse to psi^%f profile,",
               (double)q.initial_lapse_psi_exponent);
    CCTK_VInfo(CCTK_THORNSTRING, "where psi is the *uncorrected* conformal");
    CCTK_VInfo(CCTK_THORNSTRING, "factor, not psi+u!");
  }
  if (q.W_lapse)
    CCTK_VInfo(CCTK_THORNSTRING, "Setting initial lapse to W=(psi+u)^{-2}, "
                                 "needed for slow-start lapse.");
  if (q.brownsville_lapse)
    CCTK_VINFO("Setting initial lapse to a Brownsville-style profile "
               "with exp %f.",
               (double)q.initial_lapse_psi_exponent);

  grid.loop_all_device<0, 0, 0>(
      grid.nghostzones,
      [=] CCTK_DEVICE(const Loop::PointDesc &p) CCTK_ATTRIBUTE_ALWAYS_INLINE {
        using std::pow, std::sqrt;

        /* The point goes into the solver's frame here, and the curvature
           comes back to the grid's where it is written. Everything between
           is in the solver's frame. The coordinates are those of
           CoordinatesX and not p.x, p.y, p.z, which the loop computes by a
           formula of its own. */
        const Point<Solver> xi = to_solver(
            q.frame, Point<Grid>{{vcoordx(p.I), vcoordy(p.I), vcoordz(p.I)}});

        CCTK_REAL r_plus = sqrt(pow(xi.x[0] - q.binary.b, 2) + pow(xi.x[1], 2) +
                                pow(xi.x[2], 2));
        CCTK_REAL r_minus = sqrt(pow(xi.x[0] + q.binary.b, 2) +
                                 pow(xi.x[1], 2) + pow(xi.x[2], 2));

        CCTK_REAL A, B, phi;
        to_ABphi(q.binary.b, xi, A, B, phi);
        CCTK_REAL U;
        U = (A - 1) * eval_u(q.cf, q.n1, q.n2, q.n3, A, B, phi);
        r_plus = pow(pow(r_plus, 4) + pow(q.TP_epsilon, 4), 0.25);
        r_minus = pow(pow(r_minus, 4) + pow(q.TP_epsilon, 4), 0.25);
        if (r_plus < q.TP_Tiny)
          r_plus = q.TP_Tiny;
        if (r_minus < q.TP_Tiny)
          r_minus = q.TP_Tiny;
        CCTK_REAL psi1 = 1 + 0.5 * q.mp / r_plus + 0.5 * q.mm / r_minus + U;
        if (r_plus < q.TP_Extend_Radius) {
          psi1 = 1 + 0.5 * extend(q, q.mp, r_plus) + 0.5 * q.mm / r_minus + U;
        }
        if (r_minus < q.TP_Extend_Radius) {
          psi1 = 1 + 0.5 * extend(q, q.mm, r_minus) + 0.5 * q.mp / r_plus + U;
        }
        CCTK_REAL static_psi = 1;

        const Sym<Solver> Aij = bowen_york_Aij(q, xi);

        if ((q.pmn_lapse) || (q.brownsville_lapse)) {

          CCTK_REAL xp, yp, zp, rp, ir;
          CCTK_REAL s1;
          /* the uncorrected conformal factor */
          CCTK_REAL psi0;
          psi0 = 1.0;

          /* first puncture */
          xp = xi.x[0] - q.binary.b;
          yp = xi.x[1];
          zp = xi.x[2];
          rp = sqrt(xp * xp + yp * yp + zp * zp);
          rp = pow(pow(rp, 4) + pow(q.TP_epsilon, 4), 0.25);
          if (rp < q.TP_Tiny)
            rp = q.TP_Tiny;
          ir = 1.0 / rp;

          if (rp < q.TP_Extend_Radius) {
            ir = extend(q, 1., rp);
          }

          s1 = 0.5 * q.mp * ir;

          psi0 += s1;

          /* second puncture */
          xp = xi.x[0] + q.binary.b;
          yp = xi.x[1];
          zp = xi.x[2];
          rp = sqrt(xp * xp + yp * yp + zp * zp);
          rp = pow(pow(rp, 4) + pow(q.TP_epsilon, 4), 0.25);
          if (rp < q.TP_Tiny)
            rp = q.TP_Tiny;
          ir = 1.0 / rp;

          if (rp < q.TP_Extend_Radius) {
            ir = extend(q, 1., rp);
          }

          s1 = 0.5 * q.mm * ir;

          psi0 += s1;

          if (q.pmn_lapse)
            alp(p.I) = pow(psi0, q.initial_lapse_psi_exponent);
          if (q.brownsville_lapse)
            alp(p.I) = 2.0 / (1.0 + pow(psi0, q.initial_lapse_psi_exponent));

        } /* if brownsville_lapse */

        puncture_u(p.I) = U;

        gxx(p.I) = pow(psi1 / static_psi, 4);
        gxy(p.I) = 0;
        gxz(p.I) = 0;
        gyy(p.I) = pow(psi1 / static_psi, 4);
        gyz(p.I) = 0;
        gzz(p.I) = pow(psi1 / static_psi, 4);

        // W=(psi+u)^{-2}, needed for slow-start lapse; see arXiv:2404.01137,
        // Phys. Rev. D 110, 064045 (2024)
        if (q.W_lapse) {
          // ADM gij = e^{4 phi} * gtildeij
          //  --> psi1 / static_psi = e^phi = psi
          alp(p.I) = 1.0 / pow(psi1 / static_psi, 2); // <- alpha = W = psi^{-2}
        }

        const Sym<Grid> Aij_grid = to_grid(q.frame, Aij);
        kxx(p.I) = Aij_grid.xx / pow(psi1, 2);
        kxy(p.I) = Aij_grid.xy / pow(psi1, 2);
        kxz(p.I) = Aij_grid.xz / pow(psi1, 2);
        kyy(p.I) = Aij_grid.yy / pow(psi1, 2);
        kyz(p.I) = Aij_grid.yz / pow(psi1, 2);
        kzz(p.I) = Aij_grid.zz / pow(psi1, 2);

        if (q.antisymmetric_lapse || q.averaged_lapse) {
          alp(p.I) = ((1.0 - 0.5 * q.mp / r_plus - 0.5 * q.mm / r_minus) /
                      (1.0 + 0.5 * q.mp / r_plus + 0.5 * q.mm / r_minus));

          if (r_plus < q.TP_Extend_Radius) {
            alp(p.I) =
                ((1.0 - 0.5 * extend(q, q.mp, r_plus) - 0.5 * q.mm / r_minus) /
                 (1.0 + 0.5 * extend(q, q.mp, r_plus) + 0.5 * q.mm / r_minus));
          }
          if (r_minus < q.TP_Extend_Radius) {
            alp(p.I) =
                ((1.0 - 0.5 * extend(q, q.mm, r_minus) - 0.5 * q.mp / r_plus) /
                 (1.0 + 0.5 * extend(q, q.mm, r_minus) + 0.5 * q.mp / r_plus));
          }

          if (q.averaged_lapse) {
            alp(p.I) = 0.5 * (1.0 + alp(p.I));
          }
        }
      });
}

} // namespace TwoPuncturesX

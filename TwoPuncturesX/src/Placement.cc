/* TwoPuncturesX:  File  "Placement.cc"*/

#include <cctk.h>
#include <cctk_Parameters.h>

#include <cmath>
#include <limits>

#include "Placement.hh"

namespace TwoPuncturesX {

GridBinary read_binary() {
  DECLARE_CCTK_PARAMETERS;

  GridBinary w;

  for (int i = 0; i < 3; i++) {
    w.X_plus.x[i] = par_X_plus[i];
    w.X_minus.x[i] = par_X_minus[i];
    w.P_plus.v[i] = par_P_plus[i];
    w.P_minus.v[i] = par_P_minus[i];
    w.S_plus.v[i] = par_S_plus[i];
    w.S_minus.v[i] = par_S_minus[i];
  }

  return w;
}

/* The shortest turn that takes e_x to the unit vector d: the rotation R
   whose first column is d and whose axis is e_x cross d. It is made without
   trigonometry, so for d along an axis every entry is 0, 1 or -1 in every
   digit: the identity for +e_x, and a relabelling of the axes for the four
   directions along y and z. For -e_x, where the axis is not defined, it is
   the half turn about z. */
static void shortest_turn(const Vec<Grid> &d, CCTK_REAL R[3][3]) {
  const CCTK_REAL d1 = d.v[0], d2 = d.v[1], d3 = d.v[2];
  const CCTK_REAL s = d2 * d2 + d3 * d3;

  /* s below the smallest normal number counts as 0: (1 - d1) / s would
     overflow there, and a d that far from the x axis is on it to far below
     rounding. From the smallest normal number on, w below is at most
     2 / s and finite. */
  if (s < std::numeric_limits<CCTK_REAL>::min()) {
    /* d is along x */
    const CCTK_REAL e = d1 > 0 ? 1 : -1;
    R[0][0] = e;
    R[0][1] = 0;
    R[0][2] = 0;
    R[1][0] = 0;
    R[1][1] = e;
    R[1][2] = 0;
    R[2][0] = 0;
    R[2][1] = 0;
    R[2][2] = 1;
    return;
  }

  /* w = 1 / (1 + d1). For d1 < 0 it is taken from 1 + d1 = s / (1 - d1), in
     which nothing cancels as d nears -e_x. */
  const CCTK_REAL w = d1 >= 0 ? 1 / (1 + d1) : (1 - d1) / s;

  R[0][0] = d1;
  R[0][1] = -d2;
  R[0][2] = -d3;
  R[1][0] = d2;
  R[1][1] = 1 - d2 * d2 * w;
  R[1][2] = -d2 * d3 * w;
  R[2][0] = d3;
  R[2][1] = -d2 * d3 * w;
  R[2][2] = 1 - d3 * d3 * w;
}

Placement place(const GridBinary &written) {
  using std::sqrt;

  Placement pl;
  pl.written = written;

  /* From the minus puncture to the plus puncture, and half its length. The
     solver divides by the half-distance and the direction below is the
     separation over twice it, so positions that coincide are refused here. */
  const Vec<Grid> sep = written.X_plus - written.X_minus;
  const CCTK_REAL b = 0.5 * sqrt(dot(sep, sep));
  if (!(b > 0))
    CCTK_VERROR(
        "The two punctures are at the same position, (%.17g, %.17g, %.17g). "
        "TwoPuncturesX::par_X_plus is the position of the m+ puncture and "
        "TwoPuncturesX::par_X_minus that of the m- puncture, in grid "
        "coordinates, and the two must differ. Both default to the origin, "
        "so a parameter file that sets neither has both punctures there.",
        (double)written.X_plus.x[0], (double)written.X_plus.x[1],
        (double)written.X_plus.x[2]);

  /* The centre is half the sum of the two positions, and not the minus
     puncture plus half the separation: for punctures at +b and -b on an axis
     the sum is 0 and the half-distance b in every digit, and for two equal
     coordinates half the sum is that coordinate. */
  Vec<Grid> d;
  for (int i = 0; i < 3; i++) {
    pl.frame.c.x[i] = 0.5 * (written.X_plus.x[i] + written.X_minus.x[i]);
    d.v[i] = sep.v[i] / (2 * b);
  }
  shortest_turn(d, pl.frame.R);

  pl.solver.b = b;
  pl.solver.P_plus = to_solver(pl.frame, written.P_plus);
  pl.solver.P_minus = to_solver(pl.frame, written.P_minus);
  pl.solver.S_plus = to_solver(pl.frame, written.S_plus);
  pl.solver.S_minus = to_solver(pl.frame, written.S_minus);

  return pl;
}

Vec<Grid> angular_momentum(const GridBinary &w) {
  const Point<Grid> origin{{0, 0, 0}};
  const Vec<Grid> L_plus = cross(w.X_plus - origin, w.P_plus);
  const Vec<Grid> L_minus = cross(w.X_minus - origin, w.P_minus);

  Vec<Grid> J;
  for (int i = 0; i < 3; i++)
    J.v[i] = L_plus.v[i] + L_minus.v[i] + w.S_plus.v[i] + w.S_minus.v[i];
  return J;
}

} // namespace TwoPuncturesX

/* TwoPuncturesX:  File  "Frame.hh"*/

#ifndef TWOPUNCTURESX_FRAME_HH
#define TWOPUNCTURESX_FRAME_HH

/* For CCTK_DEVICE and CCTK_HOST. It brings in the headers of AMReX, so this
   file comes before TP_utilities.h, whose macros have short names (Pi, TINY,
   SWAP, norm1 and others). */
#include <loop.hxx>

#include <cctk.h>

namespace TwoPuncturesX {

/* The two frames. The grid's is the one the grid functions and the
   coordinates of CoordinatesX are in. The solver's is the one the puncture
   equation is solved in, with the punctures on its x axis. They are tags:
   declared and never defined. */
struct Grid;
struct Solver;

/* A position in the frame F */
template <typename F> struct Point {
  CCTK_REAL x[3];
};

/* A momentum, a spin or a separation in the frame F */
template <typename F> struct Vec {
  CCTK_REAL v[3];
};

/* A symmetric tensor in the frame F */
template <typename F> struct Sym {
  CCTK_REAL xx, xy, xz, yy, yz, zz;
};

/* The functions of this file are for the kernel of the fill and for the
   host alike. */

/* The separation of a from b */
template <typename F>
CCTK_DEVICE CCTK_HOST inline Vec<F> operator-(const Point<F> &a,
                                              const Point<F> &b) {
  return Vec<F>{{a.x[0] - b.x[0], a.x[1] - b.x[1], a.x[2] - b.x[2]}};
}

/* a.b. The sum starts at 0 and takes the three products one by one, in the
   order of the components. Under -ffp-contract=fast another text of the sum
   may be contracted another way and give another last digit. The tests do
   not tell: their momenta have one component. */
template <typename F>
CCTK_DEVICE CCTK_HOST inline CCTK_REAL dot(const Vec<F> &a, const Vec<F> &b) {
  CCTK_REAL s = 0;
  for (int i = 0; i < 3; i++)
    s += a.v[i] * b.v[i];
  return s;
}

/* a x b */
template <typename F>
CCTK_DEVICE CCTK_HOST inline Vec<F> cross(const Vec<F> &a, const Vec<F> &b) {
  Vec<F> c;
  c.v[0] = a.v[1] * b.v[2] - a.v[2] * b.v[1];
  c.v[1] = a.v[2] * b.v[0] - a.v[0] * b.v[2];
  c.v[2] = a.v[0] * b.v[1] - a.v[1] * b.v[0];
  return c;
}

/* The rigid motion that carries the solver's frame to the grid's:
   x_grid = c + R x_solver, with R a rotation. It is part of the placement,
   which is where it is written. */
struct Frame {
  Point<Grid> c;
  CCTK_REAL R[3][3];
};

/* The maps of a frame are the only ways from one frame to the other. */

/* The point x of the grid in the solver's frame: R^T (x - c) */
CCTK_DEVICE CCTK_HOST inline Point<Solver> to_solver(const Frame &f,
                                                     const Point<Grid> &x) {
  const Vec<Grid> d = x - f.c;
  Point<Solver> xi;
  for (int i = 0; i < 3; i++)
    xi.x[i] = f.R[0][i] * d.v[0] + f.R[1][i] * d.v[1] + f.R[2][i] * d.v[2];
  return xi;
}

/* The vector v of the grid in the solver's components: R^T v */
CCTK_DEVICE CCTK_HOST inline Vec<Solver> to_solver(const Frame &f,
                                                   const Vec<Grid> &v) {
  Vec<Solver> w;
  for (int i = 0; i < 3; i++)
    w.v[i] = f.R[0][i] * v.v[0] + f.R[1][i] * v.v[1] + f.R[2][i] * v.v[2];
  return w;
}

/* The point x of the solver's frame on the grid: c + R x */
CCTK_DEVICE CCTK_HOST inline Point<Grid> to_grid(const Frame &f,
                                                 const Point<Solver> &x) {
  Point<Grid> g;
  for (int i = 0; i < 3; i++)
    g.x[i] = f.c.x[i] +
             (f.R[i][0] * x.x[0] + f.R[i][1] * x.x[1] + f.R[i][2] * x.x[2]);
  return g;
}

/* The tensor A of the solver's frame in the grid's components: R A R^T */
CCTK_DEVICE CCTK_HOST inline Sym<Grid> to_grid(const Frame &f,
                                               const Sym<Solver> &A) {
  const CCTK_REAL a[3][3] = {
      {A.xx, A.xy, A.xz}, {A.xy, A.yy, A.yz}, {A.xz, A.yz, A.zz}};
  /* Ra = R A, and of K = Ra R^T the six components that a symmetric tensor
     has */
  CCTK_REAL Ra[3][3], K[3][3];
  for (int i = 0; i < 3; i++)
    for (int j = 0; j < 3; j++)
      Ra[i][j] =
          f.R[i][0] * a[0][j] + f.R[i][1] * a[1][j] + f.R[i][2] * a[2][j];
  for (int i = 0; i < 3; i++)
    for (int j = i; j < 3; j++)
      K[i][j] =
          Ra[i][0] * f.R[j][0] + Ra[i][1] * f.R[j][1] + Ra[i][2] * f.R[j][2];
  return Sym<Grid>{K[0][0], K[0][1], K[0][2], K[1][1], K[1][2], K[2][2]};
}

} // namespace TwoPuncturesX

#endif

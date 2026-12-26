#ifndef Z4COWGPU_RHS_PACKED_HXX
#define Z4COWGPU_RHS_PACKED_HXX

// The packed path of `Z4cowGPU_RHS`: for vacuum, at order 8 with the
// dissipation of order 5.
//
// The box is cut into slabs. For each slab two row kernels fill 94 rows of one
// scratch array, and one RHS kernel reads them and stores the 22 time
// derivatives:
//
//   row kernel 1   d_y and d_z of the fields that have second derivatives
//   row kernel 2   the other derivatives of every field and its dissipation;
//                  of gamt, beta and exAt the contractions of
//                  `wolfram/wl/Packed_rhs.wl` in place of what they contract
//   RHS kernel     `wolfram/Z4cowGPU_set_rhs_packed.hxx`
//
// What is written here is storage and loop: the rows, the slabs, and which
// stencil of FiniteDiffX is stored in which row. The contractions are
// generated (`wolfram/Z4cowGPU_set_rows.hxx`), and so is the RHS kernel.

#include <cctk.h>
#include <cctk_Arguments.h>
#include <cctk_Parameters.h>
#include <loop_device.hxx>

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <type_traits>

#include <cformx.hxx>
#include <finitediffx_derivsinline.hxx>
#include <finitediffx_dissinline.hxx>

namespace Z4cowGPU {
using namespace Arith;
using namespace Loop;
using namespace FiniteDiffX;
using namespace CFormX;

////////////////////////////////////////////////////////////////////////////////
// The rows

// The stencils of order 8 reach 4 points, and the dissipation of order 5
// reaches 3
constexpr int packed_reach = 4;

// The rows of a point lie side by side: row `n` starts `row_pitch * n` values
// into each line in x of the scratch array. A line of a row holds a piece of a
// slab in x and the `packed_reach` points on either side of it, where row
// kernel 2 reads what row kernel 1 stored, so a slab is cut in x into pieces
// of at most `max_piece_points`.
constexpr int row_pitch = 208;
constexpr int num_rows = 94;
constexpr int max_piece_points = row_pitch - 2 * packed_reach;

// The three launches of the path, of the two row kernels and of the RHS
// kernel, have this many threads in a block
constexpr int packed_threads = 128;

// One row. A kernel finds its value at a point as `ptr[layout5.linear(i, j,
// k)]`, with the `RowLayout` of the piece.
struct Row {
  CCTK_REAL *ptr;
};

// Where the points of a piece are in a row: the piece grown by `packed_reach`
// in x and in y starts at the row's `ptr`.
//
// This is not a `GF3D5layout`, which finds a point from `k * dk` with the `k`
// of the box: a line of the scratch array is `row_pitch * num_rows` values,
// and with the 264 lines of a slab of 256 to a plane that product leaves the
// range of an `int` at `k = 417`. Here `k` is counted from the first plane of
// the piece.
struct RowLayout {
  vect<int, dim> imin, imax;
  int dj, dk;

  // `scratch_shape` is the shape of the scratch array: values in a line,
  // lines in a plane, planes
  RowLayout(const vect<int, dim> &piece_min, const vect<int, dim> &piece_max,
            const vect<int, dim> &scratch_shape)
      : imin{piece_min[0] - packed_reach, piece_min[1] - packed_reach,
             piece_min[2]},
        imax{piece_max[0] + packed_reach, piece_max[1] + packed_reach,
             piece_max[2]},
        dj(scratch_shape[0]), dk(scratch_shape[0] * scratch_shape[1]) {
    assert(imax[0] - imin[0] <= row_pitch);
    assert(row_pitch * num_rows <= scratch_shape[0]);
    assert(imax[1] - imin[1] <= scratch_shape[1]);
    assert(imax[2] - imin[2] <= scratch_shape[2]);
  }

  ARITH_DEVICE ARITH_HOST int linear(const int i, const int j,
                                     const int k) const {
    // As in `GF3D5layout::linear`, the checks are for a debug build
#ifdef CCTK_DEBUG
    assert(i >= imin[0] && i < imax[0]);
    assert(j >= imin[1] && j < imax[1]);
    assert(k >= imin[2] && k < imax[2]);
#endif
    return (i - imin[0]) + (j - imin[1]) * dj + (k - imin[2]) * dk;
  }
};

// The 94 rows, as views over one scratch array. A generated kernel finds a
// tile value by its name, as `tl_<name>[n].ptr`, so these are the names of
// what a row holds, with the indices Generato counts by: of a derivative
// `[component][direction]`, of a second derivative `[direction pair]`.
//
// The row kernels store through these views and the RHS kernel loads through
// them, so a row that is stored under a name is the row that is read under it.
struct PackedRows {
  // W and alpha: the first and second derivatives and the dissipation
  std::array<Row, 3> tl_dW;
  std::array<Row, 6> tl_ddW;
  Row tl_dissW;
  std::array<Row, 3> tl_dalpha;
  std::array<Row, 6> tl_ddalpha;
  Row tl_dissalpha;

  // gamt: the first derivatives, lapgamt and the dissipation
  std::array<std::array<Row, 3>, 6> tl_dgamt;
  std::array<Row, 6> tl_lapgamt;
  std::array<Row, 6> tl_dissgamt;

  // beta: the first derivatives, lapbeta, ddivbeta and the dissipation
  std::array<std::array<Row, 3>, 3> tl_dbeta;
  std::array<Row, 3> tl_lapbeta;
  std::array<Row, 3> tl_ddivbeta;
  std::array<Row, 3> tl_dissbeta;

  // exKh, trGt and Theta: the first derivatives and the dissipation
  std::array<Row, 3> tl_dexKh;
  Row tl_dissexKh;
  std::array<std::array<Row, 3>, 3> tl_dtrGt;
  std::array<Row, 3> tl_disstrGt;
  std::array<Row, 3> tl_dTheta;
  Row tl_dissTheta;

  // exAt: advexAt, which has the dissipation in it
  std::array<Row, 6> tl_advexAt;

  // Hands out the rows in order, a field at a time, so that the rows of a
  // field are neighbours in a line
  PackedRows(const GF3D5vector<CCTK_REAL> &scratch) {
    CCTK_REAL *const data = scratch(0).ptr;
    int nrows = 0;
    const auto next = [&]() { return Row{data + row_pitch * nrows++}; };
    const auto take = [&](auto &rows) {
      for (Row &row : rows)
        row = next();
    };

    take(tl_dW);
    take(tl_ddW);
    tl_dissW = next();

    take(tl_dalpha);
    take(tl_ddalpha);
    tl_dissalpha = next();

    for (int a = 0; a < 6; ++a) {
      take(tl_dgamt[a]);
      tl_lapgamt[a] = next();
      tl_dissgamt[a] = next();
    }

    for (int a = 0; a < 3; ++a) {
      take(tl_dbeta[a]);
      tl_lapbeta[a] = next();
      tl_ddivbeta[a] = next();
      tl_dissbeta[a] = next();
    }

    take(tl_dexKh);
    tl_dissexKh = next();

    for (int a = 0; a < 3; ++a) {
      take(tl_dtrGt[a]);
      tl_disstrGt[a] = next();
    }

    take(tl_dTheta);
    tl_dissTheta = next();

    take(tl_advexAt);

    if (nrows != num_rows)
      CCTK_VERROR("Wrong number of rows: num_rows=%d nrows=%d", num_rows,
                  nrows);
  }
};

////////////////////////////////////////////////////////////////////////////////
// The slabs

// How many lines in y and how many planes a slab has at most
struct Slab {
  int ny, nz;
};

// The slab of a box whose lengths are in the ranges of a row
struct SlabRange {
  int ni_min, ni_max, nj_min, nj_max, nk_min, nk_max;
  Slab slab;
};

// The slabs that the code these rows are taken from kept for itself on
// Vista, 4 processes with one GPU each on the binary black hole at order 8
// with 9 levels: it timed its choices on the first calls of each box shape,
// and 160 lines of that run say what it kept. Every shape with 76 to 140
// planes kept 256 by 32; their other two lengths are from 16 to 289 and from
// 16 to 305 points. The shapes with 5 planes kept 256 by 8, by 16 or by 32,
// which are one slab for 5 planes, and are not in the table.
constexpr std::array<SlabRange, 1> slab_table{{
    {16, 289, 16, 305, 76, 140, {256, 32}},
}};

// A shape the table does not have gets this
constexpr Slab default_slab{256, 16};

// The slab of a box of `ni` by `nj` by `nk` points. A slab changes which
// points a launch covers and nothing a point computes.
constexpr Slab slab_for(const int ni, const int nj, const int nk) {
  for (const SlabRange &row : slab_table)
    if (ni >= row.ni_min && ni <= row.ni_max && nj >= row.nj_min &&
        nj <= row.nj_max && nk >= row.nk_min && nk <= row.nk_max)
      return row.slab;
  return default_slab;
}

// The length of the pieces that `n` points are cut into, when a piece has at
// most `max_length`: as few pieces as that allows, of one length but the last
constexpr int piece_length(const int n, const int max_length) {
  const int npieces = (n + max_length - 1) / max_length;
  return (n + npieces - 1) / npieces;
}

////////////////////////////////////////////////////////////////////////////////
// The contractions of one field

// The type of a value that a field does not have. `contract` is one function
// for a field of gamt, of beta and of exAt, and each of them has some of what
// `Z4cowGPU_set_rows.hxx` reads and stores some of what it computes. Whatever
// is computed from an `Absent` is one, and there is no way from one to a
// `CCTK_REAL`: a row cannot be stored from a derivative the field does not
// have.
//
// The operations are found by the type of their argument only, so they hide
// nothing: `Power` is CFormX's for every other argument.
struct Absent {
  friend constexpr ARITH_DEVICE ARITH_HOST Absent operator-(Absent) {
    return {};
  }

  friend constexpr ARITH_DEVICE ARITH_HOST Absent operator+(Absent, Absent) {
    return {};
  }
  template <typename T>
  friend constexpr ARITH_DEVICE ARITH_HOST Absent operator+(Absent, T) {
    return {};
  }
  template <typename T>
  friend constexpr ARITH_DEVICE ARITH_HOST Absent operator+(T, Absent) {
    return {};
  }

  friend constexpr ARITH_DEVICE ARITH_HOST Absent operator-(Absent, Absent) {
    return {};
  }
  template <typename T>
  friend constexpr ARITH_DEVICE ARITH_HOST Absent operator-(Absent, T) {
    return {};
  }
  template <typename T>
  friend constexpr ARITH_DEVICE ARITH_HOST Absent operator-(T, Absent) {
    return {};
  }

  friend constexpr ARITH_DEVICE ARITH_HOST Absent operator*(Absent, Absent) {
    return {};
  }
  template <typename T>
  friend constexpr ARITH_DEVICE ARITH_HOST Absent operator*(Absent, T) {
    return {};
  }
  template <typename T>
  friend constexpr ARITH_DEVICE ARITH_HOST Absent operator*(T, Absent) {
    return {};
  }

  friend constexpr ARITH_DEVICE ARITH_HOST Absent Power(Absent, int) {
    return {};
  }
};

template <bool has> using ValueIf = std::conditional_t<has, CCTK_REAL, Absent>;

// The variable that a field with a contraction is a component of
enum class FieldOf { gamt, beta, exAt };

// What `Z4cowGPU_set_rows.hxx` reads of one field at one point. The symmetric
// ones are in the order 11, 12, 13, 22, 23, 33.
template <FieldOf variable> struct Uncontracted {
  static constexpr bool has_second =
      variable == FieldOf::gamt || variable == FieldOf::beta;
  static constexpr bool is_advected = variable == FieldOf::exAt;
  static constexpr bool has_direction = variable == FieldOf::beta;

  // gamt and beta at the point
  std::array<ValueIf<has_second>, 6> gamt;
  std::array<ValueIf<is_advected>, 3> beta;

  // The derivatives of the field and its dissipation
  std::array<ValueIf<is_advected>, 3> df;
  std::array<ValueIf<has_second>, 6> ddf;
  ValueIf<is_advected> dissf;

  // The direction that the field is the component of beta along
  std::array<ValueIf<has_direction>, 3> ef;
};

// What it computes of them
template <FieldOf variable> struct Contracted {
  // What the field has of lapgamt or of lapbeta
  ValueIf<Uncontracted<variable>::has_second> lapf;
  // What the field adds to ddivbeta
  std::array<ValueIf<Uncontracted<variable>::has_direction>, 3> ddivf;
  // What the field has of advexAt
  ValueIf<Uncontracted<variable>::is_advected> advf;
};

// The contractions of one field at one point. This is where
// `Z4cowGPU_set_rows.hxx` is pasted, and what is above and below the paste
// are the names it reads and the names it gives.
template <FieldOf variable>
ARITH_DEVICE ARITH_HOST ARITH_INLINE inline Contracted<variable>
contract(const Uncontracted<variable> &of) {
  const auto gamt11 = of.gamt[0];
  const auto gamt12 = of.gamt[1];
  const auto gamt13 = of.gamt[2];
  const auto gamt22 = of.gamt[3];
  const auto gamt23 = of.gamt[4];
  const auto gamt33 = of.gamt[5];

  const auto beta1 = of.beta[0];
  const auto beta2 = of.beta[1];
  const auto beta3 = of.beta[2];

  const auto df1 = of.df[0];
  const auto df2 = of.df[1];
  const auto df3 = of.df[2];

  const auto ddf11 = of.ddf[0];
  const auto ddf12 = of.ddf[1];
  const auto ddf13 = of.ddf[2];
  const auto ddf22 = of.ddf[3];
  const auto ddf23 = of.ddf[4];
  const auto ddf33 = of.ddf[5];

  const auto dissf = of.dissf;

  const auto ef1 = of.ef[0];
  const auto ef2 = of.ef[1];
  const auto ef3 = of.ef[2];

#include "../wolfram/Z4cowGPU_set_rows.hxx"

  return {lapf, {ddivf1, ddivf2, ddivf3}, advf};
}

////////////////////////////////////////////////////////////////////////////////
// The row kernels

// A field and its rows, by what the rows hold. The directions are x, y, z and
// the direction pairs 11, 12, 13, 22, 23, 33.

// W and alpha
struct HessianField {
  const CCTK_REAL *gf;
  std::array<Row, 3> d;
  std::array<Row, 6> dd;
  Row diss;
};

// A component of gamt or of beta
struct LaplacianField {
  const CCTK_REAL *gf;
  std::array<Row, 3> d;
  Row lap;
  Row diss;
};

// exKh, a component of trGt, and Theta
struct FirstField {
  const CCTK_REAL *gf;
  std::array<Row, 3> d;
  Row diss;
};

// A component of exAt
struct AdvectedField {
  const CCTK_REAL *gf;
  Row adv;
};

// The fields in the bundles a thread of a row kernel takes one of
struct PackedFields {
  std::array<HessianField, 2> scalars;
  std::array<LaplacianField, 6> gamt;
  std::array<LaplacianField, 3> beta;
  std::array<Row, 3> ddivbeta;
  std::array<FirstField, 5> firsts;
  std::array<AdvectedField, 6> exAt;
};

// The values of a field, or of a row, 4 points to either side of a point
// along one direction
struct Line {
  CCTK_REAL m4, m3, m2, m1, p1, p2, p3, p4;
};

// `D` is 0, 1 or 2
template <int D, typename Layout>
ARITH_DEVICE ARITH_HOST ARITH_INLINE inline Line
line_through(const Layout &layout, const CCTK_REAL *const values, const int i,
             const int j, const int k) {
  constexpr int di = D == 0, dj = D == 1, dk = D == 2;
  return {values[layout.linear(i - 4 * di, j - 4 * dj, k - 4 * dk)],
          values[layout.linear(i - 3 * di, j - 3 * dj, k - 3 * dk)],
          values[layout.linear(i - 2 * di, j - 2 * dj, k - 2 * dk)],
          values[layout.linear(i - 1 * di, j - 1 * dj, k - 1 * dk)],
          values[layout.linear(i + 1 * di, j + 1 * dj, k + 1 * dk)],
          values[layout.linear(i + 2 * di, j + 2 * dj, k + 2 * dk)],
          values[layout.linear(i + 3 * di, j + 3 * dj, k + 3 * dk)],
          values[layout.linear(i + 4 * di, j + 4 * dj, k + 4 * dk)]};
}

// The three line stencils of FiniteDiffX that the stored path takes at order
// 8 with the dissipation of order 5 (`calc_derivs2nd_diss` in
// `finitediffx_derivsGF3D5.hxx`), of a line that is loaded
ARITH_DEVICE ARITH_HOST ARITH_INLINE inline CCTK_REAL
first_deriv(const Line &l, const CCTK_REAL invdx) {
  return fd_1_o8_line(l.m4, l.m3, l.m2, l.m1, l.p1, l.p2, l.p3, l.p4, invdx);
}

ARITH_DEVICE ARITH_HOST ARITH_INLINE inline CCTK_REAL
second_deriv(const Line &l, const CCTK_REAL c0, const CCTK_REAL invdx) {
  return fd_2_o8_line(l.m4, l.m3, l.m2, l.m1, c0, l.p1, l.p2, l.p3, l.p4,
                      invdx);
}

ARITH_DEVICE ARITH_HOST ARITH_INLINE inline CCTK_REAL
diss_deriv(const Line &l, const CCTK_REAL c0, const CCTK_REAL invdx) {
  return diss_6_o6_line(l.m3, l.m2, l.m1, c0, l.p1, l.p2, l.p3, invdx);
}

// The two row kernels of one piece of a slab: what a thread of each does at a
// point. Both are FiniteDiffX's kernels for a field with second derivatives
// (`calc_derivs2nd_diss`), taken for the fields of a bundle by one thread,
// and the second stores a contraction where the rows hold one.
struct RowKernels {
  GF3D2layout layout2;
  RowLayout layout5;
  std::array<CCTK_REAL, 3> invDxyz;
  CCTK_REAL epsdiss;
  PackedFields fields;

  // The bundles of row kernel 1 are the first three of row kernel 2
  static constexpr int num_bundles1 = 3;
  static constexpr int num_bundles2 = 5;
  enum bundle_t { of_scalars, of_gamt, of_beta, of_firsts, of_exAt };

  //////////////////////////////////////////////////////////////////////////////
  // Row kernel 1

  // d_z of a field, and d_y on the lines of the piece, where row kernel 2
  // differentiates it along x
  template <typename Field>
  ARITH_DEVICE ARITH_HOST ARITH_INLINE void
  store_dy_dz(const Field &field, const int i, const int j, const int k,
              const bool yin) const {
    const int ijk5 = layout5.linear(i, j, k);
    field.d[2].ptr[ijk5] = fd_1_o8<3>(layout2, field.gf, i, j, k, invDxyz);
    if (yin)
      field.d[1].ptr[ijk5] = fd_1_o8<2>(layout2, field.gf, i, j, k, invDxyz);
  }

  // A point of the piece grown by `packed_reach` in x and in y. `xin` and
  // `yin` say whether it is on the lines of the piece in x and in y.
  ARITH_DEVICE ARITH_HOST ARITH_INLINE void
  first_pass(const int bundle, const int i, const int j, const int k,
             const bool xin, const bool yin) const {
    // A corner: nothing reads it
    if (!xin && !yin)
      return;
    switch (bundle) {
    case of_scalars:
      for (int n = 0; n < 2; ++n)
        store_dy_dz(fields.scalars[n], i, j, k, yin);
      break;
    case of_gamt:
      for (int n = 0; n < 6; ++n)
        store_dy_dz(fields.gamt[n], i, j, k, yin);
      break;
    case of_beta:
      for (int n = 0; n < 3; ++n)
        store_dy_dz(fields.beta[n], i, j, k, yin);
      break;
    }
  }

  //////////////////////////////////////////////////////////////////////////////
  // Row kernel 2

  // What row kernel 2 takes of a field with second derivatives: d_x, the six
  // second derivatives and the dissipation. d_y and d_z are in their rows.
  struct SecondDerivs {
    CCTK_REAL dx;
    std::array<CCTK_REAL, 6> dd;
    CCTK_REAL diss;
  };

  template <typename Field>
  ARITH_DEVICE ARITH_HOST ARITH_INLINE SecondDerivs second_derivs(
      const Field &field, const int i, const int j, const int k) const {
    const CCTK_REAL c0 = field.gf[layout2.linear(i, j, k)];
    const Line x = line_through<0>(layout2, field.gf, i, j, k);
    const Line y = line_through<1>(layout2, field.gf, i, j, k);
    const Line z = line_through<2>(layout2, field.gf, i, j, k);
    // The mixed derivatives, from the rows of row kernel 1
    const Line dy_x = line_through<0>(layout5, field.d[1].ptr, i, j, k);
    const Line dz_x = line_through<0>(layout5, field.d[2].ptr, i, j, k);
    const Line dz_y = line_through<1>(layout5, field.d[2].ptr, i, j, k);
    return {first_deriv(x, invDxyz[0]),
            {second_deriv(x, c0, invDxyz[0]), first_deriv(dy_x, invDxyz[0]),
             first_deriv(dz_x, invDxyz[0]), second_deriv(y, c0, invDxyz[1]),
             first_deriv(dz_y, invDxyz[1]), second_deriv(z, c0, invDxyz[2])},
            epsdiss * calc_diss_lines<4>(diss_deriv(x, c0, invDxyz[0]),
                                         diss_deriv(y, c0, invDxyz[1]),
                                         diss_deriv(z, c0, invDxyz[2]))};
  }

  // What it takes of a field without them: the three first derivatives and
  // the dissipation
  struct FirstDerivs {
    std::array<CCTK_REAL, 3> d;
    CCTK_REAL diss;
  };

  ARITH_DEVICE ARITH_HOST ARITH_INLINE FirstDerivs first_derivs(
      const CCTK_REAL *const gf, const int i, const int j, const int k) const {
    const CCTK_REAL c0 = gf[layout2.linear(i, j, k)];
    const Line x = line_through<0>(layout2, gf, i, j, k);
    const Line y = line_through<1>(layout2, gf, i, j, k);
    const Line z = line_through<2>(layout2, gf, i, j, k);
    return {{first_deriv(x, invDxyz[0]), first_deriv(y, invDxyz[1]),
             first_deriv(z, invDxyz[2])},
            epsdiss * calc_diss_lines<4>(diss_deriv(x, c0, invDxyz[0]),
                                         diss_deriv(y, c0, invDxyz[1]),
                                         diss_deriv(z, c0, invDxyz[2]))};
  }

  // A variable at the point, for the contractions with it
  template <typename Field, std::size_t N>
  ARITH_DEVICE ARITH_HOST ARITH_INLINE std::array<CCTK_REAL, N>
  at_point(const std::array<Field, N> &variable, const int ijk) const {
    std::array<CCTK_REAL, N> values;
    for (std::size_t n = 0; n < N; ++n)
      values[n] = variable[n].gf[ijk];
    return values;
  }

  // A point of the piece
  ARITH_DEVICE ARITH_HOST ARITH_INLINE void
  second_pass(const int bundle, const int i, const int j, const int k) const {
    const int ijk = layout2.linear(i, j, k);
    const int ijk5 = layout5.linear(i, j, k);
    switch (bundle) {

    case of_scalars:
      for (int n = 0; n < 2; ++n) {
        const HessianField &field = fields.scalars[n];
        const SecondDerivs f = second_derivs(field, i, j, k);
        field.d[0].ptr[ijk5] = f.dx;
        for (int m = 0; m < 6; ++m)
          field.dd[m].ptr[ijk5] = f.dd[m];
        field.diss.ptr[ijk5] = f.diss;
      }
      break;

    case of_gamt: {
      const std::array<CCTK_REAL, 6> gamt_at = at_point(fields.gamt, ijk);
      for (int n = 0; n < 6; ++n) {
        const LaplacianField &field = fields.gamt[n];
        const SecondDerivs f = second_derivs(field, i, j, k);
        const Contracted<FieldOf::gamt> row =
            contract<FieldOf::gamt>({.gamt = gamt_at, .ddf = f.dd});
        field.d[0].ptr[ijk5] = f.dx;
        field.lap.ptr[ijk5] = row.lapf;
        field.diss.ptr[ijk5] = f.diss;
      }
      break;
    }

    case of_beta: {
      const std::array<CCTK_REAL, 6> gamt_at = at_point(fields.gamt, ijk);
      // beta is the sum of its three fields, each along its direction, and so
      // is the gradient of its divergence
      std::array<CCTK_REAL, 3> ddivbeta{0, 0, 0};
      for (int n = 0; n < 3; ++n) {
        const LaplacianField &field = fields.beta[n];
        const SecondDerivs f = second_derivs(field, i, j, k);
        const Contracted<FieldOf::beta> row = contract<FieldOf::beta>(
            {.gamt = gamt_at,
             .ddf = f.dd,
             .ef = {CCTK_REAL(n == 0), CCTK_REAL(n == 1), CCTK_REAL(n == 2)}});
        field.d[0].ptr[ijk5] = f.dx;
        field.lap.ptr[ijk5] = row.lapf;
        field.diss.ptr[ijk5] = f.diss;
        for (int m = 0; m < 3; ++m)
          ddivbeta[m] += row.ddivf[m];
      }
      for (int m = 0; m < 3; ++m)
        fields.ddivbeta[m].ptr[ijk5] = ddivbeta[m];
      break;
    }

    case of_firsts:
      for (int n = 0; n < 5; ++n) {
        const FirstField &field = fields.firsts[n];
        const FirstDerivs f = first_derivs(field.gf, i, j, k);
        for (int m = 0; m < 3; ++m)
          field.d[m].ptr[ijk5] = f.d[m];
        field.diss.ptr[ijk5] = f.diss;
      }
      break;

    case of_exAt: {
      const std::array<CCTK_REAL, 3> beta_at = at_point(fields.beta, ijk);
      for (int n = 0; n < 6; ++n) {
        const AdvectedField &field = fields.exAt[n];
        const FirstDerivs f = first_derivs(field.gf, i, j, k);
        const Contracted<FieldOf::exAt> row = contract<FieldOf::exAt>(
            {.beta = beta_at, .df = f.d, .dissf = f.diss});
        field.adv.ptr[ijk5] = row.advf;
      }
      break;
    }
    }
  }
};

// Fills the rows of one piece of a slab: two launches, each of one thread for
// every point and bundle. A launch has its bundles one above the other along
// z, and a thread finds its bundle and its plane in `p.k`; nothing else of
// `p` but `p.i` and `p.j` is read.
//
// `kernels` is taken by value, and so are the six lengths below: the two
// kernels capture copies of locals, as `loop_box_device` does of its own
// arguments (`loop_device.hxx`).
inline void store_rows(const GridDescBaseDevice &grid, const RowKernels kernels,
                       const vect<int, dim> &piece_min,
                       const vect<int, dim> &piece_max) {
  const int kmin = piece_min[2];
  const int nplanes = piece_max[2] - piece_min[2];
  const int imin = piece_min[0], imax = piece_max[0];
  const int jmin = piece_min[1], jmax = piece_max[1];

  const vect<int, dim> stack1_min{imin - packed_reach, jmin - packed_reach, 0};
  const vect<int, dim> stack1_max{imax + packed_reach, jmax + packed_reach,
                                  RowKernels::num_bundles1 * nplanes};
  grid.loop_box_device<0, 0, 0, 1, 1, packed_threads>(
      stack1_min, stack1_max, stack1_min, stack1_max,
      [=] ARITH_DEVICE(const PointDesc &p) ARITH_INLINE {
        const int bundle = p.k / nplanes;
        const int k = kmin + (p.k - bundle * nplanes);
        const bool xin = p.i >= imin && p.i < imax;
        const bool yin = p.j >= jmin && p.j < jmax;
        kernels.first_pass(bundle, p.i, p.j, k, xin, yin);
      });

  const vect<int, dim> stack2_min{imin, jmin, 0};
  const vect<int, dim> stack2_max{imax, jmax,
                                  RowKernels::num_bundles2 * nplanes};
  grid.loop_box_device<0, 0, 0, 1, 1, packed_threads>(
      stack2_min, stack2_max, stack2_min, stack2_max,
      [=] ARITH_DEVICE(const PointDesc &p) ARITH_INLINE {
        const int bundle = p.k / nplanes;
        const int k = kmin + (p.k - bundle * nplanes);
        kernels.second_pass(bundle, p.i, p.j, k);
      });
}

////////////////////////////////////////////////////////////////////////////////
// The path

// The RHS of one box on the packed path. `Z4cowGPU_RHS` chooses the path on
// the host and hands over its profiler, whose phases this starts as the
// stored path does: `derivs` for the row kernels and `rhs` for the RHS kernel.
//
// As `rhs_live` this is a named function template that declares the Cactus
// arguments and parameters itself, because the headers pasted into it find
// what they use by name. `Profiler` is the `PhaseProfiler` of `rhs.cxx`.
template <typename Profiler>
void rhs_packed(CCTK_ARGUMENTS, Profiler &profiler) {
  DECLARE_CCTK_ARGUMENTS_Z4cowGPU_RHS;
  DECLARE_CCTK_PARAMETERS;

  // Grid spacing, layout, grid functions, parameters and loop
#include "rhs_setup.hxx"

  vect<int, dim> bnd_min, bnd_max;
  grid.boundary_box<0, 0, 0>(grid.nghostzones, bnd_min, bnd_max);
  vect<int, dim> box_min, box_max;
  grid.box_int<0, 0, 0>(grid.nghostzones, box_min, box_max);
  if (any(box_max <= box_min))
    return;

  profiler.start(Profiler::temporaries);

  // The pieces: the slabs of the box, cut in x
  const vect<int, dim> box_shape = box_max - box_min;
  const Slab slab = slab_for(box_shape[0], box_shape[1], box_shape[2]);
  const vect<int, dim> piece_shape{piece_length(box_shape[0], max_piece_points),
                                   piece_length(box_shape[1], slab.ny),
                                   piece_length(box_shape[2], slab.nz)};

  // One scratch array for the rows of a piece, which every piece of the box
  // uses in its turn
  const vect<int, dim> scratch_shape{
      row_pitch * num_rows, piece_shape[1] + 2 * packed_reach, piece_shape[2]};
  const GF3D5vector<CCTK_REAL> scratch(
      GF3D5layout({0, 0, 0}, scratch_shape, scratch_shape), 1);
  const PackedRows rows(scratch);

  // Each field with the rows that hold what is stored of it
  const PackedFields fields{
      .scalars = {{{gf_W, rows.tl_dW, rows.tl_ddW, rows.tl_dissW},
                   {gf_alpha, rows.tl_dalpha, rows.tl_ddalpha,
                    rows.tl_dissalpha}}},
      .gamt = {{{gf_gamt[0], rows.tl_dgamt[0], rows.tl_lapgamt[0],
                 rows.tl_dissgamt[0]},
                {gf_gamt[1], rows.tl_dgamt[1], rows.tl_lapgamt[1],
                 rows.tl_dissgamt[1]},
                {gf_gamt[2], rows.tl_dgamt[2], rows.tl_lapgamt[2],
                 rows.tl_dissgamt[2]},
                {gf_gamt[3], rows.tl_dgamt[3], rows.tl_lapgamt[3],
                 rows.tl_dissgamt[3]},
                {gf_gamt[4], rows.tl_dgamt[4], rows.tl_lapgamt[4],
                 rows.tl_dissgamt[4]},
                {gf_gamt[5], rows.tl_dgamt[5], rows.tl_lapgamt[5],
                 rows.tl_dissgamt[5]}}},
      .beta = {{{gf_beta[0], rows.tl_dbeta[0], rows.tl_lapbeta[0],
                 rows.tl_dissbeta[0]},
                {gf_beta[1], rows.tl_dbeta[1], rows.tl_lapbeta[1],
                 rows.tl_dissbeta[1]},
                {gf_beta[2], rows.tl_dbeta[2], rows.tl_lapbeta[2],
                 rows.tl_dissbeta[2]}}},
      .ddivbeta = rows.tl_ddivbeta,
      .firsts = {{{gf_exKh, rows.tl_dexKh, rows.tl_dissexKh},
                  {gf_trGt[0], rows.tl_dtrGt[0], rows.tl_disstrGt[0]},
                  {gf_trGt[1], rows.tl_dtrGt[1], rows.tl_disstrGt[1]},
                  {gf_trGt[2], rows.tl_dtrGt[2], rows.tl_disstrGt[2]},
                  {gf_Theta, rows.tl_dTheta, rows.tl_dissTheta}}},
      .exAt = {{{gf_exAt[0], rows.tl_advexAt[0]},
                {gf_exAt[1], rows.tl_advexAt[1]},
                {gf_exAt[2], rows.tl_advexAt[2]},
                {gf_exAt[3], rows.tl_advexAt[3]},
                {gf_exAt[4], rows.tl_advexAt[4]},
                {gf_exAt[5], rows.tl_advexAt[5]}}}};

  // The rows under the names the RHS kernel finds them by
  const auto &tl_dW = rows.tl_dW;
  const auto &tl_ddW = rows.tl_ddW;
  const auto &tl_dissW = rows.tl_dissW;
  const auto &tl_dalpha = rows.tl_dalpha;
  const auto &tl_ddalpha = rows.tl_ddalpha;
  const auto &tl_dissalpha = rows.tl_dissalpha;
  const auto &tl_dgamt = rows.tl_dgamt;
  const auto &tl_lapgamt = rows.tl_lapgamt;
  const auto &tl_dissgamt = rows.tl_dissgamt;
  const auto &tl_dbeta = rows.tl_dbeta;
  const auto &tl_lapbeta = rows.tl_lapbeta;
  const auto &tl_ddivbeta = rows.tl_ddivbeta;
  const auto &tl_dissbeta = rows.tl_dissbeta;
  const auto &tl_dexKh = rows.tl_dexKh;
  const auto &tl_dissexKh = rows.tl_dissexKh;
  const auto &tl_dtrGt = rows.tl_dtrGt;
  const auto &tl_disstrGt = rows.tl_disstrGt;
  const auto &tl_dTheta = rows.tl_dTheta;
  const auto &tl_dissTheta = rows.tl_dissTheta;
  const auto &tl_advexAt = rows.tl_advexAt;

  for (int j0 = box_min[1]; j0 < box_max[1]; j0 += piece_shape[1])
    for (int k0 = box_min[2]; k0 < box_max[2]; k0 += piece_shape[2])
      for (int i0 = box_min[0]; i0 < box_max[0]; i0 += piece_shape[0]) {
        const vect<int, dim> piece_min{i0, j0, k0};
        const vect<int, dim> piece_max{
            std::min(i0 + piece_shape[0], box_max[0]),
            std::min(j0 + piece_shape[1], box_max[1]),
            std::min(k0 + piece_shape[2], box_max[2])};
        const RowLayout layout5(piece_min, piece_max, scratch_shape);

        profiler.start(Profiler::derivs);

        store_rows(grid, RowKernels{layout2, layout5, invDxyz, epsdiss, fields},
                   piece_min, piece_max);

        profiler.start(Profiler::rhs);

#include "../wolfram/Z4cowGPU_set_rhs_packed.hxx"
      }

  // The scratch array is released where this function ends. As on the stored
  // path, the release is charged to `temporaries` and not to the RHS kernel.
  profiler.start(Profiler::temporaries);
}

} // namespace Z4cowGPU

#endif // #ifndef Z4COWGPU_RHS_PACKED_HXX

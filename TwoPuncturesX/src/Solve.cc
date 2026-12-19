/* TwoPuncturesX:  File  "TwoPuncturesX.c"*/

#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <ctype.h>
#include <cctk.h>
#include <cctk_Arguments.h>
#include <cctk_Parameters.h>
// #include <loopcontrol.h>
/* Before TP_utilities.h, whose macros have short names (Pi, TINY, SWAP,
   norm1 and others) that the headers of AMReX must not meet */
#include "Placement.hh"
#include "Solution.hh"
#include "SolutionFile.hh"
#include "SolveInputs.hh"
#include "TP_utilities.h"
#include "TwoPunctures.h"
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace TwoPuncturesX {

/* The solution of this process. There is one from the first call of
   TwoPuncturesX_Solve to TwoPuncturesX_Release at terminate, and none before
   or after. */
static std::optional<Solution> the_solution;

const Solution &solution() {
  if (!the_solution)
    CCTK_ERROR("There is no solution of the puncture equation: "
               "TwoPuncturesX_Solve has not run in this process.");
  return *the_solution;
}

static void set_initial_guess(const cGH *cctkGH, const Frame &frame,
                              const SolverBinary &binary, int n1, int n2,
                              int n3, derivs v) {
  DECLARE_CCTK_PARAMETERS;

  int nvar = 1;

  CCTK_REAL *s_x, *s_y, *s_z;
  CCTK_REAL al, A, Am1, be, B, phi, R, r, X;
  CCTK_INT ivar, i, j, k, i3D, indx;
  derivs U;
  FILE *debug_file;

  if (solve_momentum_constraint)
    nvar = 4;

  s_x = (CCTK_REAL*)calloc(n1 * n2 * n3, sizeof(CCTK_REAL));
  s_y = (CCTK_REAL*)calloc(n1 * n2 * n3, sizeof(CCTK_REAL));
  s_z = (CCTK_REAL*)calloc(n1 * n2 * n3, sizeof(CCTK_REAL));
  allocate_derivs(&U, nvar);
  for (ivar = 0; ivar < nvar; ivar++)
    for (i = 0; i < n1; i++)
      for (j = 0; j < n2; j++)
        for (k = 0; k < n3; k++) {
          i3D = Index(ivar, i, j, k, 1, n1, n2, n3);

          al = Pih * (2 * i + 1) / n1;
          A = -cos(al);
          be = Pih * (2 * j + 1) / n2;
          B = -cos(be);
          phi = 2. * Pi * k / n3;

          /* Calculation of (X,R)*/
          AB_To_XR(nvar, A, B, &X, &R, U);
          /* Calculation of (x,r)*/
          C_To_c(binary, nvar, X, R, &(s_x[i3D]), &r, U);
          /* Calculation of (y,z)*/
          rx3_To_xyz(nvar, s_x[i3D], r, phi, &(s_y[i3D]), &(s_z[i3D]), U);
          /* The thorn that gives the guess is handed the point in grid
             coordinates */
          const Point<Grid> g =
              to_grid(frame, Point<Solver>{{s_x[i3D], s_y[i3D], s_z[i3D]}});
          s_x[i3D] = g.x[0];
          s_y[i3D] = g.x[1];
          s_z[i3D] = g.x[2];
        }
  Set_Initial_Guess_for_u(cctkGH, n1 * n2 * n3, v.d0, s_x, s_y, s_z);
  for (ivar = 0; ivar < nvar; ivar++)
    for (i = 0; i < n1; i++)
      for (j = 0; j < n2; j++)
        for (k = 0; k < n3; k++) {
          indx = Index(ivar, i, j, k, 1, n1, n2, n3);
          v.d0[indx] /= (-cos(Pih * (2 * i + 1) / n1) - 1.0);
        }
  Derivatives_AB3(nvar, n1, n2, n3, v);
  if (do_initial_debug_output && CCTK_MyProc(cctkGH) == 0) {
    debug_file = fopen("initial.dat", "w");
    assert(debug_file);
    for (ivar = 0; ivar < nvar; ivar++)
      for (i = 0; i < n1; i++)
        for (j = 0; j < n2; j++) {
          al = Pih * (2 * i + 1) / n1;
          A = -cos(al);
          Am1 = A - 1.0;
          be = Pih * (2 * j + 1) / n2;
          B = -cos(be);
          phi = 0.0;
          indx = Index(ivar, i, j, 0, 1, n1, n2, n3);
          U.d0[0] = Am1 * v.d0[indx];                    /* U*/
          U.d1[0] = v.d0[indx] + Am1 * v.d1[indx];       /* U_A*/
          U.d2[0] = Am1 * v.d2[indx];                    /* U_B*/
          U.d3[0] = Am1 * v.d3[indx];                    /* U_3*/
          U.d11[0] = 2 * v.d1[indx] + Am1 * v.d11[indx]; /* U_AA*/
          U.d12[0] = v.d2[indx] + Am1 * v.d12[indx];     /* U_AB*/
          U.d13[0] = v.d3[indx] + Am1 * v.d13[indx];     /* U_AB*/
          U.d22[0] = Am1 * v.d22[indx];                  /* U_BB*/
          U.d23[0] = Am1 * v.d23[indx];                  /* U_B3*/
          U.d33[0] = Am1 * v.d33[indx];                  /* U_33*/
          /* Calculation of (X,R)*/
          AB_To_XR(nvar, A, B, &X, &R, U);
          /* Calculation of (x,r)*/
          C_To_c(binary, nvar, X, R, &(s_x[indx]), &r, U);
          /* Calculation of (y,z)*/
          rx3_To_xyz(nvar, s_x[i3D], r, phi, &(s_y[indx]), &(s_z[indx]), U);
          fprintf(debug_file,
                  "%.16g %.16g %.16g %.16g %.16g %.16g %.16g %.16g %.16g %.16g "
                  "%.16g %.16g %.16g %.16g %.16g %.16g %.16g %.16g %.16g\n",
                  (double)s_x[indx], (double)s_y[indx], (double)A, (double)B,
                  (double)U.d0[0], (double)(-cos(Pih * (2 * i + 1) / n1) - 1.0),
                  (double)U.d1[0], (double)U.d2[0], (double)U.d3[0],
                  (double)U.d11[0], (double)U.d22[0], (double)U.d33[0],
                  (double)v.d0[indx], (double)v.d1[indx], (double)v.d2[indx],
                  (double)v.d3[indx], (double)v.d11[indx], (double)v.d22[indx],
                  (double)v.d33[indx]);
        }
    fprintf(debug_file, "\n\n");
    for (i = n2 - 10; i < n2; i++) {
      CCTK_REAL d;
      indx = Index(0, 0, i, 0, 1, n1, n2, n3);
      d = PunctIntPolAtArbitPosition(binary, 0, nvar, n1, n2, n3, v, s_x[indx],
                                     0.0, 0.0);
      fprintf(debug_file, "%.16g %.16g\n", (double)s_x[indx], (double)d);
    }
    fprintf(debug_file, "\n\n");
    for (i = n2 - 10; i < n2 - 1; i++) {
      CCTK_REAL d;
      int ip = Index(0, 0, i + 1, 0, 1, n1, n2, n3);
      indx = Index(0, 0, i, 0, 1, n1, n2, n3);
      for (j = -10; j < 10; j++) {
        d = PunctIntPolAtArbitPosition(
            binary, 0, nvar, n1, n2, n3, v,
            s_x[indx] + (s_x[ip] - s_x[indx]) * j / 10, 0.0, 0.0);
        fprintf(debug_file, "%.16g %.16g\n",
                (double)(s_x[indx] + (s_x[ip] - s_x[indx]) * j / 10),
                (double)d);
      }
    }
    fprintf(debug_file, "\n\n");
    for (i = 0; i < n1; i++)
      for (j = 0; j < n2; j++) {
        X = 2 * (2.0 * i / n1 - 1.0);
        R = 2 * (1.0 * j / n2);
        if (X * X + R * R > 1.0) {
          C_To_c(binary, nvar, X, R, &(s_x[indx]), &r, U);
          rx3_To_xyz(nvar, s_x[i3D], r, phi, &(s_y[indx]), &(s_z[indx]), U);
          *U.d0 = s_x[indx] * s_x[indx];
          *U.d1 = 2 * s_x[indx];
          *U.d2 = 0.0;
          *U.d3 = 0.0;
          *U.d11 = 2.0;
          *U.d22 = 0.0;
          *U.d33 = *U.d12 = *U.d23 = *U.d13 = 0.0;
          C_To_c(binary, nvar, X, R, &(s_x[indx]), &r, U);
          fprintf(debug_file,
                  "%.16g %.16g %.16g %.16g %.16g %.16g %.16g %.16g %.16g %.16g "
                  "%.16g\n",
                  (double)s_x[indx], (double)r, (double)X, (double)R,
                  (double)U.d0[0], (double)U.d1[0], (double)U.d2[0],
                  (double)U.d3[0], (double)U.d11[0], (double)U.d22[0],
                  (double)U.d33[0]);
        }
      }
    fclose(debug_file);
  }
  free(s_z);
  free(s_y);
  free(s_x);
  free_derivs(&U, nvar);
  /*exit(0);*/
}

/* -------------------------------------------------------------------*/
/* The inputs of the parameter file. The only code that reads them from the
   parameters; the 18 numbers of the binary come through read_binary. */
SolveInputs read_inputs() {
  DECLARE_CCTK_PARAMETERS;

  SolveInputs inputs;
  inputs.n1 = npoints_A;
  inputs.n2 = npoints_B;
  inputs.n3 = npoints_phi;
  inputs.binary = read_binary();
  if (give_bare_mass)
    inputs.masses = GivenBareMasses{par_m_plus, par_m_minus};
  else
    inputs.masses = TargetAdmMasses{par_m_plus, par_m_minus, target_M_plus,
                                    target_M_minus, adm_tol};
  inputs.Newton_tol = Newton_tol;
  inputs.Newton_maxit = Newton_maxit;
  return inputs;
}

/* The bare masses the solve starts with: those given, or the two guesses
   the search starts from */
static BareMasses first_masses(const GivenBareMasses &given) {
  return {given.mp, given.mm};
}
static BareMasses first_masses(const TargetAdmMasses &target) {
  return {target.mp_guess, target.mm_guess};
}

/* Sets par_m_plus and par_m_minus to the bare masses, at 17 digits, which
   give the same numbers back. The solver does not read them: they are set
   for the record of the parameters that a checkpoint keeps. */
static void set_bare_mass_parameters(const BareMasses &m) {
  char valbuf[100];

  sprintf(valbuf, "%.17g", (double)m.mp);
  CCTK_ParameterSet("par_m_plus", "TwoPuncturesX", valbuf);

  sprintf(valbuf, "%.17g", (double)m.mm);
  CCTK_ParameterSet("par_m_minus", "TwoPuncturesX", valbuf);
}

/* -------------------------------------------------------------------*/
/* The solution for the inputs. The equations take the bare masses from m,
   as they take the binary from the placement. */
static SolveResult solve(const cGH *cctkGH, const SolveInputs &inputs) {
  DECLARE_CCTK_PARAMETERS;

  BareMasses m = std::visit(
      [](const auto &masses) { return first_masses(masses); }, inputs.masses);

  int const nvar = 1, n1 = inputs.n1, n2 = inputs.n2, n3 = inputs.n3;

  int const ntotal = n1 * n2 * n3 * nvar;
#if 0
  int percent10 = 0;
#endif
  CCTK_REAL *F = NULL;
  derivs u, v, cf_v;
  CCTK_REAL mp_adm, mm_adm, E;
  CCTK_REAL admMass;

  CCTK_REAL up, um;

  /* Where the punctures are. The solve hands it down as an argument;
     make_solution places the binary again for the solution. */
  const Placement pl = place(inputs.binary);

  F = dvector(0, ntotal - 1);
  allocate_derivs(&u, ntotal);
  allocate_derivs(&v, ntotal);
  allocate_derivs(&cf_v, ntotal);

  if (use_sources) {
    CCTK_INFO("Solving puncture equation for BH-NS/NS-NS system");
  } else {
    CCTK_INFO("Solving puncture equation for BH-BH system");
  }
  CCTK_VINFO("b = %g", pl.solver.b);

  /* initialise to 0 */
  for (int j = 0; j < ntotal; j++) {
    cf_v.d0[j] = 0.0;
    cf_v.d1[j] = 0.0;
    cf_v.d2[j] = 0.0;
    cf_v.d3[j] = 0.0;
    cf_v.d11[j] = 0.0;
    cf_v.d12[j] = 0.0;
    cf_v.d13[j] = 0.0;
    cf_v.d22[j] = 0.0;
    cf_v.d23[j] = 0.0;
    cf_v.d33[j] = 0.0;
    v.d0[j] = 0.0;
    v.d1[j] = 0.0;
    v.d2[j] = 0.0;
    v.d3[j] = 0.0;
    v.d11[j] = 0.0;
    v.d12[j] = 0.0;
    v.d13[j] = 0.0;
    v.d22[j] = 0.0;
    v.d23[j] = 0.0;
    v.d33[j] = 0.0;
  }
  /* call for external initial guess */
  if (use_external_initial_guess) {
    set_initial_guess(cctkGH, pl.frame, pl.solver, n1, n2, n3, v);
  }

  /* If bare masses are not given, iteratively solve for them given the
     target ADM masses target_M_plus and target_M_minus and with initial
     guesses given by par_m_plus and par_m_minus. */
  if (const TargetAdmMasses *const target =
          std::get_if<TargetAdmMasses>(&inputs.masses)) {
    CCTK_REAL tmp, mp_adm_err, mm_adm_err;

    CCTK_REAL M_p = target->M_plus;
    CCTK_REAL M_m = target->M_minus;

    CCTK_VINFO("Attempting to find bare masses.");
    CCTK_VINFO("Target ADM masses: M_p=%g and M_m=%g", (double)M_p,
               (double)M_m);
    CCTK_VINFO("ADM mass tolerance: %g", (double)target->adm_tol);

    /* Loop until both ADM masses are within adm_tol of their target */
    do {
      CCTK_VINFO("Bare masses: mp=%.15g, mm=%.15g", (double)m.mp, (double)m.mm);
      Newton(cctkGH, pl, m, nvar, n1, n2, n3, v, inputs.Newton_tol, 1);

      F_of_v(cctkGH, pl, m, nvar, n1, n2, n3, v, F, u);

      up = PunctIntPolAtArbitPosition(pl.solver, 0, nvar, n1, n2, n3, v,
                                      pl.solver.b, 0., 0.);
      um = PunctIntPolAtArbitPosition(pl.solver, 0, nvar, n1, n2, n3, v,
                                      -pl.solver.b, 0., 0.);

      /* Calculate the ADM masses from the current bare mass guess */
      mp_adm = (1 + up) * m.mp + m.mp * m.mm / (4. * pl.solver.b);
      mm_adm = (1 + um) * m.mm + m.mp * m.mm / (4. * pl.solver.b);

      /* Check how far the current ADM masses are from the target */
      mp_adm_err = fabs(M_p - mp_adm);
      mm_adm_err = fabs(M_m - mm_adm);
      CCTK_VINFO("ADM mass error: M_p_err=%.15g, M_m_err=%.15g",
                 (double)mp_adm_err, (double)mm_adm_err);

      /* Invert the ADM mass equation and update the bare mass guess so that
         it gives the correct target ADM masses */
      tmp = -4 * pl.solver.b * (1 + um + up + um * up) +
            sqrt(16 * pl.solver.b * M_m * (1 + um) * (1 + up) +
                 pow(-M_m + M_p + 4 * pl.solver.b * (1 + um) * (1 + up), 2));
      m.mp = (tmp + M_p - M_m) / (2. * (1 + up));
      m.mm = (tmp - M_p + M_m) / (2. * (1 + um));

      /* Set the par_m_plus and par_m_minus parameters */
      set_bare_mass_parameters(m);

    } while ((mp_adm_err > target->adm_tol) || (mm_adm_err > target->adm_tol));

    CCTK_VINFO("Found bare masses.");
  }

  Newton(cctkGH, pl, m, nvar, n1, n2, n3, v, inputs.Newton_tol,
         inputs.Newton_maxit);

  F_of_v(cctkGH, pl, m, nvar, n1, n2, n3, v, F, u);

  SpecCoef(n1, n2, n3, 0, v.d0, cf_v.d0);

  CCTK_VINFO("The two puncture masses are mp=%.17g and mm=%.17g", (double)m.mp,
             (double)m.mm);

  up = PunctIntPolAtArbitPosition(pl.solver, 0, nvar, n1, n2, n3, v,
                                  pl.solver.b, 0., 0.);
  um = PunctIntPolAtArbitPosition(pl.solver, 0, nvar, n1, n2, n3, v,
                                  -pl.solver.b, 0., 0.);

  /* Calculate the ADM masses from the current bare mass guess */
  mp_adm = (1 + up) * m.mp + m.mp * m.mm / (4. * pl.solver.b);
  mm_adm = (1 + um) * m.mm + m.mp * m.mm / (4. * pl.solver.b);

  CCTK_VINFO("Puncture 1 ADM mass is %g", (double)mp_adm);
  CCTK_VINFO("Puncture 2 ADM mass is %g", (double)mm_adm);

  /* print out ADM mass, eq.: \Delta M_ADM=2*r*u=4*b*V for A=1,B=0,phi=0 */
  admMass = (m.mp + m.mm -
             4 * pl.solver.b *
                 PunctEvalAtArbitPosition(v.d0, 0, 1, 0, 0, nvar, n1, n2, n3));
  CCTK_VINFO("The total ADM mass is %g", (double)admMass);
  E = admMass;

  SolveResult result;
  result.coeffs.assign(cf_v.d0, cf_v.d0 + ntotal);
  result.mp = m.mp;
  result.mm = m.mm;
  result.mp_adm = mp_adm;
  result.mm_adm = mm_adm;
  result.E = E;

  /* The work arrays are needed for the solve alone */
  free_dvector(F, 0, ntotal - 1);
  free_derivs(&u, ntotal);
  free_derivs(&v, ntotal);
  free_derivs(&cf_v, ntotal);

  return result;
}

/* -------------------------------------------------------------------*/
/* The solution the fill and the metadata step read, from the inputs and
   what the solve gave for them */
static Solution make_solution(const SolveInputs &inputs,
                              const SolveResult &result) {
  Solution s;
  s.placement = place(inputs.binary);
  /* The one write of the coefficients: a copy from the host to the device */
  s.coeffs.resize(result.coeffs.size());
  amrex::Gpu::copy(amrex::Gpu::hostToDevice, result.coeffs.begin(),
                   result.coeffs.end(), s.coeffs.begin());
  s.n1 = inputs.n1;
  s.n2 = inputs.n2;
  s.n3 = inputs.n3;
  s.mp = result.mp;
  s.mm = result.mm;
  s.mp_adm = result.mp_adm;
  s.mm_adm = result.mm_adm;
  s.E = result.E;
  return s;
}

/* -------------------------------------------------------------------*/
/* What the solve gives for the inputs, from the solver or from the solution
   file. With no file named the run solves. A file that is there is read and
   the run does not solve; it is used only when it was solved for these
   inputs, and otherwise the run stops. When the file is not there the run
   solves and process 0 writes it. Every process reads or solves for
   itself. */
static SolveResult read_or_solve(const cGH *cctkGH, const SolveInputs &inputs) {
  DECLARE_CCTK_PARAMETERS;

  const std::string name = solution_file;
  if (name.empty())
    return solve(cctkGH, inputs);

  if (solution_file_exists(name)) {
    StoredSolution stored = read_solution_file(name);
    const std::vector<std::string> differing =
        differing_inputs(stored.inputs, inputs);
    if (!differing.empty()) {
      std::string lines;
      for (const std::string &line : differing)
        lines += line + "\n";
      CCTK_VERROR("%s was solved for other inputs:\n%sName another file in "
                  "TwoPuncturesX::solution_file, or remove this one to solve "
                  "again.",
                  name.c_str(), lines.c_str());
    }
    CCTK_VINFO("Read the solution from %s", name.c_str());
    return std::move(stored.result);
  }

  CCTK_VINFO("No file %s: solving the puncture equation", name.c_str());
  /* Made before the solve, so that a directory that cannot be written stops
     the run now and not after the solve */
  std::optional<PendingSolutionFile> pending;
  if (CCTK_MyProc(cctkGH) == 0)
    pending.emplace(name);
  SolveResult result = solve(cctkGH, inputs);
  if (pending) {
    pending->write(inputs, result);
    CCTK_VINFO("Wrote the solution to %s", name.c_str());
  }
  return result;
}

/* -------------------------------------------------------------------*/
extern "C"
void TwoPuncturesX_Solve(CCTK_ARGUMENTS);
void TwoPuncturesX_Solve(CCTK_ARGUMENTS) {
  DECLARE_CCTK_ARGUMENTS_TwoPuncturesX_Solve;

  /* Read or solve only when called for the first time */
  if (the_solution)
    return;

  const SolveInputs inputs = read_inputs();
  const SolveResult result = read_or_solve(cctkGH, inputs);
  the_solution.emplace(make_solution(inputs, result));
}

/* -------------------------------------------------------------------*/
/* On a GPU build the coefficients are freed into AMReX's arena, which the
   driver destroys at shutdown, so the solution is released at terminate. In
   a recovered run there is none to release. */
extern "C"
void TwoPuncturesX_Release(CCTK_ARGUMENTS);
void TwoPuncturesX_Release(CCTK_ARGUMENTS) {
  DECLARE_CCTK_ARGUMENTS_TwoPuncturesX_Release;

  the_solution.reset();
}

}

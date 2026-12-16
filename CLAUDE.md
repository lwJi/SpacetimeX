# SpacetimeX

SpacetimeX is a collection of Cactus thorns that prepare initial data for, evolve and analyze the spacetime metric. They are built on CarpetX.

## Project Structure & Module Organization

This repository is organized as Cactus thorns: a top-level directory with an `interface.ccl` is a thorn, with its other `.ccl` files beside it and its implementation under `src/`. A thorn's tests are in its `test/`, a `.par` parameter file plus checked-in reference output.

## Build & Test

```bash
./agent_scripts/build.sh
./agent_scripts/test.sh
```

They build and test the configuration `spacetimex` in the Cactus tree `$CACTUSX`, from the thorn list `$ETKGUIDE/../ThornList/spacetimex.th`. An incremental build takes ~30 s and the testsuite ~40 s, but a from-clean build takes ~7 min — give `build.sh` a 10-minute timeout. The CI matrix is in `.github/workflows/ci.yml`; it builds from `scripts/spacetimex.th`, and it compiles for CUDA and ROCm, which the local build does not.

The testsuite compares to a tolerance, so it passes a change that moves the last digits. A change that is not meant to change the numbers is checked for that: copy `$CACTUSX/TEST/spacetimex/<Thorn>/` after a run without the change, run again with it, and every `.tsv` must be identical. Two runs of the same code give identical `.tsv` files.

## Design rules

Before changing Z4cowGPU, WeylScalo, ADMconstraints or TwoPuncturesX, read `agent_docs/design-rules.md`, the rules these thorns are converging on. Before changing Z4cowGPU, WeylScalo or ADMconstraints, read `agent_docs/design-rules-generated-kernels.md` as well. The rules are for these thorns only; the other thorns are not arranged to them and are not a pattern for these.

In Z4cowGPU, WeylScalo and ADMconstraints a header under `wolfram/` that says `Produced with Generato` is generated from the `.wl` script of the same name beside it. Change the script and run `Generato <name>.wl` in that `wolfram/` directory; never edit the header. Generating from an unchanged script gives the header that is checked in.

## Performance

The testsuite runs on the host and says nothing about speed on a device. A change to what a kernel computes, how it is launched or where its data is stored is timed on a device before anything is built on it: one run with the change and one of its parent commit, in one queue, with one parameter file. A change that has not been timed is reported as not timed, and a plan for such a change has the timing among its checks.

Before optimising Z4cowGPU, WeylScalo or ADMconstraints, read `agent_docs/tried-directions.md`, the directions that were timed and did not work, and the runs that bounded a direction before it was taken. A plan to make a kernel faster says what it predicts, as a ratio, before the timing is made. When the timing shows that the direction did not work, the task ends with an entry for the file, whether the code is kept or not: draft it as the file's rules say, and show it for approval before it is committed. A direction that worked gets no entry, whatever it was predicted at.

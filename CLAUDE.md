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

Before changing Z4cowGPU, WeylScalo or ADMconstraints, read `agent_docs/design-rules.md`, the rules these three thorns are converging on. The rules are for these thorns only; the other thorns are not arranged to them and are not a pattern for these three.

In these three thorns a header under `wolfram/` that says `Produced with Generato` is generated from the `.wl` script of the same name beside it. Change the script and run `Generato <name>.wl` in that `wolfram/` directory; never edit the header. Generating from an unchanged script gives the header that is checked in.

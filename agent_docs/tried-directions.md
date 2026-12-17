# Tried directions

This is a guide for a plan to make a kernel of Z4cowGPU, WeylScalo or ADMconstraints faster on a device. It has the directions that were timed and did not work, and the runs that bounded a direction before it was taken, so that the same mistake is not made twice. Read it before optimising one of these thorns.

What gets an entry:

- A direction that was timed on a device and did not work. That is one of two facts: its code was dropped because of the timing, or its code is kept for a reason other than its timing.
- A run that was made to bound a direction before it is taken, with "Run" where the others have "Tried". It names the directions it bounds, and those were not tried.
- Nothing else. A direction that worked gets no entry, above its prediction or below it: what it measured is in its pull request. A measurement that bounds no direction is not an entry.
- A direction that worked on a prediction that was wrong gets one line under "The reasoning that failed", and only when that way of predicting will be used again.

What an entry holds:

- What was tried and at which commit, the ratio predicted and the ratio measured, the verdict or what the run bounds, what that does not cover, and where the code and the evidence are.
- A size is a ratio. The seconds belong to one binary, one queue and one parameter file, and are in the evidence.
- A verdict holds for what was measured at the commit the entry names, and is not a statement about the code as it is now. A direction is taken again only with a measurement its entry does not have.
- An entry has 250 words at most below its heading. What does not fit is in the evidence the entry names, and is checked to be there before it is cut from here.
- Code that is not merged is kept by a tag `tried/<name>`, so the commits an entry names stay reachable when the branch is deleted.

How it stays a guide:

- The entries are grouped by what was changed, not by date.
- An entry is rewritten when a later measurement changes its verdict or its bounds, and two entries that say the same become one. What an entry said before is in the history of this file.
- A pull request that takes away what a verdict rests on revises that entry.
- The file has 3,500 words at most. A change that takes it over that makes room in the same change.

Every measurement below is of one set-up: a binary black hole at order 8 with 9 levels, subcycling and RK4, on 4 GPUs of Vista with one MPI process each. At the time of the entries the stored path is `calc_derivs_live = no` and the live path is `calc_derivs_live = yes`. The runs of order 2 and of half boxes each change one thing of that set-up, and name it. No entry covers orders 2, 4 or 6, a host build or ROCm unless it says so, and each measurement is of one job unless its entry says otherwise. The evidence is under `.tasks/archive/tried-directions/`, which is not part of this repository, and the paths of the entries start there.

## Derivatives taken inside the RHS kernel

### 22 arrays stored in place of 132, and the live path (2026-12-07, `5a9881e2`, UtilForge `800d092`)

- Tried: the stored path kept only `d_y` and `d_z` of the 11 fields that have second derivatives. The RHS kernel took the other 110 derivatives as line stencils.
- Predicted, from a fit of the cost per byte moved and per stencil read: `Z4cowGPU_RHS` at 0.71.
- Measured: 1.71 of `dev` (`7987e885`). The RHS kernel took 2.6 times as long, and lost four times what storing gave back.
- The live path, measured before it (2026-12-06, `27980670`): with every derivative a stencil inside the one kernel, `Z4cowGPU_RHS` took 1.56 times as long as on the stored path, and 2.3 times as long as on that of a day later.
- Verdict: the line derivatives inside the RHS kernel cost far more than the arrays they replaced. At order 8 the arrays and the kernels that fill them cost less than the same stencils inside the kernel.
- Not covered: the live path at order 4, the default, where its kernel reads a third of the points. A split that stores more and takes fewer derivatives in the kernel.
- Code: the tags `tried/z4cowgpu-stored-22-arrays-slabs` and, in UtilForge, `tried/finitediffx-stored-fields`.
- Evidence: `z4cowgpu-rhs-temporaries/ticket.md` (prediction), `z4cowgpu-rhs-slab-launch/ticket.md` (measurement), `z4cowgpu-mixed-deriv-stencils/ticket.md` (the live path, whose log is not kept).

### The RHS kernel launched once per slab in y (2026-12-08, `107c8b91`)

- Tried: on top of the entry above, the RHS kernel was launched once per slab of so many rows in y, in place of once per box. Nothing a point computes changed.
- Predicted, from the same fit, on the idea that the kernel reached more memory at one time than a device cache was thought to hold: the RHS kernel at 0.33 to 0.5 of itself launched once per box, enough to bring `Z4cowGPU_RHS` below that of `dev`.
- Measured: the RHS kernel at 0.90 to 0.93 of that, at 64, 32 and 16 rows, least at 32. Over a full run `Z4cowGPU_RHS` was at 1.58 of `dev`.
- Verdict: the memory the kernel reaches was not the main cause of the slowdown of the entry above.
- Not covered: widths outside 16 to 64 rows, slabs in z, other box shapes and other devices.
- Code: the same tag, with the launcher and the parameter of its width.
- Evidence: the commit message of `b2a0dc8b`, which sets the width to 32 rows, and `z4cowgpu-audit/run-on-gpu-hpc/slab-scan.md`.

## The derivative kernels of the stored path

### Their stencils: order 2 in place of order 8 (2026-12-13, `808274d3`, UtilForge `e62dabd`)

- Run: the stored path with `deriv_order = 2` and `diss_order = 3`, in place of 8 and 5. Per point the 33 derivative kernels then have 0.44 of their instructions, 0.27 of their loads and the same 132 stores.
- Predicted, if the time follows the instructions: the derivative kernels at 0.45 to 0.55 and the dissipation at about 0.86. If one limit of memory traffic holds every phase, as their equal rates of bytes moved at order 8 had been read: both at 1.0. The RHS kernel at 1.0 either way, as the control.
- Measured: 0.875, 0.857 to 0.861, and 0.995 to 0.996.
- Bounds: a change that only makes the stencils of the derivative kernels cheaper leaves them at 0.875 or above. Writing the divisions by the stencil denominators as factors is such a change, and was not tried.
- Not covered: what the derivative kernels pay for besides their stencils, their launches and their stores, about two thirds of their time at order 8 if every family of arrays has the price of the one whose stores were measured. One box under Nsight Compute had 0.74 where the timers of the run have 0.875. The derivative kernels since SpacetimeX#83, which take the dissipation as well: the 22 dissipation kernels of this run are gone from the stored path.
- Evidence: `z4cowgpu-audit-v3/run-on-gpu-hpc/order-and-box-scan.md`, "Order 2"; for the box, `z4cowgpu-audit-v4/ncu/job5-result.txt`.

### Their launches: boxes of half the size (2026-12-13, `808274d3`, UtilForge `e62dabd`)

- Run: the same binary at order 8 with every `CarpetX::max_grid_sizes_*` halved: 7.3 to 7.9 times the box calls on the same points, each launching 33 derivative kernels, 22 dissipation kernels and one RHS kernel.
- Predicted, if a launch costs nothing: the derivative kernels at 1.00 to 1.07, the dissipation at 1.00 to 1.15 and the RHS kernel at 1.00 to 1.05. If a launch has the price a fit to the run above gave it: about 1.7, about 2.4, and 1.02 to 1.07.
- Measured: 1.53, 1.91 and 1.14, which is 135, 82 and 37 µs per extra box call.
- Verdict: a launch costs 2.2 to 4.1 µs. With the boxes of the set-up that is 4.5% to 8.4% of the time of the derivative kernels and 8.5% to 15.9% of the dissipation.
- Bounds: merging the 33 derivative kernels into 3 leaves them at 0.92 or above by the launches alone. What merged kernels give besides, by loads they share and by fewer passes over the grid functions, was not measured, and the merge was not tried.
- Since: SpacetimeX#83 took the 22 launches of the dissipation away: the derivative kernels store it. A box call launches 34 kernels, and the dissipation's share above is of kernels that are gone.
- Not covered: what the 37 µs of the RHS kernel is, which decides between the two ends of the range. A half-grid run without the profiler's waits. Other box sizes.
- Evidence: `z4cowgpu-audit-v3/run-on-gpu-hpc/order-and-box-scan.md`, "Half grid".

### Their stores: `ddgamt`, `dexAt` and `ddbeta` stored contracted (2026-12-13, `94f53721`, UtilForge `752b7f4`)

- Run: on the stored path of `dev`, passes that repeat the derivative kernels of `gamt` and of `exAt`, and passes that store their derivatives contracted: 24 stores for 54 with six loads of `gamt` more, and 6 for 18 with three loads of `beta` more. One pass stores a plain sum, 24 for 54, no load more.
- Predicted, if the four fifths of the time of the derivative kernels that their stencils and launches do not explain goes with their stores: 0.55 to 0.75 and 0.45 to 0.70 of the repeats. If not: 0.97 to 1.05.
- Measured: 1.016 and 1.153. The plain sum: 0.924.
- Verdict: the time of the derivative kernels does not go with what they store. The change was not built.
- Bounds: storing a contraction that loads another field at the point leaves the derivative kernels at 1.0 or above. A change that only stores fewer arrays and loads nothing for it is bounded by the plain sum: at its price the 132 stores together are 0.14 of the derivative kernels. That price was measured on one family only.
- Not covered: `beta`. The RHS kernel with 110 loads for 164, which no build has had: the entry of its loads has it near 0.83 on 107 distinct arrays in one profiled box, which by arithmetic and not by a timing puts the change at about 0.95 of `Z4cowGPU_RHS`.
- Code: the tags `tried/z4cowgpu-stored-contractions-probe`, in both repositories.
- Evidence: `z4cowgpu-stored-contractions/run-on-gpu-hpc/probe-prediction.txt`, `probe-timers.txt` and `compiler-read/probe-kernels.txt`.

## The stored RHS kernel

The entries of its loads and of its registers are of launches measured alone by Nsight Compute in one box of 241 x 129 x 129 points, with the caches flushed and the clocks at base. They are not timings of a full run: the one time a box was set against a run, for order 2, the box had 0.74 and the run 0.875.

### Its statements: `DDalpha` and `exAtUU` restated (2026-12-13, `f1943282` and `a2766340`)

- Tried: three restatements of `wl/Z4c_rhs.wl`, each built on the one before it and timed against it: the bracket of `dtexAt` and its trace as tensors (`07665fd0`), `DDalpha` with `Gt` and three terms in `dlnW` (`f1943282`), and `exAt` with one index raised as a tensor (`a2766340`).
- Predicted, from the multiplications counted in the header and priced at the rate of this kernel's three earlier timings: `Z4cowGPU_RHS::rhs` at 0.80 to 0.88, then 0.94 to 0.98, then 0.94 to 0.98.
- Measured: 0.840, 0.996 and 0.994. The first met its range, and the other two missed. The timers no step changed differed by up to 0.3% between two of these jobs.
- Verdict: from 2216 instructions down, the time of this kernel did not follow its instructions or its reloads from local memory. The last two steps together took out 192 instructions and every reload, and the time was at 0.990.
- Not covered: what the time of the kernel is made of at that point; no step changed its 164 loads and 22 stores. Either of the last two steps without the one before it.
- Kept: `f1943282`, as the simpler statement and not as a faster one (SpacetimeX#73). `a2766340`, which is not shown to be faster (SpacetimeX#74).
- Evidence: under `z4cowgpu-rhs-dtexat-restated/`, the files `step-*-prediction.txt`, `step-*-timers.txt` and `phase4-timers.txt` of `run-on-gpu-hpc/`, and `compiler-read/`.

### Its loads: one kernel launched on fewer distinct arrays (2026-12-14, `00a12b42`)

- Run: the RHS kernel of `dev` (`6deff88f`) launched five times in a box call, the same kernel each time, with the host pointing its 164 input arrays at 155, 107, 54 or 24 distinct arrays, and at all 164 in the last.
- Predicted, with the wait for a load, 74% of a warp's cycles between two instructions in a profile, proportional to the distinct arrays and the other 26% fixed: 0.96, 0.74, 0.50 and 0.37 of the real launch.
- Measured: 0.974, 0.833, 0.633 and 0.464.
- Verdict: the time of the RHS kernel follows the arrays it loads, by less than in proportion.
- Bounds: a change that only has the RHS kernel load fewer arrays. Loading 107 for 164, about what storing `ddgamt`, `dexAt` and `ddbeta` contracted gives, puts it near 0.83. Leaving out the 10 stress-energy loads in vacuum puts it near 0.97. No such change puts it below about 0.46. None was tried, and what a change does to the kernels that fill the arrays is not in these numbers.
- Not covered: other boxes and levels. What the 0.46 is made of.
- Code: the tag `tried/z4cowgpu-rhs-alias-probe`.
- Evidence: `z4cowgpu-audit-v4/ncu/job3-prediction.txt` and `job3-result.txt`.

### Its `dt` arrays: the dissipation added at each store (2026-12-16, `d492422c`, UtilForge `ef05596`)

- Tried: the derivative kernels of `W`, `gamt`, `alpha` and `beta` stored each field's dissipation in its `dt` array, and the RHS kernel added to it where it stores, `dt += ...`, as for the other 11 fields since `afa866a6`. The stored path then launched no dissipation kernel.
- Predicted, with each load the RHS kernel gains priced from the entry of its loads or from its bytes: `derivs` + `rhs` + `diss` at 0.87 to 0.94 of `dev` (`598663db`).
- Measured: 0.997, and 1.034 of `afa866a6`, which had 0.964. The RHS kernel took 1.187 of its time for 11 loads more; for its first 11 it had taken 1.053.
- Verdict: the header loads an input where it is first used, so a `dt` array was loaded just before its store, and the compiler, which cannot tell the `dt` arrays apart, left it there. 7 of the 11 loads stood alone between two stores. With the 22 loaded together before the first store (`8bdc1d35`) the RHS kernel was at 0.845 of this one and the sum at 0.923 of `dev`.
- Bounds: a load of the RHS kernel that stands alone between two stores cost about 2.3% of the kernel, and one in a batch about 0.25%.
- Not covered: why, since no profile was taken. The derivative kernels, at 1.135 and 1.136 of `dev`'s.
- Code: both commits are in SpacetimeX#83.
- Evidence: under `z4cowgpu-dissipation-kernel-perf/`, `run-on-gpu-hpc/step-2-timers.txt`, `probe-2b-prediction.txt` and `probe-2b-timers.txt`, and `compiler-read/step-2-d492422c/sass_ord_3_rhs_stored.txt`.

### Its registers: the kernel split by output group (2026-12-14, `64179da0`)

- Run: thirteen launches more of the generated RHS kernel of `dev` (`6deff88f`), each with some of its eight output groups stored and the others dropped: one group each, four unions, and all eight as the control.
- Predicted, since parts with fewer than the kernel's 254 registers run more warps and load again what they share: the parts of a split summing to 1.25 to 1.55 of the real launch for two, 1.7 to 2.1 for three, 1.9 to 2.4 for four and 2.1 to 2.8 for eight.
- Measured: 1.232, 1.618, 1.724 and 1.963, each below its range and above 1. The parts of `exAt` and of `Theta` keep 250 to 254 registers, `exKh` has 160 and `trGt` 196; only `W`, `gamt`, `alpha` and `beta` have 104 or fewer.
- Bounds: a split of the stored RHS kernel by output group, each part loading what it needs from the stored arrays, is not faster than the one kernel.
- Not covered: a split that hands values from one kernel to the next in arrays, or of one group by component; the one kernel with a cap on its registers. Why the one kernel takes longer for an array than its parts do.
- Code: the tag `tried/z4cowgpu-rhs-split-probe`.
- Evidence: `z4cowgpu-audit-v4/ncu/job4-prediction.txt`, `job4-result.txt` and `job4-part-loads.txt`.

## The reasoning that failed

The entries of the 22 arrays and of the slabs came from one way of reasoning. A new direction is more likely to repeat the reasoning than the code, so it is recorded too.

- **Reads and bytes were counted in the source and priced from other kernels.** The prices were fitted to kernels that move memory and take a few stencils: the derivative kernels, the dissipation and the linear combination of the integrator. For the kernel that stores `d_y` and `d_z` the fit was within 30%. For the RHS kernel it was low by a factor of 2.8, and a stencil read inside that kernel cost about 13 times the fitted price.
- **The excess was then explained by the memory the kernel reaches.** This was arithmetic on planes and cache sizes, with no cache size measured. It predicted a factor of 2 to 3, and the slabs took 10% off.
- **What decided the outcome had been listed as not known.** The ticket of the 22 arrays has "whether a kernel with the derivatives inside it is fast" under what is not known, and the one kernel of that kind that had been measured, the live path, was the slower path. The arrangement was built and shown correct on the host before a device had timed it.
- **A run that needed no code was passed over.** A smaller driver tile on the existing binary would have tested the reach before the slab launch was written. The slab launch was built first.

- **Instructions were counted in the device code and priced the same way.** This is from 2026-12-13. The derivative kernels ran about four times the instructions per second of the RHS kernel, which was read as the RHS kernel being held back and the small kernels being bound by their instructions. At order 2 their instructions fell to 0.44 and their time to 0.875. The run after it was priced from a fit to that one result, with as many unknowns as numbers, and missed in all three phases.
- **A rate measured on one kernel was taken as the most any kernel moves.** This is from 2026-12-14. Every phase of `Z4cowGPU_RHS` had been read as near one of two ceilings, of array traffic or of instructions issued. A profile of one box under Nsight Compute had the derivative and dissipation kernels not at a ceiling of instructions, with a cache as their busiest level and not device memory. Two readings were then made from that profile: that its 254 registers hold the rate of the RHS kernel down, and that the rate of a kernel that only stores is the most a kernel moves. The split by output group was priced on the second, and had parts with 254 registers that moved their arrays faster than either. The profile is written up in `z4cowgpu-audit-v4/ncu/tried-directions-entry-profile.md`.

For the RHS kernel a prediction from counted reads and bytes has been wrong by a factor of 2 to 3, twice, and by more than 3 a third time, when a load was priced without where it stands. For the derivative kernels a prediction from counted instructions took half of their time off, and the run took an eighth. Such a prediction is a hypothesis: it is tested by the cheapest run that can tell it from its alternative, before code is designed on it. The two runs of 2026-12-13 were of that kind, and were made before any code.

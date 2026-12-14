# Tried directions

These are directions that were taken to make a kernel of Z4cowGPU, WeylScalo or ADMconstraints faster on a device and did not give what was predicted, and runs that bound a direction before it is taken. Read them before optimising one of these thorns.

- An entry is an event: what was tried, at which commit, what was predicted and what was measured. It does not describe the code as it is now.
- A size is a ratio. The seconds belong to one binary, one queue and one parameter file, and are in the evidence the entry names.
- A verdict holds for what was measured. What it does not cover is listed with it, and a direction is taken again only with a measurement its entry does not have.
- A direction that misses its prediction gets an entry, whether its code is kept or not. A later measurement extends an entry and does not remove it.
- Code that is not merged is kept by a tag `tried/<name>`, so the commits an entry names stay reachable when the branch is deleted.
- A run that changes no code and bounds a direction gets an entry too, with "Run" where the others have "Tried". It names the directions it bounds, and those were not tried.

Every measurement below is of one set-up: a binary black hole at order 8 with 9 levels, subcycling and RK4, on 4 GPUs of Vista with one MPI process each. At the time of the entries the stored path is `calc_derivs_live = no` and the live path is `calc_derivs_live = yes`. The two runs of 2026-12-13 each change one thing of that set-up, and name it. The evidence is under `.tasks/`, which is not part of this repository.

## Every derivative inside the RHS kernel: the live path at order 8 (2026-12-06, `27980670`)

- What it was: one kernel took every first and second derivative as a stencil where it used it, with no derivative arrays. The stored path of the same commit filled 132 derivative arrays with 33 kernels, and its RHS kernel read them.
- Predicted: nothing. This is the measured state of the two paths, and the first sign of what the next two entries found.
- Measured: `Z4cowGPU_RHS` of the live path took 1.56 times as long as that of the stored path. It took 2.3 times as long as that of the stored path a day later (the run `dev-pr60`), when a mixed second derivative had become a first derivative of a stored first derivative.
- Verdict: at order 8 the arrays and the kernels that fill them cost less than the same stencils inside the RHS kernel.
- Not covered: orders 2, 4 and 6, and host builds. No run has the live path at order 4, the default order, where its kernel reads a third of the points.
- Evidence: `.tasks/z4cowgpu-mixed-deriv-stencils/ticket.md`, "Why it matters". The log of the live run is no longer kept.

## Storing 22 arrays in place of 132 (2026-12-07, `5a9881e2`, UtilForge `800d092`)

- Tried: the stored path kept only `d_y` and `d_z` of the 11 fields that have second derivatives, filled by one kernel. The RHS kernel took the other 110 derivatives as line stencils, on the grid functions and on the 22 arrays.
- Predicted, from a fit of the cost per byte moved and per stencil read: `Z4cowGPU_RHS` taking 29% less time.
- Measured: `Z4cowGPU_RHS` taking 71% more time than on `dev` (`7987e885`). Storing took a quarter of the time it had taken. The RHS kernel took 2.6 times as long, and lost four times what storing gave back.
- Verdict: the line derivatives inside the RHS kernel cost far more than the arrays they replaced.
- Not covered: orders 2, 4 and 6, host builds, and a split that stores more and takes fewer derivatives in the kernel.
- Kept: nothing on `dev`. The code is under the tag `tried/z4cowgpu-stored-22-arrays-slabs`, and what it needs of UtilForge is under the tag `tried/finitediffx-stored-fields` there.
- Evidence: the prediction is in `.tasks/z4cowgpu-rhs-temporaries/ticket.md`, "An estimate, from a fit and not from a measurement". The measurement is in `.tasks/z4cowgpu-rhs-slab-launch/ticket.md`, "What is wrong", from the runs `dev-pr60-profile` and `dev-temp-profile` under `.tasks/z4cowgpu-audit/run-on-gpu-hpc/`.

## Launching the RHS kernel once per slab in y (2026-12-08, `107c8b91`)

- Tried: on top of the entry above, the RHS kernel was launched once per slab of so many rows in y, in place of once per box. Nothing a point computes changed.
- Idea: the kernel reached 9 planes of 22 fields at one time, more than a device cache was thought to hold, and a narrow slab shrinks that.
- Predicted, from the same fit: the RHS kernel 2 to 3 times faster, enough to bring `Z4cowGPU_RHS` below that of `dev`.
- Measured: the RHS kernel taking 7 to 10% less time at 64, 32 and 16 rows, least at 32 and more again at 16. Over a full run `Z4cowGPU_RHS` took 58% more time than on `dev`.
- Verdict: the memory the kernel reaches was not the main cause of the slowdown of the entry above.
- Not covered: widths outside 16 to 64 rows, slabs in z, other box shapes and other devices. There was one job per width.
- Kept: nothing on `dev`. The launcher and the parameter of its width, with 32 rows as the default (`b2a0dc8b`), are under the same tag.
- Evidence: the commit message of `b2a0dc8b`, and `.tasks/z4cowgpu-audit/run-on-gpu-hpc/slab-scan.md`.

## The stencils of the derivative kernels: order 2 in place of order 8 (2026-12-13, `808274d3`, UtilForge `e62dabd`)

- Run: the stored path with `deriv_order = 2` and `diss_order = 3`, in place of 8 and 5, on the binary of `dev`. Per point the 33 derivative kernels then have 0.44 of their instructions and 0.27 of their loads, none of their 132 reciprocals, and the same 132 stores. The 22 dissipation kernels have 0.86 of their instructions and 0.70 of their loads.
- Idea: at order 8 the derivative kernels, the RHS kernel and the dissipation moved the bytes of their arrays at one rate. That was read either as one limit of memory traffic, or as chance, with the time of the small kernels following their instructions.
- Predicted, if the time follows the instructions: the derivative kernels at 0.45 to 0.55 and the dissipation at about 0.86. If there is one limit: both at 1.0. The RHS kernel at 1.0 either way, as the control.
- Measured: the derivative kernels at 0.875, the dissipation at 0.857 to 0.861 and the RHS kernel at 0.995 to 0.996, over five reports.
- Verdict: neither reading holds for the derivative kernels. What the order changes, which is the width of every stencil, every reciprocal and more than half of the instructions, is an eighth of their time at order 8.
- Bounds: a change that only makes the stencils of the derivative kernels cheaper leaves them at 0.875 or above. Writing the divisions by the stencil denominators as factors is such a change, and was not tried.
- Not covered: orders 4 and 6. What the other seven eighths are. The RHS kernel, which the run did not change. The first kernel of each pair of `calc_derivs2nd` covers fewer points at order 2, and that is inside the 0.875. There was one job.
- Kept: nothing, there is no code.
- Evidence: `.tasks/z4cowgpu-audit-v3/run-on-gpu-hpc/order-and-box-scan.md`, "Order 2". The prediction was stated before the job was submitted, and is recorded there.

## The launches of the derivative and dissipation kernels: boxes of half the size (2026-12-13, `808274d3`, UtilForge `e62dabd`)

- Run: the same binary at order 8 with every `CarpetX::max_grid_sizes_*` halved. A process then has 7.3 to 7.9 times the box calls on the same points, and each box call launches 33 derivative kernels, 22 dissipation kernels and one RHS kernel.
- Idea: the run above left most of the time of the derivative kernels unexplained, and 55 launches per box call was one candidate for it.
- Predicted, if a launch costs nothing: the derivative kernels at 1.00 to 1.07, the dissipation at 1.00 to 1.15 and the RHS kernel at 1.00 to 1.05. Predicted, if a launch has the price a fit to the run above gave it: about 1.7, about 2.4, and 1.02 to 1.07.
- Measured: 1.53, 1.91 and 1.14. Per extra box call that is 135 µs, 82 µs and 37 µs, the same to 1% in four reports.
- Verdict: a launch costs between 2.2 and 4.1 µs. With the boxes of the set-up the launches are 4.5% to 8.4% of the time of the derivative kernels and 8.5% to 15.9% of that of the dissipation.
- Bounds: merging the 33 derivative kernels into 3 leaves them at 0.92 or above by the launches alone. What merged kernels give besides, by loads they share and by fewer passes over the grid functions, was not measured, and the merge was not tried.
- Not covered: what the 37 µs per box call of the RHS kernel is, which decides between the two ends of the range. The profiler waits for the device after each phase of each box, and no half-grid run was made without it. Other box sizes. There was one job.
- Kept: nothing, there is no code.
- Evidence: `.tasks/z4cowgpu-audit-v3/run-on-gpu-hpc/order-and-box-scan.md`, "Half grid".

## `DDalpha` and `exAtUU` restated in the stored RHS kernel, after the trace of `dtexAt` (2026-12-13, `f1943282` and `a2766340`)

- Tried: three restatements of `wl/Z4c_rhs.wl`, each built on the one before it and timed against it. `07665fd0` states the bracket of `dtexAt` and its trace as tensors. `f1943282` states `DDalpha` with `Gt` and three terms in `dlnW`, and `dgam`, `GamDDD` and `Gam` go. `a2766340` makes `exAt` with one index raised a tensor, read by `exAtUU` and by the quadratic term of `dtexAt`.
- Predicted, from the multiplications counted in the header and priced at the rate of this kernel's three earlier timings: `Z4cowGPU_RHS::rhs` at 0.80 to 0.88, then 0.94 to 0.98, then 0.94 to 0.98, each of the step before it.
- Measured: 0.840, 0.996 and 0.994. The first met its range, and the other two missed. The device code had 0.798, 0.957 and 0.955 of the instructions of the step before it, and reloaded 14, 15 and 0 values per point from local memory, for 47 before the first.
- Verdict: from 2216 instructions down, the time of this kernel did not follow its instructions or its reloads. The last two steps together took out 192 instructions and every reload, and the time was at 0.990. The three earlier timings, from 5120 to 2776 instructions, had shown no floor, and the rate fitted to them held for the first step and not after it.
- Not covered: what the time of the kernel is made of at that point. Its 164 loads and 22 stores are the same in all four builds, and no step changed them. Whether the time of the first step went with its instructions or with its reloads. Either of the last two steps without the one before it. The live RHS kernel and the constraint kernel beyond one pair of guard jobs at order 8. Orders 2, 4 and 6, host builds and ROCm. There was one job per build; repeats of one executable have differed by 0.2%, and the timers no step changed differed by up to 0.3% between two of these jobs.
- Kept: `f1943282`, as the simpler statement and not as a faster one: it takes three tensors out of the kernel and the selections by position out of the constraint script (SpacetimeX#73). `a2766340`, which is not shown to be faster: the stored kernel has fewer instructions and no reloads, and the statement is the same for any `gamt` (SpacetimeX#74). With all three, one pair of guard jobs has the live RHS kernel at 0.997 of the parent's and the constraint kernel at 0.999, for a limit of 1.02; the timers no step changed are within 0.2% in that pair, so neither is shown to be faster.
- Evidence: under `.tasks/z4cowgpu-rhs-dtexat-restated/`, the files `run-on-gpu-hpc/step-A-prediction.txt`, `step-B-prediction.txt` and `step-C-prediction.txt`, each written before its job was submitted, the three `step-*-timers.txt` beside them, `run-on-gpu-hpc/phase4-timers.txt` for the guard jobs, and `compiler-read/step-A-kernels.txt`, `step-B-kernels.txt` and `step-C-kernels.txt`.

## The arrays the stored RHS kernel loads: one kernel launched on fewer distinct arrays (2026-12-14, `00a12b42`)

- Run: the stored path of `dev` at `6deff88f` with its RHS kernel launched five times in a box call. It is one kernel, with the same instructions, the same 254 registers and the same 22 stores in every launch; before each launch the host points some of its 164 input arrays at fewer distinct arrays. One launch has the 10 stress-energy arrays as one array (155 distinct), one has `ddgamt`, `ddbeta` and `dexAt` with one array a component (107), one has every field component with only its `d_x` array (54), one has all derivatives as one array and the stress-energy as one (24), and the last is the real one (164). Each launch was measured alone by Nsight Compute on one process, in the first box call after recovery, a box of 241 x 129 x 129 points. This is not a timing of a full run.
- Idea: a profile of the real kernel had it waiting on loads: 8 warps an SM, no warp eligible in 87% of cycles, 74% of a warp's cycles between two instructions spent waiting for a load, and device memory at 62% of its peak rate. If the wait goes with the arrays loaded, storing fewer arrays pays in this kernel whatever it does to the instructions.
- Predicted, as the time over that of the real launch, with the wait proportional to the distinct arrays and the other 26% fixed: 0.96 (0.94 to 0.98) at 155 arrays, 0.74 (0.70 to 0.82) at 107, 0.50 (0.45 to 0.62) at 54 and 0.37 (0.30 to 0.48) at 24.
- Measured: 0.974, 0.833, 0.633 and 0.464. The executed instructions and the registers were equal in all five launches, and the real launch and a dissipation launch were at 1.02 and 1.00 of their durations in the profile of `dev`.
- Verdict: the time of the RHS kernel follows the arrays it loads, by less than in proportion. Near 164 arrays one array less is 0.29% of the kernel's time, where proportion would be 0.61%; the share grows to 0.56% between 54 and 24 arrays. With 24 arrays loaded for 164 the kernel still takes 0.46.
- Bounds: a change that only has the RHS kernel load fewer arrays. Loading 107 for 164, which is about what storing `ddgamt`, `dexAt` and `ddbeta` contracted gives, puts the kernel near 0.83. Leaving out the 10 stress-energy loads in vacuum puts it near 0.97. No such change puts it below about 0.46. None of these was tried, and what a change does to the kernels that fill the arrays is not in these numbers.
- Not covered: the timers of a full run; the profiler runs a kernel alone, with the caches flushed and the clocks at base. Other boxes and levels, and orders 2, 4 and 6. What the 0.46 is made of: the 22 stores, the 24 loads, and 1,990 instructions a thread on 8 warps an SM were not separated, and no run has the kernel with fewer registers. There was one job.
- Kept: nothing on `dev`. The code is under the tag `tried/z4cowgpu-rhs-alias-probe`.
- Evidence: `.tasks/z4cowgpu-audit-v4/ncu/job3-prediction.txt`, written before the job was submitted, and `job3-result.txt` beside it. The profile of `dev` is `job2-kernels.txt` there.

## The registers of the stored RHS kernel: the kernel split by output group (2026-12-14, `64179da0`)

- Run: the stored path of `dev` at `6deff88f` with thirteen launches more before its RHS kernel in a box call. Each is the generated kernel with some of its eight output groups stored and the others dropped, so that it loads and computes only what those groups need: all eight as the control, one group each, and four unions of groups. A split of the kernel is a sum of such parts. Each launch was measured alone by Nsight Compute on one process, in the first box call after recovery, a box of 241 x 129 x 129 points. This is not a timing of a full run.
- Idea: the kernel has 254 registers, which leaves 8 warps an SM, and its warps wait for loads. Parts with fewer registers run more warps. Against that, a part loads again what it shares with the others: two parts move 1.41 times the arrays of the one kernel, eight parts 2.66 times.
- Predicted, as the sum of the parts over the real launch: 1.25 to 1.55 for two parts, 1.7 to 2.1 for three, 1.9 to 2.4 for four and 2.1 to 2.8 for eight. The prediction took 2.76 to 2.96 Tbyte/s, the rate of a kernel that only stores, as the most a kernel moves.
- Measured: 1.232, 1.618, 1.724 and 1.963, each below its range and each above 1. The control was at 1.001. The parts of `exAt`, `Theta` and of `exKh` with `exAt` and `Theta` have 250 to 254 registers, `exKh` has 160, `trGt` 196; only `W`, `gamt`, `alpha` and `beta` have 104 or fewer. Nine of the twelve parts moved their arrays faster than a kernel that only stores did in either launch, up to 3.68 Tbyte/s, and `Theta` moved 3.48 with 254 registers and 8 warps.
- Verdict: no split of this kernel by output group is faster than the one kernel. The groups that hold the curvature stay at the register limit, and the parts load too much twice. The rate the prediction took as the most a kernel moves was not that: a part moves an array in 0.66 to 0.74 of the time the one kernel takes for it when it has 105 arrays or fewer, with 254 registers or with 26, and in 0.75 to 0.88 with 111 to 151 arrays.
- Bounds: a split of the stored RHS kernel into kernels that each load from the stored arrays what they need, by output group. It was not tried.
- Not covered: the timers of a full run; the profiler runs a kernel alone, with the caches flushed and the clocks at base. A split that hands values from one kernel to the next in arrays, a split of one group by component, and the one kernel with a cap on its registers. Why the one kernel takes longer for an array than its parts do: the loads of the one kernel are spread over its whole length and its warps are sampled waiting over its whole length, and no run has changed that. Other boxes and levels, and orders 2, 4 and 6. There was one job.
- Kept: nothing on `dev`. The code is under the tag `tried/z4cowgpu-rhs-split-probe`.
- Evidence: `.tasks/z4cowgpu-audit-v4/ncu/job4-prediction.txt`, written before the job was submitted, `job4-result.txt` and `job4-part-loads.txt` beside it.

## The reasoning that failed

The entries of the 22 arrays and of the slabs came from one way of reasoning. A new direction is more likely to repeat the reasoning than the code, so it is recorded too.

- **Reads and bytes were counted in the source and priced from other kernels.** The prices were fitted to kernels that move memory and take a few stencils: the derivative kernels, the dissipation and the linear combination of the integrator. For the kernel that stores `d_y` and `d_z` the fit was within 30%. For the RHS kernel it was low by a factor of 2.8, and a stencil read inside that kernel cost about 13 times the fitted price.
- **The excess was then explained by the memory the kernel reaches.** This was arithmetic on planes and cache sizes, with no cache size measured. It predicted a factor of 2 to 3, and the slabs took 10% off.
- **What decided the outcome had been listed as not known.** The ticket of the 22 arrays has "whether a kernel with the derivatives inside it is fast" under what is not known, and the one kernel of that kind that had been measured, the first entry, was the slower path. The arrangement was built and shown correct on the host before a device had timed it.
- **A run that needed no code was passed over.** A smaller driver tile on the existing binary would have tested the reach before the slab launch was written. The slab launch was built first.

- **Instructions were counted in the device code and priced the same way.** This is from 2026-12-13. The derivative kernels ran about four times the instructions per second of the RHS kernel, which was read as the RHS kernel being held back and the small kernels being bound by their instructions. At order 2 their instructions fell to 0.44 and their time to 0.875. The run after it was priced from a fit to that one result, with as many unknowns as numbers, and missed in all three phases.

For the RHS kernel a prediction from counted reads and bytes has been wrong by a factor of 2 to 3, twice. For the derivative kernels a prediction from counted instructions took half of their time off, and the run took an eighth. Such a prediction is a hypothesis: it is tested by the cheapest run that can tell it from its alternative, before code is designed on it. The two runs of 2026-12-13 were of that kind, and were made before any code.

## What was not measured

The verdicts above are by exclusion. None of the following was read, so none of it is a finding, and the list is not a list of what to try.

- How many threads the device runs of a live RHS kernel at one time, and what the stored kernel takes with more of them. The registers and the stack of the RHS kernels were on this list and have been read since, at `fdf900b1` on 2026-12-09: every one of them, stored and live, has 254 registers and no stack frame, and the stored kernel reloads 47 values per point from local memory (`.tasks/z4cowgpu-rhs-reloads-and-divisions/compiler-read/step2-fdf900b1/` and `phase6-kernels.txt` beside it). What that count does to the threads at one time was on this list too, and has been read since for the stored kernel, on `dev` at `6deff88f` on 2026-12-14: Nsight Compute has the registers leaving one block of 256 threads per SM, which is 8 warps where a kernel of 32 registers has 64, and no warp eligible to issue in 87% of cycles (`.tasks/z4cowgpu-audit-v4/ncu/job2-kernels.txt`, launch 33). No run has the kernel with fewer registers. That the kernel is slow in itself, however its memory is arranged, is the reading the slab scan left standing.
- The cache size of the device, and a hardware counter in a full run. Counters and the device's bandwidth were on this list and have been read since, on 2026-12-14 by Nsight Compute, for kernels run alone with the caches flushed and the clocks at base: every kernel of one box call of the stored path, and a kernel that only stores 10 values per point, `TmunuBaseX_ZeroTmunu`. That kernel moved 2.96 and 2.76 Tbyte/s in two launches, which the profiler has as 74% and 69% of the device's peak (`.tasks/z4cowgpu-audit-v4/ncu/q1-N4-pr75-ncu-store/details.txt`). The peak, 4.0 Tbyte/s by those shares, is the profiler's figure and was not measured.
- The live path at order 4, whose kernel reads about as many points as the RHS kernel of the 22 arrays.
- Where inside the RHS kernel the time goes, by statement or by array. The two runs of 2026-12-13 had it as their control and say nothing about it. The profile of 2026-12-14 has what the warps of the stored kernel wait for, a load in 74% of the cycles between two instructions, and the entry of that date has how its time follows the number of arrays it loads. Neither says which loads or which statements, and what is left with 24 arrays loaded, 0.46 of the time, was not separated into its stores, its loads and its instructions. The profile of the split of that date has samples by instruction for the stored kernel: its 164 loads are spread from instruction 77 to instruction 1888 of 2024, and its warps are sampled in every tenth of the kernel, 84% of the time without having issued (`.tasks/z4cowgpu-audit-v4/ncu/job4-result.txt`). The samples were not mapped to statements, and why an array costs this kernel about 1.4 times what it costs a kernel of half its size was not measured.
- What the derivative kernels pay for besides their stencils and their launches, about four fifths of their time at order 8. It has their 132 stores, and all that a kernel of order 2 still does. A price per value stored was fitted to the order-2 run and is not a measurement: the same fit prices a stencil load 2.4 times apart in the derivative kernels and in the dissipation. The profile of 2026-12-14 has counters for them: over the 33 launches the busiest level of memory is a cache, at 56% to 86% of its peak throughput, with device memory at 25% to 55% of its own; for the dissipation it is 82% to 83% and 45% (`job2-kernels.txt`). That is a reading of counters and not a test: no run has one of these kernels with fewer loads and the same instructions.

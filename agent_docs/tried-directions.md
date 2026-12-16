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

Every measurement below is of one set-up: a binary black hole at order 8 with 9 levels, subcycling and RK4, on 4 GPUs of Vista with one MPI process each. At the time of the entries the stored path is `calc_derivs_live = no` and the live path is `calc_derivs_live = yes`. The runs of order 2 and of half boxes each change one thing of that set-up, and name it. The evidence is under `.tasks/`, which is not part of this repository.

## Derivatives taken inside the RHS kernel

### Every derivative inside the RHS kernel: the live path at order 8 (2026-12-06, `27980670`)

- What it was: one kernel took every first and second derivative as a stencil where it used it, with no derivative arrays. The stored path of the same commit filled 132 derivative arrays with 33 kernels, and its RHS kernel read them.
- Predicted: nothing. This is the measured state of the two paths, and the first sign of what the next two entries found.
- Measured: `Z4cowGPU_RHS` of the live path took 1.56 times as long as that of the stored path. It took 2.3 times as long as that of the stored path a day later (the run `dev-pr60`), when a mixed second derivative had become a first derivative of a stored first derivative.
- Verdict: at order 8 the arrays and the kernels that fill them cost less than the same stencils inside the RHS kernel.
- Not covered: orders 2, 4 and 6, and host builds. No run has the live path at order 4, the default order, where its kernel reads a third of the points.
- Evidence: `.tasks/archive/tried-directions/z4cowgpu-mixed-deriv-stencils/ticket.md`, "Why it matters". The log of the live run is no longer kept.

### Storing 22 arrays in place of 132 (2026-12-07, `5a9881e2`, UtilForge `800d092`)

- Tried: the stored path kept only `d_y` and `d_z` of the 11 fields that have second derivatives, filled by one kernel. The RHS kernel took the other 110 derivatives as line stencils, on the grid functions and on the 22 arrays.
- Predicted, from a fit of the cost per byte moved and per stencil read: `Z4cowGPU_RHS` taking 29% less time.
- Measured: `Z4cowGPU_RHS` taking 71% more time than on `dev` (`7987e885`). Storing took a quarter of the time it had taken. The RHS kernel took 2.6 times as long, and lost four times what storing gave back.
- Verdict: the line derivatives inside the RHS kernel cost far more than the arrays they replaced.
- Not covered: orders 2, 4 and 6, host builds, and a split that stores more and takes fewer derivatives in the kernel.
- Kept: nothing on `dev`. The code is under the tag `tried/z4cowgpu-stored-22-arrays-slabs`, and what it needs of UtilForge is under the tag `tried/finitediffx-stored-fields` there.
- Evidence: the prediction is in `.tasks/archive/tried-directions/z4cowgpu-rhs-temporaries/ticket.md`, "An estimate, from a fit and not from a measurement". The measurement is in `.tasks/archive/tried-directions/z4cowgpu-rhs-slab-launch/ticket.md`, "What is wrong", from the runs `dev-pr60-profile` and `dev-temp-profile` under `.tasks/archive/tried-directions/z4cowgpu-audit/run-on-gpu-hpc/`.

### Launching the RHS kernel once per slab in y (2026-12-08, `107c8b91`)

- Tried: on top of the entry above, the RHS kernel was launched once per slab of so many rows in y, in place of once per box. Nothing a point computes changed.
- Idea: the kernel reached 9 planes of 22 fields at one time, more than a device cache was thought to hold, and a narrow slab shrinks that.
- Predicted, from the same fit: the RHS kernel 2 to 3 times faster, enough to bring `Z4cowGPU_RHS` below that of `dev`.
- Measured: the RHS kernel taking 7 to 10% less time at 64, 32 and 16 rows, least at 32 and more again at 16. Over a full run `Z4cowGPU_RHS` took 58% more time than on `dev`.
- Verdict: the memory the kernel reaches was not the main cause of the slowdown of the entry above.
- Not covered: widths outside 16 to 64 rows, slabs in z, other box shapes and other devices. There was one job per width.
- Kept: nothing on `dev`. The launcher and the parameter of its width, with 32 rows as the default (`b2a0dc8b`), are under the same tag.
- Evidence: the commit message of `b2a0dc8b`, and `.tasks/archive/tried-directions/z4cowgpu-audit/run-on-gpu-hpc/slab-scan.md`.

## The derivative kernels of the stored path

### The stencils of the derivative kernels: order 2 in place of order 8 (2026-12-13, `808274d3`, UtilForge `e62dabd`)

- Run: the stored path with `deriv_order = 2` and `diss_order = 3`, in place of 8 and 5, on the binary of `dev`. Per point the 33 derivative kernels then have 0.44 of their instructions and 0.27 of their loads, none of their 132 reciprocals, and the same 132 stores. The 22 dissipation kernels have 0.86 of their instructions and 0.70 of their loads.
- Idea: at order 8 the derivative kernels, the RHS kernel and the dissipation moved the bytes of their arrays at one rate. That was read either as one limit of memory traffic, or as chance, with the time of the small kernels following their instructions.
- Predicted, if the time follows the instructions: the derivative kernels at 0.45 to 0.55 and the dissipation at about 0.86. If there is one limit: both at 1.0. The RHS kernel at 1.0 either way, as the control.
- Measured: the derivative kernels at 0.875, the dissipation at 0.857 to 0.861 and the RHS kernel at 0.995 to 0.996, over five reports.
- Verdict: neither reading holds for the derivative kernels. What the order changes, which is the width of every stencil, every reciprocal and more than half of the instructions, is an eighth of their time at order 8.
- Profiled (2026-12-14, `6deff88f`): one box call of the stored path at each order, by Nsight Compute on one process, a box of 241 x 129 x 129 points; not a timing of a full run. Predicted for order 2: the derivative kernels wait on full queues of memory instructions, as a kernel that only stores does, at 0.80 to 0.95 of their durations at order 8. Measured: their warps wait for the data of a load in all 33 launches, 62% to 91% of the cycles between two instructions, and they are at 0.74 of order 8 in this box. At order 8 the path from the L2 cache to the SMs is at 95% to 97% of its peak in the first-derivative kernel and in the first kernel of a pair, and at 89% in the dissipation: a stencil load in y or z misses L1 and is served by L2, 13 times for each value that comes from device memory. At order 2 that path is at 43% to 56% and no path of the derivative kernels is above 67%. The box has 0.74 where the timers of the run have 0.875, and the other levels were not profiled.
- Bounds: a change that only makes the stencils of the derivative kernels cheaper leaves them at 0.875 or above. Writing the divisions by the stencil denominators as factors is such a change, and was not tried.
- Not covered: orders 4 and 6. What the other seven eighths are. The RHS kernel, which the run did not change. The first kernel of each pair of `calc_derivs2nd` covers fewer points at order 2, and that is inside the 0.875. There was one job.
- Kept: nothing, there is no code.
- Evidence: `.tasks/archive/tried-directions/z4cowgpu-audit-v3/run-on-gpu-hpc/order-and-box-scan.md`, "Order 2". The prediction was stated before the job was submitted, and is recorded there.

### The launches of the derivative and dissipation kernels: boxes of half the size (2026-12-13, `808274d3`, UtilForge `e62dabd`)

- Run: the same binary at order 8 with every `CarpetX::max_grid_sizes_*` halved. A process then has 7.3 to 7.9 times the box calls on the same points, and each box call launches 33 derivative kernels, 22 dissipation kernels and one RHS kernel.
- Idea: the run above left most of the time of the derivative kernels unexplained, and 55 launches per box call was one candidate for it.
- Predicted, if a launch costs nothing: the derivative kernels at 1.00 to 1.07, the dissipation at 1.00 to 1.15 and the RHS kernel at 1.00 to 1.05. Predicted, if a launch has the price a fit to the run above gave it: about 1.7, about 2.4, and 1.02 to 1.07.
- Measured: 1.53, 1.91 and 1.14. Per extra box call that is 135 µs, 82 µs and 37 µs, the same to 1% in four reports.
- Verdict: a launch costs between 2.2 and 4.1 µs. With the boxes of the set-up the launches are 4.5% to 8.4% of the time of the derivative kernels and 8.5% to 15.9% of that of the dissipation.
- Bounds: merging the 33 derivative kernels into 3 leaves them at 0.92 or above by the launches alone. What merged kernels give besides, by loads they share and by fewer passes over the grid functions, was not measured, and the merge was not tried.
- Not covered: what the 37 µs per box call of the RHS kernel is, which decides between the two ends of the range. The profiler waits for the device after each phase of each box, and no half-grid run was made without it. Other box sizes. There was one job.
- Kept: nothing, there is no code.
- Evidence: `.tasks/archive/tried-directions/z4cowgpu-audit-v3/run-on-gpu-hpc/order-and-box-scan.md`, "Half grid".

### The stores of the derivative kernels: three families stored contracted, probed on two (2026-12-13, `94f53721`, UtilForge `752b7f4`)

- Run: the stored path of `dev` at `6deff88f` with five passes more between its derivative kernels and its RHS kernel, each under a timer of its own. Two repeat what the phase has: the six kernel pairs of `gamt`, and the six kernels of `exAt`. One runs the pairs of `gamt` with the second kernel storing `d_x` and the plain sum of its six second derivatives, 24 stores per point where the repeat has 54. Two run the kernels the change would have shipped: the second kernel of `gamt` stores `d_x` and its second derivatives contracted with `invgamt`, 24 stores for 54 and six loads of `gamt` at the point more in each kernel, and the kernel of `exAt` stores its first derivatives contracted with `beta`, 6 stores for 18 and three loads of `beta` more. The passes write values that nothing reads, or the values that are there, and the RHS kernel is that of `dev`.
- Idea: 72 of the 132 derivative arrays, `ddgamt`, `dexAt` and `ddbeta`, are each read by one statement and only contracted, to 18 values. The derivative kernels would store 78 arrays for 132 and the RHS kernel load 110 values for 164. About four fifths of the time of the derivative kernels was explained by neither their stencils nor their launches, and their 132 stores were in that.
- Predicted, if that time goes with the stores: the contracting pass of `gamt` at 0.55 to 0.75 of its repeat and that of `exAt` at 0.45 to 0.70. If it does not: both at 0.97 to 1.05. The change was to be built if the two savings, with four tenths of that of `gamt` again for `beta`, put the derivative kernels at 0.90 or below.
- Measured: `gamt` storing the sum at 0.924 of its repeat, `gamt` contracting at 1.016, `exAt` contracting at 1.153. That puts the derivative kernels at 1.030. The derivative kernels, the RHS kernel and the dissipation of the job were at 0.994, 0.997 and 0.998 of a job of `dev` without the passes, and the waveform was identical in all 150 files.
- Verdict: the time of the derivative kernels does not go with what they store. 30 of the 54 stores of `gamt` are 0.076 of the time of its kernels. A contraction taken in the derivative kernel gives that back and more: the six loads of `gamt` and the contraction cost 1.2 times what the 30 stores saved, and for `exAt` the three loads of `beta` cost more than storing one value for three saved. The change was not built.
- Bounds: storing a contraction that needs another field at the point leaves the derivative kernels at 1.0 or above. A change that only stores fewer arrays, and loads nothing for it, is bounded by the sum: at its price the 132 stores together are 0.14 of the derivative kernels. That price is of one family and was not measured on another.
- Not covered: `beta`, whose kernel for three fields was not built; its four tenths are a count. The RHS kernel with 110 loads for 164, which no build has had, so what its time does with its loads is still not known. `invgamt` read from six arrays in place of computed from six loads. The contracting kernel of `exAt` came out above both ranges, and why was not looked for. The repeats store to arrays the phase wrote a moment before, and the other passes store their new value to arrays first written in that box. Orders 2, 4 and 6, and a job without the profiler. There was one job.
- Read since (2026-12-14): the entry of the arrays the RHS kernel loads has that kernel on 107 distinct arrays for 164, at 0.833 in a profile of one box. By arithmetic on the two entries, and not by a timing, the change is then 3.7 s more in the derivative kernels and 17 s less in the RHS kernel, about 0.95 of `Z4cowGPU_RHS`. The first figure is from the timers of a run and the second from one box under the profiler; the one time a box was set against a run, for order 2, the box had 0.74 and the run 0.875. No build has the change.
- Kept: the tags `tried/z4cowgpu-stored-contractions-probe` in SpacetimeX and in UtilForge, on the two commits above. UtilForge's has a form of `calc_derivs1st` and of `calc_derivs2nd` that hands the derivatives of a point to a function of the caller, with a test; `nvcc` and the ROCm compiler take it, and the contracting kernels have 36 and 47 registers and no load from local memory. Nothing was merged.
- Evidence: `.tasks/archive/tried-directions/z4cowgpu-stored-contractions/run-on-gpu-hpc/probe-prediction.txt`, written before the job, and `probe-timers.txt` beside it; `compiler-read/probe-kernels.txt`.

## The stored RHS kernel

### `DDalpha` and `exAtUU` restated in the stored RHS kernel, after the trace of `dtexAt` (2026-12-13, `f1943282` and `a2766340`)

- Tried: three restatements of `wl/Z4c_rhs.wl`, each built on the one before it and timed against it. `07665fd0` states the bracket of `dtexAt` and its trace as tensors. `f1943282` states `DDalpha` with `Gt` and three terms in `dlnW`, and `dgam`, `GamDDD` and `Gam` go. `a2766340` makes `exAt` with one index raised a tensor, read by `exAtUU` and by the quadratic term of `dtexAt`.
- Predicted, from the multiplications counted in the header and priced at the rate of this kernel's three earlier timings: `Z4cowGPU_RHS::rhs` at 0.80 to 0.88, then 0.94 to 0.98, then 0.94 to 0.98, each of the step before it.
- Measured: 0.840, 0.996 and 0.994. The first met its range, and the other two missed. The device code had 0.798, 0.957 and 0.955 of the instructions of the step before it, and reloaded 14, 15 and 0 values per point from local memory, for 47 before the first.
- Verdict: from 2216 instructions down, the time of this kernel did not follow its instructions or its reloads. The last two steps together took out 192 instructions and every reload, and the time was at 0.990. The three earlier timings, from 5120 to 2776 instructions, had shown no floor, and the rate fitted to them held for the first step and not after it.
- Not covered: what the time of the kernel is made of at that point. Its 164 loads and 22 stores are the same in all four builds, and no step changed them. Whether the time of the first step went with its instructions or with its reloads. Either of the last two steps without the one before it. The live RHS kernel and the constraint kernel beyond one pair of guard jobs at order 8. Orders 2, 4 and 6, host builds and ROCm. There was one job per build; repeats of one executable have differed by 0.2%, and the timers no step changed differed by up to 0.3% between two of these jobs.
- Kept: `f1943282`, as the simpler statement and not as a faster one: it takes three tensors out of the kernel and the selections by position out of the constraint script (SpacetimeX#73). `a2766340`, which is not shown to be faster: the stored kernel has fewer instructions and no reloads, and the statement is the same for any `gamt` (SpacetimeX#74). With all three, one pair of guard jobs has the live RHS kernel at 0.997 of the parent's and the constraint kernel at 0.999, for a limit of 1.02; the timers no step changed are within 0.2% in that pair, so neither is shown to be faster.
- Evidence: under `.tasks/archive/tried-directions/z4cowgpu-rhs-dtexat-restated/`, the files `run-on-gpu-hpc/step-A-prediction.txt`, `step-B-prediction.txt` and `step-C-prediction.txt`, each written before its job was submitted, the three `step-*-timers.txt` beside them, `run-on-gpu-hpc/phase4-timers.txt` for the guard jobs, and `compiler-read/step-A-kernels.txt`, `step-B-kernels.txt` and `step-C-kernels.txt`.

### What the kernels of the stored path wait for: one box call under Nsight Compute (2026-12-14, `6deff88f`)

- Run: the stored path of `dev` at `6deff88f` at order 8, with one of its four processes under Nsight Compute, in two jobs. One profiled the two launches of `TmunuBaseX_ZeroTmunu`, a kernel that stores 10 values per point and loads none. The other profiled the 40 launches of the first box call of `Z4cowGPU_RHS` after recovery: the 33 derivative kernels, the RHS kernel and 6 of the 22 dissipation kernels, in a box of 241 x 129 x 129 points on level 0. The profiler runs each kernel alone, with the caches flushed and the clocks at base. This is not a timing of a full run.
- Idea: every phase of `Z4cowGPU_RHS` was read as within about 15% of one of two ceilings. The RHS kernel was at a ceiling of array traffic, held there by its 254 registers. The derivative and dissipation kernels were at a ceiling of instructions issued.
- Predicted, with the rate of the kernel that only stores as the reference: the RHS kernel with 8 warps an SM, moving its arrays at 0.90 to 1.05 of that rate, and waiting mostly for the data of loads. The derivative and dissipation kernels at 75% occupancy or more, moving their arrays at 0.75 to 0.95 of that rate, with their compute throughput at or above their memory throughput, or within 15 points below it.
- Measured, the kernel that only stores: 2.96 and 2.76 Tbyte/s in its two launches, which the profiler has as 74% and 69% of the peak of device memory, with 32 registers.
- Measured, the RHS kernel: 254 registers, which leave one block of 256 threads per SM, 8 warps where a kernel of 32 registers has 64. No warp was eligible to issue in 87% of cycles, and a warp spent 74% of the cycles between two instructions waiting for a load. It moved 2.48 Tbyte/s, 0.87 of the reference and 62% of the peak of device memory, with its compute throughput at 16%.
- Measured, the derivative kernels: 32 or 39 registers and 100% or 75% occupancy. They moved 1.02 to 2.19 Tbyte/s, 0.36 to 0.77 of the reference. Over the 33 launches the busiest level of memory was a cache, at 56% to 86% of its peak throughput, with device memory at 25% to 55% of its own and compute at 55% to 76%. The launches on `gamt`, `Theta` and `beta` executed 1.6 to 2.0 times the instructions per thread of the launches on the other fields, and took 1.2 to 1.5 times as long.
- Measured, the dissipation: 48 registers and 62.5% occupancy. It moved 1.79 to 1.82 Tbyte/s, 0.63 to 0.64 of the reference, with the L2 cache at 82% to 83% of its peak, device memory at 45% and compute at 55%.
- Verdict: the reading did not hold. The RHS kernel had the warps and the wait that were predicted, and moved its arrays below the predicted range. The derivative and dissipation kernels were not at a ceiling of instructions: they moved their arrays below the predicted range in 32 of 33 launches and in all 6, and their busiest level was a cache and not device memory.
- Read since: two readings made from this profile were wrong. That the registers hold the rate of the RHS kernel down, and that the rate of the kernel that only stores is the most a kernel moves: the entry of the split has parts with 254 registers that move their arrays faster than either. Which cache the derivative kernels fill is in the "Profiled" line of the order-2 entry.
- Arithmetic, and not a run: with a sector written at the rate of the kernel that only stores, and a sector read at the rate of the part `Theta` of the split, moving the arrays of the 33 derivative kernels to and from device memory is about 0.61 of their time in this box. About 0.26 goes with the width of the stencils, by the profile of order 2, and about 0.12 is neither.
- Bounds: nothing. It is the reference the other entries of 2026-12-14 are measured against.
- Not covered: the timers of a full run. One process and one box call, at iteration 0 and on one level of nine. Orders 4 and 6, and the live path. Sixteen of the 22 dissipation launches. Why the launches on `gamt`, `Theta` and `beta` executed more instructions; those fields are constant or zero in the initial data, and that this is the cause is an inference. The peak of device memory, 4.0 Tbyte/s by the shares above, is the profiler's figure and was not measured. There was one job for each of the two.
- Kept: nothing, there is no code.
- Evidence: under `.tasks/archive/tried-directions/z4cowgpu-audit-v4/ncu/`, the file `job2-prediction.txt`, written before the second job was submitted, `job2-kernels.txt` for the 40 launches, `q1-N4-pr75-ncu-store/details.txt` for the kernel that only stores, and `job5-result.txt` for the arithmetic.

### The arrays the stored RHS kernel loads: one kernel launched on fewer distinct arrays (2026-12-14, `00a12b42`)

- Run: the stored path of `dev` at `6deff88f` with its RHS kernel launched five times in a box call. It is one kernel, with the same instructions, the same 254 registers and the same 22 stores in every launch; before each launch the host points some of its 164 input arrays at fewer distinct arrays. One launch has the 10 stress-energy arrays as one array (155 distinct), one has `ddgamt`, `ddbeta` and `dexAt` with one array a component (107), one has every field component with only its `d_x` array (54), one has all derivatives as one array and the stress-energy as one (24), and the last is the real one (164). Each launch was measured alone by Nsight Compute on one process, in the first box call after recovery, a box of 241 x 129 x 129 points. This is not a timing of a full run.
- Idea: a profile of the real kernel had it waiting on loads: 8 warps an SM, no warp eligible in 87% of cycles, 74% of a warp's cycles between two instructions spent waiting for a load, and device memory at 62% of its peak rate. If the wait goes with the arrays loaded, storing fewer arrays pays in this kernel whatever it does to the instructions.
- Predicted, as the time over that of the real launch, with the wait proportional to the distinct arrays and the other 26% fixed: 0.96 (0.94 to 0.98) at 155 arrays, 0.74 (0.70 to 0.82) at 107, 0.50 (0.45 to 0.62) at 54 and 0.37 (0.30 to 0.48) at 24.
- Measured: 0.974, 0.833, 0.633 and 0.464. The executed instructions and the registers were equal in all five launches, and the real launch and a dissipation launch were at 1.02 and 1.00 of their durations in the profile of `dev`.
- Verdict: the time of the RHS kernel follows the arrays it loads, by less than in proportion. Near 164 arrays one array less is 0.29% of the kernel's time, where proportion would be 0.61%; the share grows to 0.56% between 54 and 24 arrays. With 24 arrays loaded for 164 the kernel still takes 0.46.
- Bounds: a change that only has the RHS kernel load fewer arrays. Loading 107 for 164, which is about what storing `ddgamt`, `dexAt` and `ddbeta` contracted gives, puts the kernel near 0.83. Leaving out the 10 stress-energy loads in vacuum puts it near 0.97. No such change puts it below about 0.46. None of these was tried, and what a change does to the kernels that fill the arrays is not in these numbers.
- Read with: the entry of the stores, of the day before. The kernels that would store `ddgamt`, `dexAt` and `ddbeta` contracted were probed there on `gamt` and `exAt`, and projected the derivative kernels at 1.030 where 0.90 or below was needed; the change was not built. That entry has the sum of the two.
- Not covered: the timers of a full run; the profiler runs a kernel alone, with the caches flushed and the clocks at base. Other boxes and levels, and orders 2, 4 and 6. What the 0.46 is made of: the 22 stores, the 24 loads, and 1,990 instructions a thread on 8 warps an SM were not separated, and no run has the kernel with fewer registers. There was one job.
- Kept: nothing on `dev`. The code is under the tag `tried/z4cowgpu-rhs-alias-probe`.
- Evidence: `.tasks/archive/tried-directions/z4cowgpu-audit-v4/ncu/job3-prediction.txt`, written before the job was submitted, and `job3-result.txt` beside it. The profile of `dev` is `job2-kernels.txt` there.

### The registers of the stored RHS kernel: the kernel split by output group (2026-12-14, `64179da0`)

- Run: the stored path of `dev` at `6deff88f` with thirteen launches more before its RHS kernel in a box call. Each is the generated kernel with some of its eight output groups stored and the others dropped, so that it loads and computes only what those groups need: all eight as the control, one group each, and four unions of groups. A split of the kernel is a sum of such parts. Each launch was measured alone by Nsight Compute on one process, in the first box call after recovery, a box of 241 x 129 x 129 points. This is not a timing of a full run.
- Idea: the kernel has 254 registers, which leaves 8 warps an SM, and its warps wait for loads. Parts with fewer registers run more warps. Against that, a part loads again what it shares with the others: two parts move 1.41 times the arrays of the one kernel, eight parts 2.66 times.
- Predicted, as the sum of the parts over the real launch: 1.25 to 1.55 for two parts, 1.7 to 2.1 for three, 1.9 to 2.4 for four and 2.1 to 2.8 for eight. The prediction took 2.76 to 2.96 Tbyte/s, the rate of a kernel that only stores, as the most a kernel moves.
- Measured: 1.232, 1.618, 1.724 and 1.963, each below its range and each above 1. The control was at 1.001. The parts of `exAt`, `Theta` and of `exKh` with `exAt` and `Theta` have 250 to 254 registers, `exKh` has 160, `trGt` 196; only `W`, `gamt`, `alpha` and `beta` have 104 or fewer. Nine of the twelve parts moved their arrays faster than a kernel that only stores did in either launch, up to 3.68 Tbyte/s, and `Theta` moved 3.48 with 254 registers and 8 warps.
- Verdict: no split of this kernel by output group is faster than the one kernel. The groups that hold the curvature stay at the register limit, and the parts load too much twice. The rate the prediction took as the most a kernel moves was not that: a part moves an array in 0.66 to 0.74 of the time the one kernel takes for it when it has 105 arrays or fewer, with 254 registers or with 26, and in 0.75 to 0.88 with 111 to 151 arrays.
- Bounds: a split of the stored RHS kernel into kernels that each load from the stored arrays what they need, by output group. It was not tried.
- Not covered: the timers of a full run; the profiler runs a kernel alone, with the caches flushed and the clocks at base. A split that hands values from one kernel to the next in arrays, a split of one group by component, and the one kernel with a cap on its registers. Why the one kernel takes longer for an array than its parts do: the loads of the one kernel are spread over its whole length and its warps are sampled waiting over its whole length, and no run has changed that. Other boxes and levels, and orders 2, 4 and 6. There was one job.
- Kept: nothing on `dev`. The code is under the tag `tried/z4cowgpu-rhs-split-probe`.
- Evidence: `.tasks/archive/tried-directions/z4cowgpu-audit-v4/ncu/job4-prediction.txt`, written before the job was submitted, `job4-result.txt` and `job4-part-loads.txt` beside it.

## The reasoning that failed

The entries of the 22 arrays and of the slabs came from one way of reasoning. A new direction is more likely to repeat the reasoning than the code, so it is recorded too.

- **Reads and bytes were counted in the source and priced from other kernels.** The prices were fitted to kernels that move memory and take a few stencils: the derivative kernels, the dissipation and the linear combination of the integrator. For the kernel that stores `d_y` and `d_z` the fit was within 30%. For the RHS kernel it was low by a factor of 2.8, and a stencil read inside that kernel cost about 13 times the fitted price.
- **The excess was then explained by the memory the kernel reaches.** This was arithmetic on planes and cache sizes, with no cache size measured. It predicted a factor of 2 to 3, and the slabs took 10% off.
- **What decided the outcome had been listed as not known.** The ticket of the 22 arrays has "whether a kernel with the derivatives inside it is fast" under what is not known, and the one kernel of that kind that had been measured, the first entry, was the slower path. The arrangement was built and shown correct on the host before a device had timed it.
- **A run that needed no code was passed over.** A smaller driver tile on the existing binary would have tested the reach before the slab launch was written. The slab launch was built first.

- **Instructions were counted in the device code and priced the same way.** This is from 2026-12-13. The derivative kernels ran about four times the instructions per second of the RHS kernel, which was read as the RHS kernel being held back and the small kernels being bound by their instructions. At order 2 their instructions fell to 0.44 and their time to 0.875. The run after it was priced from a fit to that one result, with as many unknowns as numbers, and missed in all three phases.

For the RHS kernel a prediction from counted reads and bytes has been wrong by a factor of 2 to 3, twice. For the derivative kernels a prediction from counted instructions took half of their time off, and the run took an eighth. Such a prediction is a hypothesis: it is tested by the cheapest run that can tell it from its alternative, before code is designed on it. The two runs of 2026-12-13 were of that kind, and were made before any code.

## What was not measured

None of the following was measured, and the list is not a list of what to try. What was read near an item is in the entry the item names.

- How many threads the device runs of a live RHS kernel at one time, and what the stored RHS kernel takes with fewer registers. Every RHS kernel, stored and live, has 254 registers and no stack frame, read at `fdf900b1` (`.tasks/archive/tried-directions/z4cowgpu-rhs-reloads-and-divisions/compiler-read/step2-fdf900b1/` and `phase6-kernels.txt` beside it). What that leaves the stored kernel is in the profile of 2026-12-14, and the entry of the split has parts with as many registers that move their arrays faster. That the kernel is slow in itself, however its memory is arranged, is the reading the slab scan left standing.
- The cache size of the device, and a hardware counter in a full run. The counters that were read are of kernels run alone (the profile of 2026-12-14). The peak rate of device memory, 4.0 Tbyte/s, is the profiler's figure.
- The live path at order 4, whose kernel reads about as many points as the RHS kernel of the 22 arrays.
- Where inside the stored RHS kernel the time goes, by statement or by array. Which loads and which statements its warps wait in: the samples by instruction of the split were not mapped to statements (`.tasks/archive/tried-directions/z4cowgpu-audit-v4/ncu/job4-result.txt`). What is left with 24 arrays loaded for 164, between its stores, its loads and its instructions (the entry of the arrays it loads). Why an array costs this kernel more than it costs a kernel of half its size (the entry of the split).
- What the derivative kernels pay for besides their stencils, their launches and their stores, about two thirds of their time at order 8. The stores were measured for one family, and the 132 are 0.14 of the phase if the other families have its price (the entry of the stores). What the kernels wait for at order 2, where no path of memory is near its peak (the "Profiled" line of the order-2 entry). No run has one of these kernels with fewer loads and the same instructions. A price per value stored was fitted to the order-2 run and is not a measurement: the same fit prices a stencil load 2.4 times apart in the derivative kernels and in the dissipation.

# Tried directions

These are directions that were taken to make a kernel of Z4cowGPU, WeylScalo or ADMconstraints faster on a device and did not give what was predicted. Read them before optimising one of these thorns.

- An entry is an event: what was tried, at which commit, what was predicted and what was measured. It does not describe the code as it is now.
- A size is a ratio. The seconds belong to one binary, one queue and one parameter file, and are in the evidence the entry names.
- A verdict holds for what was measured. What it does not cover is listed with it, and a direction is taken again only with a measurement its entry does not have.
- A direction that misses its prediction gets an entry, whether its code is kept or not. A later measurement extends an entry and does not remove it.
- Code that is not merged is kept by a tag `tried/<name>`, so the commits an entry names stay reachable when the branch is deleted.

Every measurement below is of one set-up: a binary black hole at order 8 with 9 levels, subcycling and RK4, on 4 GPUs of Vista with one MPI process each. At the time of the entries the stored path is `calc_derivs_live = no` and the live path is `calc_derivs_live = yes`. The evidence is under `.tasks/`, which is not part of this repository.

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

## The reasoning that failed

The last two entries came from one way of reasoning. A new direction is more likely to repeat the reasoning than the code, so it is recorded too.

- **Reads and bytes were counted in the source and priced from other kernels.** The prices were fitted to kernels that move memory and take a few stencils: the derivative kernels, the dissipation and the linear combination of the integrator. For the kernel that stores `d_y` and `d_z` the fit was within 30%. For the RHS kernel it was low by a factor of 2.8, and a stencil read inside that kernel cost about 13 times the fitted price.
- **The excess was then explained by the memory the kernel reaches.** This was arithmetic on planes and cache sizes, with no cache size measured. It predicted a factor of 2 to 3, and the slabs took 10% off.
- **What decided the outcome had been listed as not known.** The ticket of the 22 arrays has "whether a kernel with the derivatives inside it is fast" under what is not known, and the one kernel of that kind that had been measured, the first entry, was the slower path. The arrangement was built and shown correct on the host before a device had timed it.
- **A run that needed no code was passed over.** A smaller driver tile on the existing binary would have tested the reach before the slab launch was written. The slab launch was built first.

For the RHS kernel a prediction from counted reads and bytes has been wrong by a factor of 2 to 3, twice. Such a prediction is a hypothesis: it is tested by the cheapest run that can tell it from its alternative, before code is designed on it.

## What was not measured

The verdicts above are by exclusion. None of the following was read, so none of it is a finding, and the list is not a list of what to try.

- The registers and the stack of the RHS kernels, and how many threads the device runs of each at one time. That the kernel is slow in itself, however its memory is arranged, is the reading the slab scan left standing.
- A hardware counter, the cache size of the device, or its bandwidth on its own.
- The live path at order 4, whose kernel reads about as many points as the RHS kernel of the 22 arrays.
- Where inside the RHS kernel the time goes.

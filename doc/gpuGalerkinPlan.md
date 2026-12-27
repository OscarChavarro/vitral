# GPU Galerkin Plan: Jacobi Radiosity on the Device (Vitral + rpkCpp)

Date: 2026-12-26; reordered on 2026-12-27 after the measurements of section 1
Projects: Vitral (solver and its GPU expression) and rpkCpp (application,
options, gates). povCpp is not touched by this plan.

## 0. Committee decisions (fixed, not open for the executing agent)

1. **Only Jacobi migrates to GPU.** Gauss-Seidel and Southwell are serial by
   nature and remain CPU-serial only, exactly as was decided for CPU
   parallelism (`PARALLEL_JACOBI` exists; parallel Gauss-Seidel does not).
   Requesting Gauss-Seidel or Southwell with GPU execution ends with a message
   naming the incompatibility. Nothing falls back silently.
2. **Precision is a user parameter; single is the default.** Double precision
   on consumer GPUs is not a little slower, it is much slower; its role is
   validation of results. Single-precision images will differ from the golden
   images; that is expected, measured and documented, not a defect. Double
   precision aims at the CPU result (AE 0 where the current gates achieve it).
3. **The GPU expression of the Galerkin solver lives in Vitral's Vulkan
   library** (`cpp/vulkan14`), next to the CPU solver in
   `render/globalIllumination/galerkin`. rpkCpp keeps the adapter
   (`GalerkinRadianceMethod`), scene conversion, options, orchestration and
   gates. The algorithm and its kernels are DNA; the RenderPark program is
   the protein.
4. **Two routes for the solution**, both first-class:
   - **Transfer back to CPU**: the GPU solution is read back into the CPU
     structures, so everything downstream works unchanged — export to
     VRML/.wrl, persistence, CPU ray casting, inspection.
   - **Stay on GPU**: the solution remains in device memory as flat tables,
     for direct visualization or as irradiance input to a GPU raytracer,
     with no readback.
5. **Options are `--gpu-*`, documented once in Vitral**
   `doc/gpuCommonOptions.md`. Existing rpkCpp `--vulkan*` options are renamed
   to `--gpu-*`. Reason: a Metal variant for macOS comes later; user-facing
   options name the intent (GPU), not the API (Vulkan/Metal). The old names
   are removed, not kept as aliases, and help/man text is updated in the same
   commit.
6. **GPU use is opportunistic and memory-bound**: use the GPU when a device is
   available and device memory permits. Large scenes — `08_soda` is the known
   case, with many gigabytes on CPU — may not fit; that outcome is measured,
   reported with numbers, and ends with a named message, never with a crash
   or a silent CPU fallback the user did not ask for.

## 1. Baseline (Phase 0)

Measured on 2026-12-27 with Vitral `f70f1a581` and the C++ rpkCpp build of
2026-12-26: two sockets, 72 logical CPUs, 187 GB, GeForce RTX 3060 12 GB. The
machine was shared (load 30 to 100), so times are indicative. Runs use the
options of `cpp/scripts/0x_*.sh`, `parallel-jacobi` with 72 threads except the
cube (serial `jacobi`). The images of 01 to 07 are the golden ones (AE 0). That
of 08 differs from its golden image, captured on 2026-11-30, in 89 pixels by one
level of 255 (PSNR 96.5), inside the bound that `testReviewResults.sh` has for
it. That script also records small differences between runs of soda with the
same tree, so the gates on soda use its bound and not AE 0.

| Scene | Elements | Links | Shadow rays | Iterations | Solver (s) | Wall (s) | Peak RAM (MB) |
|---|---|---|---|---|---|---|---|
| 01 cube | 5 364 | 41 105 | 2.4 M | 11 | 1.6 | 5.3 | 157 |
| 02 corridor | 118 370 | 3.50 M | 235 M | 21 | 42.7 | 58.5 | 1 100 |
| 03 hospital | 156 189 | 3.28 M | 200 M | 11 | 31.9 | 40.2 | 967 |
| 04 office1 | 115 194 | 1.58 M | 161 M | 11 | 28.3 | 35.3 | 678 |
| 05 office2 | 12 472 | 0.17 M | 9.9 M | 11 | 3.5 | 8.2 | 203 |
| 06 office3 | 43 796 | 0.54 M | 35 M | 11 | 7.1 | 13.4 | 357 |
| 07 classroom | 115 822 | 4.23 M | 266 M | 11 | 43.3 | 51.2 | 1 282 |
| 08 soda | 316 972 | 21.9 M | 1 530 M | 11 | 222.1 | 233.6 | 6 378 |

Share of the CPU samples (`perf`, own cost grouped by symbol name; the groups
are approximate, and the rest is loading, images and unresolved symbols):

| Scene | Shadow rays | Form factors | Transport and push-pull | Oracle | Refinement, lists, allocation |
|---|---|---|---|---|---|
| 02 corridor, serial (387 s) | 77 % | 3 % | 3 % | 9 % | 3 % |
| 02 corridor | 47 % | 2 % | 30 % | 9 % | 10 % |
| 03 hospital | 67 % | 4 % | 13 % | 4 % | 8 % |
| 04 office1 | 58 % | 4 % | 18 % | 7 % | 10 % |
| 05 office2 | 65 % | 4 % | 12 % | 4 % | 10 % |
| 06 office3 | 64 % | 4 % | 6 % | 11 % | 10 % |
| 07 classroom | 64 % | 4 % | 16 % | 5 % | 9 % |
| 08 soda | 78 % | 4 % | 4 % | 3 % | 8 % |

What follows from it:

1. **Shadow rays dominate every scene but the cube**, which is too short to
   tell. About 96 % of them are traced in the first five iterations.
2. **The links are not frozen.** Every iteration tests every link with the
   oracle and refines; the transport is one part of it. A Jacobi kernel alone
   would gain at most about 1.25 times in the corridor and about 1.1 times or
   less in the others, before any upload or readback.
3. **Transport does not scale on the CPU.** In the corridor it takes about
   10 s of one thread, and about 600 s of CPU time (8.5 s of wall time) with
   72. The likely cause is memory access; it was not investigated.
4. **The serial part limits a parallel run.** In soda the main thread alone
   works about 62 to 76 of the 231 s: the commit that replays the events of
   the workers in the serial order, allocation, loading and the image. If the
   rays cost nothing, soda would still take about half of its time.
5. **Memory is not the obstacle for soda.** A link of the linear basis has 9
   coefficients, an error, two indices and four bytes of sizes: 52 bytes in
   single precision and 92 in double, so 1.1 or 2.0 GB for its links. The
   transient buffers of the refinement waves are cut into chunks.
6. **There is no stopping criterion or error norm.** The clustered gathering,
   which every case above uses, never reports convergence:
   `GatheringClusteredStrategy::doGatheringIteration` returns false and the
   run ends at `--iterations`. Runs are compared at the same number of
   iterations.

rpkCpp already analysed the alternatives in `doc/gpuPlan.md` (A visibility,
B form factors, C resident solver) and reached the same order. This plan is
the one to execute; those files stay as the detailed design of each step. Two
of their obstacles are gone: Vitral now has the exact face test in GLSL, in
single and double precision, with a software hierarchy and with ray queries
(`etc/vulkanShaders/geometry/planarFaceHierarchy.glsl` and
`planarFaceRayQueries.glsl`), and its double precision ray casting gives the
image of the CPU in the cases tried.

## 2. Architecture

### 2.1 What moves to the GPU, in order

1. **Shadow rays.** The refinement asks for 42 rays, waits and recurses; a GPU
   needs millions of rays for each call. So the CPU refinement first becomes
   breadth-first, in waves, with the same result. It is legal because during
   a Jacobi iteration refinement reads only state frozen at its start. Each
   wave asks a **batched visibility query**, an interface of Vitral with a
   CPU implementation and a Vulkan one.
2. **Form factors and oracle**, over the same waves: the device returns links
   or decisions instead of visibility bits.
3. **Transport, push-pull and resident links.** A gather for each element over
   its links in a fixed order, without atomics, with links and radiance kept
   on the device between iterations.

The hierarchy, the subdivision and the commit stay on the CPU. A solver that
subdivides on the device is outside this plan.

### 2.2 Rays that the solver excludes

A shadow ray ignores up to four faces and the faces of up to two clusters,
given as intervals of face indices (`GalerkinRayExclusions`). The Vulkan
modules take three faces (`ivec3`) and no interval, and number the faces in
the order of the hierarchy leaves. They get a variant with four faces and two
intervals, over the face index of the solver.

### 2.3 Solution routes

The solution is a **radiance snapshot**: flat tables with a documented layout,
those that the GPU ray caster already reads (`RpkVulkanGalerkinTables`).

- Route A (`--gpu-solution-transfer cpu`): read back into the CPU structures;
  VRML export and every CPU consumer work unchanged.
- Route B (`gpu`, the default when the consumer is a GPU renderer): the tables
  stay on the device. A CPU consumer then causes one explicit readback, which
  the log reports.

The default is written `auto`: `gpu` for ray casting on the device, `cpu`
otherwise.

### 2.4 Options

Defined once in Vitral `doc/gpuCommonOptions.md`:

| Option | Values | Default | Meaning |
|---|---|---|---|
| `--gpu` | flag | off | execute on the GPU |
| `--gpu-stages` | `radiance` \| `raytracing` \| `all` | `all` | which stages of the program `--gpu` moves |
| `--gpu-precision` | `single` \| `double` | `single` | number type of the shaders |
| `--gpu-method` | `gpu-compute` \| `rtx` | `gpu-compute` | how faces are found |
| `--gpu-solution-transfer` | `auto` \| `cpu` \| `gpu` | `auto` | section 2.3 |
| `--gpu-device` | index or name | first suitable | device selection |
| `--gpu-memory-limit` | MB | device capacity | refuse above this |

`--gpu-stages` exists because `--vulkan` moves only the ray tracing today. An
image traced on the GPU from a Gauss-Seidel solution works, and must keep
working with `--gpu-stages raytracing`. An option appears in a program only
when it does something there.

With the radiance stage on the GPU, the first version accepts `jacobi` and
`parallel-jacobi` with isotropic clusters. Gauss-Seidel, Southwell, oriented
and z-visibility clusters, shaft culling, importance and solving without
clusters are refused with a message that names the option.

rpkCpp renames `--vulkan` to `--gpu`, `--vulkan-precision` to
`--gpu-precision` and `--vulkan-method` to `--gpu-method`. The old spellings
are errors that name the new one. povCpp (`--vulkan`, `--vulkan=double`) and
the Scene Editor (`--gpu-raytracing-method`) adopt the names later, outside
this plan.

## 3. Phases

### Phase 1: options
- Vitral: `doc/gpuCommonOptions.md`.
- rpkCpp: the rename in code, help, man, scripts and tests, and
  `--gpu-stages`. Until Phase 4 the radiance stage has no GPU version:
  `radiance` is refused, and `all` means the ray tracing and says so.
- Same images as before.

### Phase 2: device memory
- `cpp/vulkan14` counts the device memory of the process: requested,
  committed and peak bytes, readable at the phase boundaries.
- A scene is refused before allocating, from the sizes of its tables, with
  required and available bytes. `--gpu-memory-limit` and `--gpu-device`.
- Cross-check with `nvidia-smi` where it exists.

### Phase 3: refinement in waves, on the CPU
- One maximum radiance for each cluster and iteration, instead of a traversal
  of its leaves in every oracle call.
- The batched visibility query and its CPU implementation.
- The refinement of parallel Jacobi in waves, with the same events and the
  same serial-order commit.
- Reduce the serial commit and its allocations; find out why the transport
  does not scale.
- Gate: the image of the CPU before the phase (AE 0; soda, its bound) and the same elements and
  links by type, at 1, 2 and 72 threads.
  Ray counters may change, because a wave does not use the shadow cache.
- Time and memory are reported against section 1. A slowdown of the CPU stops
  the phase for a decision.

What was built (`galerkin/refinement/`, unless another folder is given):

- `RefinementWaves` asks the oracle about every link, and then evaluates wave
  after wave the `RefinementCandidate`s that the previous one creates, in
  blocks of 128 (`RefinementWorker`): nodes and kernels, one visibility query
  for the block, form factors and oracle.
- `VisibilityBatch` and `BatchedVisibilityQuery`
  (`environment/geometry/spatialIndex/`) are the interface that phase 4
  implements on the GPU; `formFactors/GalerkinBatchedVisibility` is the CPU
  one. It keeps a shadow cache for each request, so even the ray counters are
  the ones of before.
- `RefinementCommit` applies the result in parallel. Only the ids of the new
  elements and the warnings are done by one thread. The transport did not scale
  because it went over one serial list of every link: with isotropic clusters
  and no importance, each element now gathers from its own list, in the serial
  order. The other configurations keep the list.
- `clustering/ClusterMaximumRadiance`, once for each Jacobi iteration.
- The global lock of `GalerkinLinkTable` was taken twice for each candidate, and
  was the origin of most of the system time. Rows are now taken and given back
  in blocks.

Result, with 72 threads and the options of section 1 (which has the times of
before; machine load 14 to 43). Elements, links by type and shadow rays are the
ones of the build of before in the cube, the corridor and office2; in the other
scenes the totals agree with section 1. The images are the golden ones (AE 0), and
soda has the same 89 pixels of difference that it had before the phase.

| Scene | Solver (s) before | after | Wall (s) before | after | Peak RAM (MB) before | after |
|---|---|---|---|---|---|---|
| 02 corridor | 42.7 | 11.2 | 58.5 | 24.1 | 1 100 | 650 |
| 03 hospital | 31.9 | 8.2 | 40.2 | 12.0 | 967 | 649 |
| 04 office1 | 28.3 | 5.0 | 35.3 | 8.0 | 678 | 475 |
| 05 office2 | 3.5 | 1.1 | 8.2 | 2.8 | 203 | 174 |
| 06 office3 | 7.1 | 2.2 | 13.4 | 4.7 | 357 | 273 |
| 07 classroom | 43.3 | 10.2 | 51.2 | 12.8 | 1 282 | 705 |
| 08 soda | 222.1 | 53.8 | 233.6 | 62.7 | 6 378 | 3 215 |

With one thread, on office2 (median of four paired runs), the solver takes 8.39 s
instead of 8.61 s with `parallel-jacobi`, and 8.17 s instead of 8.27 s with
`jacobi`. At 1 and 2 threads the cube and office2 were compared; the larger
scenes, only at 72.

### Phase 4: shadow rays on the GPU
- The exclusions of section 2.2, then the Vulkan implementation of the batched
  query, for `gpu-compute` and `rtx`, in both precisions, in chunks bounded
  by the memory of Phase 2.
- Differential test in Vitral: the same batch on CPU and device, counting the
  answers that differ. Double precision: none.
- `GalerkinRadianceMethod` of rpkCpp gets the GPU route and the refusals.

What was built:

- `QueuedVisibilityQuery` (`environment/geometry/spatialIndex/`), the batched
  query with two slots. `RefinementWaves` sends groups of 256 blocks (about 1.4
  million rays) and completes one while the device answers the next. Larger
  groups were not faster. `GalerkinSolver::setQueuedVisibility` turns it on;
  `jacobi` then uses the waves with one thread.
- `VulkanVisibilityQuery` and `VulkanVisibilitySlot` (`cpp/vulkan14`, package
  `visibility`) with `computeShaders/visibilityQuery.comp`. A group is several
  submissions of about 30 ms. The exclusions of section 2.2 are a hook of the
  shader modules, `geometry/faceExclusions.glsl`.
- rpkCpp: `RpkVulkanVisibility`, and `DeviceStages`, which owns the one device of
  both stages. `GalerkinOptions::checkGpu` names what is refused.
- In single precision a face that touches a point hid it at random: 2 % of the
  rays of the hospital, 15 % of its links and 7.4 % of its pixels over 1 %. The
  shader now ignores a face whose plane passes through an end of the ray, within
  the rounding of the plane equation.

Result with 72 threads and the options of section 1. Solver seconds are the best of
the runs of 2026-12-27; the CPU column has the best of this phase and
of phase 3 (soda and hospital took 72 and 10 s in the runs beside those of the
GPU, because the machine was shared). The elements, links and image are those of
`rtx`.

| Scene | CPU | single `gpu-compute` | single `rtx` | double `rtx` | Wall CPU | Wall single `rtx` | Device, single `rtx` | Elements, links in single | Single: AE, over 1 %, PSNR | Double: AE |
|---|---|---|---|---|---|---|---|---|---|---|
| 02 corridor | 11.2 | 6.1 | 6.1 | 7.0 | 24.1 | 20.2 | 0.74 | +0.3 %, +0.7 % | 12 350, 0.028 %, 72.9 | 0 |
| 03 hospital | 6.8 | 4.8 | 4.8 | 5.2 | 12.0 | 9.5 | 0.59 | +0.01 %, +0.04 % | 9 355, 0.035 %, 55.7 | 0 |
| 04 office1 | 5.0 | 3.3 | 3.3 | 4.0 | 8.0 | 7.2 | 0.31 | +0.04 %, +0.08 % | 4 040, 0.026 %, 72.1 | 0 |
| 05 office2 | 1.1 | 0.67 | 0.63 | 0.68 | 2.7 | 3.2 | 0.02 | +0.03 %, +0.01 % | 3 729, 0.012 %, 78.0 | 0 |
| 06 office3 | 2.2 | 1.3 | 1.3 | 1.5 | 4.7 | 5.0 | 0.08 | +0.01 %, +0.01 % | 560, 0.003 %, 85.4 | 4 |
| 07 classroom | 10.2 | 5.3 | 5.3 | 6.0 | 12.7 | 8.9 | 0.62 | +0.02 %, +0.03 % | 29 123, 0.016 %, 62.6 | 23 |
| 08 soda | 53.8 | 60.3 (loaded) | 26.2 | 38.2 | 62.7 | 36.8 | 4.9 | +0.003 %, +0.007 % | 1 052, 0.00005 %, 85.8 | 89, as the CPU |

- **Double precision is not AE 0 everywhere.** `gpu-compute` gives AE 0 except in
  classroom (AE 9, 3 links of 4.2 million): 8 rays of 266 million that the CPU
  finds hidden. The cause is not proven; the last bit of the square root or the
  division of the device is suspected. `rtx` gives AE 4 in office3 (1 ray of 35
  million) and 23 in classroom (25 rays). The one of office3 passes a face by less
  than the tolerance of its edges: the CPU discards its box, and the larger
  boxes of the hardware propose it. All those pixels differ by one level of 255.
- Double `gpu-compute` is slower than the CPU of 72 threads (soda 118 s, loaded):
  it is for validation.
- Memory: at most 48 MB in tables, 256 MB committed (soda). The process takes about
  0.8 GB more of RAM, nearly all of the driver.
- Opening the device costs 0.5 to 1 s, so scenes under 2 s of solver do not gain
  wall time.
- The host works a third as much (soda: 1 069 CPU seconds instead of 3 254). With 8
  threads office3 takes 2.6 s instead of 8.2 s.

**Phase 5 is justified by its condition.** In single precision the device works
about 10 % of the time of the solver (soda 19 %), and the host waits for it
less than 3 %. What remains is work of the host: in a profile of
office3 the nodes, kernels, form factors and oracle lead, and writing the rays and
reading the bits take 5 % of the samples of the process.

### Phase 5: form factors and oracle on the GPU
- Entered if the measurements of Phase 4 show that the kernel, the oracle or
  the transfer of visibility bits is a relevant part of the remaining time.
- Differential test of coefficients, error and visibility of each link.

What was built:

- `QueuedLinkEvaluator` (`galerkin/refinement/`) replaces the queued visibility
  query of Phase 4, which is removed. The device has a flat copy of the elements
  (`LinkEvaluatorElement`) and the constants of the iteration
  (`LinkEvaluatorSettings`); a candidate is two element numbers. It returns the
  coefficients, the error, the visibility and the decision of the oracle.
- `QueuedRefinement` drives it from `RefinementWaves`: it gives the new elements
  before each wave, and sends groups of 32768 pairs in two slots.
  `GalerkinSolver::setLinkEvaluator` turns it on.
- `VulkanLinkEvaluator`, `VulkanLinkEvaluatorSlot` and `VulkanElementTable`
  (`cpp/vulkan14`, package `galerkin`) with `computeShaders/galerkinLinks.comp`,
  one work group for each pair. Several pairs in each group were not faster.
- `GalerkinLinkTable` created its chunks inside its lock, and the threads waited
  for it. `RefinementWaves` now creates them in parallel before each wave, on the
  CPU route too.
- The oracle of the shader compares areas by the bits of their double precision
  numbers, in both precisions. With single precision numbers, elements of almost the
  same area were subdivided the other way: 2.8 % more links in the cube, and 0.24 %
  of its pixels over 1 %. Now it has the links of the CPU.
- rpkCpp: `RpkVulkanLinkEvaluator`, in place of `RpkVulkanVisibility`.

The differential test (`VulkanLinkEvaluatorTest`) solves a room with the CPU and
the device, with the four bases, both norms and exact visibility on and off. In
double precision every coefficient, error and visibility of every link is the same,
bit for bit, with `gpu-compute` and with `rtx`.

Result with 72 threads and the options of section 1. The solver seconds of both
phases are paired runs, one after the other, on a shared machine (load 20 to 35)
on 2026-12-27; those of office2 are not paired. Elements, links and image compare
single `rtx` with the CPU.

| Scene | CPU (Phase 4 table) | Phase 4, single `rtx` | Phase 5, single `rtx` | Device, single `rtx` | Elements, links in single | Single: AE, over 1 %, PSNR | Double `rtx`: AE |
|---|---|---|---|---|---|---|---|
| 02 corridor | 11.2 | 6.4 | 4.9 | 0.50 | +0.24 %, +0.69 % | 12 372, 0.028 %, 72.9 | 0 |
| 03 hospital | 6.8 | 4.7 | 3.3 | 0.43 | +0.01 %, +0.04 % | 9 372, 0.035 %, 55.7 | 0 |
| 04 office1 | 5.0 | 3.1 | 2.3 | 0.28 | +0.03 %, +0.08 % | 4 062, 0.026 %, 72.1 | 0 |
| 05 office2 | 1.1 | 0.63 | 0.58 | 0.01 | -0.03 %, +0.01 % | 3 763, 0.012 %, 78.0 | 0 |
| 06 office3 | 2.2 | 1.4 | 1.0 | 0.07 | +0.01 %, +0.002 % | 594, 0.003 %, 85.3 | 4 |
| 07 classroom | 10.2 | 6.8 | 3.7 | 0.41 | +0.02 %, +0.03 % | 29 214, 0.016 %, 62.5 | 23 |
| 08 soda | 53.8 | 26.7 | 21.1 | 4.6 | +0.004 %, +0.007 % | 1 093, 0.00005 %, 85.6 | 89, as the CPU |

- The host works much less: soda takes 243 CPU seconds instead of 1 119.
- **Double precision is not faster than in Phase 4, and soda is slower**: 47 to 51 s
  instead of 38 to 42 s. The device takes 32 to 35 s instead of 24 s, most of it in
  the rays, and the host has little to do meanwhile. It is for validation.
- The pixels that differ in double precision are the ones of Phase 4. With the
  square root and the divisions of the kernel corrected to the nearest number, the
  images of classroom did not change (AE 9 with `gpu-compute`, 23 with `rtx`), so
  the cause suspected in Phase 4 is not in the kernel. It is still not proven.
- Memory: 250 MB in tables and 502 MB committed for soda in single precision, 475
  and 648 in double.

**Phase 6 is justified by the same condition.** In single precision the device
works 10 to 20 % of the time of the solver. In a profile of classroom, the light
transport has 29 % of the samples of the process, and the oracle over the links
that already exist, with its loop, about 31 %. Both read every link in every
iteration, so both need the links on the device.

### Phase 6: transport on the GPU and resident solution
- Entered on the same condition. Links and radiance in device buffers, the
  gather and the push-pull by levels, one variant for each basis.
- Double precision is compared bit by bit with the CPU sums.
- Both solution routes of section 2.3, including VRML export.

What was built:

- `QueuedLightTransport` (`galerkin/refinement/`) is the interface of a processor
  that keeps the links, the hierarchy and the radiance. It works beside
  `QueuedLinkEvaluator` and with its elements. `ResidentTransport` drives it and
  sends what each iteration changed: new elements, new links and the lists of
  links. `GalerkinSolver::setLightTransport` turns it on; `isSolutionOnDevice`
  and `readSolution` are the route back.
- The host keeps the hierarchy and its own copy of the links, because it refines
  them. After the first iteration it does not send radiance: the device gives the
  children of a subdivided element the radiance of their parent.
- `VulkanLightTransport` (`cpp/vulkan14`, package `galerkin`), with
  `galerkinLinkCopy.comp`, `galerkinOracle.comp`, `galerkinGather.comp` and
  `galerkinHierarchy.comp`. The number of coefficients is a parameter of the
  shaders, not a variant for each basis. `VulkanTimedCommands` and
  `VulkanGrowingBuffer` (package `session`) are for other uses too.
- The serial solver adds the light of a group whose refinement made new links to
  itself in other order than the one of its list. The device gets that order for
  the transport of that iteration; without it the sums differ in the last bits.
- rpkCpp: `--gpu-solution-transfer auto|cpu|gpu`. With `gpu`, ray casting on the
  device copies the coefficients from the buffer of the solve
  (`RpkVulkanGalerkinTables`), and `RadianceMethod::readSolution` brings them for
  a radiance image, a VRML model, the visual debugger or other ray tracers, once,
  with a line in the log.

Tests: `RefinementWavesTest` solves with a transport written in C++, without a
device, and `VulkanLinkEvaluatorTest` with the device, with the four bases and
both norms. In double precision every link and every coefficient of the radiance
is the one of the serial CPU, bit for bit. In the cube, both routes give the same
image and the same VRML file; in double precision, the ones of the CPU.

Result with 72 threads and the options of section 1, on 2026-12-27. Solver
seconds of both phases are one paired run, one after the other, on a shared
machine (load 10 to 54), so differences of a few tenths say nothing. They are of
the route `cpu`, the default of these runs without a ray tracer.

| Scene | Phase 5, single `rtx` | Phase 6, single `rtx` | CPU seconds of the process, 5 and 6 | Device: links, oracle, transport | Phase 6, double `rtx` | Single: AE, over 1 %, PSNR | Double: AE | Tables, single and double (MB) |
|---|---|---|---|---|---|---|---|---|
| 02 corridor | 4.6 | 3.7 | 93, 39 | 0.49, 0.04, 0.24 | 6.3 | 12 363, 0.028 %, 72.9 | 0 | 366, 679 |
| 03 hospital | 3.2 | 3.2 | 42, 24 | 0.40, 0.02, 0.10 | 5.4 | 9 372, 0.035 %, 55.7 | 0 | 412, 760 |
| 04 office1 | 2.3 | 2.0 | 28, 15 | 0.27, 0.01, 0.05 | 4.0 | 4 076, 0.026 %, 72.1 | 0 | 186, 343 |
| 05 office2 | 0.55 | 0.58 | 4, 4 | 0.01, 0.001, 0.01 | 0.66 | 3 757, 0.012 %, 78.0 | 0 | 24, 35 |
| 06 office3 | 1.0 | 0.89 | 10, 6 | 0.07, 0.003, 0.02 | 1.4 | 673, 0.003 %, 85.0 | 4 | 70, 129 |
| 07 classroom | 3.6 | 3.5 | 52, 23 | 0.38, 0.02, 0.14 | 6.2 | 29 154, 0.016 %, 62.6 | 23 | 378, 702 |
| 08 soda | 22.5 | 19.0 | 249, 122 | 4.2, 0.12, 1.0 | 47.2 | 1 136, 0.00005 %, 85.5 | 89 | 1 992, 3 708 |

- **The gain in time is small**: 0 to 20 %. The transport and the oracle left the
  host, which works about half as much, but with 72 threads they were already
  parallel. What remains is mostly serial or bound by memory: storing the links,
  appending them to the lists of their receivers and walking the hierarchy.
- **The memory grows much**, because the links are on the device: in soda from
  250 MB to 2.0 GB in single precision and from 475 MB to 3.7 GB in double. A
  scene that does not fit ends with a message that names the table.
- Both routes give the same image in corridor and classroom (single precision).
  A readback takes 0.01 to 0.04 s, once with `gpu` and in each iteration with
  `cpu`: three runs of each did not show the difference over the noise.
- In double precision the count of pixels that differ is the one of Phase 5.
- The shader compiler of the NVIDIA driver 595.112 crashes with `precise` arrays;
  the shaders use `precise` variables for each sum.

### Phase 7: corpus report and hardening
- The first table of section 1, CPU against GPU, in both precisions: time
  (upload, compute, readback), peak RAM, peak device memory, and AE, PSNR and
  pixels over 1 % against the golden image. Soda included.
- Behaviour without device, without double precision, without ray queries and
  without enough memory.
- `doc/gpuCommonOptions.md` and `doc/vulkan.md` of both projects updated.

Corpus report, 2026-12-27, 72 threads, GeForce RTX 3060 12 GB, the options of
section 1 (`parallel-jacobi` in the cube too). The machine was shared (load 11 to
67) and one run took up to four times the best one. So each time is the best of
the runs that exist: three of this phase, and the one of Phase 5 (CPU) or
Phase 6 (GPU) where there is one. The times are indicative; the CPU of soda took
54 s in Phase 5 and 94, 116 and 188 s here.

| Scene | Solver, CPU (s) | Single, `rtx` | Single, `gpu-compute` | Double, `rtx` | CPU / single `rtx` | Program, CPU and single `rtx` (s) |
|---|---|---|---|---|---|---|
| 01 cube | 0.54 | 0.41 | 0.39 | 0.47 | 1.3 | 1.9, 3.0 |
| 02 corridor | 11.2 | 3.7 | 4.0 | 6.3 | 3.0 | 27.1, 21.1 |
| 03 hospital | 6.8 | 3.2 | 3.2 | 5.4 | 2.1 | 15.6, 17.6 |
| 04 office1 | 5.0 | 2.0 | 2.3 | 4.0 | 2.5 | 10.4, 6.5 |
| 05 office2 | 1.1 | 0.58 | 0.63 | 0.66 | 1.9 | 2.9, 3.5 |
| 06 office3 | 2.2 | 0.89 | 0.97 | 1.4 | 2.5 | 6.9, 5.0 |
| 07 classroom | 10.2 | 3.5 | 3.7 | 6.2 | 2.9 | 13.3, 7.3 |
| 08 soda | 53.8 | 17.3 | 25.1 | 44.8 | 3.1 | 103, 28.0 |

The program is the best of the three runs of this phase; it reads the scene,
solves and draws the radiance image with the CPU.

Device time and memory, in the fastest run of this phase. The links include the
shadow rays, the form factors and the decision to refine. The copies go in both
directions between the buffers of the host and the device:

| Scene | Links, oracle, transport, copies: single `rtx` (s) | The same, double `rtx` (s) | Tables, single and double (MB) | Committed (MB) | Peak RAM: CPU, single, double (MB) |
|---|---|---|---|---|---|
| 01 cube | 0.004, 0.000, 0.005, 0.001 | 0.02, 0.000, 0.01, 0.002 | 7, 12 | 256, 256 | 164, 970, 974 |
| 02 corridor | 0.54, 0.04, 0.23, 0.06 | 2.81, 0.05, 0.47, 0.11 | 366, 679 | 536, 918 | 650, 1 476, 1 488 |
| 03 hospital | 0.81, 0.03, 0.15, 0.05 | 2.61, 0.02, 0.23, 0.09 | 412, 760 | 668, 1 048 | 645, 1 473, 1 461 |
| 04 office1 | 0.27, 0.01, 0.04, 0.02 | 2.14, 0.01, 0.11, 0.04 | 186, 343 | 384, 614 | 469, 1 298, 1 290 |
| 05 office2 | 0.01, 0.001, 0.01, 0.003 | 0.08, 0.001, 0.02, 0.005 | 24, 44 | 256, 256 | 187, 988, 989 |
| 06 office3 | 0.08, 0.002, 0.02, 0.01 | 0.52, 0.003, 0.05, 0.01 | 70, 129 | 256, 384 | 282, 1 085, 1 080 |
| 07 classroom | 0.39, 0.02, 0.16, 0.05 | 3.26, 0.03, 0.36, 0.11 | 378, 702 | 549, 961 | 692, 1 522, 1 515 |
| 08 soda | 4.36, 0.15, 1.06, 0.33 | 31.5, 0.15, 2.11, 0.51 | 1 992, 3 707 | 2 305, 3 941 | 3 226, 4 417, 4 401 |

Images against the golden ones, and what the refinement decided:

| Scene | Elements: CPU and double, single | Links: CPU and double, single `rtx` | Single `rtx`: AE, over 1 %, PSNR | Double: AE | CPU: AE |
|---|---|---|---|---|---|
| 01 cube | 5 364, 5 364 | 41 105, 41 105 | 192, 0 %, 93.1 | 0 | 0 |
| 02 corridor | 118 370, 118 658 | 3 497 405, 3 521 422 | 12 363, 0.028 %, 72.9 | 0 | 0 |
| 03 hospital | 156 189, 156 205 | 3 284 128, 3 285 390 | 9 372, 0.035 %, 55.7 | 0 | 0 |
| 04 office1 | 115 194, 115 234 | 1 579 245, 1 580 521 | 4 076, 0.026 %, 72.1 | 0 | 0 |
| 05 office2 | 12 472, 12 468 | 166 082, 166 094 | 3 757, 0.012 %, 78.0 | 0 | 0 |
| 06 office3 | 43 796, 43 800 | 543 149, 543 159 | 673, 0.003 %, 85.0 | 4 | 0 |
| 07 classroom | 115 822, 115 842 | 4 227 737, 4 229 043 | 29 154, 0.016 %, 62.6 | 23 | 0 |
| 08 soda | 316 972, 316 984 | 21 905 433, 21 907 049 | 1 136, 0.00005 %, 85.5 | 89 | 89 |

- **The solver is 2 to 3 times faster than 72 CPU threads** in single precision,
  and at most 1.8 times in double. The whole program gains nothing in the
  cube, hospital and office2: the start of the device and the image cost more
  than the solver saves.
- **The host is the bound**: in soda the device works 6 of the 17 seconds, and in
  classroom 0.6 of 3.5. More speed needs less work in the host: storing the
  links, their lists and the walk of the hierarchy.
- **The RAM does not go down**: the host keeps its links, and a run with the GPU has
  0.8 GB more even in the cube (1.2 GB in soda). What takes it was not profiled.
- Every run of one configuration gave the same image, three times. In double
  precision soda gives the image of the CPU, whose 89 pixels against the golden
  image are the ones of section 1.
- `gpu-compute` and `rtx` in single precision decide up to 55 links in another
  way in 02, 04, 07 and 08, and their images differ in isolated pixels in those
  scenes and in 06.
- Scene 03 has the lowest PSNR, 55.7: few pixels with a large difference. It is
  not one of the cases of `testVulkan.py`, whose limit is 60.

Without what the options need, the program ends with status 1 and a message, and
writes no image:

| Condition | How it was tested | Message |
|---|---|---|
| No device | `VK_DRIVER_FILES=/dev/null` | there is no usable Vulkan 1.4 device |
| Only Vulkan 1.3 | the llvmpipe of the machine | the same, after the rejected device and its version |
| Unknown device | `--gpu-device noSuchDevice` | the same, with the devices of the machine |
| No double precision | a copy of the features of the device without `shaderFloat64`, in the profiles layer of Khronos | the device has no double precision shaders |
| No ray queries | the profiles layer, which hides them | the device has no ray queries (VK_KHR_ray_query) |
| Little memory | `--gpu-memory-limit` 1, 3 and 5 MB in the cube: the first iteration, the second and the third | the table that does not fit, what it needs and what is available |

With no ray queries or no double precision, the other method and precision work.
`testVulkan.py` of rpkCpp keeps the first, third and last rows as tests, with the
refused options (74 checks in all). The validation layer of Khronos reports
nothing in the cube with three combinations of precision and method.

## 4. Gates

Every phase, in every project that it touches:

- No errors and no warnings; the x86_64 kernel still builds; a build without
  the Vulkan module compiles and refuses `--gpu` with a message.
- The golden images of the CPU do not change.
- GPU in double precision aims at the CPU image (AE 0). Single precision is
  measured (AE, PSNR, pixels over 1 %), with limits frozen after one reviewed
  difference and loosened only with a written reason. A changed visibility
  bit can change a refinement decision, so the elements and links are
  reported beside the image.
- Comparisons use the same number of iterations.
- Memory is measured, not estimated.
- No `friend`, no STL in `cpp/base/src/main`, ownership comments and `Ref`
  names; no `Vulkan*` types in `base`.
- A report at the end of the phase: status, gates, time and memory, and the
  decisions that it needs.

| Phase | Content | Status |
|---|---|---|
| 0 | Baseline and measurement (section 1) | 🟢 |
| 1 | `--gpu-*` options | 🟢 |
| 2 | Device memory | 🟢 |
| 3 | Refinement in waves on the CPU | 🟢 |
| 4 | Shadow rays on the GPU | 🟢 |
| 5 | Form factors and oracle on the GPU | 🟢 |
| 6 | Transport on the GPU and resident solution | 🟢 |
| 7 | Corpus report and hardening | 🟢 |

## 5. Acceptance criteria

- Jacobi Galerkin runs with `--gpu` from rpkCpp, in single precision by
  default and in double for validation; what it does not support is refused
  by name.
- The GPU code of the solver is in Vitral; rpkCpp has the adapter, the
  options, the orchestration and the gates.
- No `--vulkan*` option remains in rpkCpp, except in the errors that name the
  new spelling.
- The corpus report gives time and memory for each scene, soda included. If
  Phases 5 or 6 are not entered, it gives the measurements that justify it.
- No silent fallback: a missing device, precision or memory ends with a
  message that names it.

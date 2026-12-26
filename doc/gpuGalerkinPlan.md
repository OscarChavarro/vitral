# GPU Galerkin Plan: Jacobi Radiosity on the Device (Vitral + rpkCpp)

Date: 2026-12-26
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

## 1. Architecture

### 1.1 What the GPU computes

Jacobi iteration over frozen link structure is a sparse matrix-vector product
with double buffering: each element gathers contributions from its links,
reading the previous iterate and writing the next, in a fixed summation order
per element, with no atomics. That is the compute kernel.

The adaptive parts — hierarchy construction, refinement, linking, form-factor
evaluation with visibility and quadrature — are where the cost and the
irregularity live. The architecture is therefore **hybrid by phases**:

- CPU builds/refines the hierarchy and the links, as today.
- Tables (elements, links, coefficients per basis type) are uploaded flat,
  structure-of-arrays per coefficient, specialized by basis type
  (constant/linear/quadratic/cubic) as shader variants.
- GPU runs Jacobi iterations to the same stopping criterion and error norm
  as the CPU solver.
- When refinement is due, control returns to CPU with the current iterate;
  new tables are uploaded and iteration resumes. The number of CPU/GPU
  round trips is reported.
- Form-factor evaluation on GPU is a separate, later step, taken only if the
  Phase 0 measurements show it dominates. It is not assumed.

### 1.2 Solution routes

The solver produces a **radiance snapshot**: flat tables (elements, basis
coefficients, face mapping) with a documented layout, the same snapshot the
GPU ray caster already consumes for evaluation. From the snapshot:

- `--gpu-solution-transfer cpu` (route A): read back into CPU structures;
  VRML/.wrl export and every CPU consumer work unchanged.
- `--gpu-solution-transfer gpu` (route B, default when the consumer is a GPU
  renderer): tables stay resident; visualization and GPU raytracing consume
  them in place. Asking for a CPU-only consumer (e.g. VRML export) with route
  B performs the readback explicitly and says so, or ends with a named
  message — Phase 0 decides which, once, for all consumers.

### 1.3 Options (`--gpu-*`, documented in Vitral `doc/gpuCommonOptions.md`)

Common options, defined once in Vitral and reused by every program (rpkCpp
today; povCpp and the simple raytracer adopt the same names):

| Option | Values | Default | Meaning |
|---|---|---|---|
| `--gpu` | flag | off | execute on GPU |
| `--gpu-precision` | `single` \| `double` | `single` | shader number type |
| `--gpu-method` | `gpu-compute` \| `rtx` | `gpu-compute` | how faces are found |
| `--gpu-solution-transfer` | `cpu` \| `gpu` | per consumer | route A or B (section 1.2) |
| `--gpu-device` | index/name | first suitable | device selection |
| `--gpu-memory-limit` | bytes/MB | device capacity | refuse cleanly above this |

rpkCpp renames: `--vulkan` → `--gpu`, `--vulkan-precision` →
`--gpu-precision`, `--vulkan-method` → `--gpu-method`. Help, man text,
scripts and tests are updated in the same commit; the old spellings stop
working and the error message for them names the new spelling.

## 2. Phases

### Phase 0 — Baseline and measurement
- Per scene of the test corpus (including `08_soda`): CPU Jacobi time split
  by phase (hierarchy/refinement, linking, form factors, iteration),
  iteration count to convergence, element/link counts, bytes per link,
  peak CPU memory. This decides where GPU effort goes.
- Decide the route-B consumer rule of section 1.2 and record it.
- Record current `--vulkan*` option surface in rpkCpp for the rename.

### Phase 1 — Option rename and common options document
- Vitral: write `doc/gpuCommonOptions.md` (the table of section 1.3, semantics,
  absence behavior, precision expectations).
- rpkCpp: rename `--vulkan*` to `--gpu*` everywhere (code, help, man,
  scripts, tests). No behavior change; golden images unchanged.

### Phase 2 — GPU memory instrumentation in Vitral
- `cpp/vulkan14` gains a way to measure device memory consumed by the
  process: allocations tracked by the allocator (bytes requested, bytes
  committed, peak), queryable at phase boundaries and printable in reports.
- Where available, cross-check with `nvidia-smi` in agent runs; the
  instrumentation is the portable source of truth (Metal later), `nvidia-smi`
  is corroboration on NVIDIA machines.
- A scene that will not fit is refused **before** allocation, from the table
  sizes, with a message naming required vs available bytes.

### Phase 3 — Jacobi kernel in Vitral's Vulkan library
- Flat element/link/coefficient tables (SoA), upload from the CPU solver
  state, Jacobi gather kernel specialized by basis type and precision,
  stopping criterion and error norm identical to CPU, deterministic summation
  order, no atomics.
- Unit/differential tests in Vitral: GPU iterate vs CPU iterate on small
  hierarchies, double precision bit-comparable, single precision within
  documented tolerance.

### Phase 4 — Hybrid orchestration in rpkCpp
- `GalerkinRadianceMethod` gains the GPU route: CPU refinement/linking,
  GPU iteration, round trips reported; Gauss-Seidel/Southwell with `--gpu`
  refused by name.
- Snapshot production and both routes of section 1.2, including VRML/.wrl
  export from a GPU-computed solution read back to CPU, and GPU-resident
  consumption by the GPU ray caster with no readback.

### Phase 5 — Corpus report: time and memory
For every scene of the test corpus, a comparative table, CPU vs GPU:

| Scene | Elements | Links | Iterations | CPU time | GPU time (upload / iterate / readback) | Peak CPU RAM | Peak GPU RAM | Image vs golden (AE / PSNR / pixels > 1%) |
|---|---|---|---|---|---|---|---|---|

- Both precisions reported; single is the headline, double is the validation
  column.
- `08_soda` and any scene that does not fit are reported with required vs
  available device memory and the refusal behavior, not omitted.
- The report is committed with the phase, with machine and GPU named.

### Phase 6 — Hardening
- Full corpus gates (section 3), absence behavior (no device, no double
  precision support, insufficient memory), documentation updated:
  `doc/gpuCommonOptions.md` final, rpkCpp `doc/vulkan.md` aligned to
  `--gpu-*` naming.

## 3. Gates

Every phase, in every project it touches:

- Compiles with **zero errors and zero warnings**; builds without the GPU
  module still compile and refuse `--gpu` with a named message.
- CPU golden images unchanged. GPU double precision aims at the CPU image
  (AE 0 where current gates achieve it); GPU single precision is measured
  with the similarity metric (AE, PSNR, pixels over 1%) against golden
  images, thresholds frozen after one reviewed difference, loosening only
  with a written reason.
- Convergence is compared, not just images: iteration count and final error
  norm vs CPU, per scene, both precisions.
- Memory is measured, not estimated: peak GPU bytes from the Phase 2
  instrumentation (cross-checked with `nvidia-smi` where available), peak
  CPU RAM, table sizes. A scene that exceeds device memory is refused before
  allocation with required vs available bytes.
- Ownership comments and `Ref` naming follow the Rust preparation
  conventions in new and moved code. Raw pointers with `new`/`delete`, no
  smart pointers, no STL, `java::` layer retained.
- Progress report at each phase end: 🟢/🟡/🔴 table, gate results, time and
  memory tables, decisions for the steering committee.

| Phase | Content | Status |
|---|---|---|
| 0 | Baseline and measurement | 🔴 |
| 1 | `--gpu-*` rename + `doc/gpuCommonOptions.md` | 🔴 |
| 2 | GPU memory instrumentation | 🔴 |
| 3 | Jacobi kernel in Vitral Vulkan library | 🔴 |
| 4 | Hybrid orchestration and solution routes in rpkCpp | 🔴 |
| 5 | Corpus report: time and memory | 🔴 |
| 6 | Hardening | 🔴 |

## 4. Acceptance criteria

- Jacobi Galerkin runs on GPU from rpkCpp with `--gpu`, single precision by
  default, double available for validation; Gauss-Seidel and Southwell remain
  CPU-serial and are refused on GPU by name.
- The GPU solver lives in Vitral's Vulkan library; rpkCpp contains only the
  adapter, options, orchestration and gates.
- Both solution routes work: readback to CPU with VRML/.wrl export unchanged,
  and GPU-resident consumption by visualization/raytracing without readback.
- All user options are `--gpu-*`, documented in Vitral
  `doc/gpuCommonOptions.md`; no `--vulkan*` spelling remains in rpkCpp.
- The corpus report compares time **and** memory per scene, including
  `08_soda`; scenes that do not fit in device memory are refused cleanly with
  numbers, before allocation.
- No silent fallback anywhere: absence of device, precision or memory ends
  with a message naming it.

# Galerkin radiosity on the GPU

The Jacobi iterations of the Galerkin solver run on the GPU with Vulkan 1.4, in
the C++ port. The device computes the links, decides what to refine, transports
the light and keeps the solution; the host keeps the hierarchy. The solver and
its shaders are in Vitral; rpkCpp is the program that uses them, with `--gpu`.
How the modules work is in [vulkan.md](../vulkan.md), and the options are in
[gpuCommonOptions.md](../gpuCommonOptions.md).

## What exists

### In the host (`cpp/base`, `render/globalIllumination/galerkin/refinement`)

| Class | What it does |
|---|---|
| `RefinementWaves`, `RefinementWorker` | Refine breadth first: ask the oracle about every link, then evaluate the candidates that it creates, in blocks. It is valid because a Jacobi iteration only reads the state of its start |
| `RefinementCommit` | Applies the result in parallel, in the order of the serial algorithm |
| `QueuedLinkEvaluator`, `QueuedRefinement` | Interface of a processor that evaluates links, and who feeds it in groups of 32768 pairs and two slots |
| `QueuedLightTransport`, `ResidentTransport` | Interface of a processor that keeps links, hierarchy and radiance, and who sends it what changed |

The waves also serve the CPU, with one thread or many, through
`formFactors/GalerkinBatchedVisibility`. The interfaces name no API, so
another one, such as Metal, can implement them.

### In the device (`cpp/vulkan14`, package `galerkin`)

`VulkanLinkEvaluator` (shadow rays, form factors, error and oracle) and
`VulkanLightTransport` (oracle over the existing links, gather, push and pull).
`GalerkinSolver::setLinkEvaluator` and `setLightTransport` turn them on;
`isSolutionOnDevice` and `readSolution` bring the solution to the host.

### Invariants

- **Double precision is the CPU, bit for bit**, in the coefficients, the
  errors, the visibility and the radiance of `VulkanLinkEvaluatorTest`. Single
  precision is the default.
- **Elements and links do not depend on the number of threads.**
- **The oracle compares areas in double precision** also in single, because
  elements of almost the same area would be subdivided the other way.
- **In single precision a face whose plane passes through an end of a ray does
  not hide it**; rounding would decide it at random.
- **Nothing falls back in silence.** A missing device, precision, method or
  memory ends with a message that names it.

### Performance

Solver, best of several runs on a shared machine: 72 threads (2 x Xeon Gold
6154) against a GeForce RTX 3060 of 12 GB. Scenes of rpkCpp.

| Scene | Links | CPU (s) | Single, `rtx` (s) | Double, `rtx` (s) | Tables, single (MB) |
|---|---|---|---|---|---|
| corridor | 3.5 M | 11.2 | 3.7 | 6.3 | 366 |
| classroom | 4.2 M | 10.2 | 3.5 | 6.2 | 378 |
| soda | 21.9 M | 53.8 | 17.3 | 44.8 | 1 992 |

Single precision is 2 to 3 times faster than the 72 threads. Its images differ
from those of the CPU in few pixels: at most 0.035 % of them by more than 1 %.
Opening the device takes 0.5 to 1 s, so small scenes gain nothing.

## Limits

- Only `jacobi` and `parallel-jacobi`, with isotropic clusters. Gauss-Seidel and
  Southwell are serial by nature and stay on the CPU. Other clusters, shaft
  culling, importance and solving without clusters are refused by name.
- **The host is the bound**: in soda the device works 6 of the 17 seconds. The
  rest is storing the links, their lists and the walk of the hierarchy.
- The host keeps its copy of the links, so its memory does not go down; a run
  with the GPU takes about 0.8 GB more.
- In double precision `rtx` can hit a face that the CPU discards by its box, in
  about one ray of ten million. In `gpu-compute` a few rays of the classroom
  differ too; the cause is not known.
- The clustered gathering has no stopping criterion: a run ends at
  `--iterations`.

## Future work

1. **Less work in the host.** Profile soda after `RefinementCommit` and reduce
   the storage of links and of the lists of each receiver, or subdivide the
   hierarchy on the device. Check: the same elements and links as the CPU in
   double precision, and less solver time in soda.
2. **Show the solution without reading it back.** The tables on the device
   can feed a raster or a raytracer (`getRadianceDescriptor`); today only the
   ray casting of rpkCpp uses them. It needs the radiosity provider of
   [commonMaterialPlan.md](commonMaterialPlan.md).

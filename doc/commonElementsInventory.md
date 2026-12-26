# Common elements of povCpp and rpkCpp: inventory and proposal

Phase 0 of the transversal plan that moves common elements from povCpp and
rpkCpp into Vitral, 2026-12-26. The steering committee approved the list of the
section *Proposal* that day. What it leaves out (pixel filters, bounds with
infinite sides, CSG) is reviewed in phase 7, after the moves.

## Method

- Classes: every `.h`, `.cpp` and `.txx` of `povCpp/src` (334 files, 32284
  lines) and of `rpkBase`, `rpkVulkan` and `RenderparkApplication` of rpkCpp
  (352 files, 36804 lines), compared by name with `cpp/base` and
  `cpp/vulkan14`. No class name is repeated: the copies that exist are of
  GLSL. For each class, its lines, its users and the classes of its own
  project that it includes (none = semantically neutral candidate).
- Shaders: the 22 of rpkCpp (3828 lines) and the 4 of povCpp (935) were
  counted; the modules named by the plan were read whole.
- CSG: a temporary copy of povCpp that counts the leaves of each solid, over
  its 108 test scenes, and a benchmark of the three GPU evaluators over equal
  solids.

## The gates work today

| Program | Gate | Result on 2026-12-26 |
|---|---|---|
| povCpp | `scripts/testVulkan.py`, single precision | 108 of 108 scenes within their limits, 106 s |
| rpkCpp | cases 10 and 11 at 1920x1080, double precision, `gpu-compute` and `rtx`, against the golden images | AE 0 in the four |
| Vitral | `checkSimilarity.sh`, `vitral_vulkan14_tests` | not run in this phase |

rpkCpp has no script for its GPU gate: `doc/vulkan.md` describes comparisons
made by hand. Phase 1 needs that script first.

## Candidates

Lines are those that leave the protein. Reuse: 3 = another program would use
it now, 1 = only a plausible future one. Neutrality: 3 = no semantics of the
protein, 2 = parameters to extract, 1 = mixed.

| Candidate | Lines | Users today | Reuse | Neutral | Risk | Gate |
|---|---|---|---|---|---|---|
| 2.1 `planarFaces.glsl`, `addFace` | 207 + 20 | the 4 stages of rpkCpp | 1 | 2 | low | AE 0, and a differential test |
| 2.2 `faceHierarchy.glsl`, `faceRayQueries.glsl`, `RpkVulkanFaceAccelerationStructure` | 251 + 135 | the 4 stages of rpkCpp | 1 | 3 | low | AE 0 in both methods |
| 2.3 `rand48.glsl`, `splitMix64.glsl` | 128 | 1 and 2 stages | 2 | 3 | low | AE 0 (cases 10 and 13), test bit by bit |
| 2.3 `pixelFilters.glsl` | 60, and 123 of C++ | ray matting | 1 | 3 | low | AE 0 (case 10) |
| 2.4 `scatteringArithmetic.glsl`, `phongScattering.glsl` | 332 | 3 stages | 2 | 2 | medium | AE 0 (case 13), means (case 12) |
| 2.5 `cameraRays.glsl`, part of `pathArithmetic.glsl` | 47 + 30 | the 4 stages | 2 | 2 | low | AE 0 |
| 2.6 `galerkinBasis.glsl` and its generator | 49 + 91 | ray casting | 1 | 3 | none | `--check`, AE 0 (case 11) |
| 2.7 `VulkanPovrayBounds`, `ofQuadric`, `ofHalfSpace` | 192 + 75 | povCpp | 2 | 3 | low | povCpp gate |
| 2.8 condition programs | about 15 of GLSL | povCpp | 2 | 1 | high | see below |
| 2.9 pipeline cache | 27 | povCpp | 3 | 2 | low | povCpp gate |
| 2.10 similarity harness | about 110 | all, by separate tools | 3 | 2 | medium | same verdicts before and after |
| 2.11 device wrapper | about 100 | both | 3 | 2 | low | both gates, build without Vulkan |
| 2.12 packing helpers | 0 | - | - | - | - | - |

## Corrections to the plan

1. **2.1, the other consumers.** The faces of `PolyhedralBoundedSolid` and the
   polygonal fallback are already traced on the GPU: `polygonMesh.glsl` takes
   polygons of any number of sides with holes. `PlanarFaceTable` only has
   triangles and quadrilaterals, and gives their bilinear parameters. No
   program waits for it; its value is that Vitral has the GPU side of a class
   that it already owns.
2. **2.1, the layout.** `planarFaces.glsl` reads its faces after the camera of
   rpkCpp (`FACE_NUMBERS = CAMERA_NUMBERS`) and from `integers[0]`. The module
   has to take the place of its table from the program.
3. **2.2, ties.** At equal distances the face hierarchy takes the last face
   visited, its hardware variant the last of the table, and
   `sceneTraversal.glsl` the first body. The three rules define images and are
   kept: the face hierarchy cannot be merged with the scene one.
4. **2.3, pixel filters.** Their CPU version is not in Vitral but in rpkBase
   (`raycasting/common/*Filter`), in the four ports. Moving the shader alone
   would separate it from what it copies; moving both is a change of four ports.
5. **2.4.** `phongScattering.glsl` reads the bindings of rpkCpp
   (`shadingNumbers`) and has neither textures nor transmission, which its host
   refuses. It moves with an accessor for the material and with that limit
   written at its top. Its packing (`RpkVulkanPathTables::addMaterial`) goes with it.
6. **2.5, one camera.** There are three definitions of the primary ray (rpkCpp,
   povCpp, `whitted.glsl`) with different operations and normalizations.
   One definition would change images. The rpkCpp one moves as the copy of
   `CameraRaySampler::generateDirection` that it is; the others stay. Of
   `pathArithmetic.glsl`, `epsilon()` and `leavingExclusions` are of rpkCpp.
7. **2.7 is not of Vulkan.** The class of bounds with infinite sides uses only
   `cpp/base`, so by the parity rule it needs four ports and their tests:
   Vitral would grow by several times the 267 lines removed.
8. **2.9 is mostly done.** `VulkanSession::loadPipelineCache` and
   `savePipelineCache`, and the variants of `vulkanShaders.cmake`, are in
   Vitral. What is left is choosing the file of the cache (`getCachePath`) and
   the suffix of a variant.
9. **2.11.** `VulkanSession` is already the session. What is repeated is
   opening it with a precision and a method and creating a pipeline over the
   scene bindings (`RpkVulkanDevice`, `VulkanPovrayRaytracer`,
   `VulkanSimpleRaytracer`). The *absent* classes implement the interface of
   each protein, with its types: they are a pattern to document, not code to move.
10. **2.12 is done.** `VulkanGeometryTables`, `VulkanTableBuffers`,
    `VulkanSceneBuffers`, `VulkanBodyIndex`, `VulkanReadbackBuffer` and
    `VulkanRowSubmitter` are in Vitral and both proteins use them. Neither has
    a helper of its own for alignment, layout or upload.

## CSG: condition programs against `body.glsl`

| | Roth (Vitral) | Crossing membership (Vitral) | Conditions (povCpp) |
|---|---|---|---|
| State of a ray | up to 64 crossings, a bit per leaf | the same | the current crossing |
| Limit | 32 leaves | 32 leaves | none |
| Coincident faces | defined: they change together | rounding decides | rounding decides; a tolerance of 0.001 |
| Placement in the scene | one body | one body | a body per surface, each with its box |
| Interior test of the leaves | crossings of the ray | `geometryClassify` | `bodyContains`, with the rules of POV |

The 108 test scenes of povCpp have 660 solids in 76 scenes. 9 solids of 5
scenes have more than 32 leaves (`spline` 430, `ntreal` 400, `ionic5` 41,
`snail` 37, `chess` 33): the evaluators of Vitral cannot trace them.

Time of 2^20 rays against one solid, single precision, RTX 3060, best of 9
(ms). The bodies of povCpp are tested one by one, without its hierarchy,
which would favor it in a scene:

| Solid | Leaves | Roth | Membership | Conditions |
|---|---|---|---|---|
| sphere cut by planes | 8 | 2.40 | 2.51 | 2.51 |
| | 32 | 60.9 | 28.8 | 29.6 |
| | 128 | - | - | 331 |
| union of spheres | 8 | 0.97 | 0.46 | 0.38 |
| | 32 | 6.71 | 2.53 | 1.03 |
| | 128 | - | - | 3.54 |
| sphere minus spheres | 8 | 1.10 | 1.87 | 1.73 |
| | 32 | 18.3 | 33.1 | 33.7 |
| | 128 | - | - | 435 |

In double precision with 16 leaves Roth takes about a third of the time of the
other two in intersections and differences, and the same in unions.

The answers: up to 0.6 % of the rays differ between povCpp and Vitral, all
from the rule of POV that ignores grazing rays. Without that rule and the
minimum distance of 0.001, one ray differs among all the comparisons, and only
against Roth. **The conditions are the crossing membership evaluator without
its storage**, plus the rules of POV.

Proposal: keep both, with these domains documented, and close phase 6. The
part without POV semantics is a loop of about 15 lines, so nothing
would leave povCpp. Removing the limit of 32 leaves from the crossing
membership evaluator of Vitral with the same idea is worth doing, but it is a
new capability of Vitral with its own tests, not a move.

## Proposal

Ordered list for approval:

1. A script for the GPU gate of rpkCpp, and the frozen reference images of the
   three programs.
2. 2.1 and 2.2, with the acceleration structure of the faces.
3. 2.3 without the pixel filters, 2.4, and 2.5 without a common camera.
4. 2.6.
5. 2.9 and 2.11 together, as one small device wrapper with cache and variants.
6. 2.10: one comparison tool with the metrics of the three (AE, PSNR, RMSE, %
   of pixels over 1/255, 8/255 and 1 %); each program keeps its limits file.

Decided by the committee, because they need four ports:

- 2.3 pixel filters, GLSL and CPU: proposed to stay in rpkCpp.
- 2.7 bounds with infinite sides: proposed to stay in povCpp until a second
  program needs them.

Out: 2.8 (documented domains) and 2.12 (already in Vitral).

With this list about 1350 lines leave rpkCpp and about 190 leave povCpp (cache,
half of the wrapper, harness): the sum of the *Lines* column, an estimate.

## Phase 7: what was left out

Approved and executed on 2026-12-26.

**CSG: done.** `body.glsl` traces constructive solids of any size. Up to 32
leaves nothing changed. Above, each evaluator has a version that keeps the
crossings of one leaf only: `isKeptAt` asks the conditions of the crossing
membership at each crossing, and `isSolidBoundary` evaluates the expression at
both sides of it, which gives the answer of Roth also where faces coincide. The
constant `CSG_BODIES` compiles them only for the scenes that need them. The
rules of POV stay in povCpp, whose solids do not use this code.

Time of 2^20 rays against one solid, single precision, RTX 3060, best of 9,
with other jobs in the machine (ms):

| Solid | Leaves | Roth | Membership | Conditions (povCpp) |
|---|---|---|---|---|
| sphere cut by planes | 32 | 61 | 29 | 30 |
| | 64 | 154 | 91 | 100 |
| | 128 | 586 | 355 | 362 |
| union of spheres | 64 | 166 | 2.1 | 1.9 |
| | 128 | 658 | 4.0 | 3.5 |
| sphere minus spheres | 64 | 224 | 117 | 127 |
| | 128 | 908 | 428 | 451 |

The cost grows with the square of the leaves. For large unions seen from
outside `CROSSING_MEMBERSHIP` is the evaluator to choose: it never tests the
crossings of a union.

**Bounds with infinite sides: measured, not moved.** The 31 scenes of
`etc/geometry/mitscenes` have 152 bodies. All their 9 constructive solids
already have a finite box, because `CsgSolidBounds` takes the one of any
bounded operand. The 13 unbounded bodies are half spaces, open quadrics and a
polynomial surface that no operand cuts: they are infinite, and the class
would give a finite box to none of them. It stays in povCpp, where the usual
solid is an infinite quadric cut by planes.

The measurement found 4 finite bodies without a box, one each of `Torus`,
`PolyhedralBoundedSolid`, `QuadMesh` and `TriangleMeshGroup`: these classes did
not implement `getBounds`. They do now, in the four ports
(`FiniteBodyBoundsTest`), and the 13 bodies that stay out of the hierarchy are
all infinite.
`Arrow`, `VoxelVolume`, `ParametricBiCubicPatch`, `TriangleStripMesh`,
`FunctionalExplicitSurface`, `Polygon2D` and `ParametricCurve`, which these
scenes do not have, had the same gap and give their box too: no concrete
geometry is left without it.

**Pixel filters: they stay in rpkCpp.** The classes of the four ports and the
shader move together, as the first step of the work, when the raytracers of
Vitral take several samples per pixel. Now they take one, and povCpp has the
antialiasing of POV.

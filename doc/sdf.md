# Signed Distance Fields Plan: Raymarching of the Volumes (C++ port)

Date: 2026-12-27. Branch: `sdf`, created from `main` at `de605d5f2`.
State: phases 0 to 17 are done, with the user's decisions of section 2; phase 18
is next.

## 1. Goal

1. Every solid of `environment/geometry/volume` can tell the signed distance
   from a point to its surface.
2. The Scene Editor has two more render modes: **SDF in the CPU** and **SDF in
   the GPU** (Vulkan 1.4). Both draw the existing scenes by raymarching,
   starting with `etc/geometry/mitscenes/balls.ray`.
3. **The implementation follows the history of the field**: each technique
   enters in the order in which it was published, and is compared with the one
   before it.

Only the C++ port changes. The others follow when everything works in C++.

## 2. Decisions of the user (2026-12-27)

1. Half-spaces are drawn (`PlanarHalfSpace`, `InfinitePlane`): they have a
   positive, zero or negative distance.
2. Shadows, reflection and refraction are wanted, each one as its own phase.
3. `VoxelVolume` looks as its distance function defines it, possibly with
   smoothed edges.
4. A cone without its caps is a 2D object and is ignored. An infinite cone is
   the exception: it divides space, so it is treated as in decision 1.
5. The GPU mode does not have to be interactive. It is implemented first, then
   measured, and its use is decided with the numbers.
6. The plan advances in the order of publication. The code cites its sources
   where it uses them, and the cited papers are copied to `doc/references`.
7. Each finished phase is committed in the branch `sdf`, without asking again.
   The message is a single line, with no authorship lines. **Nothing goes to
   `main`**: no merge, no commit and no push there.
8. Each solid is compared in raytracing scenes of its own, and new scenes are
   created where they are missing. A scene with any object that has no distance
   is not used to compare.

## 3. Rules of the historical development

- **A technique enters in the year of the paper used as its source.** When an
  older idea is only useful together with a later one, it enters with the later
  one and both are cited.
- **Nothing is replaced.** Each marching method stays selectable (an
  enumeration, `RaymarchingMethod`), so the same image can be made with the
  method of 1989 and with that of 2020.
- **Each phase reports against the previous one**: time, steps per ray,
  distance evaluations, rays that reached the step limit, and pixels that
  differ from the analytic raytracer. The table goes in section 9.
- **A later method that is not better is reported as such.** It stays, but the
  default is the best one measured.

### Citations

- The header of each file that implements a paper has the `References:` block
  that Vitral uses, with the key, the full citation and
  `PDF: doc/references/[KEY]_*.pdf`. Comments point to the section, figure or
  equation used. GLSL files follow the same rule.
- Where the code departs from the paper, the comment says so.
- A paper is copied to `doc/references` in the phase whose code first cites it,
  keeping its file name.
- Evident facts are not cited: the distance to a sphere, to a plane or to a
  segment, or central differences.

## 4. Design

### 4.1 Distance query

`Geometry::signedDistance` and `Geometry::getSignedDistanceQuality`, virtual,
with `Unsupported` as the default. They are in `Geometry` because
`InfinitePlane` is a `HalfSpace` and not a `Volume`. In local coordinates:

- Negative inside, zero on the surface, positive outside.
- Its absolute value never exceeds the real distance: the "signed distance
  bound" of [HART1996a], definition 2.
- Each geometry declares `Exact`, `Bound` or `Unsupported`
  (`SignedDistanceQuality`); an unsupported one gives NaN.
- `const` and without scratch in the object, so many threads can share it.

A geometry without a distance is not drawn, and the editor lists what it left
out: open cones, meshes, patches and other surfaces.

### 4.2 Shading

The nearest hit search is separated from the shading of `SimpleRaytracer`:
`SceneIntersector` answers the nearest hit, the surface data of a hit and the
light that crosses the bodies towards a point. `PreparedSceneIntersector` is the
one of raytracing, and raymarching adds another. Each `SimpleRaytracer` creates
its own through a `SceneIntersectorFactory`, so an intersector belongs to one
thread. Both renderers share materials, lights and recursion, so the differences
between their images come only from the intersection.

`SimpleRaytracer` has switches for shadows, reflection and refraction, enabled
by default, and raymarching uses all of them. The offline program has `--[no-]shadows`, `--[no-]reflection` and
`--[no-]refraction`, to compare one effect at a time.

### 4.3 Scene Editor

- The bodies ask their geometry with the point in its coordinates
  (`SceneSolid::signedDistance`), and those without a distance are listed in the
  console of the editor.
- `Viewport` gets `RENDER_MODE_CPU_SDF` and `RENDER_MODE_GPU_SDF`, with
  commands, menus, translated texts and MCP names (`cpu_sdf`, `gpu_sdf`).
- Serial or parallel is a number of threads, and the marching method is an
  option of the mode. Neither is another render mode.

### 4.4 GPU

Compute shaders with one GLSL file per solid in `etc/vulkanShaders/sdf`, using
the scene tables, camera rays and shading that exist. Vulkan code stays in
`cpp/vulkan14`.

## 5. The solids and when each one enters

| Solid | Source of its distance | Quality | Phase |
|---|---|---|---|
| `Sphere` | Evident | Exact | 1 |
| `PlanarHalfSpace`, `InfinitePlane` | Evident | Exact | 1 |
| `QuadricSurface`, `PolynomialSurface`, `BlobSolid` | Lipschitz bound of the field, [KALR1989] | Bound | 4 |
| The same three | Gradient bounded by intervals, [MITC1990] | Tighter bound | 5 |
| `Sphere` with non-uniform scale | Smallest scale factor, [HART1996a], appendix E | Bound, convex | 6 |
| `Torus` | [HART1996a], appendix A | Exact | 6 |
| `Cone` with all its caps | Its profile, as [HART1996a], appendix A | Exact | 6 |
| `Box`, `Tube`, `Prism`, `Arrow` | Profile and extrusion | Exact | 6 |
| `HeightFieldSolid` | Maximum slope as Lipschitz constant, [HART1996a], theorem 1 | Bound | 6 |
| CSG bodies | Minimum and maximum, [HART1996a], 2.5 | Bound | 6 |
| `VoxelVolume` | Distance transform [ROSE1966], [JONE2006]; trilinear field [FRIS2000] | Bound | 10 |
| `PolyhedralBoundedSolid` | Nearest face; sign by [BAER2005] | Exact | 11 |

- `Cone` cannot be infinite: it rejects a height that is not finite. The infinite
  cone is a `QuadricSurface`, with the bound of all of them
  (`sdf/cones.ray` has one).
- The distance transform of [ROSE1966] is two-dimensional and counts steps
  between neighbors, which can exceed the Euclidean distance. The 3D transform
  must be exact, or be divided by its error, to remain a bound. Trilinear
  interpolation also needs a correction.
- With a non-uniform scale, the other solids multiply by the smallest scale
  factor: a bound ([HART1996a], appendix E).

## 6. Phases

Each phase ends with its tests passing, its measurements in section 9, and one
commit in the branch `sdf` (decision 7).

| Phase | Year | Content | Source |
|---|---|---|---|
| 0 | | Baseline of the current CPU and GPU raytracers; separation of the shading; distance query | |
| 1 | 1989 | **Fixed-step marching**, serial, with `Sphere` and half-spaces. `balls.ray` to a file, then the CPU mode in the Scene Editor | [PERL1989] 3.1 |
| 2 | 1989 | **Unbounding spheres**: steps of the size of the distance, with a minimum step and a tolerance that grows with the distance to the eye | [HART1989b] 3.1, 3.2, 4.2 |
| 3 | 1989 | **Parallel CPU**. Both papers of 1989 already divided the image among 64 processors | [HART1989b], [PERL1989] |
| 4 | 1989 | **Guaranteed intersections**: Lipschitz constants, space pruning, isolation and refinement of roots | [KALR1989] |
| 5 | 1990 | **Interval arithmetic** for the same solids, on the `encloseField` that `ImplicitSolid` has | [MITC1990] |
| 6 | 1996 | **Sphere tracing**: convergence and maximum distance, the rest of the closed solids, transformations and CSG | [HART1996a] |
| 7 | | **Shadows** | See below |
| 8 | | **Reflection** | See below |
| 9 | | **Refraction**, with rays that travel inside the solids | See below |
| 10 | 2000 | **Sampled fields**: `VoxelVolume` | [FRIS2000], [ROSE1966], [JONE2006] |
| 11 | 2005 | **Polyhedra**: `PolyhedralBoundedSolid` | [BAER2005] |
| 12 | 2011 | **GPU**: the solids and methods of phases 1 to 11 in Vulkan, and the GPU mode in the Scene Editor | [REIN2011] |
| 13 | 2014 | **Enhanced sphere tracing**: over-relaxation, choice of the hit by its size on the screen, offset of secondary rays by the distance | [KEIN2014] |
| 14 | 2018 | **Steps for almost planar surfaces** | [BALI2018] |
| 15 | 2020 | **Segment tracing**: Lipschitz bounds local to a segment of the ray, for blobs and CSG | [GALI2020] |
| 16 | 2022 | **Voxels solved analytically**, with a hierarchy and the ray tracing hardware | [HANS2022] |
| 17 | 2025 | **Pruning of CSG trees** by region | [BARB2025] |
| 18 | | Measurements of all methods, choice of the default, documentation, and plan for the other ports | |

**Phase 6 is large** and has its own order: first the marcher; then torus,
cones and boxes; then the rest and CSG; last, the improvements of
[HART1996a] 2.6 (bounding volumes, triangle inequality, convexity), each one
measured. Convexity matters for `balls`: the paper notes that rays parallel to
the ground otherwise advance by constant steps.

**Phases 7 to 9 have no single year.** Shadows, reflection and refraction by
recursive rays are older than raymarching, and `SimpleRaytracer` already does
them. They come after 1996 because they need reliable distances near the
surface where the secondary ray starts. They begin with a fixed offset;
[KEIN2014] 3.3 improves it in phase 13. Phase 7 makes hard shadows, equal to
those of the raytracer. The soft shadows of [REIN2011], optional in phase 12, are
not made.

**From phase 13 on**, each technique is made in the CPU and in the GPU, except
the ray tracing hardware of phase 16.

## 7. References

The source folder has 30 papers. These are used, and are copied to
`doc/references` in the phase indicated:

| Key | Phase | Size (MB) |
|---|---|---|
| [PERL1989], [HART1989b] | 1, 2 | 2.9, 2.8 |
| [KALR1989] | 4 | 2.9 |
| [MITC1990] | 5 | 5.3 |
| [HART1996a] | 0 | 0.4 |
| [ROSE1966], [FRIS2000], [JONE2006] | 10 | 2.1, 0.5, 2.3 |
| [BAER2005] | 11 | 0.5 |
| [REIN2011] | 12 | 4.4 |
| [KEIN2014] | 13 | 5.9 |
| [BALI2018] | 14 | 2.4 |
| [GALI2020] | 15 | 3.5 |
| [HANS2022] | 16 | 49.7 |
| [BARB2025] | 17 | 9.4 |

Together they add about 95 MB to a folder of 242 MB; [HANS2022] is half of it.

These are neither copied nor cited, unless the code ends up using them:

- **Volumes and densities, without a surface to intersect**: [KAJI1984],
  [LEVO1988].
- **Shapes that Vitral does not have**: [BLIN1982] (Gaussian blobs; those of
  Vitral are polynomials), [BLOO1991], [SEYB2019] (deformations), [BALI2019]
  (offsets).
- **From fields to meshes**: [LORE1987], [JU2002a].
- **Reconstruction from measurements**: [HOPP1992], [CURL1996], [NEWC2011].
- **Fields that evolve, or other ways to compute and store them**: [OSHE1988],
  [SETH1996], [SIGG2003a], [MUSE2013].

`sdf.md` of that folder also lists Danielsson (1980) and Maurer (2003), with
Euclidean distance transforms, but their PDFs are not there. One of them may be
needed in phase 10.

## 8. Verification

For each solid, with random points and rays:

- **Sign**: agrees with `classifyPoint` away from the surface.
- **Never overestimates**: from any point and in any direction, the first hit
  of the analytic raytracer is not closer than the distance given.
- **Lipschitz**: two points do not differ in distance by more than their
  separation.

For each image, the same scene is made with the analytic raytracer, and the
different pixels and their maximum difference are recorded. Limits are set
after the first measurements. Two exceptions: fixed-step marching may miss thin
parts, which is the known defect of that method and is recorded; and
`VoxelVolume` has another shape by decision 3, so it is checked against its own
field and by the user's review.

The parallel image must equal the serial one pixel by pixel. The complete test
suite and both modes of the x86_64 kernel must pass, because the kernel
compiles `cpp/base/src/main`.

## 9. Measurements

Filled by each phase. Machine: two Intel Xeon Gold 6154 (36 cores, 72 threads)
and one NVIDIA GeForce RTX 3060. It is shared with other work (load average
between 45 and 80), so the times are indicative: the minimum of the runs, and
the difference between methods only counts when it is larger than the noise.

### Phase 0: baseline

Raytracers before any distance, 2026-12-27. The CPU images are the golden
images of `RaytracingOfflineExample`; its times come in steps of about 50 ms
with `--parallel`. The GPU is `VulkanWhittedRaytracer --method gpu-compute`,
one frame, without the preparation of its shaders; the last two columns compare
its image with that of the CPU.

| Scene | Size | CPU parallel (s) | GPU (s) | PSNR (dB) | Pixels over 1/255 |
|---|---|---|---|---|---|
| `balls` | 1920 x 1080 | 0.205 | 0.0323 | 67.5 | 0.0013 % |
| `balls_torus` | 1280 x 720 | 0.605 | 0.0828 | 67.1 | 0.0021 % |
| `csg_lens` | 640 x 480 | 1.005 | 0.0038 | 82.0 | 0.0010 % |
| `glass_lens` | 640 x 480 | 0.054 | 0.0029 | 89.4 | 0.0010 % |
| `blob_molecule` | 640 x 480 | 0.404 | 0.0035 | 84.0 | 0.0039 % |
| `quadric_pair` | 640 x 480 | 0.054 | 0.0046 | 70.6 | 0.0010 % |
| `performanceTest` | 640 x 480 | 0.054 | 0.0033 | 103.0 | 0.0000 % |
| `cow` (not used later) | 320 x 320 | 0.305 | 0.0026 | 74.1 | 0.0361 % |

With one thread, `balls` takes 5.97 s and `balls_torus` 16.7 s.

The separation of the shading changes no pixel: 124 of 124 golden renders are
equal, serial and parallel. Its cost is one virtual call per ray: 0.4 % more
instructions in `balls` and 0.1 % in `balls_torus`. The cycles of 18 alternated
runs show no difference above the noise (`balls_torus`: median 43.0 G before and
43.1 G after; `balls`: minimum 12.1 G before and 11.8 G after, median 16.5 G
and 17.7 G, with runs from 12 G to 22 G).

### Phase 1: fixed step (1989)

One thread, without shadows, reflection or refraction in either renderer.
`RaytracingOfflineExample --raymarching fixed-step --raymarching-step SIZE`
against `--no-secondary-rays`; one run of each, with other renders at the same
time. The automatic step is 1/32 of the smallest side of the smallest body (since
phase 4, a body without a box counts as one with sides of 1).
Each body is marched only inside its box, so the steps and the distance
evaluations are almost the same number.

| Scene | Step | Raytracing (s) | Marching (s) | Steps per ray | Rays at the limit | Pixels over 8/255 | PSNR (dB) |
|---|---|---|---|---|---|---|---|
| `balls` | automatic, 0.0104 | 2.24 | 3.21 | 18.4 | 0 | 0.739 % | 43.1 |
| `balls` | 0.02 | | 2.87 | 10.3 | 0 | 3.280 % | 37.4 |
| `balls` | 0.04 | | 2.75 | 5.9 | 0 | 8.374 % | 30.9 |
| `performanceTest` | automatic, 0.00625 | 0.042 | 0.039 | 0.02 | 0 | 0.001 % | 72.2 |
| `performanceTest` | 0.04 | | 0.039 | 0.004 | 0 | 0.026 % | 57.0 |
| `sdf/halfspace` | 0.02 | | 9.71 | 1297 | 15213 | 1.586 % | 38.1 |
| `sdf/halfspace` | automatic, 0.025 | | 8.02 | 1134 | 14229 | 1.299 % | 38.4 |
| `sdf/halfspace` | 0.04 | | 6.26 | 872 | 12797 | 0.981 % | 38.1 |

What the images show:

- **Bands.** The hit is up to one step behind the surface, so the shading of a
  sphere changes in concentric rings. They get weaker with a smaller step, and
  do not disappear: the method does not refine the position.
- **Missed edges.** Where a ray crosses a sphere for less than a step, it may
  pass through. These are the few pixels with a large difference.
- **The horizon.** A half-space has no box to end the march, so the rays that
  do not hit it, or hit it far away, use the 10000 steps. There a smaller step
  is worse, because the limit is reached closer to the eye.

`balls` has no such problem because its ground is a sphere, with a box. The
scenes with other solids (`halfspace_sloped`, which has a box) are not compared
until their distances exist.

### Phase 2: unbounding spheres (1989)

The same conditions: one thread, no shadows, reflection or refraction. The
machine had other work, so the times (first of three runs) are orientative and
the CPU cycles (user mode, best of three) are the ones to compare. The
automatic tolerance is a tenth of a pixel, as the paper suggests.

| Scene | Method | Time (s) | Cycles (10^9) | Steps per ray | Rays at the limit | Pixels over 8/255 | PSNR (dB) |
|---|---|---|---|---|---|---|---|
| `balls` | raytracing | 2.75 | 4.45 | | | | |
| `balls` | fixed step | 3.28 | 6.37 | 18.4 | 0 | 0.739 % | 43.1 |
| `balls` | unbounding spheres | 3.93 | 6.61 | 13.3 | 0 | 0.038 % | 41.2 |
| `sdf/halfspace` | raytracing | 0.46 | 0.53 | | | | |
| `sdf/halfspace` | fixed step | 11.28 | 15.49 | 1134 | 14229 | 1.299 % | 38.4 |
| `sdf/halfspace` | unbounding spheres | 1.74 | 2.34 | 90.2 | 162 | 0.023 % | 44.6 |

The tolerance in `balls`, with `--raymarching-clarity` and its exponent:

| Tolerance at distance d | Steps per ray | Pixels over 8/255 | PSNR (dB) |
|---|---|---|---|
| automatic | 13.3 | 0.038 % | 41.2 |
| 0.001 (constant) | 9.5 | 0.295 % | 32.4 |
| 0.001 d | 6.8 | 0.993 % | 28.0 |
| 0.01 d | 3.0 | 15.138 % | 18.6 |

What they show:

- **No bands, no missed edges.** The error of the position is the tolerance and
  not the step.
- **Outlines grow.** A ray that passes a body closer than the tolerance takes it
  as hit, so the pixels that differ are on the outlines. There the difference is
  large, which is why the PSNR of `balls` is not better with 20 times fewer
  different pixels.
- **The horizon returns.** A half-space takes 12 times fewer steps than with the
  fixed step. The rays that still reach the limit are almost parallel to a
  plane: their distance does not change, and neither does their step.
- **`balls` is not faster**, with 28 % fewer steps and 5 % fewer instructions.
  The boxes had already removed most of the empty space that this method skips,
  and each step does more work. The share of each cause was not measured.

It is the default method. A ray without a hit in a body without a box ends at
10^6 units.

### Phase 3: parallel CPU (1989)

`ParallelRaymarcher` gives to `ParallelRaytracer` the intersector of
raymarching, so both renderers divide the image in the same way: bands of rows,
and each thread takes the next pending one. The editor uses it, and
`RaytracingOfflineExample` with `--parallel` and `--threads`.

The image, the depth, the steps and the distance evaluations are equal to the
serial ones with 1, 2, 7 and 72 threads, with both methods.

Times in seconds: minimum of 12 images (2 for one and two threads, 3 for the
fixed step in `sdf/halfspace`), with the threads already created and without
progress in the console, no shadows, reflection or refraction.

| Scene | Method | 1 | 2 | 4 | 8 | 18 | 36 | 72 |
|---|---|---|---|---|---|---|---|---|
| `balls` | raytracing | 7.641 | 4.701 | 1.504 | 0.759 | 0.560 | 0.334 | 0.229 |
| `balls` | fixed step | 7.590 | 5.398 | 1.531 | 1.275 | 0.338 | 0.324 | 0.226 |
| `balls` | unbounding spheres | 15.162 | 7.201 | 1.906 | 1.074 | 0.530 | 0.341 | 0.285 |
| `sdf/halfspace` | raytracing | 0.954 | 0.556 | 0.207 | 0.099 | 0.064 | 0.040 | 0.029 |
| `sdf/halfspace` | fixed step | | | | 1.623 | 0.892 | 0.470 | 0.443 |
| `sdf/halfspace` | unbounding spheres | 1.970 | 0.976 | 0.462 | 0.212 | 0.096 | 0.072 | 0.062 |

**These times do not measure the scaling.** Other programs were using the whole
machine (load average between 113 and 131 for 72 threads), and the times of one
and two threads are up to four times those of phase 2. They only show that the
image takes a fraction of a second with all the threads. The scaling has to be
measured again with the machine free, at the latest in phase 18.

### Phase 4: guaranteed intersections (1989)

By request of the user, the phases from this one on only prove that the results
are right. The times are left for one pass over all the methods, when the
machine is free.

`QuadricSurface`, `PolynomialSurface` and `BlobSolid` have a distance, a bound
obtained from `LipschitzField`: how fast the field and its gradient change
inside a ball. The method `guaranteed-intersections` uses the same bounds to
discard the empty space of each body (`SurfaceOctree`) and to isolate the
first crossing of the ray (`LipschitzRaySearch`).

Steps per ray and pixels that differ by more than 8/255 from the raytraced
image, of 307200 (2073600 in `balls`):

| Scene | Fixed step | | Unbounding spheres | | Guaranteed | |
|---|---|---|---|---|---|---|
| `balls` | 18.4 | 15318 | 13.3 | 793 | 2.9 | 0 |
| `quadric_ellipsoid` | 551 | 214 | 21.0 | 124 | 2.2 | 0 |
| `quadric_rotated_ellipsoid` | 552 | 87 | 21.0 | 108 | 2.1 | 0 |
| `quadric_pair` | 559 | 213 | 20.7 | 125 | 2.0 | 0 |
| `quadric_cylinder` | 1389 | 116 | 32.8 | 150 | 12.5 | 0 |
| `quadric_hyperboloid` | 981 | 254 | 33.3 | 126 | 11.2 | 0 |
| `quadric_paraboloid` | 1120 | 0 | 32.3 | 106 | 11.6 | 0 |
| `quadric_saddle` | 1068 | 373 | 35.2 | 117 | 10.9 | 0 |
| `sdf/polynomial` | 785 | 2340 | 67.2 | 281 | 33.2 | 0 |
| `sdf/blob` | 608 | 1860 | 42.2 | 86 | 1.7 | 6 |
| `sdf/halfspace` | 1134 | 3992 | 90.2 | 72 | 1.2 | 1 |

- **The guaranteed images are equal to the raytraced ones**, with no pixel that
  differs even by 1/255, in the nine scenes with a 0.
- **The 6 pixels of `sdf/blob` are errors of the raytracer.** They are rays that
  graze the surface: the closed solution of the quartic misses four crossings
  where the field does change of sign, and gives two where it does not.
- **The pixel of `sdf/halfspace`** is a hit at two million units, and the rays
  end at one million.
- A step of this method costs more than one of the others: it computes the
  field, its gradient and both bounds.
- The bodies without a box have no octree, and the whole ray is one segment.
  This gives the larger numbers of steps of the open quadrics and the
  polynomial.
- The number of initial subdivisions (`--raymarching-pruning`) does not change
  the image.

A body with a distance and without a `LipschitzField` is found by sphere tracing
(phase 6) when this method or that of phase 5 is selected.

### Phase 5: interval arithmetic (1990)

`IntervalField` extends `LipschitzField`: the same field and its gradient,
evaluated with a box in place of a point. It reuses `FloatingInterval` and the
enclosures that the polynomials and the blobs had for the boolean operations.
The method `interval-arithmetic` uses them to discard boxes and to isolate the
first crossing (`IntervalRaySearch`). It shares the subdivision of the ray with
phase 4 (`RayRootSearch`), and the octree, now called `SurfaceOctree`.

Steps and evaluations per ray:

| Scene | Steps, Lipschitz | Steps, intervals | Evaluations, Lipschitz | Evaluations, intervals |
|---|---|---|---|---|
| `balls` | 2.9 | 2.8 | 33.1 | 31.6 |
| `quadric_ellipsoid` | 2.2 | 1.9 | 20.8 | 19.4 |
| `quadric_rotated_ellipsoid` | 2.1 | 1.9 | 20.5 | 19.2 |
| `quadric_pair` | 2.0 | 1.9 | 19.9 | 18.7 |
| `quadric_cylinder` | 12.5 | 8.0 | 45.5 | 38.3 |
| `quadric_hyperboloid` | 11.2 | 8.8 | 48.5 | 45.4 |
| `quadric_paraboloid` | 11.6 | 8.2 | 45.6 | 40.7 |
| `quadric_saddle` | 10.9 | 9.2 | 58.0 | 55.3 |
| `sdf/polynomial` | 33.2 | 14.2 | 69.4 | 45.7 |
| `sdf/blob` | 1.7 | 1.6 | 17.8 | 16.4 |
| `sdf/halfspace` | 1.2 | 1.2 | 21.8 | 20.8 |

- **The images have the same differences with the raytraced ones as those of
  phase 4**: none in nine scenes, the 6 pixels of `sdf/blob` and the one of
  `sdf/halfspace`.
- The intervals are tighter, above all where the whole ray is one segment and
  in the polynomial. An evaluation with intervals costs more than one with
  numbers, so fewer evaluations do not say that it is faster: that is for the
  measuring pass.
- The limits are rounded to the outside, which the paper describes as safer and
  does not do. The refinement of the root uses ordinary numbers, as there.
- The superquadrics and the sums of Gaussians of the paper are not solids of
  Vitral.

### Phase 6: sphere tracing (1996)

All the closed solids have a distance now, except voxels (phase 10) and
polyhedra (phase 11). `CsgTree` combines those of its operands with minimum and
maximum. The method `sphere-tracing` advances by the distance up to a relative
precision of 1e-7 (`--raymarching-precision`).

Steps per ray and pixels that differ by more than 8/255 from the raytraced
image:

| Scene | Unbounding spheres | | Sphere tracing without convexity | | Sphere tracing | |
|---|---|---|---|---|---|---|
| `balls` | 13.3 | 793 | 19.5 | 2 | 5.3 | 2 |
| `balls_torus` | 10.8 | 566 | 18.6 | 1 | 6.4 | 1 |
| `object` | 17.1 | 285 | 30.4 | 1 | 7.7 | 1 |
| `box_offsets` | 28.8 | 18 | 51.6 | 0 | 3.0 | 0 |
| `cubemap` | 50.1 | 192 | 72.4 | 0 | 4.2 | 0 |
| `glass_lens` | 162.1 | 99 | 231.4 | 0 | 4.1 | 0 |
| `halfspace_sloped` | 89.7 | 18 | 156.2 | 308 | 3.0 | 1 |
| `csg_lens` | 33.1 | 119 | 59.4 | 0 | 5.2 | 0 |
| `csg_sculpture` | 32.0 | 93 | 58.5 | 0 | 4.3 | 0 |
| `csg_union_pov` | 32.5 | 70 | 59.3 | 0 | 5.3 | 0 |
| `prism_csg` | 17.6 | 163 | 21.9 | 0 | 4.3 | 0 |
| `blob_molecule` | 27.8 | 248 | 54.8 | 0 | 12.6 | 0 |
| `poly_surfaces` | 54.1 | 304 | 75.2 | 1 | 49.6 | 1 |
| `heightfield_terrain` | 13.3 | 6151 | 30.2 | 1553 | 30.2 | 1553 |
| `quadric_ellipsoid` | 21.0 | 124 | 50.0 | 0 | 4.9 | 0 |
| `quadric_saddle` | 35.2 | 117 | 71.0 | 0 | 24.7 | 0 |
| `sdf/halfspace` | 90.2 | 72 | 158.9 | 308 | 3.3 | 1 |
| `sdf/ellipsoid` | 32.8 | 341 | 53.6 | 1 | 4.5 | 1 |
| `sdf/cones` | 36.1 | 195 | 56.3 | 0 | 10.9 | 0 |
| `sdf/torus` | 34.7 | 202 | 55.6 | 0 | 14.2 | 0 |
| `sdf/tube` | 32.0 | 459 | 51.1 | 0 | 11.3 | 0 |
| `sdf/arrow` | 30.1 | 194 | 52.1 | 0 | 6.2 | 0 |
| `sdf/prism` | 29.0 | 83 | 47.9 | 0 | 4.1 | 0 |
| `sdf/polynomial` | 67.2 | 281 | 89.8 | 0 | 52.6 | 0 |
| `sdf/blob` | 42.2 | 86 | 76.0 | 6 | 9.1 | 6 |

- **Convexity** ([HART1996a] 2.6.5) is the improvement that matters, because
  almost all the scenes have a floor. The slope is taken from the last two
  distances, without gradients, so it also serves for bounds. That is why the
  numerical distance to an ellipsoid of the plan was not needed.
- **Without it, 308 pixels of the horizon** of the two scenes with rays almost
  parallel to the floor reach the limit of 10000 steps.
- **The order by bounding volumes** (2.6.2) is only used to choose the first
  body. The triangle inequality (2.6.3) saves nothing here, because each body
  is marched alone. Neither was measured apart.
- **`heightfield_terrain`**: 1550 of its different pixels are ties. The box of
  the lake and that of the terrain share the planes of their sides, and each
  method chooses one.
- **`csg_sculpture_pov`** differs in 1626 pixels of 76800, and must: its
  evaluator keeps the surfaces that the union has inside, and a distance only
  describes the solid. It is not used to compare.
- The maximum slope of a height field and the bounds of quadrics and polynomials
  give the larger numbers of steps. Phases 14 and 15 address them.

### Phase 7: shadows

A shadow ray marches from the surface point to the light, by the method that
finds the bodies (`RaymarchingIntersector::transmittance`). Each body it hits
removes light as in raytracing: all of it if it is opaque, or a part if it is
transparent. The bodies without a distance give no shadow, as they are not
drawn.

Steps per ray, over camera and shadow rays, and pixels that differ by more than
8/255 from the raytraced image, both images without reflection or refraction:

| Scene | Unbounding spheres | | Sphere tracing | |
|---|---|---|---|---|
| `balls` | 13.9 | 1550 | 14.3 | 3 |
| `balls_torus` | 11.4 | 1443 | 13.0 | 1 |
| `blob_molecule` | 20.9 | 444 | 14.3 | 0 |
| `box_offsets` | 24.2 | 74 | 3.7 | 0 |
| `csg_lens` | 27.6 | 293 | 8.4 | 0 |
| `csg_sculpture` | 26.7 | 197 | 6.6 | 0 |
| `csg_union_pov` | 27.2 | 142 | 8.6 | 0 |
| `cubemap` | 28.3 | 384 | 18.3 | 0 |
| `glass_lens` | 104.6 | 147 | 7.3 | 0 |
| `halfspace_sloped` | 54.1 | 78 | 3.6 | 1 |
| `heightfield_terrain` | 16.3 | 6151 | 35.9 | 1553 |
| `object` | 33.1 | 1026 | 10.1 | 1 |
| `poly_surfaces` | 48.6 | 614 | 47.9 | 2 |
| `prism_csg` | 16.8 | 233 | 8.2 | 0 |
| `quadric_ellipsoid` | 14.0 | 234 | 6.0 | 0 |
| `quadric_saddle` | 85.6 | 117 | 266.2 | 0 |
| `sdf/arrow` | 25.9 | 388 | 7.1 | 0 |
| `sdf/blob` | 33.2 | 162 | 14.9 | 6 |
| `sdf/cones` | 31.6 | 396 | 14.8 | 0 |
| `sdf/ellipsoid` | 28.7 | 576 | 10.3 | 1 |
| `sdf/halfspace` | 54.4 | 119 | 3.8 | 1 |
| `sdf/polynomial` | 56.9 | 618 | 49.9 | 0 |
| `sdf/prism` | 24.3 | 169 | 7.9 | 0 |
| `sdf/torus` | 30.2 | 523 | 20.4 | 0 |
| `sdf/tube` | 27.3 | 664 | 17.1 | 0 |

- **The surface point has the error of the method.** With fixed steps it is
  inside the solid by up to one step, and everything would shadow itself. So a
  point inside a body, no deeper than that error, counts as on its surface, and
  the ray leaves it before a hit counts.
- **The tolerance follows the distance to the eye** along the whole path, as
  [HART1989b] 4.2 says, and not the distance to the start of the shadow ray.
  With the second one, the steps near the surface were minute: in `sdf/torus`,
  29.9 steps per ray instead of 20.4, and 116 rays at the limit instead of 5.
- **`quadric_saddle`** has 2174 shadow rays at the limit of 10000 steps, which
  run almost along the surface. No pixel changes. The methods that isolate
  roots take 38.7 and 23.6 steps there, with no ray at the limit.
- **Guaranteed intersections and interval arithmetic** were compared in six
  scenes: no more different pixels than sphere tracing.
- **Fixed steps** differ in 0.4 to 1.4 % of the pixels of the same scenes, at
  the edges of the shadows and where the step limit ends the ray.

### Phase 8: reflection

A reflected ray marches as a camera ray, through the same `closestHit`. The
directions, the recursion and the materials are those of `SimpleRaytracer`.

The scenes with reflective materials: reflected rays, steps per ray over all the
rays, and pixels that differ by more than 8/255 from the raytraced image, both
images with shadows and without refraction:

| Scene | Reflected | Unbounding spheres | | Sphere tracing | |
|---|---|---|---|---|---|
| `balls` | 1038700 | 15.3 | 5261 | 14.5 | 9 |
| `balls_torus` | 388337 | 12.3 | 5257 | 14.3 | 3 |
| `blob_molecule` | 52669 | 21.0 | 435 | 16.2 | 0 |
| `box_offsets` | 41665 | 23.7 | 74 | 3.7 | 0 |
| `csg_lens` | 48883 | 29.6 | 311 | 9.2 | 0 |
| `csg_sculpture` | 42209 | 27.4 | 200 | 8.2 | 0 |
| `csg_union_pov` | 36542 | 28.7 | 142 | 9.4 | 0 |
| `cubemap` | 152803 | 27.8 | 433 | 15.3 | 0 |
| `glass_lens` | 46440 | 99.3 | 166 | 6.9 | 0 |
| `halfspace_sloped` | 23429 | 51.9 | 78 | 3.5 | 1 |
| `heightfield_terrain` | 45304 | 16.2 | 6203 | 34.6 | 1553 |
| `object` | 118371 | 31.9 | 3873 | 10.9 | 1 |
| `poly_surfaces` | 56272 | 53.6 | 616 | 54.2 | 2 |
| `prism_csg` | 155304 | 18.8 | 241 | 8.8 | 0 |
| `quadric_ellipsoid` | 18469 | 14.0 | 234 | 6.4 | 0 |
| `sdf/arrow` | 23510 | 27.2 | 388 | 7.9 | 0 |
| `sdf/cones` | 81637 | 34.5 | 397 | 16.0 | 0 |
| `sdf/ellipsoid` | 62230 | 31.6 | 564 | 9.7 | 1 |
| `sdf/prism` | 75697 | 24.1 | 172 | 9.0 | 0 |
| `sdf/torus` | 58054 | 34.0 | 518 | 22.1 | 0 |
| `sdf/tube` | 79873 | 27.8 | 655 | 20.9 | 0 |

- **The start of every secondary ray** follows the two rules that phase 7 made
  for shadows (`RaymarchingIntersector::startMarch`): a start inside a body by
  less than the error of the method is on its surface, and the tolerance follows
  the distance to the eye. That distance is the straight one, shorter than the
  path of a reflected ray, so the tolerance is never too large.
- **Curved mirrors enlarge the error of a hit**, because it changes the direction
  of the reflected ray. With unbounding spheres the different pixels grow in the
  scenes with mirror spheres (`balls` from 1550 to 5261, `object` from 1026 to
  3873), and with sphere tracing hardly at all.
- **A defect of phase 7 was fixed**: a ray that started inside a body by the
  error of the method, and left it, marched to the maximum distance and not to
  the end of the box. It only cost steps, above all with fixed steps.
- **Guaranteed intersections and interval arithmetic** were compared in six
  scenes: at most 2 different pixels.
- **Fixed steps** differ in 0.2 to 4.6 % of the pixels of the same scenes.

### Phase 9: refraction

With refraction, a raymarched image has every effect of a raytraced one. A
refracted ray enters the solid and marches inside to its exit, through the same
`closestHit`. Snell's law, total reflection and the stack of media are those of
`SimpleRaytracer`.

Three scenes have glass and only solids with a distance: `glass_lens`, `sboard`,
and the new `sdf/glass`, with a torus, a box, a lens and a hollow sphere made
with CSG, and a cylinder half inside the box. Steps per ray over all the rays, and pixels that
differ by more than 8/255 from the complete raytraced image:

| Method | `glass_lens` | | `sboard` | | `sdf/glass` | |
|---|---|---|---|---|---|---|
| `fixed-step` | 1924.3 | 5883 | 16.4 | 2174 | 1847.8 | 4700 |
| `unbounding-spheres` | 97.3 | 280 | 19.5 | 368 | 41.7 | 1398 |
| `guaranteed-intersections` | 4.0 | 0 | 5.5 | 0 | 30.7 | 3 |
| `interval-arithmetic` | 3.9 | 0 | 5.3 | 0 | 30.7 | 3 |
| `sphere-tracing` | 13.6 | 0 | 26.2 | 0 | 33.0 | 4 |

The scenes of phase 6 were made again with two methods: sphere tracing keeps the
different pixels of phase 8, and unbounding spheres has the same or fewer.

- **The side of a ray that starts on a surface is the one where it goes**
  (`findStartSide`). The rule of phase 7 only knew rays that leave a solid. A
  refracted ray starts a little outside and goes inside: its first crossing is
  the surface where it already is, and not a hit.
- **A start next to the bounding box is a start on the surface too.** After a
  total reflection the point may be outside the box of the solid. The ray then
  seemed to come from far away, and entered twice: the base of the glass box
  showed other colors, with any size of step. That was not an error of the
  method but of the code, and it is fixed.
- **The tolerance follows the straight distance to the eye at each position**, so
  the error of a point is known without the path of its ray.
- **The probe of the start costs steps.** Its length doubles in the methods with
  a small error. The rest of the scenes need more steps than in phase 8 with
  sphere tracing: `object` 10.9 to 11.9, `sdf/torus` 22.1 to 30.1.
- **Fixed steps converge** to the raytraced image: 9323, 4871 and 2619 different
  pixels in `sdf/glass` with steps of 0.02, 0.01 and 0.005.

### Phase 10: voxels (2000)

`VoxelDistanceField` keeps the signed distance at the center of each voxel, and
interpolates it with the trilinear function of [FRIS2000], section 3.3. The
samples are a distance transform ([ROSE1966], section 4.2) of the filled and
empty voxels ([JONE2006], section 3.2.1). `Geometry::prepareSignedDistance`
makes it before the threads start, and a change of a voxel or of the threshold
discards it.

`ReaderMitScene` got the word `voxels n`: the primitive that follows becomes a
volume of n x n x n voxels. `sdf/voxels.ray` has a sphere of 12 voxels by side,
an ellipsoid and a cone of 64, and a rotated box of 32. Steps per ray over all
the rays, and pixels that differ by more than 8/255 from the image of sphere
tracing (the raytraced one has other shapes, by decision 3):

| Method | Steps | Different pixels |
|---|---|---|
| `fixed-step` | 1334.4 | 10073 |
| `unbounding-spheres` | 29.6 | 4161 |
| `guaranteed-intersections` | 15.4 | 0 |
| `interval-arithmetic` | 15.4 | 0 |
| `sphere-tracing` | 16.6 | 0 |

- **The transform is exact, not the one of the papers.** That of [ROSE1966]
  counts steps between neighbors and the ones of [JONE2006] are approximate:
  both can exceed the Euclidean distance. The squared distance is separable, so
  it is minimized along one axis after another, also if the voxels are not cubes.
- **The interpolated distance is still not a bound.** Its slope can be greater
  than 1, so it is divided by the largest one of the volume, found from the
  differences between neighbor samples.
- **The surface is half way between a filled voxel and an empty one**, so steps
  of one voxel become slopes. The edges are smoothed only at the scale of a
  voxel: the terraces of a sphere of 64 are still seen, because a filled voxel
  does not tell how much of it is filled.
- **The normal is the gradient of the cell**, which changes suddenly between
  cells (phase 16 made it continuous). The surface data of a raytraced volume are those of the faces of its
  voxels, so bodies have `doSignedDistanceInformation` for the marched surface.
- **The two methods that isolate roots march by the distance** in a volume,
  which has neither a Lipschitz field nor an interval one. The method of phase 16
  solves the cells.
- **Some solids cannot be voxelized**: `Torus` and others have no containment
  test and give an empty volume, and implicit solids do not decide with a
  tolerance. That was so before this plan; the reader rejects them.

### Phase 11: polyhedra (2005)

`PolyhedralDistanceField` finds the nearest point of a `PolyhedralBoundedSolid`,
and the side with the angle weighted pseudonormal of [BAER2005], equations 3
and 5. All the closed solids have a distance now. It is a copy of the faces,
made by `Geometry::prepareSignedDistance` when they are not those of the last
time: the nodes of a solid do not notify their changes, so they are compared.

`sdf/polyhedra.ray` has the three objects of [APPE1967] and a rotated box;
`balls_featured_object`, which was not comparable, is now. Steps per ray over
all the rays, and pixels that differ by more than 8/255 from the raytraced image:

| Method | `sdf/polyhedra` | | `balls_featured_object` | |
|---|---|---|---|---|
| `fixed-step` | 869.0 | 4043 | | |
| `unbounding-spheres` | 25.8 | 540 | 20.5 | 4088 |
| `guaranteed-intersections` | 17.1 | 22 | 24.2 | 154 |
| `interval-arithmetic` | 17.1 | 22 | | |
| `sphere-tracing` | 18.4 | 22 | 28.2 | 156 |

- **The pixels that the precise methods change are errors of the raytracer.**
  They are on edges, and darker than both neighbors in the raytraced image. It
  widens each face by 2e-5, so a ray may hit out of the solid; in the test, the
  only different ray hits 2.2e-5 away from the surface.
- **The faces are polygons with holes, not triangles.** The pseudonormal does not
  change with the triangulation (section 2.1), so a concave corner only needs its
  angle, of more than half a turn.
- **The vertices are joined by their position**, not by the topology, so parts
  that touch at a vertex or an edge add their normals there.
- **Only a surface without border that encloses a volume has a distance.** If all
  the faces look inwards, they are turned.
- **A box hierarchy** (`BinnedSahHierarchy`) finds the nearest face. Section 4 of
  the paper uses oriented boxes and a queue.
- **The normal of a hit is that of the nearest face**, and not that of the first
  face of the ray, because the ray may start on another face.
- **A solid with parts that overlap** (`PolyhedralBoundedSolid::merge`) is not
  handled: the paper needs a surface that does not cross itself.

### Phase 12: GPU (2011)

`VulkanSimpleRaymarcher` makes in compute shaders the images of
`SimpleRaymarcher`, with the five methods, and the editor has the mode *GPU:
Raymarching (signed distances, Vulkan 1.4)*. Each solid has a module in
`etc/vulkanShaders/sdf`, over the same tables as raytracing; the illumination is
the same file.

`VulkanSimpleRaymarcherTest` compares 16 scenes and the 5 methods with the CPU,
at 160 x 120:

- **In double precision every depth is that of the CPU**, and with the three
  precise methods every color too (limit of 8/255).
- **`fixed-step` and `unbounding-spheres` change the color of up to 87 pixels of
  19200**, because their hits are not on the surface. There, at the edges, the
  constructive solids of the CPU take the leaf of the nearest ray crossing, and
  the GPU the one that gives the distance; and the normals of the cones and of
  the torus have other formulas (with those of the CPU no pixel changes).
- **In single precision**, which is what images use, the precise methods change
  at most 4 pixels.

Departures from [REIN2011]:

- **The shader reads the scene from tables.** The paper generates the source of a
  shader for each scene (section 4.1), so a change of the tree compiles again.
  Here only another combination of types of solids does.
- **Each body is marched alone, in its box**, as in the CPU; the paper advances by
  the minimum of all the objects.
- **The distance to a box is the Euclidean one**, and not the maximum metric of
  section 3.3.
- **The gradient compensation of section 4.2 is not used**: the fields are divided
  by their Lipschitz constants, which is safe, and not a heuristic.

Notes:

- **A `float` adds a limit to every tolerance**: four roundings of the largest
  coordinate that takes part, with the center of the body. The ground of `balls`
  is a sphere centered at 100, so it counts more than the ray.
- **The space pruning of phase 4 is not in the GPU.** It only changes the speed.
- **The drivers expand every call of a shader**, with all the solids inside. The
  loops are state machines with one evaluation of the distance: the first
  version had several, and its scenes took between 1.5 and 3 times as long to
  compile.

### Phase 13: enhanced sphere tracing (2014)

The method `enhanced-sphere-tracing` is in the CPU (`RaymarchingIntersector`), in
the GPU (`etc/vulkanShaders/sdf/raymarching.glsl`) and in the menus of the
editor. It has the five techniques of [KEIN2014]:

| Section | Technique | Here |
|---|---|---|
| 3.1 | Over-relaxation | Steps of 1.2 times the distance, checked at the next position (`--raymarching-relaxation`) |
| 3.2 | Choice of the hit by its size on the screen | A hit is closer than half a pixel; a ray that the step limit ends, and finds no body, takes its best position |
| 3.3 | Dynamic offset of the secondary rays | The start leaves the surface by twice its own distance to it |
| 3.4 | Reduction of discontinuities | Three iterations of the fixed point after each hit |
| 3.5 | Convex solids | The exit of a ray is found from the end of the box, backwards |

Distance evaluations per ray, over all the rays, and pixels that differ by more
than 8/255 from the complete raytraced image:

| Scene | Unbounding spheres | | Sphere tracing | | Enhanced | |
|---|---|---|---|---|---|---|
| `balls` | 20.3 | 5013 | 16.2 | 9 | 6.6 | 24080 |
| `object` | 34.9 | 3437 | 13.2 | 1 | 8.0 | 15769 |
| `cubemap` | 34.3 | 426 | 16.4 | 0 | 7.5 | 1555 |
| `glass_lens` | 98.6 | 280 | 14.9 | 0 | 7.8 | 1478 |
| `csg_lens` | 32.0 | 266 | 12.7 | 0 | 7.6 | 1234 |
| `blob_molecule` | 22.4 | 360 | 20.4 | 0 | 9.2 | 2333 |
| `poly_surfaces` | 55.8 | 532 | 59.3 | 2 | 41.1 | 4190 |
| `heightfield_terrain` | 16.7 | 6203 | 34.2 | 1553 | 10.7 | 21961 |
| `quadric_saddle` | 88.4 | 117 | 240.7 | 0 | 38.9 | 509 |
| `sdf/ellipsoid` | 34.7 | 512 | 14.9 | 1 | 6.9 | 3086 |
| `sdf/cones` | 37.8 | 330 | 20.7 | 0 | 14.1 | 1911 |
| `sdf/torus` | 37.4 | 409 | 31.3 | 0 | 11.1 | 2175 |
| `sdf/tube` | 31.5 | 618 | 28.5 | 0 | 10.3 | 3092 |
| `sdf/polynomial` | 60.5 | 535 | 57.2 | 0 | 37.8 | 4328 |
| `sdf/glass` | 43.3 | 1398 | 34.6 | 4 | 11.8 | 7271 |
| `sboard` | 21.7 | 368 | 28.4 | 0 | 10.3 | 1789 |

- **The different pixels are those of a tolerance of half a pixel**: the objects
  grow by it, and mirrors and glass enlarge the error. They are four to
  eight times those of `unbounding-spheres`, whose tolerance is a tenth of a pixel.
  With `--raymarching-clarity 1e-7` they are those of sphere tracing: at most 13
  (`balls`), without counting the ties of `heightfield_terrain`.
- **With the same tolerance as `unbounding-spheres` the errors are the same**: in
  the scene of `SecondaryRayMarchingTest`, 41 and 46 pixels with 3e-3, 13 and 14
  with 1e-3, and none with 1e-6.
- **Part of the saving is that tolerance.** With 1e-7 the evaluations are 7.5 in
  `balls`, 8.4 in `glass_lens` and 28.3 in `sdf/torus`: the exits of convex
  solids still save, and the torus hardly does.
- **The relaxation matters little with convexity**, whose steps are longer. Only
  the rest of the solids use it. Without convexity (`--no-raymarching-convexity`)
  it saves about an eighth of the evaluations:

  | Scene | Factor 1 | Factor 1.2 |
  |---|---|---|
  | `glass_lens` | 68.2 | 58.3 |
  | `csg_lens` | 24.9 | 21.9 |
  | `sdf/ellipsoid` | 25.6 | 22.4 |
  | `sdf/cones` | 31.5 | 27.8 |
  | `sdf/torus` | 27.8 | 24.2 |
  | `sdf/glass` | 26.3 | 23.5 |

  Towards a sphere alone it saves nothing.
- **The best position is not always a hit.** Without convexity, the 640 pixels of
  the horizon of `glass_lens` are rays parallel to the floor, which reach the
  step limit; this rule paints them as floor, and they were sky.
- **In the GPU every depth is that of the CPU in double precision.** The colors
  change in up to 3.3 % of the pixels (`sdf/glass`), by the formulas of the
  normals explained in phase 12; with a tolerance of 1e-7, no pixel changes in
  the four scenes that had most.

Departures from the paper:

- After a step that was too long the ray goes to the end of the sphere before
  it, and not a little before, as in listing 2.
- A relaxed step does not pass the end of the box of the body.
- The offset of section 3.3 goes along the ray, and not along the normal: here
  the marcher finds the side of the ray by itself (phase 9).
- The hit after smoothing does not leave the box of the body, so where the
  surface touches the box the distance is less than the tolerance.
- The level set that compensates the growth of the objects, which the paper
  only mentions, is not used.

### Phase 14: steps for almost planar surfaces (2018)

The method `planar-sphere-tracing` is in the CPU, in the GPU and in the menus of
the editor. [BALI2018] calls it *enhanced sphere tracing*, the name that
[KEIN2014] already had. With the last two distances it infers the next one as if
the surface were a plane (equation 1), and the step goes to where both
unbounding spheres would touch. As in phase 13, the step is checked at the next
position; if it was too long, the ray goes back and the next step is simple.

A hit has the precision of `sphere-tracing`, 1e-7, so the images can be compared
exactly. Distance evaluations per ray, over all the rays, and pixels that differ
by more than 8/255 from the complete raytraced image; the enhanced method of
phase 13 has here a tolerance of 1e-7 too:

| Scene | Sphere tracing | | Enhanced, 1e-7 | | Planar | |
|---|---|---|---|---|---|---|
| `balls` | 16.2 | 9 | 7.5 | 13 | 6.2 | 9 |
| `object` | 13.2 | 1 | 9.0 | 1 | 7.7 | 1 |
| `cubemap` | 16.4 | 0 | 7.7 | 0 | 6.4 | 0 |
| `glass_lens` | 14.9 | 0 | 8.4 | 0 | 6.7 | 0 |
| `csg_lens` | 12.7 | 0 | 11.9 | 0 | 9.1 | 0 |
| `csg_sculpture` | 10.9 | 0 | 11.2 | 0 | 8.6 | 0 |
| `blob_molecule` | 20.4 | 0 | 19.1 | 0 | 14.8 | 0 |
| `poly_surfaces` | 59.3 | 2 | 51.9 | 1 | 36.0 | 2 |
| `heightfield_terrain` | 34.2 | 1553 | 30.0 | 1554 | 20.1 | 1553 |
| `quadric_saddle` | 240.7 | 0 | 208.8 | 0 | 140.3 | 0 |
| `sdf/ellipsoid` | 14.9 | 1 | 7.3 | 1 | 6.2 | 1 |
| `sdf/cones` | 20.7 | 0 | 16.3 | 0 | 13.5 | 0 |
| `sdf/torus` | 31.3 | 0 | 28.3 | 0 | 19.9 | 0 |
| `sdf/tube` | 28.5 | 0 | 26.2 | 0 | 18.4 | 0 |
| `sdf/polynomial` | 57.2 | 0 | 50.3 | 0 | 35.1 | 0 |
| `sdf/glass` | 34.6 | 4 | 26.6 | 5 | 19.7 | 5 |
| `sboard` | 28.4 | 0 | 12.4 | 0 | 10.5 | 0 |

- **It needs the fewest evaluations of the three in the 27 scenes** that were
  compared, with the different pixels of sphere tracing or one more.
- **The convex solids keep the steps of phase 6**, to the tangent plane, because
  they are longer: they do not leave room for the next sphere. The gain is in
  CSG, blobs, tori, height fields and polynomials. The exits of convex solids
  are found backwards, as in phase 13.
- **The factor that multiplies the inferred distance** is 0.9
  (`--raymarching-planar-relaxation`). With 1 the rounding errors undo many
  steps, and with 0 the steps are those of sphere tracing:

  | Scene | 0 | 0.5 | 0.8 | 0.9 | 0.95 | 1 |
  |---|---|---|---|---|---|---|
  | `csg_lens` | 11.4 | 9.5 | 9.1 | 9.1 | 9.1 | 13.0 |
  | `blob_molecule` | 20.5 | 15.4 | 14.6 | 14.8 | 15.1 | 23.2 |
  | `poly_surfaces` | 59.4 | 41.8 | 36.5 | 36.0 | 37.0 | 57.1 |
  | `heightfield_terrain` | 34.4 | 23.4 | 20.1 | 20.1 | 21.1 | 35.0 |
  | `sdf/torus` | 31.5 | 22.9 | 20.4 | 19.9 | 19.8 | 35.2 |
  | `sdf/glass` | 27.9 | 20.8 | 19.6 | 19.7 | 20.3 | 35.4 |

- **The rays that reach the step limit are fewer**: 156 in `quadric_saddle`, and
  1245 with sphere tracing. They are shadow rays almost tangent to the surface.
- **A defect was found and fixed**: a step up to the end of the ray left the loop
  without its check, so a surface that it jumped was lost. The first
  images had 282 different pixels in `csg_sculpture` and 63 in `sdf/glass`. The
  method of phase 13 has the same loop; its images were made again in ten
  scenes, with the same different pixels.
- **In the GPU every depth and every color is that of the CPU** in double
  precision, in the 16 scenes of `VulkanSimpleRaymarcherTest`.

Departures from the paper:

- A step to beyond the end of the ray in the body goes to that end, and is
  checked there. A ray that leaves the body usually ends with that distance.
- The first step is simple: with one distance, algorithm 3 has nothing to infer.
- The convex solids, as explained above.
- **The multiresolution rendering of section 4 is not made.** It is not a way to
  march but to share the start of the rays among pixels, and would change the
  renderers and not the marcher. Phase 18 can decide with the measurements.

### Phase 15: steps by the slope in a segment of the ray (2020)

The method `segment-tracing` is in the CPU, in the GPU and in the menus of the
editor. A distance obtained from a field divides its value by the fastest change
in all the directions around the point. [GALI2020] looks only at the segment of
the ray in front of the point: the step is the value divided by the largest
slope in that segment, and the next segment is some times longer than the step
(section 3.2).

The new query is `signedAdvance`: how far the ray may advance without changing
its side, with the sign of the side. `LipschitzField::sampleSegment` gives the
value and the limits of the slope. Blobs sum the limits of their components,
quadrics have them at the ends of the segment, spheres have the cosine with the
radius, and polynomials take the slope at the middle plus what the gradient may
change.

Distance evaluations per ray, over all the rays, and pixels that differ by more
than 8/255 from the complete raytraced image:

| Scene | Sphere tracing | | Planar | | Segments | |
|---|---|---|---|---|---|---|
| `csg_lens` | 12.7 | 0 | 9.1 | 0 | 6.5 | 0 |
| `csg_sculpture` | 10.9 | 0 | 8.6 | 0 | 6.4 | 0 |
| `csg_union_pov` | 13.3 | 0 | 9.7 | 0 | 5.8 | 0 |
| `prism_csg` | 10.8 | 0 | 7.4 | 0 | 6.6 | 0 |
| `blob_molecule` | 20.4 | 0 | 14.8 | 0 | 8.6 | 0 |
| `poly_surfaces` | 59.3 | 2 | 36.0 | 2 | 25.2 | 0 |
| `quadric_ellipsoid` | 8.9 | 0 | 7.2 | 0 | 4.8 | 0 |
| `quadric_saddle` | 240.7 | 0 | 140.3 | 0 | 17.8 | 0 |
| `sdf/cones` | 20.7 | 0 | 13.5 | 0 | 9.3 | 0 |
| `sdf/polynomial` | 57.2 | 0 | 35.1 | 0 | 23.4 | 0 |
| `sdf/blob` | 19.1 | 6 | 14.4 | 6 | 8.8 | 6 |
| `sdf/glass` | 34.6 | 4 | 19.7 | 5 | 13.5 | 5 |

- **It needs the fewest evaluations in these 12 scenes**, and the same as the
  planar method in the other 15 that were compared, which have no fields and no
  CSG, or only convex solids. There it takes the steps of phase 14: of a torus
  or a height field only the distance is known. An evaluation here costs more
  than one of the distance (it has the slopes too), so the times have to wait
  for the measurements of phase 18.
- **No ray reaches the step limit**, not even in `quadric_saddle`: a ray almost
  tangent to the surface has a slope of almost zero, and long steps.
- **The amplification** of the segment is 2, as in the paper
  (`--raymarching-amplification`). Between 2 and 5 the differences are small;
  very long segments are bad for polynomials, whose bound is loose far away:

  | Scene | 1.5 | 2 | 3 | 5 | 100 |
  |---|---|---|---|---|---|
  | `csg_lens` | 6.9 | 6.5 | 6.3 | 6.2 | 6.3 |
  | `blob_molecule` | 9.4 | 8.6 | 8.3 | 8.3 | 10.0 |
  | `poly_surfaces` | 26.7 | 25.2 | 26.7 | 30.1 | 69.8 |
  | `quadric_saddle` | 22.3 | 17.8 | 15.7 | 14.8 | 17.7 |
  | `sdf/polynomial` | 25.0 | 23.4 | 24.4 | 27.0 | 59.1 |
  | `sdf/glass` | 14.6 | 13.5 | 12.9 | 12.7 | 13.2 |

- **Two defects were found and fixed.** On a flat face the slope of the distance
  was only rounding error, and a ray that left the face jumped the solid: the
  bound now includes that error. In the GPU, the operand of a hit was that of the
  shortest advance; but an operand that was just crossed is left behind, and its
  advance is the whole segment, so another one gave the normal. It is now chosen
  by the distances, as in the CPU.
- **In the GPU the 16 scenes of `VulkanSimpleRaymarcherTest` agree with the CPU**
  within the limits of the other precise methods, in single and in double
  precision.

Departures from the paper:

- **The slope has a sign.** The paper bounds its magnitude; here a ray that goes
  away from the surface has a free segment.
- **CSG combines the advances and not the fields** (section 4.2 of the paper takes
  the largest bound of the operands). Each operand has its own bound, and a
  solid without a field takes part with its distance or, if it is convex, with
  the step to its tangent plane.
- The first segment is the whole ray inside the box of the body.
- The variants with spheres and with complete rays, which the paper only
  compares, are not made.

### Phase 16: voxels solved in their cells (2022)

The method `analytic-voxels` is in the CPU, in the GPU and in the menus of the
editor. In a volume of voxels the ray does not approach the surface: in each
cell the interpolated distance is a cubic polynomial along the ray, and its first
root is the hit ([HANS2022], section 2). The other solids have the steps of
phase 15.

- **Walk along the grid** (`VoxelDistanceField::firstCrossing`, in the CPU and in
  the GPU): the cells without surface are jumped with the distance.
- **Ray tracing hardware** (`VulkanVoxelAccelerationStructure`, the sparse voxel
  set of section 4.1.1): a box for each cell with surface, and an instance for
  each body. A compute shader with ray queries solves the cells that the
  hardware proposes. It is used if the device has it and hardware is wanted, and
  the hits are the same.
- **Continuous normals** (section 3.2), for all the methods: the mean of the unit
  gradients of the eight nearest cells. The edges between cells are not seen any
  more in the sphere of 12 voxels of `sdf/voxels.ray`; its flat sides and the
  terraces of the volumes of 64 are of the shape, and stay.

Distance evaluations per ray in `sdf/voxels.ray`, over all the rays, and pixels
that differ by more than 8/255 from `guaranteed-intersections`. The counts of
phase 10 were older, before other changes in the start of the rays:

| Method | Evaluations | Different pixels |
|---|---|---|
| `fixed-step` | 1349.8 | 9159 |
| `unbounding-spheres` | 31.4 | 4349 |
| `guaranteed-intersections` | 22.5 | 0 |
| `interval-arithmetic` | 21.5 | 0 |
| `sphere-tracing` | 18.0 | 0 |
| `enhanced-sphere-tracing` | 7.6 | 15692 |
| `planar-sphere-tracing` | 12.6 | 2 |
| `segment-tracing` | 12.6 | 2 |
| `analytic-voxels` | 6.4 | 4 |

- **It needs half of the evaluations of the best precise method**, but each one
  reads the eight samples of a cell and may solve a cubic. The times are for
  phase 18.
- **The GPU gives the image of the CPU in double precision**, with the hardware
  and without it: no pixel changes. In single precision 112 of 307200 pixels
  change, the same ones with both, by the rounding of the normals at the edges.
- **A defect was found and fixed**: past the last samples the function of the last
  cell has no meaning, but was still solved there, and gave hits in the air. The
  ray is now cut to the samples.

Departures from the paper:

- **The cubic is refined, not solved by a formula**: Newton-Raphson steps, its
  method NR, but always inside the interval that has the root. In a ray parallel
  to a face the term of third degree is zero, and the closed solution fails.
- **A ray may start inside**, for refraction and shadows, and looks for the exit.
- **The distances are not copied to each cell** (4 x 4 x 4 in the paper): the
  shader reads them from the grid.
- The distances are not limited to 8 bits, and there is no hierarchy of grids: the
  ones far from the surface are already long.
- **The brick set, the octree and the shortcut of shadow rays are not made.** The
  paper finds the first two slower than the cells; the last one needs a query
  that returns no position, and phase 18 can decide it.
- The voxels that are part of a constructive solid advance by their distance.

### Phase 17: constructive solids by regions (2025)

A constructive solid of many operands evaluates all of them at every point,
although near each piece of its surface only one or two matter. `CsgRegionGrid`
divides the box of the solid in cells, and gives each one a smaller expression
([BARB2025]):

- **Pruning** (section 3.4): an operator whose operands differ in the whole cell
  by more than what they change in it is replaced by the one that counts. The
  value does not change.
- **Hierarchy** (section 3.5): 4, 16 and 64 cells in the longest side; the
  expression of a cell is where the 4 x 4 x 4 inside it start.
- **Far field** (section 3.6): a cell far from the surface has only a number, a
  smaller distance that is still safe.

It is not a method: it works under all of them, in the CPU and in the GPU, with
the option `--raymarching-regions N` (levels, 0 to 3), an item in the menu of the
editor, and the argument `raymarchingRegions` of its MCP tool
`viewport.set_rendering`. **It is off until phase 18.** The CPU builds the grid
when the distances are prepared, and the GPU receives it in the tables.

Evaluations of operands per ray in one solid, over 20000 rays that start at its
box, without regions and with 3 levels:

| Solid | Leaves | Leaves per cell | Far cells | Sphere tracing | | Segments | |
|---|---|---|---|---|---|---|---|
| `sdf/csg_regions` | 74 | 1.52 | 68 % | 245.3 | 4.5 | 94.5 | 3.0 |
| `csg_sculpture` | 5 | 1.40 | 75 % | 24.6 | 5.4 | 11.3 | 3.2 |
| `csg_lens`, not convex | 2 | 1.04 | 83 % | 12.2 | 4.9 | 3.6 | 2.8 |
| `csg_union_pov` | 2 | 1.05 | 81 % | 11.8 | 5.3 | 3.2 | 3.0 |
| `sdf/glass`, not convex | 2 | 1.00 | 74 % | 12.4 | 5.0 | 3.4 | 2.8 |
| `csg_lens`, convex | 2 | 1.10 | 0 % | 9.6 | 5.4 | 2.7 | 15.2 |

- **The cost no longer grows with the operands**: 74 leaves need as many
  evaluations as two. `sdf/csg_regions.ray` is new, a box with 48 pits and a ring
  of balls.
- **The images are almost the same** with the methods that stop on the surface: 0
  to 4 pixels of 307200 change, by 12/255 at most. Those that stop at the size of
  a pixel, and the fixed step, end in another point near the surface, and up to
  201 pixels differ by more than 8/255.
- **The GPU gives the depths of the CPU in double precision**, in the four scenes
  and five methods of `VulkanCsgRegionsTest`.
- **Convex solids gain less, and lose with segments** (last row), because they have
  no far field and each cell is a stop. With the default options segment tracing
  does not advance by segments in them, so it does not happen.
- The "evaluations per ray" that the programs print count the solid as one, and
  a step by segments may go through several cells: they do not show this gain.
- Not measured: the time to build the grid, and the one it saves. A grid of 64
  cells makes 0.1 to 0.8 million evaluations of operands, once for each edition
  of the solid. That is for phase 18, with the default value.
- Without regions, the colors of `sdf/csg_regions` in the GPU differ from the CPU
  in 0.8 % of the pixels with the fixed step and in 0.6 % with unbounding spheres,
  more than the 0.5 % that the test allows in the other scenes. The depths, and
  the colors with the precise methods, are within the limits. It is probably what
  that test explains for the other scenes: at the edges the two choose the operand
  of an approximate hit in different ways, and this scene has many more edges. It
  was not checked apart, and the matrix of `VulkanSimpleRaymarcherTest` does not
  include the scene.

Departures from the paper:

- **Each operand has an interval of values in a cell.** The paper compares the
  values at the center, which needs functions that change by no more than the
  distance. The distances of blobs and polynomials are found with an error of up
  to 20 % (`Geometry::getSignedDistanceSpread`), and their intervals are wider.
- **The advances of phase 15 go from cell to cell**, because an expression is only
  valid in its cell. The paper has only sphere tracing.
- **No far field in the convex solids**: their distance would not be convex, and the
  long steps of phases 6, 13 and 14 need it.
- The CPU builds the grid, with 64 cells at most; the paper does it in the GPU for
  every image, with up to 256.
- The operators have no blending: Vitral has none.
- A solid without a finite box has no grid.

## 10. Risks

- **The ground of `balls` is a sphere of radius 99.5.** Near coordinate 100,
  single precision advances by about 8e-6, so the GPU tolerance cannot be
  smaller than the resulting error.
- **Grazing rays** need many steps, near the ground and on silhouettes.
- **Loose Lipschitz bounds** give tiny steps, and quadrics and polynomials can
  be unbounded: they need a region where the bound holds.
- **The 72 threads are 36 cores** on two sockets: the speedup will be lower
  than 72.
- **Separating the shading** touches every raytraced image: they must stay the
  same, and not be slower.

## 11. Comparison scenes

An SDF image is compared with the one that the current raytracer makes of the
same scene (decision 8):

- **One scene per solid**, with that solid and at most a ground and lights. The
  existing `.ray` files (the MIT format, in `etc/geometry/mitscenes`) are used
  where they serve: `quadric_*.ray`, `halfspace_sloped.ray`,
  `performanceTest.ray` (sphere). The new ones are in
  `etc/geometry/mitscenes/sdf`, so the scripts that render all the scenes of the
  folder above, against their golden images, do not take them.
- `sdf/polynomial.ray` (torus as a polynomial) and `sdf/blob.ray`, of phase 4.
- `sdf/{cones,torus,tube,arrow,prism,ellipsoid}.ray`, of phase 6. The reader got
  the primitives `tube` and `arrow`.
- `sdf/glass.ray`, of phase 9: glass solids, two of them made with CSG.
- `sdf/voxels.ray`, of phase 10, only between methods. The reader got `voxels n`.
- `sdf/polyhedra.ray`, of phase 11, with the words that the reader already had.
- **New `.ray` scenes** for the solids that have none of their own, each one
  added in the phase of its solid, which decides between extending
  `ReaderMitScene` and building the scene in the test.
- **Combined scenes** whose objects all have a distance: `balls.ray`,
  `balls_torus.ray`, `sboard.ray`, and those of CSG, blobs, prisms,
  polynomials and height field.
- **Not used**: scenes with meshes, patches or polygons, such as
  `balls_cowobj.ray`, `cow.ray`, `bezier_patches.ray`, `quadmesh_test.ray` and
  `test.ray`.

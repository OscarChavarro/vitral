# Signed distances and raymarching

Every closed solid of Vitral can tell the signed distance from a point to its
surface, and a scene can be drawn by advancing along each ray with those
distances instead of solving intersections. The methods published between 1989
and 2025 are implemented side by side, in the CPU and in the GPU (Vulkan 1.4),
so that the same image can be made with each one and compared. It exists in the
C++ port.

What somebody who changes this code must know, and what is pending, is in
[agents/sdfPlan.md](agents/sdfPlan.md).

## What the distance is

`Geometry::signedDistance(point)`, in the local coordinates of the geometry:
negative inside, zero on the surface, positive outside. Its magnitude never
exceeds the real distance, so a ray can advance by it without crossing the
surface. `Geometry::getSignedDistanceQuality` says what it is:

- `Exact`: the Euclidean distance.
- `Bound`: smaller than it, or equal.
- `Unsupported`: there is none, and `signedDistance` gives NaN.

| Solid | Quality | Source |
|---|---|---|
| `Sphere`, `PlanarHalfSpace`, `InfinitePlane` | Exact | Evident |
| `Box`, `Tube`, `Prism`, `Arrow`, `Cone` with all its caps | Exact | Distance to the profile, [\[HART1996a\]](references/%5BHART1996a%5D_SphereTracingAGeometricMethodForTheAntialiasedRayTracingOfImplicitSurfaces.pdf) appendix A |
| `Torus` | Exact; bound if it crosses itself | [\[HART1996a\]](references/%5BHART1996a%5D_SphereTracingAGeometricMethodForTheAntialiasedRayTracingOfImplicitSurfaces.pdf) appendix A |
| `PolyhedralBoundedSolid`, closed | Exact | Nearest face; side by [\[BAER2005\]](references/%5BBAER2005%5D_SignedDistanceComputationUsingTheAngleWeightedPseudonormal.pdf) |
| `QuadricSurface`, `PolynomialSurface`, `BlobSolid` | Bound | Lipschitz constants of the field, [\[KALR1989\]](references/%5BKALR1989%5D_GuaranteedRayIntersectionsWithImplicitSurfaces.pdf) |
| `HeightFieldSolid` | Bound | Steepest slope, [\[HART1996a\]](references/%5BHART1996a%5D_SphereTracingAGeometricMethodForTheAntialiasedRayTracingOfImplicitSurfaces.pdf) theorem 1 |
| `VoxelVolume` | Bound | Distance transform and trilinear interpolation, [\[ROSE1966\]](references/%5BROSE1966%5D_SequentialOperationsInDigitalPictureProcessing.pdf), [\[JONE2006\]](references/%5BJONE2006%5D_3DDistanceFieldsASurveyOfTechniquesAndApplications.pdf), [\[FRIS2000\]](references/%5BFRIS2000%5D_AdaptivelySampledDistanceFieldsAGeneralRepresentationOfShapeForComputerGraphics.pdf) |
| CSG bodies (`CsgTree`) | Bound | Minimum and maximum of the operands, [\[HART1996a\]](references/%5BHART1996a%5D_SphereTracingAGeometricMethodForTheAntialiasedRayTracingOfImplicitSurfaces.pdf) 2.5 |

A body with a scale multiplies the distance by its smallest factor, so with a
non-uniform scale it is a bound ([\[HART1996a\]](references/%5BHART1996a%5D_SphereTracingAGeometricMethodForTheAntialiasedRayTracingOfImplicitSurfaces.pdf) appendix E).

Meshes, patches, polygons, open cones and the other surfaces have no distance.
They are not drawn, give no shadow, and are listed in the console.

## Methods

All of them march each body alone, inside its bounding box when it has one, and
share materials, lights, shadows, reflection and refraction with the
raytracer.

| Method | Source | What it does |
|---|---|---|
| `fixed-step` | [\[PERL1989\]](references/%5BPERL1989%5D_Hypertexture.pdf) 3.1 | Steps of constant size |
| `unbounding-spheres` (default) | [\[HART1989b\]](references/%5BHART1989b%5D_RayTracingDeterministic3DFractals.pdf) 3, 4.2 | Steps of the size of the distance, up to a tenth of a pixel |
| `guaranteed-intersections` | [\[KALR1989\]](references/%5BKALR1989%5D_GuaranteedRayIntersectionsWithImplicitSurfaces.pdf) | Divides the ray until each part has one crossing or none, with Lipschitz constants |
| `interval-arithmetic` | [\[MITC1990\]](references/%5BMITC1990%5D_RobustRayIntersectionWithIntervalArithmetic.pdf) | The same, with the field evaluated in intervals |
| `sphere-tracing` | [\[HART1996a\]](references/%5BHART1996a%5D_SphereTracingAGeometricMethodForTheAntialiasedRayTracingOfImplicitSurfaces.pdf) | Steps of the size of the distance, longer towards convex solids, up to a precision |
| `enhanced-sphere-tracing` | [\[KEIN2014\]](references/%5BKEIN2014%5D_EnhancedSphereTracing.pdf) | Longer steps that are checked, up to half a pixel |
| `planar-sphere-tracing` | [\[BALI2018\]](references/%5BBALI2018%5D_AcceleratingSphereTracing.pdf) | The best steps towards a plane, checked, up to a precision |
| `segment-tracing` | [\[GALI2020\]](references/%5BGALI2020%5D_SegmentTracingUsingLocalLipschitzBounds.pdf) | Steps by the slope of the field in the next segment of the ray |
| `analytic-voxels` | [\[HANS2022\]](references/%5BHANS2022%5D_RayTracingOfSignedDistanceFunctionGrids.pdf) | Voxels solved in the cells that the ray crosses; the rest as `segment-tracing` |

Which one to use:

- **The image of the raytracer**: `segment-tracing`. It needs the fewest
  distance evaluations of the methods that stop on the surface: 5 to 25 per ray
  in the scenes of `etc/geometry/mitscenes`. Without fields or CSG in the scene
  its steps are those of `planar-sphere-tracing`.
- **Voxels**: `analytic-voxels`, with half the evaluations of any other precise
  method.
- **A proof of the hit** in quadrics, polynomials and blobs:
  `guaranteed-intersections` or `interval-arithmetic`. The other solids are
  found by sphere tracing.
- **A quick image with errors at the outlines**: `enhanced-sphere-tracing`. The
  objects grow by half a pixel, and mirrors and glass enlarge that error.
- **To compare with the first papers**: `fixed-step`, which leaves bands and may
  miss thin parts, and `unbounding-spheres`, whose objects grow by a tenth of a
  pixel.

**Regions of constructive solids** ([\[BARB2025\]](references/%5BBARB2025%5D_LipschitzPruningHierarchicalSimplificationOfPrimitiveBasedSDFs.pdf)) is not a method but an option
under all of them: a grid that gives each cell a smaller expression, so that the
cost of a CSG body does not grow with its number of operands. It is off by
default.

## Options

`RaytracingOfflineExample` and `VulkanWhittedRaytracer` choose the method with
`--raymarching METHOD`. The other options are in the first one, and their complete
text in its [README](../cpp/testsuite/OfflineExamples/RaytracingOfflineExample/README.md):

| Option | Default | For |
|---|---|---|
| `--raymarching-step` | from the smallest body | `fixed-step` |
| `--raymarching-clarity`, `--raymarching-clarity-exponent` | from the pixels, 1 | Tolerance of `unbounding-spheres` and `enhanced-sphere-tracing` |
| `--raymarching-pruning` | 4 | Empty space of the two methods that isolate roots |
| `--raymarching-precision` | 1e-7 | Methods that stop on the surface |
| `--[no-]raymarching-convexity` | on | Long steps towards convex solids |
| `--raymarching-relaxation` | 1.2 | `enhanced-sphere-tracing` |
| `--raymarching-planar-relaxation` | 0.9 | `planar-sphere-tracing` |
| `--raymarching-amplification` | 2 | `segment-tracing` |
| `--raymarching-regions` | 0 | CSG by regions, in both programs |
| `--raymarching-max-steps` | 10000 | All |

```bash
cd cpp/testsuite/OfflineExamples/RaytracingOfflineExample
./run.sh ../../../../etc/geometry/mitscenes/balls.ray --parallel --raymarching segment-tracing
```

In the Scene Editor the render modes are "CPU: Raymarching (signed distances)"
and "GPU: Raymarching (signed distances, Vulkan 1.4)"; the menu has the methods and
the regions. The MCP tool `viewport.set_rendering` takes the modes `cpu_sdf` and
`gpu_sdf`, and the arguments `raymarchingMethod` and `raymarchingRegions`.

From code: `SimpleRaymarcher` (one thread), `ParallelRaymarcher` (same image,
pixel by pixel) and `VulkanSimpleRaymarcher`, all with a
`RaymarchingConfiguration`.

## Scenes

`etc/geometry/mitscenes/sdf` has one scene for each family of solids. Of the
scenes one folder above, those with only closed solids are drawn complete
(`balls`, `csg_*`, `quadric_*`, `glass_lens`, `blob_molecule`...). In the MIT
format, `voxels n` turns the primitive that follows into a volume of n x n x n
voxels.

## Limits

- `VoxelVolume` looks as its distance function defines it, with slopes in place of
  the faces of the voxels: it is not the image of the raytracer.
- `balls` has a ground of radius 99.5: near coordinate 100 a `float` advances by
  about 8e-6, which is a floor for the tolerance of the GPU in single precision.
- A body without a box is marched up to 10^6 units.
- `fixed-step`, `unbounding-spheres` and `sphere-tracing` need many steps on rays
  almost parallel to a surface, and may reach the limit of steps.

## References

The PDFs are in [references](references), as `[KEY]_*.pdf`.

- [\[ROSE1966\]](references/%5BROSE1966%5D_SequentialOperationsInDigitalPictureProcessing.pdf) Rosenfeld, Pfaltz. Sequential Operations in Digital Picture Processing.
- [\[HART1989b\]](references/%5BHART1989b%5D_RayTracingDeterministic3DFractals.pdf) Hart, Sandin, Kauffman. Ray Tracing Deterministic 3-D Fractals.
- [\[KALR1989\]](references/%5BKALR1989%5D_GuaranteedRayIntersectionsWithImplicitSurfaces.pdf) Kalra, Barr. Guaranteed Ray Intersections with Implicit Surfaces.
- [\[PERL1989\]](references/%5BPERL1989%5D_Hypertexture.pdf) Perlin, Hoffert. Hypertexture.
- [\[MITC1990\]](references/%5BMITC1990%5D_RobustRayIntersectionWithIntervalArithmetic.pdf) Mitchell. Robust Ray Intersection with Interval Arithmetic.
- [\[HART1996a\]](references/%5BHART1996a%5D_SphereTracingAGeometricMethodForTheAntialiasedRayTracingOfImplicitSurfaces.pdf) Hart. Sphere Tracing: A Geometric Method for the Antialiased Ray
  Tracing of Implicit Surfaces.
- [\[FRIS2000\]](references/%5BFRIS2000%5D_AdaptivelySampledDistanceFieldsAGeneralRepresentationOfShapeForComputerGraphics.pdf) Frisken et al. Adaptively Sampled Distance Fields.
- [\[BAER2005\]](references/%5BBAER2005%5D_SignedDistanceComputationUsingTheAngleWeightedPseudonormal.pdf) Baerentzen, Aanaes. Signed Distance Computation Using the Angle
  Weighted Pseudonormal.
- [\[JONE2006\]](references/%5BJONE2006%5D_3DDistanceFieldsASurveyOfTechniquesAndApplications.pdf) Jones, Baerentzen, Sramek. 3D Distance Fields: A Survey of Techniques
  and Applications.
- [\[REIN2011\]](references/%5BREIN2011%5D_InteractiveModelingOfImplicitSurfacesUsingADirectVisualizationApproachWithSignedDistanceFunctions.pdf) Reiner et al. Interactive Modeling of Implicit Surfaces Using a Direct
  Visualization Approach with Signed Distance Functions.
- [\[KEIN2014\]](references/%5BKEIN2014%5D_EnhancedSphereTracing.pdf) Keinert et al. Enhanced Sphere Tracing.
- [\[BALI2018\]](references/%5BBALI2018%5D_AcceleratingSphereTracing.pdf) Balint, Valasek. Accelerating Sphere Tracing.
- [\[GALI2020\]](references/%5BGALI2020%5D_SegmentTracingUsingLocalLipschitzBounds.pdf) Galin et al. Segment Tracing Using Local Lipschitz Bounds.
- [\[HANS2022\]](references/%5BHANS2022%5D_RayTracingOfSignedDistanceFunctionGrids.pdf) Hansson-Soderlund, Evans, Akenine-Moller. Ray Tracing of Signed Distance
  Function Grids.
- [\[BARB2025\]](references/%5BBARB2025%5D_LipschitzPruningHierarchicalSimplificationOfPrimitiveBasedSDFs.pdf) Barbier et al. Lipschitz Pruning: Hierarchical Simplification of
  Primitive-Based SDFs.

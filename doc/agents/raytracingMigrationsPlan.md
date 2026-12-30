# Solid geometry and CSG for ray operations, in the four ports

The typed geometry contract, the CSG package and the extended MIT scene format
exist in Java, C++, Turbo C++ and TypeScript, with the same classes, public
interfaces and tests. The four render the scenes of `etc/geometry/mitscenes`
with `RaytracingOfflineExample`. There is no pending work; this document keeps
the contracts and the decisions of the Turbo C++ port.

## What exists

### Geometry contract

`environment/geometry/Geometry` answers typed queries: `classifyRay`,
`queryFirstHit`, `querySurfaceDetail`, `getBounds`, `classifyPoint`,
`classifyPointCertified`, `classifyBoxCertified`. `Unsupported`,
`InvalidInput` and `Indeterminate` are results, never silent defaults. The
simpler `doIntersectionFirstHit`, `doContainmentTest` and `getMinMax` remain.

- `geometry/element` has the values: `RayBoundary`, `RayCrossing`,
  `RaySolidBoundary`, `RaySolidClassification`, `RayInstancePath`,
  `GeometryBounds`, and `GeometryQueryWorkspace`, the scratch memory of the
  caller, one per thread.
- `RayHit` carries the identity of the mesh and the triangle, -1 when unknown.
  `doExtraInformation` tests only that triangle, so geometries keep no state
  between rays.
- `Ray::fromAffine` keeps the magnitude of the direction, so `t` means the
  same in every space.
- Outputs do not change when a query fails.

### Scene

`SceneSolid` has the geometry, its affine placement with the inverse, and the
queries of a placed solid. `SimpleBody` adds appearance. `SimpleScene` owns the
shared images and normal maps.

### CSG

Package `environment/scene/csg`:

- Expressions: `CsgExpression`, `CsgTree`, `CsgPlacedExpression`,
  `CsgBodyOperand`. `CsgOperation` keeps the identifiers 9, 10 and 11 of POV.
- Exact dyadic arithmetic and equivalence of solids, to know when two faces
  coincide.
- Certified classification of points.
- Two evaluators: the intervals of [ROTH1982] (`CsgRothRayClassifier`) and the
  membership of the crossings, as POV does (`CsgCrossingMembershipFilter`).
  In the scenes, `roth` and `pov`.
- `CsgBody`, the body that renders an expression.

The two evaluators differ where faces coincide: Roth changes them together, in
the other rounding decides.

### Solids and scenes

`PlanarHalfSpace`, `QuadricSurface`, `ImplicitSolid`, `PolynomialSurface`,
`BlobSolid`, `HeightFieldSolid`, `SubdividedBezierPatch`, and certified
distances to ellipsoids. `ReaderMitScene` reads them, with `csg ... end`
blocks, transforms, textures, bump maps, meshes and cube maps.

### Verification

`checkGoldenImages.sh` of each `RaytracingOfflineExample` compares the renders,
serial and parallel, with the golden images of the C++ port, pixel by pixel.

The sources with certified bounds need binary64 with rounding to nearest: C++
compiles them with `-fno-fast-math -ffp-contract=off` (the list is in
`cpp/base/CMakeLists.txt`). Do not reassociate their operations and do not use
fused multiply-add. In Java and TypeScript the exact arithmetic keeps the
fixed capacity and the overflow failures of C++; do not replace it with
`BigInteger` or `BigInt` of any size.

### Decisions of Turbo C++

Turbo C++ 3.0 has no integer of 64 bits, its `int` has 16 bits and the x87
evaluates in extended precision. Therefore:

- **One implementation for all its compilers.** The design for 32 bits is also
  the one of the host build, so the host tests the code that runs on DOS.
- **Modules may differ inside.** `CsgExactArithmetic` and the dyadic classes
  use limbs of 16 bits. Class names, paths, interfaces and contracts are those
  of C++, and the header says what differs.
- **Less proven, never wrong.** An exact comparison that does not fit returns
  "not proven", and a certified query answers `Indeterminate`. The evaluators
  then use their other paths.
- **Counters and indices that can pass 32,767 are `long`.**
- **Memory before fidelity.** Buffers may be smaller than in C++. What does not
  fit ends with an error, not with corruption.
- **Include guards** have at most 31 characters and are unique
  (`turboc/scripts/checkIncludeGuards.py`); every file has a unique 8.3 name in
  `mappings_83.csv` (`checkMappings83.py`, `validateDos83.py`).

## Limits

- `ShadersExample` and the OpenGL 4 renderer do not exist in Turbo C++, which
  has only the fixed pipeline.
- On DOS, scenes that need optional decoders (JPEG cube maps) or large meshes
  do not run.

## References

- [ROTH1982] Roth, S. "Ray Casting for Modeling Solids", Computer Graphics and
  Image Processing 18(2), 1982.

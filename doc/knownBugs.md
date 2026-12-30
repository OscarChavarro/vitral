# Known bugs, deviations and technical debt

Only what is present in the code. When something is solved, delete its entry.
The plan to solve these entries is in [agents/cleanupPlan.md](agents/cleanupPlan.md),
and the differences between ports are in
[agents/portParityPlan.md](agents/portParityPlan.md). Unless an entry starts with
another folder, paths are relative to `<port>/base/src/main/vsdk/toolkit`.

## 1. Defects

### Errors and process

- The library ends the process in some fatal errors:
  - C++ and Turbo C++: `Logger::processFatalError` calls `exit(1)` unless
    `setWithSystemExit(false)` was called (in C++, also with the property
    `vsdk.withSystemExit`). In Java and TypeScript the same errors are a
    `VSDKFatalException`.
  - `GalerkinElement.fromFaceIndex` (a face without element) in Java,
    C++ and Turbo C++.
  - `ParallelJacobiSolver.stopIfOutOfMemory` (memory guard of the
    discontinuity meshing) in Java, C++ and Turbo C++.
  - `PolygonBoxClipper` with too many vertices, in C++ and Turbo C++;
    also `ScreenPolygon` and `ConvexWindowClipper` in Turbo C++. Java
    throws `VSDKFatalException` in these cases.
  - `VulkanError::checkResult` (cpp/vulkan14), when no callback is set, and
    `XmWidgetSupport::requireMotifShell` (cpp/xm and turboc/xm).

- Errors without a report (Java):
  - `ImagePersistence.importRGB` and `importRGBA` of an `InputStream`: when
    the data are not an image, or the helper fails, the exception is lost and
    the caller receives a test image. (io/image)
  - `VoxelVolume` ignores any exception of the access to a voxel.

### Java layer (`<port>/base/src/main/java`)

Differences with JDK 17, in C++ and Turbo C++. The ones marked with "Rust" are also in
that port, which follows C++. The first one is not in TypeScript, where the others were not
looked for.

- `PriorityQueue.remove(elem)` can leave the queue unsorted (also Rust): it moves the last
  element to the hole only towards the leaves, and it may have to go towards the root.
  Add 16, 3, 28, 6, 8, 4, 5 and remove 16: `poll` gives 3, 4, 6, 5, 8, 28.
- The iterator of `HashSet` skips elements when it removes them from a bucket with many
  collisions, which is a tree (also Rust). Of 12 strings with the same hash, removing all of
  them with the iterator visits 10 and leaves 2.
- `TreeMap` and `TreeSet` compare `double` keys with `<` (also Rust). NaN is equal to any key:
  `put(NaN, x)` changes the value of another key. And 0.0 and -0.0 are one key.
  `TangibleInterfaceMarkersCreator` uses `TreeSet<double>` with coordinates.
- `Matcher.find` does not end with some expressions that have empty alternatives inside
  repetitions, as `(c*()|((?:|aa)+[\w-]+[\w-])a|b*)+` with `aaa_1`: `regexec` of glibc does
  the search.
- `ServerSocket.close` does not wake up a thread that waits in `accept` without a time limit
  (Linux). The thread remains there until a client connects, and that client is accepted.
  `WebServiceServer.requestStop` of `TangibleInterfaceMarkersDetectorServer` depends on it, so
  the server does not stop until the next connection. `McpHttpServer` has a time limit.
- Closing a stream of a `Socket` and then the socket closes the same descriptor twice. If
  another part of the program opened a file in between, that file is closed.
- `CompletionStage`: when a function throws something that is not a `Throwable`, as
  `std::runtime_error`, the exception leaves `complete`, and neither its stage nor the ones
  registered after it end: `get` waits forever.
- `FileLock` remains after its stream is closed while a process that started with the file
  open is running, because the process inherits the descriptor. Seen in C++ with
  `ProcessBuilder`; not tried in Turbo C++.
- `BufferedOutputStream.close` does not close a stream that is not a file or another buffer: it
  calls `dispose`, which does nothing in `OutputStream`.
- `StreamTokenizer`: after a `-` at the end of the text, `nextToken` reads `ctype[-1]`. The
  result is right by chance.
- `SimpleDateFormat.parse` with a space inside fields of digits without separators gives
  another date (also Rust): `yyMMdd` with `91 1026` is 1991-01-26 in Java and 1991-10-26 here.
- `Random.nextInt(bound)` gives 0 when `bound` is not positive (also Rust); Java throws
  `IllegalArgumentException`.

### Geometry

- `PolyhedralBoundedSolidModeler.split` loses the shells that the plane does
  not cut (all ports). Two separate unit cubes, one of them cut by the
  plane and the other one above it, give pieces that add up to one
  cube; a cube with a closed cavity that the plane misses loses the cavity.
  (`_PolyhedralBoundedSolidSplitter`)

- Polygon triangulation by monotone decomposition can not run in two
  threads: `_Construct`, `_Monotone` and `_RandomSegmentOrder` keep their
  tables and counters in static fields without a lock, in the four ports.
  With four threads almost every call throws an exception.
  (environment/geometry/geometricProcessing/polygonTriangulation/
  monotoneDecomposition)

- `Camera.clipLineCohenSutherlandCanonicVolume` rejects visible lines when the
  projection is orthogonal: its outcodes are the ones of a perspective volume
  (Java and TypeScript, the ports that have it).
  `clipLineCohenSutherlandPlanes` is right in both projections.
  (environment/camera)

- `TranslateGizmo` with a rotation in its matrix: the axes are drawn rotated,
  but the drag moves along the axes of the world (all ports). The scene editors
  give it a translation only. (gui/gizmo)

### Images, textures and materials

- `ImageProcessing.resize` to a smaller size averages only the integer part of
  the ratio, so it skips columns and rows when the ratio is not an integer: from
  5 to 3 pixels, a white line in the middle disappears (all ports).
  (processing)

- `Rasterizer2D.drawLine` truncates the coordinate instead of rounding it, so a
  line can end one pixel before its end point: from (0, 5) to (10, 8) it ends
  in (10, 7) (all ports). (render/raster)

- `NormalMap.importBumpMap` without repetition overwrites one row and one column
  of valid normals, next to the border, with their neighbors (all ports).
  (media/image)

- Bodies without texture coordinates nor tangent in the raytracer, so textures
  and bump maps do not apply to them: `Cone` and `InfinitePlane` in all
  ports, and `Torus` in Java and TypeScript.

- `Prism`: on its bottom face the bump map is inverted in the v direction,
  because the tangent, the normal and the texture coordinates do not have the
  orientation of the other faces (all ports).

- Models of `environment/material` and their shaders. The first four define the
  images of rpkCpp, see
  [agents/commonMaterialPlan.md](agents/commonMaterialPlan.md):
  - `PhongLobe.transmissionDensity`: the density of the diffuse transmission is
    negative.
  - `PhongMaterial.scatteringEvaluate`: transmission counts only if there is
    also a reflection lobe.
  - `PhongMaterial` without a medium: the refraction index is 0 to evaluate and
    to sample, and 1 for the density.
  - `Texture.evaluateColor`: the weights of the bilinear interpolation are the
    position in the image, not in the texel, so the texture is blurred.
  - `CookTorranceShader` and its GLSL: the specular term lacks the factor N·L.

- JOGL 2: `Jogl2ImageRenderer.deactivate` of an uncompressed RGBA image, as the
  text labels are, leaves blending and the texture enabled, which changes the
  colors of what is drawn next. The OpenGL 1 renderers of C++ and Turbo C++
  disable them. (java/jogl2)

### Radiosity (render/globalIllumination/galerkin, all ports)

- `PowerAccumulator` keeps the contribution of the last element of the cluster
  instead of the sum of all (`ORIENTED` clustering).
- `ClusterTraversalStrategy.surfaceProjectedAreaToSamplePoint` measures the
  projected area from the origin of the world, not from the sample point
  (`ORIENTED` clustering).
- `ClusterTraversalStrategy.clusterRadianceToSamplePoint` with `ISOTROPIC`
  clustering gives the total radiance also to the shooting method, which needs
  the radiance not shot yet.

### Rendering

- Entries of `SpherePolyhedralCache` can be deleted while in use (C++ and
  Turbo C++): `obtain` returns an entry after its lock is released, and an
  `obtain` on a full table (256 entries), or `clear`, deletes all of them.
  It is safe with one drawing thread, as the sphere renderers use it.
  (render)

- Hidden surface removal (render/hiddenSurface, all ports): bodies that can not
  be exported to a `PolyhedralBoundedSolid` are not drawn and cast no shadows,
  and the reference grid of the scene editor is not drawn in this mode.

- Vulkan, compared with the CPU: without regions, the raymarcher with
  `sdf/csg_regions` gives other colors in 0.6 % to 0.8 % of the pixels
  ([agents/sdfPlan.md](agents/sdfPlan.md)), and in the mode `gpu-compute` of the
  Galerkin solver a few shadow rays differ
  ([agents/gpuGalerkinPlan.md](agents/gpuGalerkinPlan.md)). The causes are not
  known.

### Checks

- `./gradlew build` fails in `verifyAttributeNames`: eight names of `cpp/base`
  and `cpp/vulkan14` do not follow
  [attributesGettersAndSettersNames.md](attributesGettersAndSettersNames.md).
  `./gradlew assemble test` passes.
- Four TypeScript tests can exceed the limit of 5 s of vitest on a loaded
  machine; they pass with `--testTimeout=60000`.

## 2. Deviations from the design rules

- "No `friend`": eight declarations remain in C++, seven in the memory and
  buffer handles of `cpp/vulkan14` (`VulkanBufferSubAllocatorHandle`,
  `VulkanStagingMemorySetID`, `VulkanAllocationID`,
  `VulkanDeviceMemoryAllocator.cpp`, `VulkanDeviceMemoryAllocatorBlockID`)
  and one in `cpp/opengl4` (`OpenGL4DoomSurfaceRenderer`).

- The Java sources of `geometricProcessing/genericPolygonClipper` declare
  the package `...geometricProcessing.polygonClipper`: the folder and the
  package have different names. The other ports use the name of the folder.

- "Pure core without external dependencies": `java/base` depends on
  `jackson-databind`.

- "The toolkit reports through `Logger`": about 125 `System.out` and
  `System.err` calls remain in `java/base`, about 115 `printf` in each C++
  core, and about 40 `console` calls in `@vitral/base`.

- The layer `java/` of TypeScript and Turbo C++ has classes that the JDK
  has not: see
  [agents/javaAbstractionLayerForNonJavaPorts.md](agents/javaAbstractionLayerForNonJavaPorts.md).

## 3. Technical debt

- `TreeMap` and `TreeSet` in C++, Turbo C++ and Rust are a sorted list and not a tree: adding a
  key moves the ones after it. 200,000 keys take seconds.

- Two C++ trees. `cpp/base` and `turboc/base` have 2385 files at the same
  path, of which 116 are identical: almost every change is written twice.

- Dead code: `Torus.java` keeps more than 1100 lines of a commented-out
  analytic solver (`calculateRoot`).

- `HiddenSurfaceRenderer` (2560 lines in Java) checks and repeats each clip
  (`verifiedClip`, `isConsistentClip`, `trapezoids`,
  `clipByConvexPolygon`), although `WeilerAthertonPolygonClipper` solves
  degenerate contacts by itself. The comment of its constant `SCALE` says
  that the tolerances of the clipper are absolute; they are relative to the
  size of the operands.

- Global mutable state, besides the one of section 1: identifier counters
  (`_PolyhedralBoundedSolidEdge.currentId`,
  `_PolyhedralBoundedSolidHalfEdge.currentId`, `GeometryMetadata.lastId`),
  `CsgCrossingMembershipFilter.membershipTest`,
  `CpuTextureSamplingConfig`, `ToneMap.activeToneMapRef`, the counters of the Galerkin
  `GalerkinElement` and `Interaction`, and the textures of
  `ReaderBinNeedForSpeed.setTextures`.

- Boolean set operations and splits run one at a time in each process: the
  operator keeps the numeric context and the identifier namespace of the
  operation in static fields (`_PolyhedralBoundedSolidOperator`), and
  `PolyhedralBoundedSolidModeler` serializes the calls with a lock. It also
  keeps diagnostics in `ThreadLocal`s, so the Java tests run serially inside
  each JVM (`java/base/build.gradle`).

- Tolerances: `VSDK.EPSILON` is used next to more than ten literal values
  (from 1e-15 to 1e-3), and each algorithm has its own policy
  (`PolyhedralBoundedSolidNumericPolicy`, the polygon clipper, the hidden
  surface renderer, the raytracer). There is no common layer of geometric
  predicates.

- Overlapping methods in `Geometry`: containment has `doContainmentTest`
  (`int` constants), `classifyPoint` and `classifyPointCertified`; the
  first hit of a ray has `doIntersectionFirstHit` and `queryFirstHit`.

- `TriangleMesh.clone` in Java and TypeScript leaves out the materials, the
  textures and their ranges; the one of C++ copies them.

- `QuadMesh` exports itself to a new `TriangleMeshGroup` in each ray query,
  which takes most of the time of a scene with it.

- Broad exception handling: about 60 `catch ( Exception ... )` in
  `java/base`.

- The CMake build of `cpp/` has no warning options, except the program
  `triangulatePolygon2D`; `turboc/` builds with `-Wall`.

- TypeScript: about ten thousand non-null assertions (`!`), from the literal port
  of Java references.

- No continuous integration: the test suites, the checks of `scripts/` and
  the deployment to the test machines run on request.

- `ViewportInteractionTechniques.setCamera` changes the camera controller
  only. The caller must also call `setCamera` of the three gizmos before it
  deletes the first camera, as the scene editor does. (gui/viewport)

## 4. Platform limitations

See [portability.md](portability.md).

- DOS, 286 protected mode: the libraries build, but the image of the
  raytracer (about 1.27 MB) does not fit in the 1 MB of a TLINK image.
- Minimalistic kernel, GRUB 2 Multiboot2 x86_64: the screen stays black
  with the standard VGA of QEMU (`-vga std`; it works with `cirrus` and
  `vmware`), and there are no mode changes on real
  hardware.
- Tru64 is verified in an emulator only. OSF/1, IRIX and Solaris are
  targets that are not verified, and macOS has no record of a run in the
  test environment.
- The DOS scene editor (BGI) has the menus only; it does not draw scenes.
- Parallel rendering needs threads: DOS and Debian 1.1 render serially.

## 5. Reports to confirm with a run

They were found by tests of the solver and are not verified against a reference.
Confirm or delete them.

- Galerkin with the shooting method (`SOUTH_WELL`) and `useConstantRadiance`,
  which is off by default: a scene that must converge to 2 converges to -2.
- Galerkin with `SOUTH_WELL` and importance: the direct potential counts twice
  when the potentials exist before `initialize`.

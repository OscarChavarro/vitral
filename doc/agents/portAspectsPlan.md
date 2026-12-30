# Vitral port aspects

The Java implementation under `java/` is the reference of Vitral. Every other
port (`cpp`, `turboc`, `typescript`, and any future one, such as a Rust port)
reproduces it 1:1, with the equivalent technology of its platform.

This document lists the 47 aspects that a port of the Java reference must
cover, and what each one requires to stay at parity. Use it in three
situations:

- **Starting a port.** Take the aspects in order. Each one names its Java
  packages, the Java semantics it depends on, and how parity is verified.
- **Propagating a change from Java to the ports.** Find the aspects whose
  packages the change touches, and apply the parity points of those aspects
  in each port.
- **Bringing a change from a port back to Java.** When a port changes first,
  the change goes into Java, written in Java terms, and then propagates from
  Java to the other ports. A port never becomes the reference for another
  port.

Each port has its own guide for its language and toolchain (for example
`cpp/x86_64_smp_kernel/AGENTS.md`, `turboc/`, `typescript/README.md`), and
[portability.md](../portability.md) describes the platforms and the test
environment. This document stays independent of any port language.

## Parity discipline

1. **Port the code, not the idea.** Keep the control flow, the order of
   mutations, the numeric tolerances, the diagnostics, and the comments that
   state invariants. A simpler or "equivalent" algorithm is not a port.
2. **Port the dependencies first.** For a complex algorithm, port its whole
   private dependency graph first: state types, predicates, allocators,
   ordering helpers and nested result types. Port the public entry points
   after them.
3. **No placeholders.** A port must not contain empty bodies, dummy returns,
   "not implemented" errors, fake renderers or code written only to make the
   build pass. If a Java branch cannot run on a platform, document the
   boundary in the code and make it fail the way Java fails without the
   capability.
4. **Keep names and structure.** Keep the class, method and field names,
   the nested types, the constants, the overloads, the inheritance, and the
   visibility. A port may split a Java file or merge files only where its
   language requires it. When it does, the split or merge must be easy to
   trace back to the Java file.
5. **Implement the library semantics the code needs.** When the port's
   standard library does not behave like the Java library Vitral uses,
   implement that behavior (see "Java semantics that ports must reproduce").
   Do not change the calling code to fit the port's library.
6. **Libraries throw, programs decide.** Library code reports failures as
   exceptions or error values. Only applications end the process.
7. **Tests come from Java.** Translate the Java tests of a package, keeping
   their assertions, fixtures and tolerances. Do not invent tests.
   Additional evidence comes from parity drivers and reference programs, not
   from new test suites.
8. **Shared data stays shared.** The `etc/` tree holds the data that every
   port reads: GUI definitions, dialogs, fixtures, shaders, fonts, images and
   geometry. A port reads these files; it does not keep its own copy with
   different content.

## Procedure for one class

1. Read the current Java source and its nested types. Find its imports,
   subclasses, implementors, callers and tests.
2. If the port already has a version, compare it with Java field by field,
   constructor by constructor, method by method, and error path by error
   path. A file with the same name does not prove parity.
3. Translate the whole class. Resolve each language difference explicitly.
   Do not hide differences with unchecked casts, disabled checks or "any"
   types.
4. Export the class through the port's public surface. Make sure this does
   not create an initialization cycle.
5. Translate the Java tests whose dependencies the port now has.
6. Verify with the aspect gate below.

## Parity drivers

A parity driver is a small throwaway program, kept outside the repository.
It runs the same inputs through the Java class and through the port's class
and prints a canonical text dump of the results. The two dumps must be
identical.

- **Inputs.** Use real fixtures from `etc/`, plus generated cases:
  boundaries, degenerate data, malformed input, values outside their range,
  and Unicode edge cases.
- **Dumps.** Print numbers bit-exactly where they matter: hexadecimal float
  bits, or hashes of pixel and vertex arrays. Print each exception as its
  class name and message.
- **Variable text.** Where the text of a message legitimately depends on the
  runtime (JDK helpful NullPointerException messages, JSON syntax error
  texts), compare only the exception class.
- **Rule.** A difference is either fixed in the port or recorded as a
  boundary beside the code. It is never ignored.

Reference programs (see the last section) give the same evidence end to end:
the same arguments must produce the same console output and the same image
files, compared pixel by pixel or byte by byte.

## Aspect gate

An aspect is at parity in a port when all of the following hold:

- **Inventory.** Every Java class of the aspect's packages has its port
  counterpart, or a recorded boundary (JNI, an excluded platform). Nothing
  is unaccounted for.
- **Completeness.** No placeholder, skipped test, focused test or blanket
  suppression was added.
- **Java reference.** The Java tests of the aspect compile and pass.
- **Port build.** The port builds cleanly, with no warnings that its guide
  treats as errors.
- **Port tests.** The translated tests pass, and the counts of run and
  skipped tests are reported.
- **Parity.** Parity drivers, or reference programs, give identical output
  for the aspect's observable behavior, including error and degenerate
  cases.
- **Platform checks.** Where the aspect reaches the platform (GUI, GPU,
  files, network, threads), it is checked on the real host. In a browser
  that means a browser; on a legacy target it means the target machine or
  its emulator.

## Java semantics that ports must reproduce

These semantics come up in every aspect. Each entry is a behavior of the Java
reference that a port in another language does not get by default.

### Numbers

- **Integers.**
  - `int` is a 32-bit two's-complement integer that wraps on overflow.
    `long` is 64-bit.
  - `byte` is signed. `char` is an unsigned 16-bit UTF-16 code unit.
  - Shift counts are masked: by 31 for `int`, by 63 for `long`.
  - `/` and `%` truncate toward zero.
- **Floating point.**
  - Arithmetic on `float` is binary32: every operation rounds to float.
    Expressions that mix `float` and `double` follow Java's promotion rules.
  - `Float.parseFloat` rounds the decimal literal to binary32 only once.
    Parsing to binary64 and then rounding to float differs at midpoints.
  - `Double.toString` and `Float.toString` print the shortest digit string
    that reads back as the same value, always with a decimal part ("1.0").
- **Casts and rounding.**
  - A cast from `double` to `int` or `long` saturates, and NaN becomes 0.
    A cast from `long` to `int` wraps.
  - `Math.round` rounds half up. `Math.floorMod` and `Math.floorDiv` follow
    the sign of the divisor.
- **Hashes.** `hashCode`-style accumulators (`31 * h + v`) wrap at 32 bits.
  `System.identityHashCode` and `IdentityHashMap` work on object identity.

### Text

- **Strings.** Strings are UTF-16. Lengths, `charAt`, `substring` and
  indices count code units.
- **Whitespace.** These are three different rules:
  - `String.trim` removes characters up to `' '`.
  - `String.isBlank` and `strip` use `Character.isWhitespace`, which does
    not treat no-break spaces as whitespace.
  - Unicode "white space" is a third, different set.
- **Case.**
  - `equalsIgnoreCase` compares code unit by code unit, in upper case and
    then in lower case.
  - `toLowerCase(Locale.ROOT)` does not depend on the locale.
- **Regular expressions.** `String.split` drops trailing empty strings
  unless the limit is negative. `java.util.regex` has its own dialect: the
  meaning of `.`, `^`, `$`, `\s`, `\b`, the POSIX `\p{...}` classes, class
  intersection and inline flags. A port translates the dialect; it does not
  pass a Java pattern unchanged to another regex engine.
- **Formatting.** `DecimalFormat`, `SimpleDateFormat` and `String.format`
  produce exact, locale-dependent text.

### Collections

- `HashMap` and `HashSet` iteration order is only observable when code
  prints or walks it; check every such use. `LinkedHashMap` keeps insertion
  order.
- `Collections.sort` and `List.sort` are stable merge sorts. A comparator
  that returns inconsistent results makes Java throw; it does not make Java
  reorder silently.
- `WeakHashMap` and `IdentityHashMap` compare their keys by identity.
- Iterators fail fast on concurrent modification only where Vitral depends
  on it.

### Exceptions

- **Class and message.** Every exception keeps its class and message. Java
  distinguishes `getMessage()` (which may be null) from `toString()`. An
  exception that overrides `toString` but has no message still has a null
  message.
- **Checked or unchecked.** Checked exceptions and runtime exceptions map to
  the port's error model without being merged. Callers that catch one kind
  must still catch that same kind.
- **No library exit.** Library code never calls `System.exit`. Out-of-range
  pixel access and similar errors are exceptions.

### Streams and files

- `InputStream.read()` returns -1 at end of file.
- `DataInputStream` reads big-endian. The little-endian helpers of
  `PersistenceElement` read signed and unsigned values exactly as written.
- `FileInputStream.available()` returns the bytes between the current
  position and the end of the file. `skip()` seeks, even past the end, and
  returns the distance moved. Readers that loop on `available()` depend on
  both.
- `GZIPInputStream`, `ObjectInputStream` and `RandomAccessFile` keep their
  stream positions and failure behavior.
- Process pipes (`PipeInputStream`, `PipeOutputStream`) give their
  child process a lifetime, which closing the stream ends. Closing a
  `PipeOutputStream` closes the child's standard input and then waits for the
  child to exit; it never kills it, so the command consumes all the input.

### JSON (Jackson)

- `get` and `path` differ. `get` returns null for a missing field. `path`
  returns a missing node, and every accessor of a missing node returns its
  default.
- `asText` gives "null" for a JSON null, an empty string for an object or an
  array, and a floating-point number with a decimal part.
- `asInt`, `asBoolean` and the other `as*` methods convert texts, numbers and
  booleans by Jackson's rules: integral numbers count as booleans, and
  numeric text is parsed.
- An empty or blank document reads as a missing node, not as a syntax error.
- A document that is not JSON is an error. Jackson throws a
  `JsonProcessingException`; a port without exceptions in its JSON layer
  (C++, whose Turbo C++ target has none) reads it as a missing node and
  gives the problem through its mapper, and each caller turns it into the
  error its Java version gives.

### Concurrency

- Java threads map to the port's model: native threads, workers, or one
  cooperative scheduler on targets without threads. The output of a
  parallel computation, such as a parallel raytrace, must equal the serial
  output.
- `ThreadLocal` scratch data and mutable kernel state must be private to
  each worker.
- Progress, cancellation and errors follow the same contract in every port
  (aspect 12).

### Graphics

- JOGL calls `GLEventListener.init` again whenever it creates a new GL
  context. A port's GPU layer must therefore re-create every GPU object
  (programs, buffers, textures, framebuffers) after the context is lost and
  restored. Caches of GPU objects must not survive a context change.
- GLU tessellation, point sizes, polygon modes, line widths and the
  orientation of framebuffer readback are observable. A platform without one
  of them must reproduce the result, not drop it.
- AWT and Swing map to the port's toolkit (Xt/Motif/Athena/GTK/Xlib, HTML,
  DOS graphics). The comparison is by responsibility: what the user sees and
  can do, and which commands run.

### Native boundaries

Some Java classes only bind native C or C++ code through JNI:

- `NativeLibraryLoader`;
- `NativeImageReaderWrapper`, with its header class;
- `SpharmonicKitWrapper` (aspect 47);
- the LZW decompressor library.

For each of these, a port can:

- port the native code;
- bind the native library;
- or take the path Java takes when the library is not loaded.

Whichever it does, it must state its choice.

## Aspect index

| # | Aspect | Java packages (under `vsdk/`) |
|---|---|---|
| 1 | Java runtime compatibility | the JDK and third-party APIs imported by `java/base` |
| 2 | Common entity foundation | `toolkit/common` (root) |
| 3 | Linear algebra | `toolkit/mathCore/linealAlgebra`, `.../exceptions` |
| 4 | Symbolic algebra | `toolkit/mathCore/symbolicAlgebra` |
| 5 | Color | `toolkit/common/color` |
| 6 | Logging | `toolkit/common/logging` |
| 7 | Memory management | `toolkit/common/memoryManagement` |
| 8 | Numerics and quasi-Monte Carlo | `toolkit/mathCore/numerics`, `toolkit/mathCore/numericalAnalysis/{lowDiscrepancySequences,cubatureRules,monteCarlo,pseudoRandomNumberGeneration,fixedPointArithmetic}` |
| 9 | Data structures | `toolkit/common/dataStructures` |
| 10 | Statistics | `toolkit/mathCore/statistics` |
| 11 | Command-line options | `toolkit/common/commandLineOptions` |
| 12 | Progress monitors | `toolkit/gui/feedback`, `.../parallel` |
| 13 | Tangible interfaces | `toolkit/gui/tangibleInterfaces` |
| 14 | Media: images, sound and music | `toolkit/media/**`, `toolkit/render/music`, `toolkit/gui/{media,music}/**` |
| 15 | General processing | `toolkit/processing`, `.../linealAlgebra` |
| 16 | Materials | `toolkit/environment/material` |
| 17 | Geometry base | `toolkit/environment/geometry`, `.../boundingVolumeHierarchy`, `.../spatialIndex`, `.../point` |
| 18 | Curves | `toolkit/environment/geometry/curve` |
| 19 | Geometry elements | `toolkit/environment/geometry/element` |
| 20 | Boundary-representation nodes | `toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes` |
| 21 | Surfaces | `toolkit/environment/geometry/surface`, `.../polygon`, `.../doom` |
| 22 | Volumes and boundary representation | `toolkit/environment/geometry/volume`, `.../polyhedralBoundedSolid` |
| 23 | Backgrounds | `toolkit/environment/background` |
| 24 | Cameras | `toolkit/environment/camera` |
| 25 | Geometric processing | `toolkit/environment/geometry/geometricProcessing/**`, `toolkit/physics/doom` |
| 26 | Lights | `toolkit/environment/light` |
| 27 | Tone mapping | `toolkit/common/color/toneMapping` |
| 28 | Scene model | `toolkit/environment/scene`, `.../csg`, `.../doom` |
| 29 | Numerical analysis | `toolkit/mathCore/numericalAnalysis/{lookUpTables,polynomial}` |
| 30 | I/O wrappers | `toolkit/io` (root), `toolkit/io/wrapper` |
| 31 | I/O metadata | `toolkit/io/metadata` |
| 32 | Binary I/O | `toolkit/io` (root: `PersistenceElement` and its implementations), `toolkit/io/wrapper` |
| 33 | Image I/O | `toolkit/io/image/**` |
| 34 | XML I/O | `toolkit/io/xml` |
| 35 | VRML I/O | `toolkit/io/geometry/vrml` |
| 36 | Geometry, sound and music I/O | `toolkit/io/geometry/**`, `toolkit/io/sound/**`, `toolkit/io/music/**` |
| 37 | SGL | (no package) |
| 38 | GUI model and controllers | `toolkit/gui`, `.../camera`, `.../controllers`, `.../dialog/**`, `.../editor`, `.../gizmo`, `.../viewer/**`, `.../viewport`, `.../visualAnalytics`, `.../widget/**` |
| 39 | Software shaders | `toolkit/render/shaders` |
| 40 | CPU rendering | `toolkit/render`, `.../dithering`, `.../doom`, `.../feedback`, `.../gizmo`, `.../globalIllumination/**`, `.../hiddenLine`, `.../hiddenSurface`, `.../illumination`, `.../raster/**`, `.../raytracing`, `.../sampling`, `.../stereo`, `.../viewport`, `.../visualAnalytics` |
| 41 | GPU rendering | `java/jogl4`: `toolkit/render/jogl/**`, `toolkit/fixtures`; `toolkit/render/glsl` |
| 42 | Animation | `toolkit/animation` |
| 43 | Application framework | `framework/**` |
| 44 | GUI persistence | `toolkit/io/gui` |
| 45 | Inventory closure | all of the above |
| 46 | Parity and dependency closure | all of the above |
| 47 | SpharmonicKit | `toolkit/processing/SpharmonicKitWrapper`, `pkgs/SpharmonicKit27` |

The AWT/Swing adapters of `java/awt` (`toolkit/gui`, `toolkit/gui/editor`,
`toolkit/io/image`, `toolkit/media/sound`, `toolkit/render/awt`,
`toolkit/render/swing`) belong to aspects 14, 33, 38 and 40. Each port compares them with its own toolkit adapters
by responsibility.

To list the Java classes of an aspect, run this from the repository root,
with the aspect's package:

```sh
find java/base/src/main/vsdk/toolkit/mathCore/linealAlgebra -name '*.java' | sort
```

The Java tests of an aspect are under the same packages in
`java/base/src/test`.

## Aspects

### 1. Java runtime compatibility

The JDK and third-party APIs that `java/base` imports:

- `java.io`;
- `java.lang` and `java.lang.reflect`;
- `java.math`;
- `java.net`, including `java.net.http`;
- `java.nio`, including `java.nio.charset` and `java.nio.file`;
- `java.text`;
- `java.util`, `java.util.concurrent` (with `.atomic`),
  `java.util.function`, `java.util.regex` and `java.util.zip`;
- `javax.xml.transform`;
- `org.w3c.dom`;
- Jackson's `JsonNode` and `ObjectMapper`.

The current list comes from the imports:

```sh
grep -rhoE '^import (static )?(java|javax|org|com)\.[A-Za-z0-9_.]+' java/base/src/main | sort -u
```

- Reproduce the library behavior described in "Java semantics that ports
  must reproduce". Implement it where the port's library differs.
- Map Java annotations that have no runtime effect to nothing. Do not
  create empty classes for them.
- Give concurrency a single contract in this aspect: threads, executors,
  futures, atomics and `ThreadLocal`. Every other aspect uses it.
- Keep platform-neutral code free of files, windows and GPU calls. Put the
  runtime bindings in adapters, so that a port can build its core without
  them.
- Verify with parity drivers for number parsing and formatting, the regex
  dialect, the stream helpers and the collections.

### 2. Common entity foundation

- Port the entity and exception hierarchies, the `VSDK` utilities and the
  `PresentationElement` dependency.
- `VSDK` carries the fatal-report configuration and the conversion helpers,
  such as `unsigned8BitInteger2signedByte`. Ports must produce the same
  bytes.

### 3. Linear algebra

- Keep the `double` and `float` variants of the vectors, matrices and
  quaternions, and the complex arithmetic. Each `float` variant computes in
  binary32.
- Keep the overloads, the bounds checks, the mutability of each type, the
  matrix exceptions and the text of `toString`.
- Translate the `mathCore/linealAlgebra` tests.

### 4. Symbolic algebra

- Port the `StreamTokenizer`-based recursive-descent parser literally. A
  precedence-climbing rewrite changes both the trees it builds and the text
  of its errors. Example: Java folds a negative literal into a constant,
  while a rewrite produces a unary minus node.
- Keep operator precedence, associativity, named constants, the evaluation
  order and the error messages.
- Verify with `AlgebraicExpressionExample`.

### 5. Color

- Keep the `ColorRgb`, `ColorRgba` and CIE conversions with their exact
  arithmetic, including clamping and `float`/`double` mixing.

### 6. Logging

- Keep the logging levels, the message format, where each level is printed,
  and what happens on a fatal report.
- No logging method may be a no-op.

### 7. Memory management

- `MemoryPool` reuses objects with Java's allocation semantics. Keep its
  observable behavior: what reuse returns, and what resetting clears.

### 8. Numerics and quasi-Monte Carlo

- Keep `FloatingInterval`'s interval arithmetic with its rounding.
- The low discrepancy sequences (Halton, Sobol, Faure, Niederreiter) and the
  pseudo-random generators give the values of Java exactly. The
  characterization hashes of their tests are the same in every port.
- Keep the points and weights of the cubature rules.

### 9. Data structures

- Keep the traversal order of the containers, trees and lists, and their
  mutation behavior during traversal and their bounds errors.
- Primitive-specialized containers keep Java's numeric types.
- Translate the `common/dataStructures` tests.

### 10. Statistics

- Keep the counters and reports (geometry, solid texture, raytrace), their
  64-bit counts, and their text format.
- Instrumentation that is optional must cost nothing when disabled.

### 11. Command-line options

- Port `common/commandLineOptions`: the declaration of options, the parser, its
  diagnostics and the help text. The rules are in
  [commandLineOptions.md](../commandLineOptions.md).
- No program walks its arguments by hand, and the texts of errors and help are
  the same in every port.

### 12. Progress monitors

- Port the contracts for progress events, producers, consumers, reporters
  and listeners, including parallel progress.
- Reports must arrive in the same order and with the same values, whichever
  threading model the port uses.

### 13. Tangible interfaces

- Port `TangibleInterfaceNetworkClient` with its WebSocket lifecycle:
  connecting, receiving messages, handling partial and malformed input,
  disconnecting and reconnecting. Its message patterns use the regex
  dialect.
- Port the pose model and the controllers.
- The editor's connection dialog (aspect 44) drives the connection through
  a `DialogSession`.

### 14. Media: images, sound and music

- Keep each pixel format's memory layout (byte, short and int) and its
  signedness.
- Keep the palettes, the z-buffers and the 2D and procedural solid textures.
- Out-of-range pixel access throws.
- Compare images through hashes of their pixels.
- Sound and music: port the models, the mixer and the synthesizers with their
  arithmetic; compare their samples. The device is an adapter of each platform,
  and a port without one uses `SilentPcmSoundOutput`. See
  [audio.md](../audio.md) and [waveTables.md](../waveTables.md).

### 15. General processing

- Port the general algorithms and the `processing/linealAlgebra` strategies,
  for example `LinearAlgebraStrategiesConsistencyTest`.
- `SpharmonicKitWrapper` is aspect 47.

### 16. Materials

- Keep the numeric defaults, the presets, equality, copying, and every
  value that serialization makes visible.
- Microfacet data files are read from `etc/materials`.

### 17. Geometry base

- Port the `Geometry` root contract, intersection and bounding volumes.
- Port the bounding-volume hierarchy and the spatial indices with their
  construction order, so that traversal and hit results are identical.

### 18. Curves

- Keep the evaluation of parametric curves and their aggregates, including
  the behavior at parameter boundaries.

### 19. Geometry elements

- Port the element abstractions (rays, triangles, vertices and others) with
  their ownership and reference semantics.
- A port must not replace a shared reference with a copy, or a copy with a
  shared reference.

### 20. Boundary-representation nodes

- Port the solid, face, loop, half-edge, edge and vertex nodes, and every
  relationship between them.
- Keep the identifiers and the list orders. Validators and reports print
  them.

### 21. Surfaces

- Port the surfaces, the mesh containers, polygon contours and parametric
  evaluation.
- Keep mesh layout and ordering exactly. Renderers and exporters depend on
  them.

### 22. Volumes and boundary representation

- Port the primitive volumes, including `VoxelVolume` and its threshold.
- Port the polyhedral bounded solid: topology, predicates, validators,
  Euler operators and numeric policy.
- Translate the `volume` and `polyhedralBoundedSolid` tests.

### 23. Backgrounds

- Keep background sampling (simple, cube map, spherical) independent of any
  display backend.

### 24. Cameras

- Keep projection math, clipping, ray generation and jitter (including
  spherical jitter) exactly. Raytraced images depend on them bit for bit.

### 25. Geometric processing

- Port the polygon clippers, polygon triangulation (monotone decomposition,
  ear clipping and the Delaunay family) and the set operators of the polyhedral bounded solid. The set-operator
  packages are `booleans`, `classification`, `intersection`, `topology`,
  `construction`, `fallbacks`, `slicing`, `validation` and their fixtures.
- Keep the tolerances, the order of topology mutations, the diagnostics and
  the deterministic ordering.
- This is the largest aspect. Port each private dependency before the
  public operation that uses it.
- Translate the `polyhedralBoundedSolidOperators` tests, which form the
  largest test group.
- Verify with `PolygonTriangulation`, over all `etc/polygons` fixtures.

### 26. Lights

- Keep light models, attenuation and color behavior.

### 27. Tone mapping

- Port the tone mapping operators of `common/color/toneMapping` with their exact
  arithmetic.

### 28. Scene model

- Port the scene containers, the object bindings, the active camera and
  background indices, and traversal.
- Port the CSG scene tree, `scene/csg`, with its tests.

### 29. Numerical analysis

- Port the lookup tables and the polynomial solvers, keeping their numeric
  behavior at roots and in degenerate cases.

### 30. I/O wrappers

- Port `FileLocator`, `PersistenceElement` and the stream wrappers,
  including the process pipe streams.
- Port `XmlException`.
- Keep EOF behavior, resource lifetime and error behavior.
- Keep file discovery relative to the shared `etc/` tree.

### 31. I/O metadata

- Port `ShapeDescriptorPersistence` (the persistence of shape descriptors).

### 32. Binary I/O

- Keep the binary semantics of the shared helpers: Java `long`, signedness,
  endianness and EOF.
- Keep the decompression wrappers: GZIP, and the LZW decompressor, which a
  port may write in its own language (see "Native boundaries").

### 33. Image I/O

- Port the `ImagePersistence` dispatcher and its format helpers (Targa,
  SGI, RGBE, color palettes), and the format detection. Keep their exact
  binary output and their failure on malformed or truncated data
  (`ImageNotRecognizedException`).
- `NativeImageReaderWrapper` is a JNI boundary. Without the native library,
  Java falls back to its pure-Java readers.
- AWT image import and export belong here, compared by output.

### 34. XML I/O

- Keep the line tokenizer, node parameters, byte spans and the results on
  malformed input.

### 35. VRML I/O

- Port the reader and the writer of `io/geometry/vrml`, with the compressed input
  (`.wrz`, `.wrl.gz`).
- Keep its results on malformed input.

### 36. Geometry, sound and music I/O

- Port every importer and exporter:
  - 3DS, with its chunk hierarchy;
  - ASE, OBJ, PLY, VTK, GTS and VRML;
  - MD2 and Need for Speed binaries;
  - MIT `.ray` scenes and their quad and triangle groups, and MGF scenes;
  - Doom WAD files;
  - altimetry, parametric curves and bicubic patches, and binary
    viewpoints;
  - fonts;
  - STEP, reader and writer, and the STL writer;
  - WAV sound, compressed audio, General MIDI and MUS songs, and `.pat`
    instruments.
- Port `EnvironmentPersistence`, the dispatcher that chooses the reader.
- 3DS readers loop on `available()` and use `skip()`; see "Streams and
  files".
- Arithmetic done in `float` (for example texture coordinates) must stay
  binary32.
- Translate the I/O tests, for example `ReaderMitSceneTest` and
  `StlWriterTest`.

### 37. SGL

- No Java package belongs here. It is a checkpoint in the dependency graph.

### 38. GUI model and controllers

- Port the platform-neutral interaction model:
  - camera controllers and the camera-control schemes;
  - gizmos;
  - viewports, the generic editor and visual analytics;
  - widgets and widget variables;
  - the dialog runtime: `DialogSession`, `DialogFileFilter` and
    `DialogTreeNode`.
- Each controller must give the same result for the same input events.
- The toolkit bindings come in two layers:
  - Java's AWT/Swing adapters are `java/awt` (`render/swing`, including
    `SwingDialogHost`; `render/awt`; `gui/editor`).
  - Each port has its own counterparts in its toolkit.
- A dialog host builds its forms and file choosers from the shared dialog
  definitions (aspect 44): file filters from the definition, labels from
  its keys, and actions through a `DialogSession`.
- Translate the `gui` tests, for example `CameraControllerInteractionTest`.

### 39. Software shaders

- Port the CPU shaders: lighting, texture sampling, bump mapping,
  interpolation and numeric edge cases.
- Raytraced images must match bit for bit.

### 40. CPU rendering

- Port the CPU renderers:
  - rasterization and polygon scan conversion;
  - hidden lines and hidden surfaces (Weiler–Atherton);
  - wireframe, dithering, stereograms and 2D gizmo drawing;
  - global illumination by Galerkin radiosity, with its discontinuity meshing;
  - the raytracers: `SimpleRaytracer` and `ParallelRaytracer`, with tiling.
- Parallel rendering must give the same image as serial rendering.
- Translate the render tests, for example `HiddenLineRendererTest` and
  `RasterTileGeneratorTest`.
- Verify with `RaytracingOfflineExample` (serial and parallel give the same
  file), `Rasterizer2DExample` and `WireframeOfflineExample`.

### 41. GPU rendering

- Port every JOGL4 renderer of `java/jogl4` to the port's GPU API (OpenGL,
  WebGL 2, or the target's renderer). This covers:
  - camera, light, material and image renderers;
  - mesh and surface renderers;
  - volume renderers, including `VoxelVolume`;
  - gizmos, viewports, polyhedral-solid debug views and fixtures.
- Each JOGL4 file has one counterpart, named by replacing the `Jogl4`
  prefix.
- Light calls (`glLight`) are only in the light renderers, and material calls
  (`glMaterial`, shading model) only in the material renderers. Applications do
  not reset the matrices or change the culling by themselves.
- Check these on the real host:
  - context initialization and shader compilation (`etc/glslShaders`);
  - geometry and texture upload, including RGB, RGBA, compressed and 3D
    textures;
  - framebuffer readback, color and depth;
  - resource disposal, so that leaving a view releases its context;
  - context recovery, as described in "Graphics" above.

### 42. Animation

- Port the animation controllers, timers and frame state.
- State transitions must be deterministic whatever scheduler the port uses.

### 43. Application framework

- `framework/Component` and the 2D shape-descriptor generators
  (`ShapeDescriptor2DGenerator`, `ShapeDescriptor2DGeneratorFourier`) are
  reusable contracts.
- A port may treat this aspect as outside its scope. Its applications then
  orchestrate themselves.

### 44. GUI persistence

`GuiPersistence` reads the Aquynza GUI definitions (`etc/gui/english.json`,
`spanish.json` and the language list). `DialogPersistence` reads the shared
dialog schema (`etc/gui/dialogs.json`).

- Follow Jackson's node semantics exactly (see "JSON (Jackson)"):
  - `asText` of a JSON null is "null";
  - booleans may be given as `"on"` or `"true"`;
  - type names are compared with `equalsIgnoreCase`;
  - an empty document reads as a missing node.
- **Command images.** A missing or unreadable icon prints a warning and
  loading goes on.
- **Dialog validation.** Errors are `IllegalArgumentException`s whose
  messages give the element's path (`dialogs[i].content[j].children[k]`).
  Validation covers:
  - the schema version, read with `asInt`;
  - required, non-blank identifiers, using Java's `isBlank`;
  - duplicate dialog ids (also against dialogs already in the widget);
  - duplicate element ids within a dialog;
  - the closed set of element kinds: `column`, `row`, `textInput`,
    `button`, `tree`, `action`, `fileChooser`, `fileFilter`, `slider`,
    `label` and `checkbox`;
  - a required binding or action for each kind.
- **Missing fields.** A missing name in a GUI definition raises
  `ExceptionWidgetBadName`, whose message is null.
- **Load failure.** If the language GUI file or `dialogs.json` cannot be
  loaded, the application reports "Fatal error: can not open GUI file". This
  covers missing, malformed and invalid files.
- **Dialog behavior.** A dialog host must behave like `SwingDialogHost`:
  - **Import chooser.** Its filters come from the `scene.import` definition,
    with no "all files" filter.
  - **`tangible.connect`.** Each element is laid out by its kind.
  - **Empty endpoint.** It starts no action.
  - **During a connection.** The button shows "connect".
  - **Failed connection.** The button shows the retry message in red.
  - **Closing the window.** It closes the dialog session.
- **Translated labels.** Every label comes from the message keys of the
  current language.

### 45. Inventory closure

- Compare the Java inventory with the port in both directions.
  - **Every Java production class** has a counterpart, or a stated boundary:
    JNI, excluded, or an aspect outside the port's scope.
  - **Every port-only file** is one of three things: a helper split out of a
    Java class, a platform adapter (toolkit, file system, browser, worker),
    or legacy code kept on purpose.
- [portParityPlan.md](portParityPlan.md) has the open gaps and describes a name-based comparison of classes and
  methods that can drive this check.

### 46. Parity and dependency closure

- Check the public API of each class against Java (constructors, overloads,
  accessors), its private algorithm dependencies, and the test coverage.
- Check that the port's packaging exposes what its applications import.
- Private Java helpers that the port has inlined must still be traceable to
  their Java source.
- A port may treat this deeper audit as outside its scope, and rely on the
  aspect gates instead.

### 47. SpharmonicKit

`vsdk.toolkit.processing.SpharmonicKitWrapper` binds the native
`spharmonickit` library: the CMake project `pkgs/SpharmonicKit27`, C++11
classes. When the library is not loaded, Java reports the error
once, on the first call, and the wrapper does nothing.

A port must take one of three paths:

- port the library to its language;
- bind the native library where its platform allows it;
- or keep Java's behavior without the library, and say so.

## Reference programs

The Java testsuite programs are the cross-port oracles. A port reproduces
them with the same arguments, the same `run*.sh` entry points and the same
`etc/` data. It then compares their console output and their output files.

- **Offline programs** (`java/testsuite/OfflineExamples`):
  `AlgebraicExpressionExample`, `ImageOfflineExample`,
  `KurlanderBowlBuilder`, `PolygonTriangulation`,
  `PolyhedralBoundedSolidExpotImportExample`, `Rasterizer2DExample`,
  `RaytracingOfflineExample`, `SoundPlayerExample` and
  `WireframeOfflineExample`.
- **Interactive GPU programs** (`java/testsuite/Jogl4Examples`, with
  `_APITests/_JOGL4HelloWorld`): `CameraExample`, `DoomExample`,
  `ImageExample`, `MD2Example`, `MeshExample`, `OfflineRasterizationExample`, `PolygonClippingExample`,
  `PolyhedralBoundedSolidExample`, `ShadersExample` and
  `SolidTextureExample`.
  - Compare the image they draw and their keyboard and mouse controls.
  - Check context recovery and release (aspect 41).
- **Scene editor** (`java/testsuite/ApplicationCases/SceneEditorApplication`)
  exercises aspects 38, 40, 41 and 44 together. In particular:
  - the GUI and dialogs in every language;
  - importing every geometry format, including complete MIT `.ray` scenes;
  - exporting to OBJ, GTS and VTK;
  - voxelization;
  - CPU and GPU viewports;
  - the tangible-interface client;
  - the agent (MCP) command protocol.
- **Other programs** (`VSDKExamples`, `Techniques`, `Tools`, `Benchmarks`)
  are ported when a port takes on the aspects they exercise.
  `MatrixExample` carries `MatrixExampleTest` and `CommandLineOptionsTest`.

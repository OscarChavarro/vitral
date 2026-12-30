# Rust port migration plan

Plan to add a Rust port of Vitral, built with Cargo, in a folder `rust/`. It is
not started: there is no Rust code. The other ports are prepared for it: private
attributes, and an ownership tag in each pointer
([rustPreparationPlan.md](rustPreparationPlan.md)).

**Goal: safe Rust only**, enforced by the compiler, without libraries written in
other languages. Java is the reference:
[portAspectsPlan.md](portAspectsPlan.md) has the aspects, the parity discipline
and the gate, and all of it applies here. C++ is the source of the translation,
because its files, its explicit memory and its `java::` layer are the closest to
what Rust needs. [ownershipMap.md](../ownershipMap.md) gives the Rust expression
of each of its pointers.

## Safety rules

### Vitral code

- Every crate has `#![forbid(unsafe_code)]`, and the workspace sets
  `unsafe_code = "forbid"`. There are no exceptions, neither for adapters nor
  for performance.
- So these do not exist here: raw pointers, `unsafe impl Send`, `transmute`,
  `get_unchecked`, `static mut`, uninitialized memory, SIMD intrinsics,
  memory-mapped files, and FFI in both directions.
- They are replaced by: arenas with typed indices for graphs with back links;
  `Rc`, `Weak` and `RefCell` for shared objects of a scene, and immutable `Arc`
  snapshots for parallel readers; checked indexing and iterators; `OnceLock`,
  `LazyLock` and `Mutex` for global state; `from_le_bytes` for binary formats.

### Dependencies

The trusted base is the standard library, the operating system and, only for the
GPU and the windows, the driver and the windowing system. For the rest:

1. No code in another language is compiled or linked: no `-sys` crates, no
   build scripts with `cc`, `cmake`, `bindgen` or `pkg-config`.
2. First choice: Vitral's own implementation, ported. These exist:
   - zlib, PNG and JPEG, reading and writing: `pkgs/zlib`, `pkgs/libpng`,
     `pkgs/libjpeg` (C++), and the readers `ImagePersistencePngReader` and
     `ImagePersistenceJpegReader` of Java and TypeScript;
   - `GZIPInputStream` and `Inflater` of `typescript/base/src/main/java/util/zip`;
   - OpenEXR without library: `ImagePersistenceExr` and its decoders;
   - JSON, DOM and regular expressions: `cpp/base/src/main/jackson`,
     `org/w3c`, `javax/xml` and `java/util/regex`.
3. Second choice: a crate in pure Rust, with its whole tree, that forbids
   `unsafe`. One with internal `unsafe` needs to be widely audited, and the
   approval of the user.
4. The accepted crates are listed with their version and reason in
   `rust/doc/dependencies.md` and `rust/deny.toml`. The core crates depend on no
   crate with `unsafe`.

### Enforcement, in `rust/scripts/compile.sh`

`cargo deny check` (bans, advisories, licenses, sources), a text check for
`unsafe`, `extern "C"`, `no_mangle` and `#[link`, and at the end of each phase a
`cargo geiger` report.

## Workspace

```
rust/
  Cargo.toml  Cargo.lock  rust-toolchain.toml  deny.toml
  doc/dependencies.md
  jre/        crate vitral_jre: Java runtime layer (groups 08, 09)
  base/       crate vitral_base: core of the toolkit (groups 11 to 71)
  gpu/        crate vitral_gpu: GPU renderers
  window/     crate vitral_window: windows, events and sound devices
  viewer/     crate vitral_viewer
  testsuite/  reference programs and scene editor
  scripts/    compile.sh, runTests.sh, coverage.sh, safetyReport.sh
```

- One crate per band of groups, not per group: Cargo forbids cycles between
  crates and some groups depend on each other. The order inside a crate is
  checked with the dependency analyzer.
- The module path follows the Java package, with one module file per Java class.
  A file that joins or splits classes says so in its header.
- Features: `png`, `jpeg`, `truetype`, `exr` (Vitral's own code) and `parallel`
  (on by default). A `std` feature only if a target without `std` enters the
  scope.
- Tests are the Java tests, translated, with one module per test class. They run
  in parallel; the slow ones have `#[ignore]`.
- `cargo vendor` for machines without network. The toolchain is pinned.

## Language mapping

Each point is one decision, written in `rust/README.md` in phase 0 and not
repeated per class.

### Classes

- Abstract class or interface: a trait. The state of an abstract class is a
  struct inside each subclass, with an accessor in the trait. Deep hierarchies
  are chains of traits, with `as_any` for `instanceof` and casts.
- An open hierarchy is not replaced by an enum. Enums are for Java enums and
  closed sets of constants.
- `toString`, `equals`, `hashCode` and `clone` map to `Display`, `PartialEq`,
  `Hash` and `Clone` only when the semantics of Java are the same.
- `pub(crate)` fields to reach the state of another class break the rule against
  `friend`: use accessors.
- Classes, methods, attributes and packages keep the literal names of Java
  (`getX`, `linealAlgebra`), with the naming lints off, so the parity tools need
  no mapping.
- Overloads get a suffix from the types of their parameters, in a table for each
  class. Operators are optional and call the methods with Java names.

### Ownership and graphs

- Boundary representation, triangulations, hierarchies of volumes, clipper
  graphs and Galerkin hierarchies: arenas (`Vec<HalfEdge>`) with typed indices
  (`HalfEdgeId(u32)`). Removing a node keeps the other indices, because the
  Euler operators and the boolean kernel keep identifiers. The printed
  identifiers are the ones of Java. The nodes of C++ keep their place in their
  list (`ArrayLinkable`), so next and previous stay O(1).
- Scene: `Rc<RefCell<T>>` in serial code, `Weak` for back references and
  listeners, and an `Arc` snapshot that does not change during a render.
- A `BORROW` kept longer than a call is not an attribute `&mut T`: the table of
  [rustPreparationPlan.md](rustPreparationPlan.md#readiness-for-safe-rust) gives
  the expression of each case.
- `null` is `Option`. `dispose()` is `Drop`. The classes of
  `common/memoryManagement` exist only where they are API of Java.

### Errors

- A Java exception that a caller catches or a test asserts is a `Result`. Inside
  there is one struct, `Throwable`, with a descriptor of its class (the Java name
  and the superclass), the message and the cause.
- Each exception class of Java is a thin type around `Throwable`, and it is the
  one in the signature, as `throws` in Java: `Result<i32, IOException>`. The
  descriptor remains when the type changes: an `EOFException` returned as
  `IOException` is still an `EOFException` for `isInstanceOf`.
- A macro of `vitral_jre` declares the type, its descriptor and a `From` to each
  of its superclasses, so `?` converts only from a class to its superclasses.
  Every crate declares its own exceptions with it.
- A `catch` is a `match` with `isInstanceOf::<EOFException>()`. The `catch` of a
  base class takes its subclasses too.
- A method that throws classes of different branches returns their nearest common
  superclass, and its comment names them. The unchecked exceptions, those of
  `RuntimeException`, are in the signature only when a caller catches them or a
  test asserts them.
- The hierarchy is the one of Java. The few classes with more data than the
  message, as `ParseException`, keep it in an optional part of `Throwable`.
- `panic!` is only for what Java reports as an `Error`. Only `main` ends the
  process. An access out of an image is an `Err`.

### Numbers

| Java | Rust | Action |
|---|---|---|
| `int` wraps on overflow | panics in debug | `wrapping_*` in hashes, generators and checksums |
| masked shifts, `>>>` | panics, no operator | `wrapping_shl`, `wrapping_shr`; shift as unsigned |
| `MIN_VALUE / -1` | panics | `wrapping_div` |
| `(int)` of a `double` saturates | `as` saturates | none |
| `Math.round`, `floorMod`, `floorDiv` | different for negatives | port them |
| `Double.toString`, `Float.toString` | no `.0`, no `E` | port `_FloatingDecimal` |
| `java.util.Random` | does not exist | port it |

Rust does not fuse `a * b + c`, which helps the parity. Where a parity driver
needs exact transcendental functions, port `StrictMath` (fdlibm).

### Text, collections and concurrency

- `JString` in `vitral_jre`, with the API of Java in UTF-16 units, where the code
  indexes or measures strings. `String.format`, `split`, `DecimalFormat` and
  `StringTokenizer` are ported, because their output is compared.
- Regular expressions: port `java::util::regex`. The crate `regex` has other
  syntax, and neither lookaround nor back references.
- Port `PriorityQueue`, `HashMap`, `LinkedHashMap`, `TreeMap` and `TimSort` of
  the `java::` layer: the order of the ones of Rust is different. `ArrayList` is
  `Vec`, and `ArrayDeque` is `VecDeque`.
- Threads: `std::thread::scope`, `mpsc`, `Mutex` and atomics under thin types
  with the Java names. Each worker has its own workspace and an immutable view,
  and the results are merged in a fixed order, so the parallel output is the
  serial one. `rayon` changes the order of effects and has `unsafe`: not used.

## External libraries

| Library of the C++ port | In Rust |
|---|---|
| libpng, libjpeg, zlib, OpenEXR | Vitral's own codecs (above) |
| FreeType | a TrueType reader of Vitral (`cmap`, `loca`, `glyf`), or `ttf-parser` if it has no `unsafe`. The outlines are a parity target, the pixels of labels are not |
| ALSA, Core Audio, OSS, mpg123, vorbis, avcodec | none in the core: the models `media/sound`, `media/music` and `media/video` are ported with `SilentPcmSoundOutput`. A device or a decoder needs a crate of the platform list |
| OpenGL, Vulkan, GLUT, Xt, Xaw, Motif, GTK, Xlib | the safe GPU and window crates |
| sockets, processes, directories | `std::net`, `std::process`, `std::fs`; not `libc` or `nix` |
| SpharmonicKit, LZW | port them (`pkgs/SpharmonicKit27`, `pkgs/LempelZivWelch`) |

`NativeLibraryLoader` and `NativeImageReaderWrapper` follow the path of Java
when the library is not loaded.

**GPU stack** (decision of the user, before phase 9):

- `wgpu` with `winit`: the most audited one; Vulkan, Metal, DirectX, OpenGL and
  WebAssembly. The shaders need a WGSL version and the renderers another
  structure. Recommended, because the goal is safety.
- `glium` with `winit`: uses the GLSL shaders of `etc/` and keeps the structure
  of `cpp/opengl4`, with fewer maintainers, and OpenGL is deprecated in macOS.

Only `gpu/`, `window/`, `viewer/` and the interactive programs depend on them.

## Future work: phases

The phases follow the groups of the project `vitralCpp` of the VSDK dependency
graph analyzer: a group depends only on groups with a lower or equal number.
Before each phase, bring the grouping up to date with its MCP tools
(`analyze_grouping`, `assign_nodes`), without orphans or red relations. Groups
with the same number are independent, except `64_gui_gizmo` and
`64_gui_viewport`, which go together.

A phase is done when each group passes the aspect gate: inventory, no
placeholders, Java tests translated and passing, clean build, and parity drivers
with the output of Java.

| Phase | Groups | Notes |
|---|---|---|
| 0. Workspace | - | Crates, scripts, safety tools, the decisions of "Language mapping", a parity driver that prints as the Java one, and a Rust graph builder in the analyzer |
| 1. Java layer | `08`, `09` | Order: numbers, strings, exceptions, collections and sorting, formatting, random numbers, streams, files, sockets, processes, concurrency, regular expressions, JSON, DOM. The evidence is the C++ tests of `base/src/test/java` and drivers against JDK 17 |
| 2. Foundation | `11` to `18` | `common`, `mathCore`, color and tone mapping, data structures, statistics, animation, command line options, progress monitors. Exact bits in the random and low discrepancy sequences. The list storage is designed with the arenas of phase 4 |
| 3. Media and processing | `19`, `20`, `21` | Images, solid textures, sound, music synthesis (its samples are compared exactly), Doom media, materials |
| 4. Geometry | `22` | The root first, then curves, elements, hierarchies of volumes, clippers, surfaces and volumes. The arena design is proved here, with the Euler operators, before the rest |
| 5. Geometric processing and scene | `23` to `26` | Background, camera, lights, triangulation, boolean kernel, scene, CSG, Doom physics, tessellators. The kernel is checked with the tests of Java and with dumps of random pairs of solids |
| 6. Input and output | `31` to `37` | Files, network, images, MCP, audio, MGF, VRML and the other geometry formats. Fixtures from `etc/` |
| 7. GUI model | `61` to `66` | Interaction, widgets, dialogs, framebuffer GUI, gizmos, viewports, tangible interfaces |
| 8. CPU rendering | `71`, `72_render_global_illumination`, `72_render_tektronix4014` | Shaders, raytracer, raymarcher, hidden lines and surfaces, rasterizer, Galerkin. Then the offline programs, with the images and the console output of Java. No crate with `unsafe` up to here |
| 9. GPU, windows and viewers | `72_render_opengl`, `73` | Renderers, recovery of lost devices, asset viewers, GPU examples and scene editor |
| 10. Optional | - | WebAssembly, whose glue has `unsafe` and overlaps the TypeScript port. The kernel `cpp/x86_64_smp_kernel` needs FFI: only with an exception of the user |

Platforms: Linux x86_64 and macOS arm64; Linux i386 is optional. There is no Rust
compiler for DOS, Debian 1.1, Tru64, IRIX or OSF/1. After phase 1, add the port
to [portability.md](../portability.md) and to the nodes of
`etc/portMachines/secrets.json`.

## Decisions that remain

1. **GPU stack**, before phase 9.

## Risks

- The arenas of the boundary representation and of the triangulation are the
  largest design risk: prototype them before phase 4.
- Bounds checks, `RefCell` and the lack of SIMD can slow the raytracer, the
  hidden lines, the triangulation and the decoders. Measure against C++ with 72
  threads, and optimize with safe code only.
- The core of C++ is about 2,700 files and 320,000 lines, with 760 test files,
  and it grows. Each phase ends in a state that builds and passes its tests.

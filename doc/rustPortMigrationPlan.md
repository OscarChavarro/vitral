# Rust port migration plan

## Purpose

This document collects what has to be taken into account to add a Rust port
of Vitral, built with Cargo, and orders the work in phases. Each phase
migrates the modules of one or more groups of the dependency graph of the
`cpp` port, from the most basic groups to the most composite ones.

**Goal: safe Rust only.** The Rust port must be written without `unsafe`:
no `unsafe` block, function, trait or impl in any Vitral crate, enforced by
the compiler. This also means not linking libraries written in other
languages, as far as possible: Vitral either uses its own pure
implementations of what the C and C++ ports take from native libraries
(libpng, libjpeg, zlib, gzip, FreeType, ...), or Rust crates that are known
to be safe. The section "Safety goal: no `unsafe` code" gives the rules, and
every other section of this plan follows them.

It complements, and does not replace:

- [portAspectsPlan.md](portAspectsPlan.md): the 47 language-neutral aspects,
  the parity discipline, the "Java semantics that ports must reproduce" and
  the aspect gate. The Rust port follows all of it. Java stays the
  reference; the C++ port is the translation source used in this plan
  because its file layout, its explicit memory management and its
  Java-like runtime layer are the closest to what Rust needs.
- [portParityPlan.md](portParityPlan.md): the name-based class and method
  comparison that drives the inventory checks.
- [portability.md](portability.md): platforms and the test environment.
- [cppConsiderations.md](cppConsiderations.md): lessons of the C++ build
  that also apply to the shape of the Rust workspace.

## Safety goal: no `unsafe` code

### Rule for Vitral code

- Every crate of the workspace declares `#![forbid(unsafe_code)]`, and the
  workspace sets `unsafe_code = "forbid"` in `[workspace.lints.rust]`. There
  is no exception: not for adapters, not for performance. `forbid`, unlike
  `deny`, cannot be overridden by an inner `allow`.
- As a consequence these are not available: dereferencing raw pointers,
  `unsafe impl Send` / `Sync`, `transmute`, `get_unchecked`, `static mut`,
  uninitialized memory (`MaybeUninit`, `mem::zeroed`), the SIMD intrinsics
  of `core::arch`, memory-mapped files, and FFI in both directions
  (`extern` blocks, `#[no_mangle]`, `#[export_name]`, `#[link]`).
- What replaces them:
  - arenas with typed indices for every graph with back links (B-rep,
    triangulations, BVH, clipper graphs), instead of raw back pointers and
    intrusive lists;
  - `Rc`, `Weak` and `RefCell` for shared scene objects, and immutable
    `Arc` snapshots for parallel readers;
  - checked indexing and iterators. Bounds checks are the price: measure
    them, and remove the hot ones with iterator forms, `chunks_exact` or
    slice patterns, never with `unsafe`;
  - `OnceLock`, `LazyLock` and `Mutex` for global state;
  - `from_le_bytes` / `to_be_bytes` for binary formats, and files read into
    a `Vec<u8>` instead of mapped;
  - compiler auto-vectorization only (`std::simd` needs a nightly
    toolchain, and the toolchain is pinned to stable).

### Rule for dependencies

The trusted base, accepted as it is: the Rust standard library (`core`,
`alloc`, `std`, which contain `unsafe` internally and come with the
toolchain), the operating system, and, for the GUI phases only, the
platform's windowing system and GPU driver, which no Rust program can avoid
(see "GPU and windowing").

Everything else follows these rules:

1. **No code in another language is compiled or linked.** No `-sys`
   crates, no build scripts that run `cc`, `cmake`, `bindgen` or
   `pkg-config`, no crate with a `links` key. The native libraries of the
   other ports (libpng, libjpeg, zlib, FreeType, GLFW, GLU, the
   SpharmonicKit JNI library) are replaced, not bound (see "External
   dependencies").
2. **First choice: Vitral's own pure implementation**, ported from a port
   that already has it. The project already contains several:
   - `cpp/x86_64_smp_kernel/src/main/lib/zlib/ZlibInflater.cpp`: inflate
     (RFC 1950 and 1951);
   - `cpp/x86_64_smp_kernel/src/main/lib/libpng/PngDecoder.cpp` and
     `typescript/fs/src/main/vsdk/toolkit/io/image/ImagePersistencePngReader.ts`
     (every color type, bit depth and Adam7, 8 bit output as the C++ port
     asks libpng for);
   - `typescript/fs/src/main/vsdk/toolkit/io/image/ImagePersistenceJpegReader.ts`:
     baseline JPEG following libjpeg 6b step by step (`jpeg_idct_islow`,
     fancy upsampling, the `jdcolor.c` tables), so it gives the same pixels
     as the C++ port;
   - the stored-block DEFLATE writer of
     `typescript/base/src/main/vsdk/toolkit/io/image/ImagePersistencePng.ts`;
   - the C++ Jackson (`cpp/base/src/main/jackson`), DOM
     (`cpp/base/src/main/org/w3c`, `javax/xml`) and `java::util::regex`
     layers.

   A ported implementation also keeps the byte and pixel parity that a
   third-party crate may not give.
3. **Second choice: a pure Rust crate known to be safe.** It must meet all
   of these criteria:
   - the crate and its whole dependency tree are pure Rust;
   - it declares `#![forbid(unsafe_code)]`, or `cargo geiger` reports no
     `unsafe` used in its tree. A crate with internal `unsafe` is accepted
     only if it is widely used and audited (published `cargo vet` audits,
     no open RustSec advisory), and only with the user's approval;
   - it is maintained, pinned in `Cargo.lock` and vendored.
4. **The accepted crates are listed**, with version and reason, in
   `rust/doc/dependencies.md` and in the allow list of `rust/deny.toml`.
   Adding a crate means adding it there first. The core crates
   (`vitral_jre`, `vitral_base`) must not depend on any crate with
   `unsafe`: `cargo geiger` on them shows only the standard library.

### Enforcement

- The compiler, through `#![forbid(unsafe_code)]` and the workspace lint.
- `cargo deny check` in `compile.sh`: bans (`cc`, `cmake`, `bindgen`,
  `pkg-config`, every `-sys` crate outside the platform list, any crate not
  on the allow list), advisories (RustSec), licenses and sources (crates.io
  or the vendored folder only).
- A `cargo geiger` report at the end of every phase, kept with the phase
  result: zero `unsafe` in Vitral crates, and dependencies that match the
  list.
- A text check in `compile.sh` for `unsafe`, `extern "C"`, `no_mangle` and
  `#[link` in `rust/**/*.rs`, as a cheap second line.

## Source of the phases: the dependency graph of the C++ port

The phases come from the group definition of the project `vitralCpp` in the
VSDK dependency graph analyzer
(`/paradigmas/master/VSDK/dependencyGraphAnalyzer/etc/vitralCpp/`). Its
inputs are only production code: `cpp/base/src/main` and
`cpp/opengl4/src/main` (no test code, no testsuite programs).

- A group file is `NN_name.txt`. The leading number is the layer: a group
  only depends on groups with a lower or equal number.
- Groups that share a number are peers and can be migrated in parallel,
  except when they depend on each other (see "Same-number cycles").
- State of the grouping on 2026-12-08: 1605 nodes, no orphan, no node in two
  groups, **no backward (red) relation**. The only same-number mutual
  dependency is `64_GUI_GIZMO` with `64_GUI_VIEWPORT`.

Before starting each phase, refresh the grouping against the current
sources: the C++ port keeps changing (in the last update, about 200 new
files were unclassified). With the analyzer backend running, use its MCP
tools (`analyze_grouping`, `describe_nodes`, `assign_nodes`) as described in
the analyzer's `AGENTS.md`, and keep `999_orphans.txt` empty and the red
relations at zero. A phase must not start while one of its files is an
orphan or causes a red relation, because the Rust crate boundaries (below)
turn red relations into build errors.

### Placements that do not follow the folder

Some files are in the group that their dependencies require, not the one
their folder suggests. The Rust module tree follows the folder (to keep the
path traceable to Java), but the migration order follows the group:

- `environment/scene/csg/CsgDyadic` is in `14_NUMERICAL_ANALYSIS`: it is an
  exact dyadic number type used by the planar predicates of polygon
  triangulation (`23`) and by the CSG solids (`25`).
- `environment/geometry/boundingVolumeHierarchy/TriangleMeshAccelerationMethod.h`
  is in `21_MATERIAL`.
- `animation/Md2AnimationListener` is in `22_GEOMETRY_SURFACE` (it depends on
  `Md2Mesh`), as in the Java and TypeScript groupings.
- `processing/BezierPatchTessellator`, `CurveModeler`,
  `SolidBoundaryTessellator*` and
  `geometricProcessing/GeometryCalligraphicExporter` are in
  `26_PROCESSING_GEOMETRY`, above the scene model.
- `io/SocketGuiViewerCommandReceiver` and `io/gui/*` are in `66_IO_GUI`,
  after the GUI model.
- `gui/dialog/**` is in `63_GUI_DIALOG` (after the widgets), and
  `gui/viewer/**` in `73_GUI_VIEWER` (after the OpenGL renderers).

## Workspace layout with Cargo

A new top-level folder `rust/`, a Cargo workspace, beside `java/`, `cpp/`,
`turboc/` and `typescript/`.

```
rust/
  Cargo.toml              # [workspace], shared profiles and lints
  Cargo.lock              # committed: the build must be reproducible
  rust-toolchain.toml     # pinned toolchain (MSRV)
  deny.toml               # cargo-deny: banned and allowed crates
  doc/dependencies.md     # accepted crates, versions and reasons
  jre/                    # crate vitral_jre: the Java runtime layer (08, 09)
  base/                   # crate vitral_base: toolkit core (11..66, 71)
  opengl4/                # crate vitral_opengl4 (72), over the safe GPU crate
  window/                 # crate vitral_window: window and event adapter
  viewer/                 # crate vitral_viewer (73)
  testsuite/              # binaries: reference programs, scene editor
  scripts/                # compile.sh, runTests.sh, coverage.sh
```

### Crates and layers

Cargo forbids cycles between crates, so a crate boundary is a layering check
that the compiler enforces. Two options:

1. **One crate per group** (about 55 crates). Exact enforcement, but slow to
   build, hard to navigate, and every same-number mutual dependency
   (`64_GUI_GIZMO` / `64_GUI_VIEWPORT`) must be merged anyway.
2. **One crate per band** (recommended). A band is a range of groups with no
   red relation to a higher band: `vitral_jre` (08-09), `vitral_base`
   (11-71, possibly split later into foundations 11-20, environment 21-26,
   io 31-37, gui 61-66, render 71), `vitral_opengl4` (72),
   `vitral_viewer` (73). Inside a crate, modules can form cycles, so the
   order of groups inside a band is checked with the analyzer instead.

To check the Rust sources with the same tool, add a `RUST_SOURCES` graph
builder to `graphBuilderPlugins` (nodes are `.rs` files, edges are `use`
and `mod` declarations, external crates become external nodes) and a
`vitralRust` group folder that mirrors `vitralCpp`. This keeps the Rust port
under the same red-edge rule as the other ports.

### Module tree and names

- The module path mirrors the Java package path, as the C++ folders do:
  `vitral_base::vsdk::toolkit::common::lineal_algebra::Vector3D`, one module
  file per Java class (`Vector3D.rs` or `vector3_d.rs`, see below). A file
  that merges or splits a Java class must say so in its header, as the
  parity discipline requires.
- **Naming decision** (the user must take it before Phase 1):
  - Keep Java names verbatim (`getX`, `Vector3D`, `linealAlgebra`) and allow
    `non_snake_case` lints in the workspace. Traceability is immediate and
    the parity tools need no mapping.
  - Or use Rust names (`get_x`, `lineal_algebra`) through a mechanical,
    reversible rule, and teach `portParityPlan.md`'s comparison the rule.
    The code looks like Rust and `cargo clippy` stays clean by default.
  - Recommendation: Rust names with the mechanical rule, types keep their
    Java names (they are already UpperCamelCase). Java overloads have no
    Rust equivalent: give each overload a suffix derived from its
    parameter types, recorded in a table per class.
- Lints in `[workspace.lints]`: `unsafe_code = "forbid"` in every crate,
  with no exception (see "Safety goal"); `warnings` treated as errors by
  `compile.sh`, as in the other ports.

### Features and targets

- Optional formats become Cargo features, mirroring the CMake options:
  `png`, `jpeg`, `truetype` (`WITH_PNG`, `WITH_JPEG`, FreeType). They select
  Vitral's own pure Rust code; no feature links a native library.
- `parallel` (default on): threads for the raytracer, hidden line removal,
  progress monitors.
- A `std` feature (default on) if the bare-metal kernel target is ever in
  scope (see Phase 15): the core would then be `#![no_std]` plus `alloc`,
  with files, sockets, threads and time behind `std`.

### Build and test scripts

- `rust/scripts/compile.sh`: `cargo build --workspace --all-features`,
  `cargo clippy -- -D warnings`, `cargo fmt --check`, `cargo deny check`
  and the text check for `unsafe` and FFI (see "Enforcement").
- `rust/scripts/safetyReport.sh`: `cargo geiger` over the workspace, with
  the core crates and the GUI crates reported apart.
- Tests: `cargo test --workspace` runs in parallel by default; keep it that
  way (`--test-threads` equal to the cores) and never force serial runs.
  Slow cases go behind `#[ignore]` and run with `--ignored`, as the C++
  `vitral_base_slow_tests` target does.
- Coverage: `cargo llvm-cov` with the same report layout as
  `cpp/scripts/coverage.sh`.
- Offline builds: `cargo vendor` for the test machines without network.
  The vendored folder is also what `cargo deny` checks the sources
  against.
- Toolchain: rustc 1.96 is installed on the development machine. Pin it in
  `rust-toolchain.toml`; raise it only on purpose.

## Language mapping: what to decide before porting

Each point below is a decision that every phase reuses. Record it once in
`rust/README.md` and do not re-decide it per class.

### Classes, inheritance and virtual dispatch

The C++ core has about 870 `virtual` declarations in 250 files and 105
`dynamic_cast` uses.

- An abstract Java class or interface becomes a trait. Shared state of an
  abstract base class becomes a struct embedded in each subclass, with the
  trait giving access to it (`fn base(&self) -> &GeometryBase`). Java
  methods with a body in the base class become trait default methods.
- Deep hierarchies (`Entity` → `Geometry` → `Surface` → `Sphere`) become a
  chain of traits with supertraits, and an `as_any(&self) -> &dyn Any`
  method in the root trait to support `instanceof` and casts
  (`downcast_ref::<Sphere>()`).
- Do not replace an open hierarchy with an enum: it changes the structure
  that the parity discipline asks to keep. Use enums only where Java uses an
  `enum` or a closed set of constants.
- Java `toString`, `equals`, `hashCode` and `clone` map to `Display`,
  `PartialEq`, `Hash` and `Clone` only when the Java semantics match;
  otherwise keep explicit methods with the Java names.
- No `friend` equivalent: the project rule against `friend` also applies to
  `pub(crate)` fields used to reach another class's state. Use accessors or
  a constructor that establishes the full state.

### Ownership and object graphs

This is the largest design risk, and the one that the safety goal
constrains most. The C++ core uses raw `new`/`delete` (about 1000 and 600
occurrences), back pointers and shared references, as Java does with
garbage collection. Safe Rust has no raw back pointer and no intrusive
linked list, so the patterns below are not a style choice: they are the
only way to keep these structures without `unsafe`.

- **Boundary representation solids** (`PolyhedralBoundedSolid`, half-edge
  nodes with `parentLoop`, `parentEdge`, `startingVertex`, mirror links):
  use arenas (`Vec<Vertex>`, `Vec<HalfEdge>`, ...) owned by the solid and
  typed indices (`HalfEdgeId(u32)`) for every link. The C++ port already
  keeps each half-edge's index in its list (`ArrayLinkable`, `listIndex`),
  so `next()` and `previous()` stay O(1). Removing a node must keep indices
  stable (free list or tombstones) because the Euler operators and the
  boolean kernel keep ids; the ids printed in dumps must be the Java ids.
- **Triangulation data structures, BVH, spatial indexes, polygon clipper
  graphs**: the same arena and index pattern.
- **Scene model** (geometries, materials, textures and cameras shared by
  several things, listeners): `Rc<RefCell<T>>` in single-threaded code,
  `Weak` for back references and listener lists. Where the parallel
  renderers read the scene, freeze it into an `Arc` snapshot that is
  immutable during the render, instead of `Arc<Mutex<_>>` on every node.
- Java `null` becomes `Option`. A method that Java documents as never
  returning null returns the value directly.
- The C++ `dispose()` calls and `13_MEMORY_MANAGEMENT` (`MemoryPool`,
  `ArrayAllocator`, `SharedPointer`) map to `Drop`, `Vec` and `Rc`/`Arc`.
  Keep a class of that group only where it is public API that Java has.

### Errors and exceptions

The C++ core throws in about 100 files and catches in 40.

- Library code returns `Result<T, E>` for every Java exception that a
  caller catches or that a test asserts. The error type keeps the Java
  exception class and message: an enum of the Java exception classes used by
  Vitral (or a struct with the class name, an optional message and an
  optional cause), so parity drivers can print "class: message" exactly.
- Checked and unchecked exceptions stay distinct: a caller that catches only
  one kind must still catch only that kind.
- `panic!` is only for broken invariants that Java would report as an
  `Error` or an `AssertionError`. Library code never calls
  `std::process::exit`; only `main` of the testsuite programs decides.
- Out-of-range pixel access and similar errors are `Err` values, as in Java
  (not panics from slice indexing).
- The JSON layer can follow Jackson directly (`Result` with a
  `JsonProcessingException` class); the exception-free design of the C++
  `ObjectMapper` exists only because of Turbo C++.

### Numbers

Rust gets several Java behaviors for free and breaks others:

| Java | Rust default | Action |
|---|---|---|
| `int` overflow wraps | panics in debug builds | `wrapping_*` or `Wrapping<i32>` where Java relies on it (hash codes, LCGs, Sobol and Niederreiter generators, checksums); keep `overflow-checks` on to catch the others |
| shift counts masked | panics in debug when out of range | `wrapping_shl` / `wrapping_shr` (they mask like Java) |
| `>>>` | no operator | cast to the unsigned type, shift, cast back |
| `Integer.MIN_VALUE / -1` gives `MIN_VALUE` | panics | `wrapping_div`, `wrapping_rem` |
| `(int) double` saturates, NaN → 0 | `as` saturates, NaN → 0 | none: identical |
| `Math.round` half up | `f64::round` half away from zero | port `Math.round` (differs for negative halves) |
| `Math.floorMod`, `floorDiv` | `rem_euclid` differs for negative divisors | port them |
| `Double.toString` / `Float.toString` | `{}` prints `1`, not `1.0`, and no `E` notation | port Java's algorithm (shortest digits, `1.0E10` beyond 10^7, below 10^-3) |
| `Float.parseFloat` rounds once | `str::parse::<f32>` rounds once | none, but test the midpoints |
| `float` arithmetic in binary32 | `f32` | keep the Java types; no implicit promotion exists, so write Java's promotions explicitly |
| `byte` signed, `char` UTF-16 unit | `i8`, `u16` | keep these types for those values |
| `java.util.Random` | no equivalent | port the 48-bit LCG (the C++ and TypeScript ports already have it) |

Rust does not contract `a * b + c` into a fused multiply-add unless
`mul_add` is called, which is good for bit parity. The transcendental
functions (`sin`, `exp`, `pow`) come from the platform libm through `std`
(part of the trusted base), as in C++; where the parity drivers need
bit-exact results, port `StrictMath` (fdlibm) to safe Rust for the
functions involved.

### Text

- Java strings are UTF-16; Rust `String` is UTF-8 and indexes bytes. The
  C++ `java::String` keeps a `char*`, which is only correct for ASCII.
- Recommendation: a `JString` type in `vitral_jre` that offers Java's API
  (`length`, `charAt`, `substring` and `indexOf` in UTF-16 code units,
  `trim`, `strip`, `split`, `equalsIgnoreCase`, `toLowerCase(Locale.ROOT)`)
  over a Rust `String`, with conversion to `&str` for the I/O layer. Use it
  wherever Java code indexes or measures strings; plain `String` elsewhere.
- `String.split`, `String.format` / `Formatter`, `DecimalFormat` and
  `StringTokenizer` must be ported, not replaced with Rust idioms, because
  their output is compared byte by byte.
- **Regular expressions.** The `regex` crate has no lookaround and no
  backreferences, and its syntax differs from `java.util.regex`. Port the
  C++ `java::util::regex` layer (and its pattern translation) or implement
  the Java dialect subset that Vitral uses. Never pass a Java pattern
  unchanged to another engine.

### Collections

| Java / C++ layer | Rust | Notes |
|---|---|---|
| `ArrayList` | `Vec` | `ArrayList` methods that throw become `Result` or checked indexing |
| `ArrayDeque`, `Queue`, `Deque` | `VecDeque` | |
| `PriorityQueue` | port it | `BinaryHeap` has a different tie order; Java's order is observable when equal priorities are popped |
| `HashMap`, `HashSet` | port Java's bucket order where iteration is observable; `std::collections::HashMap` with a fixed hasher written in Vitral elsewhere | Rust's default hasher is randomized per process: never iterate it where output depends on order |
| `LinkedHashMap` | port it (from the C++ `java::util` layer) | insertion order; no external crate needed |
| `TreeMap`, `TreeSet` with a `Comparator` | port, or `BTreeMap` with a key wrapper | `BTreeMap` needs `Ord`, not a runtime comparator |
| `IdentityHashMap`, `WeakHashMap` | maps keyed by `Rc::as_ptr` / arena ids | identity, not equality |
| `Collections.sort`, `List.sort` | port the Java merge sort (TimSort) | Rust's `sort_by` is stable but, since Rust 1.81, may panic or reorder differently on an inconsistent comparator; Java throws `IllegalArgumentException`. The C++ port already reproduces Java's behavior |

### Concurrency

- `java::lang::Thread`, `Executors`, `Future`, `ConcurrentLinkedQueue`,
  atomics and locks map to `std::thread` (prefer `std::thread::scope` for
  fork-join work), `std::sync::mpsc`, `Mutex`, `Condvar` and
  `std::sync::atomic`. Keep the Java class names in `vitral_jre` as thin
  types over them, so the toolkit code keeps Java's structure.
- `Send` and `Sync` will reject shared mutable state that Java and C++
  accept. Never answer with `unsafe impl Send` or `Sync` (it is forbidden
  anyway): restructure the data. The parallel raytracer and hidden line remover must give each
  worker its own scratch state (`ThreadLocal` in Java) and an immutable view
  of the scene; workers return tiles that the caller merges in a fixed
  order, so the parallel output equals the serial output.
- Progress monitors and cancellation (`18_GUI_PROGRESS_MONITORS`) follow
  aspect 12 of the aspects plan.
- Do not add `rayon` as a shortcut: its work stealing changes the order of
  side effects, and the port must keep Java's scheduling contract. It also
  has internal `unsafe`, so it would need the user's approval under the
  dependency rule. It can be evaluated later for internal loops whose order
  is not observable.
- Measure 72-thread runs and their peak memory as the other ports do.

### Templates and generics

The C++ class templates (`.txx`) become Rust generics. The missing-`.txx`
link failures of the C++ build (cppConsiderations.md, section 1) cannot
happen in Rust. Generic code is monomorphized per crate; keep the hot
containers (`Vec<Vector3D>`) concrete where compile time grows.

### Operators

The C++ port overloads about 425 operators. Java has none, so the Java
method names (`add`, `multiply`, `dotProduct`) are the API to keep.
`std::ops` implementations can be added for vectors and matrices as a
convenience, as long as they call the Java-named methods.

### Global state

Static singletons and caches become `std::sync::OnceLock` or
`LazyLock` values; mutable globals need a `Mutex` or an atomic. `static mut`
is not allowed (it needs `unsafe` to be read).

## External dependencies (groups 01 to 09)

The lowest groups of `vitralCpp` are system and third-party libraries. Each
needs a Rust counterpart decided before the phases that use it, under the
dependency rule of the safety goal: a Vitral port first, a pure Rust crate
known to be safe second, never a binding to a C or C++ library.

| C++ group | Content | Rust counterpart |
|---|---|---|
| `01_CPP` | C/C++ standard library | `core`, `alloc`, `std` (trusted base) |
| `02_CPP_PARALLEL` | `pthread.h`, atomics | `std::thread`, `std::sync` |
| `02_OPENGL` | GL, GLU, glad, GL 4.1 core | the safe GPU crate of "GPU and windowing". Raw bindings (`gl`, `glow`, `gl_generator`) are excluded: every GL call is an `unsafe fn` there. GLU tessellation is ported to safe Rust (aspect "Graphics" of the aspects plan) |
| `03_UNIX` | sockets, `dirent`, `regex.h`, `fork`/`wait`, `poll` | `std::net`, `std::fs`, `std::process`. `std` has no `poll`: use a reader thread per connection, or `set_read_timeout` and non-blocking sockets. The `libc` and `nix` crates are excluded. The Java regex dialect is ported (see Text) |
| `04_IMAGE_LIBS`: libpng | PNG decoding and encoding | decoder ported from `ImagePersistencePngReader.ts` (and the kernel `PngDecoder.cpp`), over the ported inflater; encoder ported from `ImagePersistencePng.ts`, with stored DEFLATE blocks or a Vitral DEFLATE compressor. The `png` crate (pure Rust) only as a fallback approved by the user |
| `04_IMAGE_LIBS`: libjpeg | JPEG decoding | port `ImagePersistenceJpegReader.ts`: it reproduces libjpeg's default path, so the pixels equal those of the C++ port. Not `zune-jpeg` (SIMD through `unsafe`) nor `jpeg-decoder` (a different IDCT) |
| `04_IMAGE_LIBS`: FreeType | glyph outlines (`Freetype2FontReader`: `FT_Load_Glyph`, `FT_Outline_Decompose`) and window labels (`cpp/glfw`) | a Vitral TrueType reader (`cmap`, `loca`, `glyf`, quadratic contours), or the pure Rust `ttf-parser` if `cargo geiger` confirms it has no `unsafe`; labels rasterized by a Vitral coverage rasterizer. FreeType hinting is not reproduced: label pixels are not a parity target, outline coordinates are |
| (Java and kernel) | `java.util.zip`, `GZIPInputStream` (`ReaderVrml` reads `.wrl.gz`), zlib | inflate ported from `ZlibInflater.cpp`, with a streaming reader where Java reads lazily; the gzip framing (header, CRC-32, ISIZE) ported from Java's `GZIPInputStream` semantics, as `typescript/fs` does. `miniz_oxide` (pure Rust, no `unsafe`) only as an approved fallback |
| `08_JAVA` | the Java-like runtime layer (148 files) | crate `vitral_jre`, see Phase 1 |
| `09_JACKSON` | `JsonNode`, `ObjectMapper` | port the C++ Jackson layer and its parser, returning `Result` with a `JsonProcessingException` class instead of `getReadProblem()`. No `serde_json`: it has internal `unsafe` and is not needed |
| `09_JAVA_XML` | `org.w3c.dom`, `javax.xml` | port the C++ `DocumentBuilder`, `Transformer` and DOM classes. No `quick-xml` or `roxmltree` |
| GLFW window adapter | GLFW | `winit`, see "GPU and windowing". The `glfw` crate is excluded: it binds the C library |

The native boundaries of the aspects plan have no FFI path in Rust:

- `SpharmonicKitWrapper`: port the C++11 classes of SpharmonicKit (the
  ones behind the JNI library) to safe Rust.
- The LZW library: port it.
- `NativeLibraryLoader` and `NativeImageReaderWrapper`: take Java's
  "library not loaded" path, and decode the formats with Vitral's own
  readers.

### GPU and windowing

The GPU driver and the windowing system (X11, Wayland, Cocoa) are native
code that no Rust program can avoid. Vitral reaches them only through crates
with a safe API, which still contain `unsafe` inside and load the system
libraries at run time. They form the "platform list" of `rust/deny.toml`,
approved by the user once, and only the GUI crates (`vitral_opengl4`,
`vitral_window`, `vitral_viewer`, the interactive testsuite programs)
depend on them. The core crates never do.

**Decision for the user** (before Phase 15):

- **`wgpu` + `winit`**: the most used and audited safe GPU stack (Firefox
  ships it), with Vulkan, Metal, DirectX and OpenGL backends. On macOS it
  uses Metal, which removes the OpenGL 4.1 ceiling, and it also targets
  WebAssembly. Cost: the shaders get a WGSL version (kept in `etc/` beside
  the GLSL ones), and each renderer is rewritten to the WebGPU model
  (pipelines, bind groups, command encoders), while keeping one Rust
  renderer per C++ renderer.
- **`glium` + `glutin` + `winit`**: a safe wrapper over OpenGL. The GLSL
  4.1 shaders of `etc/` are used unchanged and the renderers keep the
  structure of `cpp/opengl4`. Cost: a smaller maintainer base and a weaker
  audit record, and OpenGL is deprecated on macOS.
- Recommendation: `wgpu`, because the goal of the port is safety and it has
  the strongest audit record; `glium` if fidelity to the C++ OpenGL
  renderers weighs more.
- With either choice, Phase 14 (CPU rendering, the reference programs) does
  not depend on it, so the whole port up to Phase 14 uses no crate with
  `unsafe` at all.

## Phases

Each phase migrates the groups listed, in that order. Same-number groups are
independent unless noted. The file counts are those of the C++ groups on
2026-12-08 (headers and sources together; one class is usually two files).

A phase is done when every group in it passes the aspect gate of
`portAspectsPlan.md`: inventory, no placeholders, translated Java tests
passing, clean build, parity drivers identical to Java.

### Phase 0: workspace and tooling

- Create the Cargo workspace, scripts, lints and the pinned toolchain,
  with `#![forbid(unsafe_code)]` in every crate from the first commit.
- Safety tooling: `rust/deny.toml`, `rust/doc/dependencies.md` (empty
  allow list at the start), the `cargo deny` and text checks in
  `compile.sh`, and `safetyReport.sh` with `cargo geiger`.
- Take the naming, error-type, string and arena decisions above and write
  them in `rust/README.md` and `rust/AGENTS.md`.
- Parity driver infrastructure: a Rust binary per driver that prints the
  same canonical dump as the Java driver (hexadecimal float bits, hashes of
  pixel and vertex arrays, "class: message" for errors).
- Test conventions: tests translated from Java live in `#[cfg(test)]`
  modules or in `tests/` folders that mirror the Java test packages, one
  test module per Java test class. Shared fixtures are read from `etc/`.
- `RUST_SOURCES` builder and `vitralRust` group folder in the analyzer
  (can run in parallel with Phase 1).

### Phase 1: Java runtime layer (`08_JAVA`, 148 files)

`java/lang` (38), `java/io` (38), `java/util` (28), `java/net` (17),
`java/util/function` (7), `java/util/concurrent` (7), regex, nio.

- Port only the semantics, not the C++ implementation details: many C++
  classes exist because C++ lacks them (`String`, `ArrayList`), while Rust
  has a native type that only needs Java-behavior helpers.
- Order inside the phase: numbers (`Double`, `Float`, `Integer`, `Long`,
  `Math`, `StrictMath` where needed), `JString` and `StringBuilder`,
  exceptions, collections and sorting, `Formatter` and `String.format`,
  `Random`, streams (`InputStream` returning -1, big-endian
  `DataInputStream`, `available()`/`skip()` semantics, `RandomAccessFile`),
  `File`, sockets, process pipes, concurrency, regex.
- The C++ tests of `base/src/test/java` and the Java behavior they encode are
  the evidence for this layer; parity drivers for number parsing and
  formatting, string splitting and regex.

### Phase 2: Java library emulations (`09_JACKSON`, `09_JAVA_XML`, 15 files)

Jackson-compatible JSON and the DOM subset. Verify with the JSON cases of
the aspects plan (missing nodes, `asText` of null, numeric text, empty
documents).

### Phase 3: common foundation (`11_COMMON`, `12_LOGGING`, `12_SYMBOLIC_ALGEBRA`, 24 files)

`VSDK`, `Entity`, `EntityControlAccessor`, listeners and events,
`SystemProperties`, `Logger`, and the symbolic algebra expression trees
(a natural `Box`-based tree in Rust).

### Phase 4: math core (`13_COLOR`, `13_LINEAL_ALGEBRA`, `13_MEMORY_MANAGEMENT`, 40 files)

Vectors, matrices, quaternions, color. These types are `Copy` structs.
`13_MEMORY_MANAGEMENT` mostly disappears into `Vec`/`Rc`; record each
class that is not ported as a boundary.

### Phase 5: numerics (`14_NUMERICAL_ANALYSIS`, `14_QUASI_MONTE_CARLO`, `14_TONE_MAPPING`, 62 files)

Polynomial solvers, look-up tables, `FloatingInterval`, `CsgDyadic`,
cubature rules, low-discrepancy sequences (Halton, Faure, Sobol,
Niederreiter), pseudo-random generators (`Rand48`, `SplitMix64Sequence`),
stratified sampling, tone mapping. Bit parity of the sequence generators is
mandatory: they rely on wrapping integer arithmetic and unsigned shifts.

### Phase 6: data structures, animation, statistics (`15_DATA_STRUCTURES`, `16_ANIMATION`, `17_STATISTICS`, 26 files)

`ArrayLinkable` and the list storage used by the half-edge lists must be
designed together with the Phase 9 arenas.

### Phase 7: monitors, media and processing (`18_GUI_PROGRESS_MONITORS`, `19_MEDIA`, `19_MEDIA_SOLID_TEXTURES`, `20_PROCESSING`, 84 files)

`18_COMMAND_LINE_OPTIONS` is empty in C++; Java's command-line options class
is ported with the reference programs (Phase 14). Images (RGB, RGBA,
indexed, z-buffers, palettes) with out-of-range access as errors; parallel
progress monitors use the concurrency decisions of Phase 1.

### Phase 8: materials (`21_MATERIAL`, 20 files)

### Phase 9: geometry (`22_GEOMETRY*`, 238 files)

`22_GEOMETRY` (the `Geometry` root) first, then its peers:
`22_GEOMETRY_CURVE`, `22_GEOMETRY_ELEMENT`,
`22_GEOMETRY_BOUNDING_VOLUME_HIERARCHY` (BVH and spatial indexes),
`22_GEOMETRY_POLYGON_CLIPPER` (Weiler-Atherton and convex clippers),
`22_GEOMETRY_SURFACE` (meshes, MD2, polygons), and
`22_GEOMETRY_VOLUME` (100 files: analytic volumes and the
`PolyhedralBoundedSolid` half-edge structure with its Euler operators).

This is where the arena design is proven. Port the B-rep nodes and the Euler
operators first, then validate with the Java tests of the solid and with
dumps of ids, loops and coordinates.

### Phase 10: geometric processing and environment (`23_*`, 203 files)

`23_BACKGROUND`, `23_CAMERA`, `23_LIGHT`, `23_GEOMETRIC_PROCESSING`,
`23_POLYGON_TRIANGULATION` (117 files: monotone decomposition,
constrained Delaunay, refinement, centroidal Voronoi) and
`23_SOLID_OPERATORS` (52 files: the boolean kernel with exact contacts,
classification, topology, validation).

The boolean kernel must reproduce the invariants recorded for the other
ports (Kurlander bowl face, edge and vertex counts and volume, the
near-degenerate and composite cases, rigid motion, tiny-angle cells) and the
Java dumps on random cell pairs.

### Phase 11: scene (`24_SCENE`, `25_SCENE_CSG`, `26_PROCESSING_GEOMETRY`, 109 files)

Scene containers, CSG trees with ray crossing membership, tessellators.
`25_NUMERICAL_ANALYSIS` is an empty placeholder in C++.

### Phase 12: input and output (`31_IO_WRAPPER` to `37_IO_GEOMETRY`, 108 files)

Persistence elements and events, little-endian helpers, image formats
(Vitral's own PNG and JPEG readers and the PNG writer, behind the
`png`/`jpeg` features, over the ported inflater), gzip input for
`.wrl.gz`, network client, geometry readers and
writers (OBJ, 3DS, MD2, STL, part of STEP). `32_IO_CONTEXT`, `33_IO_BIN` and
`36_IO_VRML` are empty in C++; their Java classes (aspects 31, 32, 35) are
taken from Java directly when the Rust port includes them. Shared fixtures
are read from `etc/`, never copied.

### Phase 13: GUI model (`61_GUI` to `66_IO_GUI`, 185 files)

Toolkit-independent interaction model: GUI definitions, controllers,
visual analytics, widgets, dialogs, the frame buffer GUI, gizmos and
viewports (`64_GUI_GIZMO` and `64_GUI_VIEWPORT` depend on each other and
must be migrated together, in the same crate), tangible interfaces, GUI
persistence. `41_SGL` is empty in C++.

### Phase 14: CPU rendering and reference programs (`71_RENDER`, 168 files)

Software shaders, raytracer (serial and parallel by tiles), hidden line
removal, hidden surface removal with shadows, rasterizer, dithering, gizmo
drawing, stereo, feedback painters. Then the offline reference programs of
`cpp/testsuite/OfflineExamples` (`AlgebraicExpressionExample`,
`ImageOfflineExample`, `PolygonTriangulation`, `Rasterizer2DExample`,
`RaytracingOfflineExample`, `WireframeOfflineExample`), compared with Java
by console output and pixel by pixel.

### Phase 15: GPU rendering, window adapter and viewers (`72_RENDER_OPENGL`, `73_GUI_VIEWER`, 127 files)

GPU renderers over the safe GPU crate chosen in "GPU and windowing", with
the shaders read from `etc/`, the fixtures, a `winit` window adapter, loss
and re-creation of the device and of every GPU object (aspect
"Graphics"), then the asset viewers. The platform list of `deny.toml` is
approved before this phase starts, and the safety report checks that the
core crates still depend on none of it. Then the OpenGL examples and
the scene editor application.

### Phase 16: platform extensions (optional, after the core is at parity)

- **WebAssembly** (`wasm32-unknown-unknown`): the core without `std` I/O,
  rendering through WebGPU or WebGL. The core crates build without
  `unsafe`; the JavaScript glue (`wasm-bindgen`, `web-sys`) generates
  `unsafe` code and would have to join the platform list. It would overlap
  with the TypeScript port; decide whether it is worth it.
- **Bare-metal kernel**: not compatible with the safety goal. Linking the
  core into `cpp/x86_64_smp_kernel` needs FFI exports (`extern "C"`,
  `#[no_mangle]`), and a Rust kernel needs `unsafe` for port I/O, page
  tables and interrupts. It is possible only as an exception recorded by
  the user, confined to a glue crate; the core crates would stay safe
  `no_std` + `alloc` code, which needs the `std` feature split of Phase 0 to
  have been respected from the start.
- Other toolkits (GTK 4, Xlib) only when there is a reason; the comparison
  with Java is by responsibility, as for the other ports.

## Platform scope

Rust cannot reach most of the legacy platforms of the project: there is no
Rust compiler for MS-DOS real mode, the 286, Debian 1.1, Tru64 on Alpha,
IRIX or OSF/1. The Rust port targets the platforms where `rustc` has Tier 1
or Tier 2 support:

| Platform | Target | Notes |
|---|---|---|
| Linux x86_64 (Ubuntu 22.04 to 26.04) | `x86_64-unknown-linux-gnu` | main development and test platform |
| macOS Apple M1 | `aarch64-apple-darwin` | OpenGL 4.1 core is the ceiling, as for `cpp` |
| Linux i386 (modern) | `i686-unknown-linux-gnu` | optional |
| Vitral SMP kernel | custom `no_std` target | Phase 16 only, and only with an exception to the safety goal |

Add a `rust` value to the `ports` field of the nodes in
`etc/portMachines/secrets.json` that can run it, and extend
`doc/portability.md` with the Rust build and test procedure once Phase 1 is
done.

## Risks and open decisions

1. **Naming convention** (Java names verbatim or mechanical snake_case):
   affects every file; decide in Phase 0.
2. **Arena design for the B-rep and triangulation structures**: affects
   Phases 6, 9 and 10; prototype it with the Euler operators before Phase 9
   starts.
3. **String type** (`JString` with UTF-16 semantics or plain `String`):
   decide in Phase 1.
4. **Exception mapping** (one error enum or a class-name struct): decide in
   Phase 1; it changes every fallible signature.
5. **Bit parity of image decoding and transcendental functions**: binding
   the C libraries is not an option under the safety goal. The ported
   decoders keep pixel parity with the C++ port (the JPEG reader follows
   libjpeg's integer IDCT); port `StrictMath` (fdlibm) where the parity
   drivers need bit-exact functions, and accept tolerances elsewhere.
6. **GPU stack** (`wgpu` or `glium`, see "GPU and windowing"): decide
   before Phase 15; it is the only place where crates with internal
   `unsafe` enter the build.
7. **Cost of safety**: bounds checks, `RefCell` borrow checks and the
   absence of SIMD intrinsics can slow the hot loops (raytracer, hidden
   line removal, triangulation, image decoding). Measure against the C++
   port at 72 threads in Phase 14 and optimize with safe code; a slower
   result is not a reason to add `unsafe`.
8. **Dependency drift**: every crate update goes through `cargo deny` and
   `cargo geiger` again; a new `unsafe` in a dependency's tree is treated
   as a new crate that needs approval.
9. **Keeping the grouping current**: the C++ port keeps growing; refresh the
   `vitralCpp` groups before each phase and the `vitralRust` groups after
   it.
10. **Effort**: the C++ production code is about 1440 files and 171,000
    lines in `base` alone, with 329 test files. Each phase should end in a
    state that builds, tests and can be committed by the user, so the port
    can advance in small steps.

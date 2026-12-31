# Rust port migration plan

Plan of the Rust port of Vitral, built with Cargo, in the folder `rust/`. The Java
layer exists (phase 1); the rest is to be done. The rules of the translation are in
[rust/README.md](../../rust/README.md). The other ports are prepared for it: private
attributes, and an ownership tag in each pointer
([rustPreparationPlan.md](rustPreparationPlan.md)).

**Goal: safe Rust only**, enforced by the compiler, without libraries written in
other languages. Java is the reference:
[portAspectsPlan.md](portAspectsPlan.md) has the aspects, the parity discipline
and the gate, and all of it applies here. **The first criterion is to resemble the
C++ implementation**: the same packages, files, classes, methods, private classes and
algorithms. The port departs from C++ only where safe Rust forces it: ownership,
errors, overloads and inheritance. [ownershipMap.md](../ownershipMap.md) gives the Rust expression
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
   `rust/README.md`. The core depends on no external crate.

### Enforcement, in `rust/scripts/compile.sh`

The compiler with `forbid(unsafe_code)`, a text check for `unsafe`, `extern "C"`,
`no_mangle` and `#[link`, and a check that `Cargo.lock` has no external crates. When
the crates of phase 9 enter, `cargo deny check` (bans, advisories, licenses,
sources) is added for them.

## Workspace

```
rust/
  Cargo.toml  Cargo.lock  rust-toolchain.toml  README.md
  base/       crate vitral_base: mirror of cpp/base
    src/main/{java,javax,jackson,org}   Java layer (groups 08, 09)
    src/main/vsdk                       core of the toolkit (groups 11 to 71)
    src/test/                           mirror of cpp/base/src/test
  scripts/    compile.sh, runTests.sh, clean.sh
```

- `rust/base` is one crate, as `cpp/base` is one library: the Java layer is not
  another crate. The order between the groups is checked with the dependency
  analyzer. The adapters of phase 9 go to folders at the side of `base`, as in `cpp`.
- Each `.h` with its `.cpp` or `.txx` is one `.rs` with the same name and folder, and
  each `XTest.cpp` is `XTest.rs`.
- Features: `png`, `jpeg`, `truetype`, `exr` (Vitral's own code) and `parallel`
  (on by default). A `std` feature only if a target without `std` enters the
  scope.
- The tests run in parallel; the slow ones have `#[ignore]`.

## Language mapping

Each point is one decision. [rust/README.md](../../rust/README.md) has them in the
detail that a translation needs.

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
- Overloads that only change the type of an argument are one generic method; the
  others get a suffix from the types of the parameters that they add. Operators are
  optional and call the methods with Java names.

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
- The macro `throwable!` declares the type, its descriptor and a `From` to each
  of its superclasses, so `?` converts only from a class to its superclasses.
  The toolkit declares its own exceptions with it.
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

- `java::lang::String` is the one of C++: UTF-8, with lengths and indices in bytes.
  `String.format`, `split`, `DecimalFormat` and `StringTokenizer` are ported, because
  their output is compared.
- Regular expressions: port `java::util::regex`. The crate `regex` has other
  syntax, and neither lookaround nor back references.
- All the collections of the `java::` layer are ported from C++, also `ArrayList` and
  `ArrayDeque`: the order of the maps, the queues and the sort of Rust is different.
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
| OpenGL, Vulkan, GLUT, Xt, Xaw, Motif, GTK, Xlib | none in the core. The adapters are chosen before phase 9 (below) |
| sockets, processes, directories | `std::net`, `std::process`, `std::fs`; not `libc` or `nix` |
| SpharmonicKit, LZW | port them (`pkgs/SpharmonicKit27`, `pkgs/LempelZivWelch`) |

`NativeLibraryLoader` and `NativeImageReaderWrapper` follow the path of Java
when the library is not loaded.

### GPU, windows and interfaces: not chosen yet

The port starts pure, with the fewest dependencies: phases 2 to 8 develop only the
base, without external crates. Meanwhile the state of the APIs is followed, and
before phase 9 the user decides what to adopt, and in which order. The platforms can
advance separately: for example, Metal in macOS before Vulkan in Linux.

Only `gpu/`, `window/`, `viewer/` and the interactive programs will depend on what is
chosen. The models of `gui` (phase 7) do not.

| Candidate | For | State |
|---|---|---|
| [`gpui`](https://github.com/zed-industries/gpui) (Apache-2.0) | Windows, input, layout, text, menus and dialogs of the interactive programs | Preferred for the interfaces, possibly not from the start. Details below |
| `wgpu`, with `winit` or `gpui` | GPU in all the platforms | Safe interface; the shaders need a WGSL version |
| Metal, through `objc2-metal` | GPU in macOS | To be studied: how much `unsafe` its use needs |
| Vulkan, through `vulkano` or `ash` | GPU in Linux | `ash` 0.38, under both, has no Vulkan 1.4, and its direct use needs `unsafe` |

What to follow: Vulkan 1.4 in `ash` and `wgpu`, ray tracing in `wgpu` without
`unsafe`, and textures of the program inside a window of `gpui`.

The facts below are of `gpui` 0.3.0, with `wgpu` 31.0.1. Check them again before
choosing: both change often.

| Platform | What `gpui` draws with |
|---|---|
| Linux (Wayland and X11) | `wgpu`, over Vulkan or OpenGL ES |
| macOS | Metal, without `wgpu` |
| Windows | Direct3D 11, without `wgpu` |

**Vulkan 1.4 is not available through `gpui`:**

- `wgpu` asks the driver for Vulkan 1.3 at most, and `ash` 0.38, the bindings under
  it, has no Vulkan 1.4. A device with 1.4 works, used as one with 1.3.
- `cpp/vulkan14` requires 1.4, but of that version it only calls
  `vkCmdPushDescriptorSet`, which `wgpu` replaces with its bind groups. The rest is
  dynamic rendering (1.3), compute, ray queries and ray tracing pipelines
  (extensions). `wgpu` has compute, and both forms of ray tracing as experimental
  features, which are enabled with an `unsafe` call.
- The shaders of `etc/vulkanShaders` are GLSL. They need a WGSL version: `wgpu` takes
  SPIR-V without translation only through an `unsafe` function.

**An image made on the GPU inside a window of `gpui`:**

- 0.3.0 has no public way to draw a texture of the program in Linux: its `wgpu`
  renderer ignores the element `surface`, which exists only for macOS and iOS.
- What works in all the platforms is to read the image back to memory and give it to
  `gpui` as a `RenderImage`. It is enough for a render that takes longer than the
  copy, and slow for a viewport that moves.
- The [pull request 1322](https://github.com/zed-industries/gpui/pull/1322), not
  merged, gives the program the `wgpu` device of the window and draws its textures
  without a copy, only in Linux. With it, the renderers of Vitral would share that
  device.

**`gpui` does not meet the rules of dependencies.** Its tree has about 700 crates in its
`Cargo.lock` for all the platforms, with internal `unsafe`, and in Linux it links C
libraries: `xkbcommon`, FreeType and Fontconfig. Adopting it needs an
exception, approved by the user, only for the folders above.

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
| 0. Workspace | - | The crate, its scripts and safety checks exist. To do: a parity driver that prints as the Java one, for the groups from `11` on. The analyzer needs a Rust generator to check the groups: its plan is `doc/rustSourcesPlan.md` of the project `dependencyGraphAnalyzer` |
| 1. Java layer | `08`, `09` | Exists, with the C++ tests of `base/src/test/java`, `jackson` and `javax`. To do: the other platforms. In macOS check first that closing a `ServerSocket`, `DatagramSocket` or `DatagramChannel` wakes the threads that wait in it, and the time limit of `accept`: both use the behaviour of Linux. The name of the machine and the files of time zones are read from the places of Linux |
| 2. Foundation | `11` to `18` | `common`, `mathCore`, color and tone mapping, data structures, statistics, animation, command line options, progress monitors. Exact bits in the random and low discrepancy sequences. The list storage is designed with the arenas of phase 4 |
| 3. Media and processing | `19`, `20`, `21` | Images, solid textures, sound, music synthesis (its samples are compared exactly), Doom media, materials |
| 4. Geometry | `22` | The root first, then curves, elements, hierarchies of volumes, clippers, surfaces and volumes. The arena design is proved here, with the Euler operators, before the rest |
| 5. Geometric processing and scene | `23` to `26` | Background, camera, lights, triangulation, boolean kernel, scene, CSG, Doom physics, tessellators. The kernel is checked with the tests of Java and with dumps of random pairs of solids |
| 6. Input and output | `31` to `37` | Files, network, images, MCP, audio, MGF, VRML and the other geometry formats. Fixtures from `etc/` |
| 7. GUI model | `61` to `66` | Interaction, widgets, dialogs, framebuffer GUI, gizmos, viewports, tangible interfaces |
| 8. CPU rendering | `71`, `72_render_global_illumination`, `72_render_tektronix4014` | Shaders, raytracer, raymarcher, hidden lines and surfaces, rasterizer, Galerkin. Then the offline programs, with the images and the console output of Java. No crate with `unsafe` up to here |
| 9. GPU, windows and viewers | `72_render_opengl`, `73` | Renderers, recovery of lost devices, asset viewers, GPU examples and scene editor, with what is chosen |
| 10. Optional | - | WebAssembly, whose glue has `unsafe` and overlaps the TypeScript port. The kernel `cpp/x86_64_smp_kernel` needs FFI: only with an exception of the user |

Platforms: Linux x86_64 and macOS arm64; Linux i386 is optional. There is no Rust
compiler for DOS, Debian 1.1, Tru64, IRIX or OSF/1. To test it on a node,
add `rust` to its `ports` in `etc/portMachines/secrets.json`.

## Decisions that remain

Before phase 9:

1. **What to adopt first** for the GPU, the windows and the interfaces, and in which
   platform.
2. **Exceptions to the safety rules** that it needs: dependencies with `unsafe` or
   with C libraries (`gpui`), and a small crate with `unsafe` if ray tracing by
   hardware or Vulkan 1.4 need it.

## Risks

- The arenas of the boundary representation and of the triangulation are the
  largest design risk: prototype them before phase 4.
- Bounds checks, `RefCell` and the lack of SIMD can slow the raytracer, the
  hidden lines, the triangulation and the decoders. Measure against C++ with 72
  threads, and optimize with safe code only.
- The core of C++ is about 2,700 files and 320,000 lines, with 760 test files,
  and it grows. Each phase ends in a state that builds and passes its tests.

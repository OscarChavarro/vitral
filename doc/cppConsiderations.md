# C++ portability considerations (cpp and turboc ports)

One goal of Vitral is that `scripts/compile.sh` (and the `compile.sh` of each
port) finishes **without warnings and without errors on every supported
platform**. A change that builds clean with g++ on Linux can still break the
macOS build (Apple clang, ld64, the macOS SDK, XQuartz). This document lists
what to keep in mind so that changes to the `cpp` and `turboc` ports do not
break other platforms, and how to check it from a Linux machine before
committing.

## How these findings were obtained

- Baseline: commit `c9c123401` ("Typescript port: PolyhedralBoundedSolid
  boolean rewrite and bug fixing"), exported with `git archive` into scratch
  workspaces, so the working tree was not touched.
- Linux x86_64, Ubuntu 22.04: g++ 11.4.0 and Ubuntu clang 14.0.0.
- Builds: `cpp` with CMake (`-DWITH_JPEG=ON`, as `cpp/scripts/compile.sh`
  does), `turboc` with `turboc/scripts/compileWithMake.sh`. The `ctest` step of
  `cpp/scripts/compile.sh` was not run; only compilation and linking were
  checked.
- A macOS agent produced a patch (`/tmp/a.patch`, summarized in
  [the macOS patch](#the-macos-patch) below) that makes `turboc` build without
  warnings on macOS and fixes part of the clang problems of `cpp`. That patch
  was applied on top of `c9c123401` and the clang builds were repeated.

| Build | g++ 11.4 (Linux) | clang 14 (Linux), `c9c123401` | clang 14 (Linux), + macOS patch | clang 14, + macOS patch + `.txx` includes |
|---|---|---|---|---|
| `cpp` (CMake) | 0 warnings, 0 errors | 137 warnings, **compile error** (`-Werror`) and **link errors** | 0 warnings, **link errors** in 22 targets | **0 warnings, 0 errors** |
| `turboc` (make) | 0 warnings, 0 errors | 729 warnings (75 distinct) | 1 warning (`-Wabsolute-value`, x86_64 only) | n/a |

The macOS patch applies cleanly (`git apply --check`) to the working tree as
it was when this document was written.

## 1. Template member definitions (`.txx`) must be visible where they are instantiated

**This was the most serious finding, and the macOS patch does not fix it.**

The `cpp` port keeps the member definitions of its class templates
(`java::ArrayList`, `ArrayDeque`, `TreeSet`, ...) in `.txx` files, and a `.cpp`
that instantiates them is expected to `#include` the `.txx` (252 files do it
for `ArrayList.txx`). There are no explicit instantiations
(`template class java::ArrayList<double>;`) anywhere. If a `.cpp` uses a
container but includes only the `.h`, the compiler emits an *external
reference* and relies on another object file to provide the code.

With g++ this usually works by accident. g++ emits every destructor variant
(`D0`, `D1`, `D2`, as a `D5` comdat group) in each object that instantiates the
destructor, so some other object in the library always provides it. clang
never emitted the complete-object destructor `D1` of `ArrayList` in **any**
object file of the build (it emits `D2` and `D0` only). An object that
references `D1` without seeing the definition therefore fails to link:

```
libvitral_base.so: undefined reference to `java::ArrayList<double>::~ArrayList()'
EarClippingTriangulatorTest.cpp: undefined reference to `java::ArrayList<Vector2Dd>::~ArrayList()'
EarClippingTriangulatorTest.cpp: undefined reference to `java::ArrayList<int>::~ArrayList()'
```

`libvitral_base.so` itself carries the unresolved `D1`, so **every executable
linking it fails** (22 targets: all examples, `SceneEditorApplication`,
`vitral_base_tests`, `vitral_base_slow_tests`, ...). Apple clang follows the
same Itanium ABI emission strategy, and Mach-O has no symbol aliases at all, so
expect the same failure on macOS. It was reproduced only on Linux with clang.

The translation units that currently break the clang link are:

- `cpp/base/src/main/vsdk/toolkit/gui/gizmo/LightGizmoOmniBillboard.cpp`
  (destroys a `Calligraphic2DBuffer`, whose `ArrayList<double> lineData` needs
  `~ArrayList<double>`)
- `cpp/base/src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/earClipping/EarClippingTriangulatorTest.cpp`
- `cpp/base/src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/MonotoneDecompositionTriangulatorTest.cpp`
  (both through the `ArrayList<Vector2Dd>` and `ArrayList<int>` members of
  `PolygonTriangulation`)

Adding `#include "java/util/ArrayList.txx"` to those three files was verified
to make the whole clang build of `cpp` link with 0 warnings and 0 errors.

Other files have the same latent problem. They link today only because some
other object happens to emit the symbols they need, so a change elsewhere can
make them fail. clang's `-Wundefined-func-template` lists them:

- Library: `gui/framebuffer/FramebufferMenuReader.cpp`,
  `gui/gizmo/ScaleGizmoInteractionTechnique.cpp`,
  `gui/tangibleInterfaces/TangibleInterfaceEvent2RayGizmoMapper.cpp`,
  `gui/viewport/ViewportInteractionTechniques.cpp`,
  `io/geometry/ReaderAltimetry.cpp`,
  `media/solidTexture/procedural/ColorTextureFixture.cpp` (all under
  `cpp/base/src/main/vsdk/toolkit/`)
- Tests: `environment/geometry/volume/HeightFieldTestFactory.cpp`,
  `media/solidTexture/TextureUtilsTest.cpp` (under
  `cpp/base/src/test/vsdk/toolkit/`)
- Testsuite (18 files), mostly through the inline special members of headers
  that hold containers by value: `InputGizmo.h`, `TextureUtils.h`,
  `ArrayListStorage.h`, `HiddenLineRenderer.h`, `AnimationEventGenerator.h`,
  `ArrayDeque.txx`, `ConcurrentLinkedQueue.h`, and the `MarkerGroup.hpp` /
  `MarkersModel.hpp` / `MarkerEventBus.hpp` models of
  `TangibleInterfaceMarkersDetectorServer`.

**Rules**

- A `.cpp` that constructs, copies, destroys or calls a member of a
  `java::` container instance must include that container's `.txx`, even when
  the container appears only as a by-value member of another class (the
  implicit or `= default` constructor and destructor instantiate it). Tests and
  testsuite programs included.
- A header whose inline code (including `= default` destructors and implicit
  special members) instantiates container members includes the `.txx` itself,
  right after the container's `.h`, so that no includer can forget it. This is
  how the problem was fixed (as `_LloydMethod.h` already did): 15 headers now
  include `java/util/ArrayList.txx` (`Calligraphic2DBuffer.h`, `InputGizmo.h`,
  `TextureUtils.h`, `ArrayListStorage.h`, `PolygonTriangulation.h`,
  `_FilledRegion.h`, `HeightFieldSolid.h`, `WidgetMenu.h`,
  `HiddenLineRenderer.h`, `AnimationEventGenerator.h`, and the testsuite
  headers `SceneMembershipOperation.h`, `ShadersModel.h`, `MarkerEventBus.hpp`,
  `MarkerGroup.hpp`, `MarkersModel.hpp`). Unlike `ArrayDeque.h`, `HashMap.h` and
  `Collections.h`, `ArrayList.h` does not include its `.txx` at its end.
  Doing so (there is no include cycle) would remove this whole class of errors,
  at the cost of compiling the `ArrayList` definitions in every file that
  includes the header: a decision for the maintainers, not taken here.
- The g++ build cannot detect this. Run the clang check below; it must report
  no `-Wundefined-func-template` warning.

## 2. `override` must be consistent inside a class

clang enables `-Winconsistent-missing-override` **by default** (no `-Wall`
needed). If any member function of a class is marked `override`, every other
member that overrides a virtual must be marked too. g++ has no such warning by
default. The `cpp` build has no `-Wall`, and this warning alone produced 137
warnings with clang from five headers: `TriangleMeshGroup.h`,
`VoxelVolume.h`, `Torus.h`, `GridTriangleHierarchy.h` and
`BinnedSahTriangleHierarchy.h`.

**Rule:** in `cpp`, when you add `override` to one member, or add a new
overriding member to a class that already uses `override`, mark *all*
overriding members of that class (`virtual ... override` is fine). Turbo C++
3.0 has no `override`, so this applies only to the `cpp` port.

## 3. Overloaded virtual functions hidden in derived classes

The ports keep Java-style overload sets, for example
`Geometry::doIntersectionFirstHit(const Ray&)` and
`doIntersectionFirstHit(const Ray&, RayHit*) const`. A derived class that
overrides only some of the overloads hides the others. clang's `-Wall`
includes `-Woverloaded-virtual`. g++ 11 does not, but g++ 13 and later put a
milder form of it in `-Wall`, so newer Linux distributions will warn too.

- `cpp`: most targets build without `-Wall`, **but**
  `cpp/testsuite/OfflineExamples/PolygonTriangulation/CMakeLists.txt` builds
  `triangulatePolygon2D` with `-Wall -pedantic -Wextra -Werror`. Any `base`
  header it includes must therefore be clean under clang `-Wall -Wextra
  -pedantic`. With clang, `Polygon2D.h` broke that target
  (`'Polygon2D::doIntersectionFirstHit' hides overloaded virtual function
  [-Werror,-Woverloaded-virtual]`). Fix: bring the base overloads back with a
  using-declaration (`using Geometry::doIntersectionFirstHit;`), as is already
  done in the BVH classes (`using TriangleAccelerationStructure::firstHit;`).
  Do this for any class you touch that overrides only part of an overload set.
- `turboc`: Turbo C++ 3.0 has no using-declarations, so the overload sets stay
  partially overridden on purpose (465 warnings, 75 distinct, with clang). The
  macOS patch silences it for clang in `turboc/legacy.mk`
  (`-Wno-overloaded-virtual`), as `-woff 1682` already does for MIPSpro on
  IRIX. Do not add using-declarations to `turboc`.

## 4. Unused entities: clang finds more than g++

clang `-Wall` reports these and g++ `-Wall` does not (all found in `turboc`,
which builds with `-Wall`):

| Warning | Example (fixed by the macOS patch) | What to do |
|---|---|---|
| `-Wunused-private-field` | `_TriangulationConformer2::triangulation`, `GuiJsonReader::text` (both reference members only stored by the constructor) | Do not keep private members that are never read. Remove them and their initializers. |
| `-Wunused-function` | `static inline double radiansToDegrees()` in `CameraControllerAquynza.cpp` | g++ never warns on unused `static inline` functions in a `.cpp`; clang does. Remove unused file-local helpers. |
| `-Wunused-but-set-variable` | `numTextureSpans` in `turboc` `ReaderObj.cpp`, only updated with `+=` | clang counts compound assignments (`+=`, `++`) as "set", not "used"; g++ does not. Remove the variable, or, when it exists only for parity with Java, mark it with `(void)variable;`. |
| `-Wself-assign-overloaded` | `assigned = assigned;` in `ArrayListTest.cpp` | Self-assignment tests must go through a reference: `ArrayList<T>& same = assigned; assigned = same;`. |

The `cpp` port does not build with `-Wall`, but the same code moves between
ports, and the `-Werror` target of section 3 compiles `base` headers with
`-Wall -Wextra`. Write `cpp` code that would also be clean under these rules.

## 5. Warnings that depend on type sizes (x86_64 vs. arm64)

`long double` is 80-bit on Linux x86_64 and 64-bit (the same as `double`) on
Apple arm64. Calling `fabs` with a `long double` warns with clang only where
the argument is wider than the parameter:

```
turboc/base/src/test/vsdk/toolkit/environment/scene/csg/CertifiedContainmentTest.cpp:126:35:
warning: absolute value function 'fabs' given an argument of type 'const long double'
but has parameter of type 'double' which may cause truncation of value [-Wabsolute-value]
```

That is why the macOS build was clean while clang on Linux still warns after
the macOS patch. The warning remains in `c9c123401`.

**Rule:** do not pass `long double` (or `long`, `long long`) to the `double`
or `int` functions of the C library (`fabs`, `abs`, `sqrt`, ...). In `cpp` use
the `std::` overloads (`std::fabs`, `std::abs`), which resolve to the
`long double` version. In `turboc`, where the old C libraries of the targets
may lack `fabsl`, write the sign test explicitly (`x < 0.0L ? -x : x`).
Generally, never assume `sizeof(long double) == sizeof(double)` or the
opposite. The ports also run on 16-bit DOS and on LP64 Alpha/MIPS.

## 6. String literals passed as `char*` (Xt `String`)

Xt's `String` is `char*` (renamed `XtString` in the port). `XtSetArg(args[n],
XtNx, x)` passes a string literal as `char*`. clang reports
`-Wwritable-strings` at the macro expansion in our code (254 warnings in
`turboc`, from the Xaw/Xm panel widgets, the renderers and the scene editor).
g++ suppresses diagnostics that come from macros defined in system headers, so
it stays silent. The macOS patch adds `-Wno-writable-strings` for clang in
`turboc/legacy.mk`.

**Rule:** for our own functions, take `const char*`, never `char*`, for
read-only text. Do not write new conversions from literals to `char*` outside
the Xt macros. They would be reported by g++ (`-Wwrite-strings`) as well.

## 7. Third-party API differences: do not key on version macros

`XawListChange` takes `String*` (`char**`) in older Xaw (Ubuntu 7.04,
XQuartz on macOS) and `const char**` in current Xaw, and `XawVersion` does not
tell them apart. The `#if XawVersion <= 6700002L` in
`turboc/.../SceneEditorApplication/src/gui/xaw/XawFileDialog.cpp` chose the
wrong branch on macOS. The macOS patch replaces it with a small adapter class
with both conversion operators (`operator char**()` and
`operator const char**()`), so overload resolution picks the one the
installed header declares.

**Rule:** when a system API's signature differs between platforms or versions,
prefer a construct that compiles against all of them (an adapter with
conversion operators, or a cast to the type the call needs) over
`#if` on version macros. If a platform test is unavoidable, test the feature
(`#ifdef __APPLE__`, `CMAKE_SYSTEM_NAME`), not a version number.

## 8. Toolchain, linker and SDK differences

| Topic | Linux (g++ / GNU ld) | macOS (Apple clang / ld64 / SDK) | Where handled |
|---|---|---|---|
| Archive groups | `-Wl,--start-group ... --end-group` resolves the mutual references of `libvitral_base.a` and `libvitral_base_geometry.a` | ld64 has no `--start-group` (link error) but resolves archive cross references by itself | `turboc/legacy.mk`: `BASE_LINK = $(BASE_LIBRARY)` on `Darwin` (macOS patch) |
| `-fno-semantic-interposition` | Valid for ELF shared libraries | Meaningless for Mach-O. Apple clang ignores it (may report an unused argument) | `cpp/base/CMakeLists.txt`: only `if(NOT APPLE)` (macOS patch) |
| Deprecations | none | The SDK marks `sprintf` and OpenGL/GLUT as deprecated (`-Wdeprecated-declarations`) | `cpp`: `GL_SILENCE_DEPRECATION` under `if(APPLE)` for `vitral_opengl1`, `vitral_opengl4`, `vitral_glut`, `ShadersExample` and `SceneEditorApplication`; `turboc`: `-Wno-deprecated-declarations` on `Darwin` (it keeps `sprintf`: Turbo C++ 3.0 has no `snprintf`) |
| `-Wl,--no-undefined` | GNU ld | ld64 does not know it (it fails on undefined symbols by default) | `cpp/xt`, `xaw`, `xm`, `xlib`: only `if(NOT APPLE)` |
| C++ standard library | libstdc++ | libc++, whose headers include fewer other headers | include what you use (rule below) |
| X11 | system headers in `/usr/include` | XQuartz (`/opt/X11`), older Xaw/Xt API (section 7) | |
| Compiler id | `GNU` | `AppleClang` (`CMAKE_CXX_COMPILER_ID MATCHES "Clang"` covers it) | |

**Rules**

- Guard every compiler or linker flag by compiler *and* platform: in CMake
  with `if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")` and `if(APPLE)` /
  `if(NOT APPLE)`, in `legacy.mk` with `$(shell uname -s)` and
  `$(CXX) --version`, as the Tru64 and IRIX sections already do. Never add a
  GNU-ld-only option (`--start-group`, `--no-as-needed`, `-z ...`) without such
  a guard.
- `cpp` uses no `sprintf` today; keep it that way (use `snprintf`).
- A new target that includes OpenGL or GLUT headers gets
  `GL_SILENCE_DEPRECATION` under `if(APPLE)`, as the existing ones do.
- Include the standard header of everything you use (`<cstring>` for
  `memcpy`/`strlen`, `<algorithm>` for `std::sort`/`std::min`, `<limits>`,
  `<cstdint>`, `<functional>`, `<memory>`, ...). libstdc++ brings many of them
  in transitively, libc++ does not, so a missing include compiles on Linux and
  fails on macOS. clang on Linux uses libstdc++ and does not catch this.
- `-Werror` makes any new warning on any platform a build break. Do not add
  `-Werror` to more targets, and when touching headers included by
  `triangulatePolygon2D`, compile that target with clang.

## How to check on Linux before committing

clang is installed on the Linux development machine, so most macOS problems
can be caught there. Build into a separate directory so the regular `build`
folders are not disturbed.

```sh
# cpp with clang (keep going to see every failure)
cd cpp
CC=clang CXX=clang++ cmake -S . -B build-clang -DWITH_JPEG=ON
cmake --build build-clang -j"$(nproc)" -- -k 2>&1 | tee /tmp/cpp-clang.log
grep -c 'warning:' /tmp/cpp-clang.log; grep -E 'error:|undefined reference' /tmp/cpp-clang.log

# turboc with clang (on a copy of the port or after "compileWithMake.sh clean":
# buildmk.config forces a clean when the compiler changes)
cd turboc
CXX=clang++ sh scripts/compileWithMake.sh 2>&1 | tee /tmp/turboc-clang.log
grep 'warning:' /tmp/turboc-clang.log | sort -u
```

Local quirk: Ubuntu's clang 14 selects the gcc 12 installation, which has no
libstdc++ headers here, so `<cmath>` is not found (`turboc` is not affected,
as it uses only the C headers). Add the gcc 11 headers when configuring:

```sh
CXXFLAGS="-isystem /usr/include/c++/11 -isystem /usr/include/x86_64-linux-gnu/c++/11" \
CC=clang CXX=clang++ cmake -S . -B build-clang -DWITH_JPEG=ON
```

To find the files of section 1 before they break a link, compile with
`-Wundefined-func-template` (only `-fsyntax-only` is needed). Every warning
`instantiation of function 'java::...' required here, but no definition is
available` is a `.cpp` that needs a `.txx` include:

```sh
# a separate, check-only configuration
CXXFLAGS="-Wundefined-func-template" CC=clang CXX=clang++ \
    cmake -S . -B build-clang-txx -DWITH_JPEG=ON
cmake --build build-clang-txx -j"$(nproc)" -- -k 2>&1 | grep 'Wundefined-func-template'
# or, per file, with the flags of its target (CMakeFiles/<target>.dir/flags.make):
clang++ $CXX_FLAGS $CXX_DEFINES $CXX_INCLUDES -Wundefined-func-template -fsyntax-only file.cpp
```

What the Linux clang build does **not** catch, and still needs a macOS node
(see [portability.md](portability.md#deployment-to-the-test-environment-instructions-for-ai-agents)):
ld64 options, macOS SDK deprecations, XQuartz header differences, and Mach-O
specific behavior. Conversely, some warnings appear only on x86_64 (section 5),
so a clean macOS build does not prove a clean Linux clang build.

## The macOS patch

The patch recovered from the macOS agent (`/tmp/a.patch`) is now applied to
the working tree. It makes these changes:

- `cpp/base/CMakeLists.txt`: `-fno-semantic-interposition` only
  `if(NOT APPLE)` (section 8).
- `cpp` headers: `override` added consistently in `BinnedSahTriangleHierarchy.h`,
  `GridTriangleHierarchy.h`, `TriangleMeshGroup.h`, `Torus.h`, `VoxelVolume.h`
  (section 2); `using Geometry::doIntersectionFirstHit;` in `Polygon2D.h`
  (section 3).
- `turboc/legacy.mk`: on `Darwin`, `BASE_LINK` without `--start-group` and
  `-Wno-deprecated-declarations`; for clang, `-Wno-overloaded-virtual
  -Wno-writable-strings` (sections 3, 6, 8).
- `turboc` sources: unused members and helpers removed in
  `_TriangulationConformer2`, `GuiJsonReader`, `CameraControllerAquynza.cpp`
  and `ReaderObj.cpp`; self-assignment through a reference in
  `ArrayListTest.cpp` (section 4).
- `XawFileDialog.cpp`: the `XawListEntries` adapter replaces the `XawVersion`
  test (section 7).

## Status

The macOS patch is applied to the working tree, together with these changes:

1. `java/util/ArrayList.txx` included by the 15 headers of section 1. With
   them, the clang build of `cpp` links and reports no
   `-Wundefined-func-template` warning.
2. `fabs` on `long double` replaced by an explicit sign test in
   `turboc/base/src/test/vsdk/toolkit/environment/scene/csg/CertifiedContainmentTest.cpp`
   (section 5). The `cpp` version already used `std::fabs`.
3. Port parity of section 4: the same dead code removed from `cpp`
   (`radiansToDegrees` in `CameraControllerAquynza.cpp`, the unused
   `numTextureSpans` loop in `ReaderObj.cpp`, the unused `triangulation` member
   of `_TriangulationConformer2.h`). Java and TypeScript use
   `numTextureSpans` to size their arrays and have no `radiansToDegrees`, so
   they are unchanged.
4. `GL_SILENCE_DEPRECATION` for `vitral_glut` on macOS (section 8).

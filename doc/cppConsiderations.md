# C++ portability considerations (cpp and turboc ports)

One goal of Vitral is that `scripts/compile.sh` of each port finishes **without
warnings and without errors on every supported platform**. A change that builds
clean with g++ on Linux can still break the macOS build (Apple clang, ld64, the
macOS SDK, XQuartz). This document has the rules that avoid it, and how to check
them from a Linux machine before committing.

## 1. Template member definitions (`.txx`) must be visible where they are instantiated

The `cpp` port keeps the member definitions of its class templates
(`java::ArrayList`, `ArrayDeque`, `TreeSet`, ...) in `.txx` files, without
explicit instantiations. If a `.cpp` uses a container but includes only the
`.h`, the compiler emits an external reference and relies on another object file
to give the code.

With g++ this usually links by accident: it emits every variant of the
destructor in each object that instantiates it. clang never emits the
complete-object destructor (`D1`) of `ArrayList`, so an object that needs it
without seeing the definition does not link, and neither does any program that
uses the library with that object:

```
libvitral_base.so: undefined reference to `java::ArrayList<double>::~ArrayList()'
```

**Rules**

- A `.cpp` that constructs, copies, destroys or calls a member of a `java::`
  container includes the `.txx` of that container, also when the container is
  only a by-value member of another class (the implicit or `= default`
  constructor and destructor instantiate it). This includes tests and testsuite
  programs.
- A header whose inline code (`= default` destructors and implicit special
  members included) instantiates container members includes the `.txx` itself,
  right after the `.h` of the container.
- `ArrayList.h` does not include its `.txx`, unlike `ArrayDeque.h`, `HashMap.h`
  and `Collections.h`: to include it would compile its definitions in every file
  that uses the header.
- g++ does not detect a missing `.txx`. The clang check below must give no
  `-Wundefined-func-template` warning.

## 2. `override` must be consistent inside a class

clang enables `-Winconsistent-missing-override` by default; g++ does not have it.

**Rule:** in `cpp`, when one member of a class has `override`, all its overriding
members have it (`virtual ... override` is fine). Turbo C++ 3.0 has no
`override`, so this applies only to `cpp`.

## 3. Overloaded virtual functions hidden in derived classes

The ports keep the overload sets of Java, for example
`Geometry::doIntersectionFirstHit(const Ray&)` and
`doIntersectionFirstHit(const Ray&, RayHit*) const`. A derived class that
overrides only some of them hides the others. `-Wall` of clang includes
`-Woverloaded-virtual`, and `-Wall` of g++ 13 and later a milder form.

- `cpp`: bring the overloads of the base back with a using-declaration
  (`using Geometry::doIntersectionFirstHit;`), in any class that overrides only
  part of a set. Most targets build without `-Wall`, but `triangulatePolygon2D`
  (`cpp/testsuite/OfflineExamples/PolygonTriangulation`) builds with
  `-Wall -pedantic -Wextra -Werror`, so the headers of `base` that it includes
  must be clean under clang with those options.
- `turboc`: Turbo C++ 3.0 has no using-declarations, so the sets stay partially
  overridden on purpose. `turboc/legacy.mk` silences the warning
  (`-Wno-overloaded-virtual` for clang, `-woff 1682` for MIPSpro).

## 4. Unused entities: clang finds more than g++

`-Wall` of clang reports these, and the one of g++ does not:

| Warning | What to do |
|---|---|
| `-Wunused-private-field` | Do not keep private members that are never read. |
| `-Wunused-function` | Remove unused helpers local to a file, also `static inline` ones. |
| `-Wunused-but-set-variable` | clang counts `+=` and `++` as "set", not "used". Remove the variable, or mark it with `(void)variable;` when it exists for parity with Java. |
| `-Wself-assign-overloaded` | Tests of self-assignment go through a reference: `ArrayList<T>& same = assigned; assigned = same;`. |

The `cpp` port does not build with `-Wall`, but the same code moves between
ports: write code that is clean under these rules.

## 5. Warnings that depend on type sizes (x86_64 vs. arm64)

`long double` has 80 bits on Linux x86_64 and 64, as `double`, on Apple arm64, so
`-Wabsolute-value` for `fabs` of a `long double` appears only on some platforms.

**Rule:** do not pass `long double` (or `long`, `long long`) to the `double` or
`int` functions of the C library (`fabs`, `abs`, `sqrt`, ...). In `cpp`, use the
`std::` overloads. In `turboc`, where the old C libraries may lack `fabsl`, write
the sign test (`x < 0.0L ? -x : x`). Never assume that
`sizeof(long double) == sizeof(double)`, or the opposite: the ports also run on
16-bit DOS and on 64-bit Alpha and MIPS.

## 6. String literals passed as `char*` (Xt `String`)

`String` of Xt is `char*` (`XtString` in the port), and `XtSetArg(args[n], XtNx,
x)` passes a literal as `char*`. clang reports `-Wwritable-strings` there; g++
suppresses it because the macro is of a system header. `turboc/legacy.mk` has
`-Wno-writable-strings` for clang.

**Rule:** our own functions take `const char*`, never `char*`, for read-only
text, and there are no conversions from literals to `char*` outside the macros of
Xt.

## 7. Third-party API differences: do not key on version macros

`XawListChange` takes `String*` in some versions of Xaw and `const char**` in
others, and `XawVersion` does not tell them apart. The class `XawListEntries` of
`XawFileDialog.cpp` has both conversion operators, so the overload resolution
picks the one that the installed header declares.

**Rule:** when the signature of a system API differs between platforms, prefer a
construct that compiles against all of them (an adapter with conversion
operators, or a cast) over `#if` on version macros. If a test is unavoidable,
test the feature or the platform (`#ifdef __APPLE__`, `CMAKE_SYSTEM_NAME`), not a
version number.

## 8. Toolchain, linker and SDK differences

| Topic | Linux (g++ / GNU ld) | macOS (Apple clang / ld64 / SDK) | Where handled |
|---|---|---|---|
| Archive groups | `-Wl,--start-group ... --end-group` for the mutual references of the `libvitral_base*.a` archives | ld64 has no `--start-group`, and resolves them by itself | `BASE_LINK` in `turboc/legacy.mk` |
| `-fno-semantic-interposition` | valid for ELF | meaningless for Mach-O | `cpp/base/CMakeLists.txt`, only `if(NOT APPLE)` |
| Deprecations | none | the SDK marks `sprintf`, OpenGL and GLUT | `cpp`: `GL_SILENCE_DEPRECATION` under `if(APPLE)`; `turboc`: `-Wno-deprecated-declarations` on `Darwin` (it keeps `sprintf`, because Turbo C++ 3.0 has no `snprintf`) |
| `-Wl,--no-undefined` | GNU ld | unknown; it fails on undefined symbols by default | the adapters of `cpp`, only `if(NOT APPLE)` where they build on macOS |
| C++ standard library | libstdc++ | libc++, whose headers include fewer others | include what you use |
| X11 | `/usr/include` | XQuartz (`/opt/X11`), other Xaw and Xt API (section 7) | |
| Compiler id | `GNU` | `AppleClang` (`MATCHES "Clang"` covers it) | |

**Rules**

- Guard every compiler or linker flag by compiler and platform: in CMake with
  `if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")` and `if(APPLE)`; in `legacy.mk`
  with `$(shell uname -s)` and `$(CXX) --version`. An option that only GNU ld has
  (`--start-group`, `--no-as-needed`, `-z ...`) always has a guard.
- `cpp` uses `snprintf`, never `sprintf`.
- A new target that includes headers of OpenGL or GLUT gets
  `GL_SILENCE_DEPRECATION` under `if(APPLE)`.
- Include the standard header of everything you use (`<cstring>` for `memcpy`,
  `<cmath>` for `std::sqrt`, ...). libstdc++ brings many of them in transitively
  and libc++ does not, so a missing one compiles on Linux and fails on macOS.
  clang on Linux uses libstdc++ and does not catch it. In `cpp/base` and the Scene
  Editor only the headers that the minimalistic kernel has are allowed (see
  `AGENTS.md`).
- `-Werror` makes a new warning of any platform a build break: do not add it to
  more targets.

## How to check on Linux before committing

Most of these problems appear with clang on Linux. By default the libraries go
to the shared folder `cpp/base/build` whatever the build folder is, so keep
the check apart with `VITRAL_BASE_ISOLATED_OUTPUT`, or do it in a copy of the
repository.

```sh
# cpp with clang (keep going to see every failure)
cd cpp
CC=clang CXX=clang++ CXXFLAGS="-Wundefined-func-template" \
    cmake -S . -B build-clang -DWITH_JPEG=ON -DVITRAL_BASE_ISOLATED_OUTPUT=ON
cmake --build build-clang -j"$(nproc)" -- -k 2>&1 | tee /tmp/cpp-clang.log
grep -c 'warning:' /tmp/cpp-clang.log; grep -E 'error:|undefined reference' /tmp/cpp-clang.log

# turboc with clang (on a copy of the port: buildmk.config forces a clean when
# the compiler changes)
cd turboc
CXX=clang++ sh scripts/compileWithMake.sh 2>&1 | tee /tmp/turboc-clang.log
grep 'warning:' /tmp/turboc-clang.log | sort -u
```

Each warning `instantiation of function 'java::...' required here, but no
definition is available` is a file that needs a `.txx` (section 1).

If clang selects a gcc installation without the headers of libstdc++, `<cmath>`
is not found. Add the ones of the installed version to `CXXFLAGS`, for example
`-isystem /usr/include/c++/11 -isystem /usr/include/x86_64-linux-gnu/c++/11`.

This check does not catch the options of ld64, the deprecations of the macOS SDK,
the headers of XQuartz or the behavior of Mach-O: they need a macOS node (see
[portability.md](portability.md#deployment-to-the-test-environment-instructions-for-ai-agents)).
Some warnings appear only on x86_64 (section 5), so a clean macOS build does not
prove a clean one with clang on Linux.

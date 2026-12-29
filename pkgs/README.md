# Vitral Native Packages

This directory contains the native (C / C++) libraries used by the Vitral
Java toolkit through JNI, plus the third party code they are based on:

| Project            | Library                   | Used from                                   |
| ------------------ | ------------------------- | ------------------------------------------- |
| `NativeImageReader`| `libNativeImageReader.so` | `vsdk.toolkit.io.image.NativeImageReaderWrapper` |
| `LempelZivWelch`   | `libLZW.so`               | `vsdk.toolkit.processing.LzwWrapper`        |
| `SpharmonicKit27`  | `libspharmonickit.so`     | `vsdk.toolkit.processing.SpharmonicKitWrapper` |

and Vitral's own codecs, used by the C++ toolkit (see [Own Codecs](#own-codecs)):

| Project   | Library              | Used from                                         |
| --------- | -------------------- | ------------------------------------------------- |
| `zlib`    | `libvitral_zlib.a`   | `GzipPersistenceElement`, `libpng`                |
| `libpng`  | `libvitral_png.a`    | `ImagePersistence` (PNG)                          |
| `libjpeg` | `libvitral_jpeg.a`   | `ImagePersistence` (JPEG)                         |

## Building

All the projects are built with CMake (they used hand written Makefiles
before, which depended on `javah`, a tool removed in JDK 10):

```bash
cd pkgs
cmake -S . -B build
cmake --build build -j
```

The own codecs need no JDK: they are built even when the JNI packages are
skipped (`-DWITH_OWN_CODECS=OFF` leaves them out).

`SpharmonicKit27` is a C++11 port of SpharmonicKit 2.7 (see its
`doc/README.VSDK`) and comes with GoogleTest unit tests, built by default
(`-DSPHARMONICKIT_BUILD_TESTS=OFF` skips them). GoogleTest is downloaded
unless an installed copy is found; to build offline pass
`-DFETCHCONTENT_SOURCE_DIR_GOOGLETEST=<extracted googletest>`. Run them with
`ctest --test-dir build -j`.

Each project leaves its shared library inside its own `build` directory, and
can also be built alone:

```bash
cd pkgs/NativeImageReader
cmake -S . -B build/cmake
cmake --build build/cmake -j
```

Requirements: a C/C++ compiler, CMake 3.16+, a JDK (for `jni.h` and for the
`javac -h` header generation) and, for `NativeImageReader`, libpng
(`libpng-dev` on Debian / Ubuntu, `brew install libpng` or `port install
libpng` on MacOSX).

On MacOSX the projects also look for libpng under `/opt/homebrew`,
`/opt/local` and `/usr/local`, as CMake does not search the Homebrew and
MacPorts prefixes by default on Apple Silicon. If your libpng is somewhere
else, point CMake to it:

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH="$(brew --prefix libpng)"
```

If the JDK is not found, export `JAVA_HOME` (i.e.
`export JAVA_HOME=$(/usr/libexec/java_home -v 17)`) before configuring. Note
the libraries are named `libNativeImageReader.dylib`, `libLZW.dylib` and
`libspharmonickit.dylib` there, which is exactly what
`System.mapLibraryName` reports, so the Java side finds them unchanged. The
JVM and the libraries must be built for the same architecture: an arm64
library is not loadable from an x86_64 JVM running under Rosetta (that case
is now reported as a diagnostic instead of aborting the application).

## How Java Finds The Libraries

`vsdk.toolkit.common.NativeLibraryLoader` locates the libraries by itself,
so neither a system wide installation nor `-Djava.library.path` are needed.
It searches, in this order:

1. The file named by the `vsdk.nativeLibrary.<library>` system property.
2. The directories listed in the `VSDK_NATIVE_LIB_PATH` environment variable.
3. `pkgs/<project>/build` inside the Vitral source tree, located from the
   current directory and from the place the toolkit classes were loaded from.
4. `java.library.path` (`System.loadLibrary`).
5. The usual system library directories.

All these libraries are optional: when one is missing, the toolkit falls
back to its pure Java implementation (i.e. the AWT based png reader) instead
of failing.

Note that `NativeImageReader` reports an ABI version to its Java binding, so
obsolete copies left in system directories by old `make install` runs are
detected and ignored instead of breaking the application. If you have one
(i.e. `/usr/lib/libNativeImageReader.so`), you can safely delete it.

## JNI Header Generation

`NativeImageReader` generates `vsdk_toolkit_io_image_NativeImageReaderWrapper.h`
during the build, with `javac -h`, directly from the Java binding classes, so
the native signatures can not drift from the Java ones. Its Java binding
classes are written to compile stand alone (they do not extend any toolkit
class) precisely to make that generation cheap.

## Own Codecs

`zlib`, `libpng` and `libjpeg` are Vitral's own, written from scratch with
the least code that does the job, first for the minimal kernel
(`cpp/x86_64_smp_kernel`), which has no other ones. Each offers only the
subset of the real library's API that Vitral's C++ code calls, so that code
compiles unchanged against either:

- `zlib`: inflation of deflate data (RFC 1951), alone or in zlib (RFC 1950)
  and gzip (RFC 1952) streams, in one call (`uncompress`) or in pieces
  (`inflateInit2`, `inflate`, `inflateSetDictionary`, `inflateReset`,
  `inflateEnd`), and the CRC-32 and Adler-32 checksums. No compression.
- `libpng`: reading of non interlaced PNG images of 8 bits, gray, RGB,
  palette (without its transparency) or RGBA, with the transformations
  `ImagePersistence` asks for (to 8 bit RGB or RGBA), and writing of 8 bit
  RGB and 8 bit palette ones (stored deflate blocks, so the files are not
  compressed). Errors jump back to the caller's `setjmp(png_jmpbuf(png))`.
- `libjpeg`: reading of baseline JPEG images (ITU-T T.81 sequential DCT
  with Huffman codes, gray or YCbCr, any subsampling, restart markers),
  giving the samples libjpeg gives with its default settings (its slow
  integer IDCT, its smooth upsampling and its color conversion), and
  writing of baseline YCbCr ones without subsampling, with the standard
  tables scaled by the quality. Progressive images are not read. An error
  gives a 0 x 0 image instead of ending the program.

Their functions are linked under `vitral_` names (`__asm__` labels), so a
program can hold them and the system's libraries at once, as when a GUI
toolkit loads the system's libpng. Each project builds a static library
(position independent, so it links into `libvitral_base.so`) and, when
configured by itself or from this directory, its GoogleTest host tests,
which compare the decoded samples of images in `etc/` with the ones the
system's libraries give:

```bash
cd pkgs/libjpeg
cmake -S . -B build && cmake --build build -j
ctest --test-dir build
```

Who uses them:

- The minimal kernel always, compiling their sources with its own flags
  (`VITRAL_PKGS_DIR` in its `CMakeLists.txt`; it defines
  `VITRAL_PNG_BUILTIN_SETJMP`, as it has no C library `setjmp`).
- `cpp/base` (`libvitral_base`) in place of a system library it does not
  find, and in place of all of them with `-DVITRAL_OWN_CODECS=ON`. libpng
  and zlib go together: when one of them is missing, the own ones are used
  for both. The configuration summary tells which ones are used
  (`JPEG Support: ON (own: ON)`).

# Vitral C++ Port

This directory contains the C++ port of the Vitral graphics toolkit. It follows the same architectural principles as the Java implementation while using C++ and native libraries for performance-critical operations.

## Overview

The C++ port includes:

- **Core module** (`base/`): linear algebra, scene model, the solid modeling
  kernel (boundary representation solids, booleans, CSG), computational
  geometry (triangulation, Weiler-Atherton clipping, BVH), the CPU renderers
  (raytracer, hidden line, hidden surface with shadows, rasterizer, software
  shaders), media and IO. It is written in C++11 without the containers,
  strings or streams of the C++ standard library: `base/src/main/java` holds
  a Java-like layer (`java::lang`, `java::util`, `java::io`,
  `java::util::concurrent`) that the toolkit uses instead, which keeps the
  code close to the Java port and lets `turboc/` derive from it. The math,
  geometry, material and IO wrapper classes are shared, file by file, with
  the rpkCpp project, from which radiosity and global illumination are being
  brought in (they are not in this port yet).
- **Raytracing in the GPU** with Vulkan 1.4 (`vulkan14/`), optional: see
  [doc/vulkan.md](../doc/vulkan.md).
- **Rendering backends**: OpenGL 4.1 core with GLSL shaders (`opengl4/`),
  OpenGL 1.2 fixed function pipeline without shaders (`opengl1/`, a
  mechanical port of `opengl4/` without Phong / Cook-Torrance shading nor
  bump mapping), plain X11 drawing (`xlib/`, which also has the keys of the
  keyboard by their positions, `XlibKeyboard`) and SVGALIB (`svgalib/`)
- **Window systems and GUI toolkits**: GLFW (`glfw/`), GLUT (`glut/`),
  GTK 4 (`gtk4/`), Xt (`xt/`) with Motif (`xm/`) or Athena (`xaw/`)
- **Native window** (`base/src/main/vsdk/toolkit/gui/window`, see its README),
  for the programs that draw their own pixels: the X Window System (`xlib/`)
  and macOS (`cocoa/`), behind the `VideoWindow` of `base/`; the CMake target
  `vitral_window` is the one of the platform
- **Sound** (`doc/audio.md`): ALSA on Linux (`alsa/`), Core Audio on macOS
  (`coreaudio/`) and OSS (`oss/`, the minimalistic kernel), behind the `SoundDevice` of `base/`; the CMake target
  `vitral_audio` is the one of the platform
- **Compressed sound and video**: MP3 over libmpg123 (`mpg123/`, library
  `vitral_mpg123`), whole (`Mpg123AudioDecoder`) or while it is heard
  (`Mpg123StreamDecoder`), Ogg Vorbis over libvorbis (`vorbis/`, library
  `vitral_vorbis`), in the same two ways (`VorbisAudioDecoder`,
  `VorbisStreamDecoder`), and the pictures of VP6 over libavcodec, of FFmpeg
  (`avcodec/`, library `vitral_avcodec`). `base` only has their interfaces
  (`AudioDecoder`, `AudioStreamDecoder`, `VideoDecoder`). Each one is built when
  its library is installed: `libmpg123-dev`, `libvorbis-dev` and
  `libavcodec-dev` in Ubuntu, `mpg123`, `libvorbis` and `ffmpeg` in Homebrew
- **Minimalistic kernel** (`x86_64_smp_kernel/`): a small preemptive SMP
  kernel for i386 and x86_64 that runs the raytracer and the scene editor
  over `base/` without an operating system (see its README)
- **Testsuite** (`testsuite/`): the scene editor (`ApplicationCases`),
  offline examples, OpenGL 4 and VGA examples, API tests and tools
- **Native library integration**: optional libpng, libjpeg, OpenEXR and FreeType in
  the core; OpenCV and Open CASCADE Technology (OCCT) only in tools of the
  testsuite (the marker detector server and the boolean comparison tool)

## Build

From the `cpp/` directory:

```bash
mkdir -p build
cd build
cmake ..
cmake --build . -j"$(nproc)"
```

`scripts/compile.sh` does the same with one job per CPU and runs the tests. This shared tree `cpp/build` is the
only one that builds the libraries: each one has one file, in the build folder of its module
(`base/build/libvitral_base.so`, `opengl4/build/libvitral_opengl4.so`, ...), and every program uses it. A program
built in a tree of its own (the variants of the Scene Editor, the tools that need OpenCV, a program configured
from its own folder) imports them through `cmake/vitralSharedLibraries.cmake`, so
`scripts/buildSharedTarget.sh vitral_base ...` must have built them first; the `run*.sh` scripts of those
programs do it. The variants of the Scene Editor build only their GUI and OpenGL libraries, next to their
executable, since each variant may link another X11/OpenGL stack.

### Build Options

The following CMake options are available:

```bash
cmake -DWITH_JPEG=ON -DWITH_PNG=ON -DVITRAL_BUILD_TESTS=ON ..
```

- `WITH_JPEG` (ON/OFF): Enable JPEG image format support
- `WITH_PNG` (ON/OFF): Enable PNG image format support
- `WITH_OPENEXR` (ON by default): Read every kind of OpenEXR image (`.exr`) with the OpenEXR library, 2 or 3
  (`sudo apt-get install libopenexr-dev`). When it is OFF, or the library is not found, only the images of
  16 bits in rows, without compression or with PIZ, are read
- `VITRAL_BUILD_TESTS` (ON/OFF): Build test suites
- `VITRAL_COVERAGE` (OFF by default): Instrument the libraries and their tests for gcov

### Tests and coverage

The unit tests of `base/` are in `base/src/test`, in folders that mirror
`base/src/main`, one `*Test` class per file; `scripts/compile.sh` builds and
runs them in parallel, then builds the minimalistic kernel for x86_64
(`x86_64_smp_kernel/scripts/run64.sh -n`, build only), which compiles the
base library and the Scene Editor without the STL (see below).

The tests of the worlds of the Doom engine (the `doom` packages, `physics`,
`media/music`, `media/sound`, `io/music` and `io/sound`) that read WAD files
take them from `etc/wad`, which has none: VITRAL does not distribute them.
Each one skips, with a message, when its WAD file is missing; copy yours
there (`etc/wad/README.md`). `testsuite/OpenGL4Examples/DoomExample` walks on
the maps of a WAD file.

### Keeping the minimalistic kernel building

`x86_64_smp_kernel/` compiles `base/src/main` and the Scene Editor's
framebuffer sources from where they live, with its own C library and C++
runtime and without the STL, so a change there that only builds on Linux
breaks it:

- In `base/src/main` and the Scene Editor, include only the C++ headers
  that `x86_64_smp_kernel/src/main/lib/vitralStdC++/include` has
  (`<cmath>`, `<cstdio>`, `<cstring>`, `<typeinfo>`, ...). No `<limits>`,
  `<algorithm>`, `<vector>`, `<string>`, `<memory>`, `<functional>` or
  other STL header: use the `java::` layer (`java::Double::MAX_VALUE`
  for `std::numeric_limits<double>::max()`, `java::Math::max` for
  `std::max`, `java::ArrayList` for `std::vector`).
- A source that the Scene Editor's framebuffer GUI needs goes to
  `testsuite/ApplicationCases/SceneEditorApplication/framebufferSources.cmake`,
  the one list that its `x11_framebuffer` variant and the kernel share.
- What needs a library the kernel lacks (FreeType, regex, ...) is left out
  in the kernel's `CMakeLists.txt`, with the reason.
- `scripts/compile.sh` must pass, kernel included (it is skipped, with a message, where LLVM, lld or mtools is missing). The adapter libraries also have tests under their
`src/test` folders. Build `vitral_unit_tests` from the root C++ project to
compile all enabled libraries and tests without the interactive examples.

`scripts/coverage.sh [jobs] [CMake options...]` makes an instrumented build
of all enabled libraries in `build-coverage-all/` and writes line and branch
coverage to `build-coverage-all/report/index.html`, `summary.json` and a full
`coverage.json` suitable for merging runs with gcovr (needs
`gcovr`). Set `VITRAL_COVERAGE_BUILD_DIR` to choose another build directory.
On headless Linux use `xvfb-run -a -s '-screen 0 1280x1024x24 -noreset' ./scripts/coverage.sh 6`: tests labeled
`graphics` need an X display, and the OpenGL tests require a 4.1 core context.
They report a skip when that environment is unavailable. Use
`-DVITRAL_XT_WIDGET_SET=xaw` in a separate build directory to test Athena;
the default tests Motif. Both widget sets are kept in separate processes.
The indexed palette cases need an additional run on an 8-bit X server:
`xvfb-run -a -s '-screen 0 640x480x8 -noreset' ctest --test-dir build-coverage-all -R '^XtDisplayTest' --output-on-failure`.

## Requirements

The C++ port requires the following dependencies:

### Core Requirements

- **C++ compiler** with C++11 support (GCC, Clang, MSVC, or Apple Clang)
- **CMake** 3.16 or higher

### Optional: Image Format Support

To build with JPEG and PNG image support, install the corresponding development libraries:

#### Linux (Debian/Ubuntu)

**PNG Support:**

```bash
sudo apt-get update
sudo apt-get install libpng-dev
```

**JPEG Support:**

```bash
sudo apt-get update
sudo apt-get install libjpeg-dev
```

**Both (recommended):**

```bash
sudo apt-get update
sudo apt-get install libpng-dev libjpeg-dev
```

#### macOS (using Homebrew)

**PNG Support:**

```bash
brew install libpng
```

**JPEG Support:**

```bash
brew install libjpeg
```

**Both (recommended):**

```bash
brew install libpng libjpeg
```

#### Verification

After installation, verify the libraries are available:

**Linux:**

```bash
pkg-config --cflags --libs libpng
pkg-config --cflags --libs libjpeg
```

**macOS:**

```bash
ls /usr/local/opt/libpng/include
ls /usr/local/opt/libjpeg/include
```

### Optional: OpenGL Rendering

To build with OpenGL support:

#### Linux (Debian/Ubuntu)

```bash
sudo apt-get install libglfw3-dev libglu1-mesa-dev freeglut3-dev
```

#### macOS

```bash
brew install glfw3
```

### Optional: GTK 4 frontend

The native GTK 4 frontend (`vitral_gtk4`) and the GTK variant of
`SceneEditorApplication` use GTK development headers and `pkg-config`.
On Ubuntu 22.04, install the available GTK 4.6 development package with:

```bash
sudo apt-get update
sudo apt-get install libgtk-4-dev pkg-config
```

The current GTK target supports GTK 4.6 or newer.  Newer GTK APIs must remain
behind version checks so the Ubuntu 22.04 baseline (GTK 4.6.9) keeps working.

### Optional: sound

The sound library of Linux (`vitral_alsa`) and the programs that play sound
(`SoundPlayerExample` and `AudioNoteSynth` in `testsuite/OfflineExamples`) need the ALSA headers; without
them they are skipped with a message. macOS needs nothing: Core Audio is part
of the system.

```bash
sudo apt-get install libasound2-dev
```

### Optional: OpenCV and OCCT

Some testsuite tools use native libraries outside the core toolkit:

- **OpenCV** is used by `TangibleInterfaceMarkersDetectorServer` for camera
  capture, calibration, image processing, and preview.  It is optional; CMake
  skips that tool when OpenCV is absent.
- **Open CASCADE Technology (OCCT)** is used by the optional
  `booleanSetOperator` API test for CAD/B-Rep boolean-operation comparison.
  It is not a core dependency.

For Ubuntu/Debian systems, OpenCV can be installed with:

```bash
sudo apt-get install libopencv-dev
```

Ubuntu packages OCCT by component; the following development packages provide
the usual foundation, modeling and data-exchange modules:

```bash
sudo apt-get install libocct-foundation-dev libocct-modeling-data-dev \
  libocct-modeling-algorithms-dev libocct-data-exchange-dev
```

The OCCT comparison target also accepts a self-built OCCT installation through
`-DOCCT_ROOT=/path/to/occt` (or the `OCCT_ROOT` environment variable), which
is the recommended route when its CMake package configuration is needed.

### Optional: Xt GUI with Motif or Athena (Linux only)

The `xt` module (`vitral_xt`) is the Xt layer of the toolkit, the C++
counterpart of the Java `awt` module: the options of the window system and the
text labels (`XtSystem`), Xlib image renderers (`render/xlib`), the interfaces
of the widget sets over the Xt Intrinsics (`XtWidgetSet`, `XtPanelWidgets`,
`XtGuiRenderer`) and the Xt generic editor. It depends only on libXt and on the
`xlib` module (`vitral_xlib`), whose `XlibSystem` converts the X events of the
keyboard and the mouse to vitral ones: it needs only libX11, and the programs
with their own window use it too, as the ones with Motif or Athena. On macOS,
`CocoaSystem` of the `cocoa` module (`vitral_cocoa`) does the same with the
events of AppKit.

The widgets come from one of two sibling modules, which implement those
interfaces and never use each other:

- `xm` (`vitral_xm`): Motif, the default.
- `xaw` (`vitral_xaw`): Athena.

The widget set is chosen when building, with the `VITRAL_XT_WIDGET_SET`
CMake option (`xm` or `xaw`): each executable links only one of them, since
Motif and Athena must not share a process. Only the chosen module is built.
They are built on Linux only, and need:

```bash
sudo apt-get install libxt-dev libmotif-dev   # Motif (default)
sudo apt-get install libxt-dev libxaw7-dev    # Athena
cmake -DVITRAL_XT_WIDGET_SET=xaw ..           # to build with Athena
```

The `xt_layers` test (`scripts/checkXtLayers.py`) checks that the Xt layer
uses neither widget set and that they do not use each other.

8-bit indexed displays (PseudoColor) are supported, as in the turboc port:
the scene editor shares the default colormap when its GLX visual is the
default one (under CDE, Motif widgets take their pixels from the default
colormap), and the Xlib renderers of `xt` convert colors with
`XlibColorPalette`: masks on TrueColor visuals, and on indexed ones the
cells of a `ColorCube` (base, `render/dithering`; 5 x 9 x 5 levels, the
dither palette of Mesa) allocated read-only on demand, with ordered
dithering for images and the nearest color when the colormap is full.

## Building with Image Format Support

Once you have installed the required libraries, build with support enabled:

```bash
mkdir build
cd build
cmake -DWITH_JPEG=ON -DWITH_PNG=ON ..
cmake --build . -j"$(nproc)"
```

### Without Optional Dependencies

If you want to build the core library without image format support, simply use:

```bash
mkdir build
cd build
cmake ..
cmake --build . -j"$(nproc)"
```

The build will succeed but JPEG and PNG image loading will display an error message at runtime suggesting which option to recompile with.

## Runtime Behavior

### Missing Library Warning

If you attempt to load a JPEG or PNG image without having compiled that support, the program will print a message like:

```
ERROR: ImagePersistence: JPEG support not compiled in.
       Recompile with -DWITH_JPEG=ON to enable JPEG support.
```

or

```
ERROR: ImagePersistence: PNG support not compiled in.
       Recompile with -DWITH_PNG=ON to enable PNG support.
```

This allows you to defer building optional dependencies until needed.

## Porting Notes

### Differences from Java Implementation

1. **Image I/O**: Uses native `libpng` and `libjpeg` instead of Java AWT or JNI bindings
2. **Memory management**: Explicit `new`/`delete` (no garbage collection)
3. **Namespaces**: Avoid introducing project-specific C++ namespaces; preserve only `java::` where needed for the Java-compatibility layer
4. **Build system**: CMake instead of Gradle
5. **Standard library**: the Java-like layer of `base/src/main/java` instead
   of the STL containers, strings and streams; from the standard library
   only the C functions (`<cmath>`, `<cstring>`, `<cstdio>`) are used

### Design Principles

- **Minimal dependencies**: Core (`base/`) avoids external libraries where possible
- **Gradual feature enablement**: Optional features (JPEG, PNG) compile conditionally
- **Platform compatibility**: Uses standard C++ with careful platform-specific handling
- **Educational value**: Code is structured for clarity and learning

## Related Documentation

- [Main README](../README.md)
- [Portability and test environment](../doc/portability.md)
- [Known bugs and technical debt](../doc/BUGS.txt)
- [Minimalistic kernel](x86_64_smp_kernel/README.md)
- [Legacy port](../turboc/README.md)

## Contributing

When porting features from Java or adding new capabilities:

1. Maintain architectural consistency with `java/base`
2. Follow the coding conventions established in existing C++ files
3. Use `new`/`delete` explicitly (no smart pointers per project style), and
   state in the header who owns each pointer a class keeps or returns
4. No `friend` declarations, no `goto`, no project namespaces
5. Preserve academic references and documentation comments
6. Test with both optional dependencies enabled and disabled

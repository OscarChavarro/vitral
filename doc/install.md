# Installing Vitral

Each port builds on its own: install only what the port you want needs.
Libraries for sound, video, GPU and some formats are optional: when one is
missing, the build leaves its module out and prints which package to install.

| Port | Needs | Build and test |
|---|---|---|
| [Java](#java) | JDK 17 or newer | `cd java && ./gradlew assemble test` |
| [C++](#c) | C++11 compiler, CMake 3.16 | `cd cpp && ./scripts/compile.sh` |
| [TypeScript](#typescript) | Node.js 22 or newer | `cd typescript && ./scripts/compile.sh` |
| [Rust](#rust) | Cargo 1.96 or newer | `cd rust && ./scripts/compile.sh` |
| [Turbo C++ and old Unix](#turbo-c-and-old-unix) | a compiler from 1992 on | see [turboc/README.md](../turboc/README.md) |

```bash
git clone https://github.com/OscarChavarro/vitral.git
cd vitral
```

## C++

### Debian and Ubuntu

The complete installation, verified on Ubuntu 22.04 (Vulkan apart, see below):

```bash
# Required
sudo apt-get install build-essential cmake git python3 \
  libgl1-mesa-dev libglu1-mesa-dev libglfw3-dev freeglut3-dev \
  libx11-dev libxext-dev libxt-dev libmotif-dev

# Optional: images, fonts, windows, GTK, sound, music and video
sudo apt-get install pkg-config libpng-dev libjpeg-dev zlib1g-dev \
  libfreetype-dev libopenexr-dev \
  libxrandr-dev libxi-dev libxcb-shm0-dev libxaw7-dev libgtk-4-dev \
  libasound2-dev libmpg123-dev libvorbis-dev libavcodec-dev libavutil-dev
```

A program that only needs the toolkit core (scenes, solids, CPU raytracer,
images) can do without all of the above but the first line, building `cpp/base` alone:

```bash
cmake -S cpp/base -B build/base -DVITRAL_BASE_ISOLATED_OUTPUT=ON -DVITRAL_BUILD_TESTS=OFF
cmake --build build/base -j"$(nproc)"
```

### macOS

```bash
xcode-select --install
brew install cmake pkgconf libpng jpeg-turbo freetype openexr glfw gtk4 \
  mpg123 libvorbis ffmpeg
```

The window (Cocoa) and the sound (Core Audio) come with the system. The Scene
Editor is an X11 program there and needs XQuartz; see its
[README](../cpp/testsuite/ApplicationCases/SceneEditorApplication/README.md#macos-xquartz).

### What each library is for

| Feature | Debian / Ubuntu | Homebrew | Without it |
|---|---|---|---|
| OpenGL programs | `libgl1-mesa-dev` `libglu1-mesa-dev` `libglfw3-dev` `freeglut3-dev` | `glfw` | `cpp` does not configure |
| Scene Editor with Motif | `libxt-dev` `libmotif-dev` | `openmotif`, with XQuartz | on Linux, `cpp` does not configure |
| Scene Editor with Athena | `libxt-dev` `libxaw7-dev` | XQuartz | no Athena variant |
| Scene Editor with GTK 4 (4.6 or newer) | `libgtk-4-dev` `pkg-config` | `gtk4` `pkgconf` | no GTK variant |
| Native window for programs that draw their pixels | `libxrandr-dev` `libxi-dev` `libxcb-shm0-dev` | part of macOS (Cocoa) | no native window |
| **Sound and music output** | `libasound2-dev` | part of macOS (Core Audio) | sound is computed, but not played |
| **MP3 sound** | `libmpg123-dev` `pkg-config` | `mpg123` `pkgconf` | no MP3 |
| **Ogg Vorbis sound** | `libvorbis-dev` `pkg-config` | `libvorbis` `pkgconf` | no Ogg Vorbis |
| **VP6 video**, over FFmpeg | `libavcodec-dev` `libavutil-dev` `pkg-config` | `ffmpeg` `pkgconf` | no video |
| PNG, JPEG and gzip | `libpng-dev` `libjpeg-dev` `zlib1g-dev` | `libpng` `jpeg-turbo` | Vitral's own codecs (`pkgs/`) are used |
| TrueType fonts | `libfreetype-dev` | `freetype` | no TrueType text |
| Every kind of OpenEXR image | `libopenexr-dev` | `openexr` | only 16 bit EXR images, plain or with PIZ |
| Raytracing on the GPU | Vulkan SDK 1.4 | Vulkan SDK 1.4 (MoltenVK) | CPU only |
| Marker detector tool | `libopencv-dev` | `opencv` | that tool is not built |

The synthesis of music (FM and recorded instruments) needs no library, only a
sound output to be heard. The recorded instruments are `.pat` files, which Vitral
does not distribute: see [waveTables.md](waveTables.md).

**Vulkan 1.4.** Ubuntu 22.04 and 24.04 ship older headers. Install the
[LunarG SDK](https://vulkan.lunarg.com/sdk/home), which has the loader, the
headers and the `glslc` compiler. See [vulkan.md](vulkan.md).

### Build

```bash
cd cpp
./scripts/compile.sh       # configures, builds with every CPU and runs the tests
```

To build without running the tests:

```bash
cmake -S . -B build -DWITH_JPEG=ON
cmake --build build -j"$(nproc)"      # macOS: -j"$(sysctl -n hw.ncpu)"
```

The first build with tests downloads GoogleTest; `-DVITRAL_BUILD_TESTS=OFF`
leaves the tests out. The options are in [cpp/README.md](../cpp/README.md#build-options).

Render a first image, then open the Scene Editor:

```bash
cd testsuite/OfflineExamples/RaytracingOfflineExample
./build/RaytracingOfflineExample --parallel --output balls.png
cd ../../ApplicationCases/SceneEditorApplication
./run.sh
```

### Kernel that boots without an operating system

```bash
sudo apt-get install clang lld llvm mtools qemu-system-x86     # Linux
brew install cmake qemu llvm lld mtools                        # macOS
```

See [cpp/x86_64_smp_kernel/README.md](../cpp/x86_64_smp_kernel/README.md).

## Java

```bash
sudo apt-get install openjdk-17-jdk     # Linux
brew install openjdk@17                 # macOS
```

```bash
cd java
./gradlew assemble test
```

`gradlew` downloads the right Gradle and the dependencies, JOGL among them; the
Gradle package of Ubuntu is too old. The `run.sh` of each program calls `gradle`:
install [Gradle 9](https://gradle.org/install/) to use them (`brew install gradle` on macOS).

```bash
cd java/testsuite/ApplicationCases/SceneEditorApplication
./run.sh
```

To use Vitral from another project,
`./gradlew publishToMavenLocal` puts `co.cubestudio:base`, `awt`, `jogl2` and
`jogl4` in `~/.m2`.

Java 19 or newer writes the shortest decimal text of each `double`, as the C++
and TypeScript ports do. Java 17 computes the same values but sometimes writes
more digits (JDK-4511638), so text outputs may differ between ports.

Sound uses Java Sound, part of the JDK. The native libraries of `pkgs/` (a faster
PNG reader, LZW, spherical harmonics) are optional and need CMake, a C++ compiler and libpng:

```bash
cd pkgs
cmake -S . -B build && cmake --build build -j
```

## TypeScript

Install Node.js 22 or newer from [nodejs.org](https://nodejs.org) or, on macOS,
with `brew install node`. The Node.js of Ubuntu 22.04 and 24.04 is older.

```bash
cd typescript
npm ci
./scripts/compile.sh
cd testsuite/VitralWebTestsuiteContainer
npm ci && ./run.sh            # Scene Editor and examples in the browser
cd ../Tools/DistributedAudioSetup
npm ci && ./run.sh            # Real and virtual loudspeakers and microphones, with the sounds of a folder
```

Sound uses Web Audio and needs nothing else.

## Rust

The Rust port has only the Java layer so far, as a library with its tests. Install Rust
with [rustup](https://rustup.rs); the packages of Ubuntu are older. It has no external
crates, so the build needs no network.

```bash
cd rust
./scripts/compile.sh
```

## Turbo C++ and old Unix

`turboc/` builds with compilers from Borland Turbo C++ 3.0 (1992) to gcc 4.1
(2007), with CMake or plain Makefiles. [turboc/README.md](../turboc/README.md) has
the steps for DOS, Debian 1.1, IRIX and others.
[portability.md](portability.md) lists the systems where each port is tested.

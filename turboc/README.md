# Vitral C++ Port (turboc legacy port)

This directory contains the turboc port of the Vitral graphics toolkit: a
legacy derivative of the C++ port (`cpp/`) that keeps the same architecture
and the same toolkit code, written in a conservative C++ subset that builds
with compilers from 1992 to 2007, including Borland Turbo C++ 3.0 for DOS.

## Overview

The turboc port includes:

- **Core module** (`base/`): Linear algebra, geometry, media, and IO
  foundations, over the Java-like layer of `base/src/main/java` instead of
  the C++ standard library
- **Rendering backend**: OpenGL 1.2 fixed function pipeline without shaders
  (`opengl1/`) and GLUT (`glut/`); unlike the cpp port there is no OpenGL
  4.1 (`opengl4/`), GLFW nor GTK 4
- **Xlib layer**: `xlib/`, the X events as vitral ones
- **Xt GUI layer**: `xt/`, over it, with the Motif (`xm/`) and Athena (`xaw/`)
  widget sets
- **DOS layers**: `dos/` (the services DOS lacks, the 286 protected mode
  loader) and `bgi/` (drawing through the Borland Graphics Interface)
- **Testsuite** (`testsuite/`): offline examples (no window system), OpenGL
  1.2 / GLUT examples, VGA examples (SVGALIB), BGI examples for DOS (a
  menu-only scene editor), API tests and the Xt scene editor, whose Xlib
  drawing offers raytracing, hidden lines and hidden surfaces with shadows
- **Native library integration**: optional libpng, libjpeg and FreeType

## Gradual derivation from the cpp port

The port was derived from the C++ port in successive steps, each one
targeting an older toolchain while keeping the previous ones working:

1. **Copy of the cpp port (C++11).** The starting point was a copy of
   `cpp/`, which uses C++11 and the C++ standard library.
2. **gcc 4.1.2 (Ubuntu 7.04, 2007).** The C++11 and newer extensions were
   removed (no `auto`, lambdas, `nullptr`, range `for`, smart pointers,
   ...), the OpenGL 4.1 / GLFW / GTK backends were replaced by OpenGL 1.2,
   GLUT and Xt (Motif and Athena), and the code was moved to a pre-ISO C++
   style.
3. **gcc 2.7.2.1 (Debian 1.1, 1996).** The C++ standard library containers,
   strings, streams and algorithms were replaced by the Java-like classes of
   `base/src/main/java`; the code avoids member templates, template
   specializations and the other constructs gcc 2.7.2 does not support or
   crashes on, and builds with plain Makefiles (no CMake), libc 5, X11R6.1,
   LessTif 0.76 and Mesa 2.2 / 3.0, with or without POSIX threads.
4. **Borland Turbo C++ 3.0 (DOS, 1992).** The language was reduced to the
   subset of Turbo C++ 3.0 (no `bool`, no `mutable`, no static member
   initializers, 32 bit `long long`, 32 character identifiers, ...) through
   the macros of `vsdk/toolkit/common/VSDK.h`, with `#ifdef __TURBOC__`
   alternatives for the few C library and POSIX services DOS lacks.

The rules that came out of each step are listed below, in
[Legacy toolchains](#legacy-toolchains-gnu-make-only).

### Platforms and stack

| Platform | Compiler | Build | Window system / graphics |
|---|---|---|---|
| Ubuntu 7.04 (i686) | g++ 4.1.2 | CMake 2.4.6 or Makefiles | X11, Xt, Motif 2.2.3, Athena, Mesa 6.5.2, freeglut 2.4.0, SVGALIB |
| Debian 1.1 (i386) | gcc 2.7.2.1 | Makefiles | X11R6.1, Xt, LessTif 0.76, Athena, Mesa 2.2 / 3.0 |
| DOS (8086/8088) | Borland Turbo C++ 3.0 | Turbo C++ | none: `base` and the offline examples only |
| DOS (80286) | Borland Turbo C++ 3.0 | Turbo C++ | none: `base` and the offline examples only |
| OSF/1 (MIPS) | — | — | — |
| IRIX 6.5.30 (MIPS R10000) | gcc 3.4.6 and MIPSpro 7.4.4m, n32 and 64 ABIs | Makefiles (GNU make 3.81) | X11R6, Xt, Motif, OpenGL (IRIX) |

DOS has none of SVGALIB, X11, Xt, Xaw, Motif nor OpenGL, so only the core
library and the programs that need no window system are built there.
Despite that, the code base is the same for every platform: there is no
DOS specific fork, and the same sources build and run unchanged on the
supported toolchains, with the platform differences confined to a few
`#ifdef`s in `base`.

Container replacements must preserve the semantics of the corresponding
`cpp/` containers, including pointer identity. Turbo C++ compares only the
offsets of far pointers with its built-in `<`; pointers in different
segments can therefore compare equivalent despite being unequal.
`_naturalOrderLess` includes the selector when ordering Turbo pointers, and
TreeSet, TreeMap and compound half-edge keys use it. Without this total
order, BREP maps can merge unrelated nodes and topology summaries can lose
vertices depending on heap placement. `OrderedContainersTest.cpp` (in
`dos/src/test/vsdk/kernel/286/vitralLibC`) checks keys with identical
offsets in different segments, as well as ordinary value keys. Keep boolean operations and their validation aligned with `cpp/`;
do not weaken topology checks to accommodate a container-port defect.

### CPU and memory targets

The turboc port runs on 32-bit systems and on single-core 16-bit CPUs such
as the Intel 8086, 8088 and 80286. On DOS, it supports real mode for small
programs that fit within the 640 KB conventional RAM limit, and 80286
protected mode for medium-sized programs that fit within its 16 MB address
space. The cpp port also runs in 32-bit mode, on 386 and later machines,
including SMP systems.

The code does not assume 64-bit pointers or a 64-bit `long`, and on Turbo
C++ `long long` is a 32-bit `long` (see `VSDK_LL` / `VSDK_HAS_LONG_LONG`
below).

### No threads nor `Future` on DOS

DOS has no SMP nor any equivalent (and supporting it would make no sense
there), so the threads / `Future` model of the cpp port is not supported
on DOS. Without POSIX threads (`VITRAL_WITHOUT_PTHREADS`, the default of
the Makefiles) `java/lang/PosixThreads.h` supplies a single threaded subset
(no-op mutexes and conditions, and a `pthread_create` that fails), and
`ExecutorService::execute` runs each task right away in the calling thread.

## Build

From the `turboc/` directory (systems with CMake, i.e. Ubuntu 7.04):

```bash
mkdir -p build
cd build
cmake ..
cmake --build .
```

### DOS build and transfer (Turbo C++ 3.0)

The DOS backends are separate: `TURBO_C_8086_REAL_MODE_ENABLED` selects
real-mode/XMS storage; `TURBO_C_286_ENABLED` selects the ring-0 runtime and
`Protected286ModeRgbImage`, with direct selector-based RGB storage. Do not
define both. The default `DOS.BAT`/`DOSLINK.BAT` build the 286 backend without
XMS objects; passing `8086` builds the real-mode XMS library instead (all
BASE/application objects must use the matching mode macro).

The 286 image reserves a physical RAM window using the BIOS-reported end,
capped at 16 MiB, excluding the HMA and its loaded executable. It requires
a bare boot without HIMEM, EMM386, DPMI, SMARTDRV or other extended-memory
clients. Use DOS's F5 startup bypass when testing the executable already
copied to C:. Build and transfer first, since bypassing CONFIG.SYS also
disables the CD-ROM driver. See [dos/src/main/vsdk/kernel/286/README.md](dos/src/main/vsdk/kernel/286/README.md).

The protected build currently requires a hardware 287-compatible FPU.
Its CRT initializes C++ globals and calls the portable raytracer entry;
native 287 math replaces Borland's real-mode interrupt shortcuts. `RUN1.BAT`
loads the staged Appel 3 scene via a relative path and renders 320x240 to
`APPEL3.PPM` in the current directory, then waits for a key and resets.

The DOS build uses an 8.3 copy of `etc/` and `turboc/` under
`C:\VITRAL`.  DOS cannot consume the source tree directly: its directory
depth and long file names exceed the limits of the DOS filesystem and tools.
`scripts/map_to_83.py` produces the mapped layout and updates source includes
to use it.

Every file of the port needs a row in `scripts/mappings_83.csv`:
`map_to_83.py` stops on a source of `base/Makefile` without one, and leaves
out of the DOS payload any other file without one.  After adding files, run
`python3 scripts/checkMappings83.py`: it lists the files without a row, the
rows of removed files, names that are not 8.3, collisions (also of the
object names of the library, which share one folder) and folders over the
DOS path limit.  With `--add` it appends a proposed row for each missing
file; check the names it makes.

### Validated DOS VM transfer procedure

Copying the mapped layout into the DOS VM needs a deliberately reproducible
procedure.  Agents maintaining this port should install `djtar` and its
DJGPP runtime requirements (`GO32.EXE` and `CWSDPMI.EXE`) in `C:\NETDOS`,
and use a mounted ISO image as the normal transfer medium.

Two rules apply to every DOS machine:

- Everything an agent creates stays inside `C:\VITRAL`: the mapped tree,
  logs, probes and scratch tests.  Never leave files or folders elsewhere
  (`C:\`, `C:\NETDOS`, `C:\TURBOC`, `C:\DOSVIEW`), and do not change
  `AUTOEXEC.BAT` or `CONFIG.SYS` without asking the user.  The tools that
  are already installed in those folders are used read only.
- Never copy the whole repository: DOS machines have little disk space.
  Only `etc/` and `turboc/` go, mapped to 8.3 names, and never
  `etc/portMachines` (the credentials of the test nodes).

`scripts/stageDosFull.sh` builds that complete payload in one step: every
git-tracked file of `etc/` and `turboc/` whose mapped path is 8.3 (1826
files, about 7.5 MB compressed), plus the top-level `ETC` scene copies
read by the raytracer's `RUN*.BAT`, and prints a staging folder with
`FILES.LST`, `VITRAL.TGZ` and `VITRAL.ISO`.  The X11, OpenGL and svgalib
parts, the host scripts and build folders are left out.
`scripts/stageDos286.sh` and `scripts/stageDosBgi.sh` package a single
program instead.

1. Produce a temporary DOS staging tree with exactly two top-level
   directories, `ETC` and `TURBOC`.  It must contain only the 8.3-mapped
   source/data files selected by `scripts/mappings_83.csv`, plus the files
   generated by `scripts/map_to_83.py`.  In particular, retain
   `TURBOC/BASE/SRC/MAIN/JAVA/IO/NAMES83.H`: it is generated rather than
   listed as a source file, and `File.cpp` cannot compile for Turbo C++
   without its tables.

   **Never copy a source file directly from the normal checkout into this
   staging tree.**  Mapping changes not only file and directory names, but
   also `#include` spellings (for example, `vsdk/toolkit/...` becomes its
   8.3 `VSDK/...` counterpart).  A long-name source file placed in an
   otherwise 8.3 archive can therefore look valid by pathname yet fail to
   compile in DOS with missing-header errors.  Re-run the mapping process on
   changed sources, or apply the change to their already-normalized staging
   counterpart, before making the archive.
2. Validate the staging tree before packaging: every path component must be
   an 8.3 DOS name, and the build batches (`BASE.BAT`, `BASELINK.BAT`,
   `DOS.BAT`, `DOSLINK.BAT`, and the Rasterizer `COMPILE.BAT` / `RUN*.BAT`)
   must be present.  Validate normalized include directives as well as path
   components.  Do not copy the unmapped X11, OpenGL, or host build subtrees
   merely because they exist in the working checkout.  In particular, the
   `VITRAL.TGZ` put on the ISO must be built from this staging tree only,
   never from the ordinary repository checkout.
3. On the host, archive the two directories and create an ISO containing
   only that archive.  A gzip-compressed TAR is appropriate because `djtar`
   reads it directly:

   ```bash
   tar -C /tmp/vitraltc -czf /tmp/vitral-iso/VITRAL.TGZ ETC TURBOC
   xorriso -as mkisofs -iso-level 1 -V VITRAL83 \
     -o /path/to/VITRAL-83.iso /tmp/vitral-iso
   ```

4. Replace the VM's existing virtual CD medium in place.  The DOS VM uses
   the IDE optical device at port 1, device 0, so this does not require a
   guest reboot:

   ```bash
   VBoxManage storageattach DOS --storagectl IDE --port 1 --device 0 \
     --type dvddrive --medium /path/to/VITRAL-83.iso
   ```

5. In DOS, start from `C:\VITRAL`.  When replacing a complete tree, remove
   the previous extracted copies first, otherwise `djtar` may refuse to
   overwrite files or prompt once per file.  Then extract the mounted CD:

   ```dos
   CD C:\VITRAL
   DELTREE ETC
   DELTREE TURBOC
   C:\NETDOS\DJTAR -x D:\VITRAL.TGZ
   ```

`djtar` recreates the directory hierarchy and performs the filename
conversions needed by DOS.  It automatically reads gzip-compressed TAR
archives; its extraction switch is `-x`, so do not use GNU tar's combined
`xvfz` syntax.  A successful extraction prints the archived entries and
returns to the `C:\VITRAL` prompt.

Avoid mTCP FTP for a complete source-tree copy whenever an ISO can be used.
FTP requires creating every destination directory and transferring every
file separately, so a dropped command, stale manifest, case mismatch, or an
interrupted session can silently leave an incomplete tree.  DOS floppy disks
are also unsuitable for this job: their capacity is tiny, they require many
manual swaps, and they make it easy to lose a file or a directory level.  A
floppy is acceptable only as a small bootstrap medium for tools such as
`djtar`; it is not the source-transfer mechanism.  An ISO avoids both
limitations, preserves one auditable archive, and can be inserted or
replaced as CD media without rebooting the VM.

To send only a few changed sources after a complete transfer, run
`scripts/stageDosFull.sh` again, compare its tree with the previous staging
folder (`cmp` on each path of `FILES.LST`), and put a TGZ with only the
changed paths on a new ISO.  In DOS, delete the old copies first (`djtar`
does not overwrite them), then extract it from `C:\VITRAL` as above.
Never edit the sources inside the DOS machine.

### Driving the DOS VM from the host (agents)

The guest has no usable network for this work, so an agent drives its
console with `scripts/dosVm.sh` (VirtualBox `keyboardputstring` and
`screenshotpng`, OCR with tesseract):

```bash
python3 scripts/checkTurboCpp.py          # Turbo C++ pitfalls, on the host
stage=$(sh scripts/stageDosFull.sh)        # complete 8.3 payload
scripts/dosVm.sh full "$stage"             # empty C:\VITRAL, extract, count files
scripts/dosVm.sh type "cd C:\VITRAL\TURBOC\BASE"
scripts/dosVm.sh type "BASE"
scripts/dosVm.sh wait 60 3600              # prints the last lines of the screen
# after fixing sources on the host:
new=$(sh scripts/stageDosFull.sh)
scripts/dosVm.sh patch "$new" "$stage"     # only the changed files
```

`full` and `patch` replace the files with the procedure above (`patch`
also puts a `DELOLD.BAT` on the ISO that deletes the old copies, because
`djtar` stops at an invisible overwrite prompt when its output is
redirected; `dosVm.sh ctrlc` aborts it). Two DOS limits matter when typing
or generating batch files: COMMAND.COM truncates command lines at 127
characters, and keys are lost when long strings are typed at once
(`dosVm.sh type` sends 12 characters at a time).

A compile batch stops at its first error, and `BASE.BAT` needs about 20
minutes, so after larger changes probe the whole library first:

```bash
python3 scripts/makeProbeBat.py "$new/TURBOC/BASE/BASE.BAT" "$new/TURBOC/BASE/PROBE.BAT"
```

Send `PROBE.BAT` with the next patch and run it from `C:\VITRAL\TURBOC\BASE`.
It compiles every object without stopping and writes only the error lines
to `PROBE.LOG`; `find /c "Error" PROBE.LOG` counts them, and
`find "Error" PROBE.LOG | more` shows them (one header that repeats in
many files appears once per file: filter it with `find /v`). Run the real
`BASE.BAT` and `BASELINK.BAT` once the probe is clean.

After a change to a few base sources, the libraries can be updated without
rerunning `BASE.BAT` and `BASELINK.BAT` (8.3 object names, without `.OBJ`):

```bash
python3 scripts/makeUpdateBat.py "$new/TURBOC/BASE" UPDATE.BAT FILE ENVIPERS
echo TURBOC/BASE/UPDATE.BAT >> "$new/FILES.LST"   # then patch, run UPDATE
```

`UPDATE.BAT` repeats the compile steps of `BASE.BAT` for these objects and
replaces them (`tlib -+`) in the libraries where `BASELINK.BAT` puts them.

Files of the guest (link maps, logs) are read on the host with
`scripts/dosVm.sh get <host dir> C:\VITRAL\TURBOC\TESTSUIT\OFFLEXAM\RAYOFFEX RAY286.MAP TLINK.LOG`
(a scratch floppy image replaces the one in A: for the copy). Two link
limits of the large model matter for the bigger programs; both are found in
the `/s` map of TLINK:

- "Group DGROUP exceeds 64K": the near data (`_DATA` and `_BSS` of every
  module) is a single 64 KB segment. The detailed map lists one line per
  module, with the length at column 12:
  `find "G=DGROUP" RAY286.MAP | sort /R /+12 | more`. Large initialized
  tables must be `far`, and few: the generated `java/io/NAMES83.H` keeps
  all the names in one far array of characters with far offset tables,
  as one far array per name (some 900) makes TCC die with "GP FAULT".
  A GP fault ends TCC with errorlevel 0, so a batch must also check that
  the object file exists (`BASE.BAT` and `UPDATE.BAT` do).
- "Relocation item exceeds 1Meg DOS limit": the whole image (code, data and
  the 32 KB stack of the 286 payload) must fit in 1 MB, even though the 286
  loader places it in extended memory. The segment addresses of the map
  wrap around at 1 MB, so add up the lengths instead of reading the last
  address. All the DOS batches compile with `-vi-` (no inline expansion),
  which takes some 15% off the code of a program (TLINK already merges the
  out of line copies of inline functions); `TC_INLINE_SOURCES` of
  `map_to_83.py` lists the sources that make TCC fail with it. The 286
  raytracer still needs about 1.27 MB (see doc/portability.md).

After the mapped tree has been copied, open a DOS prompt and build in this
order:

```dos
cd C:\VITRAL\TURBOC\BASE
BASE
BASELINK

cd ..\DOS
DOS
DOSLINK

cd ..\TESTSUIT\OFFLEXAM\RAS2DEXA
COMPILE
RUN
RUN1
RUN2
RUN3
```

`BASE.BAT` compiles the core objects and `BASELINK.BAT` splits them into the
partial `BASE*.LIB` libraries.  `DOS.BAT` and `DOSLINK.BAT` respectively
compile and archive the DOS/XMS services as `DOS.LIB`.  `COMPILE.BAT` then
builds `RASTERIZ.EXE`, the non-GUI Rasterizer2D offline example.  `RUN.BAT`
runs the default line test; `RUN1.BAT`, `RUN2.BAT`, and `RUN3.BAT` run the
line, polygon, and smooth-polygon cases and write `OUTPUT1.PPM`,
`OUTPUT2.PPM`, and `OUTPUT3.PPM`.

`RASTERIZ.EXE` takes the options of the program (`RASTERIZ --help`), and
`RUN.BAT` passes them on: `RASTERIZ --mode line --output OUTPUT1.PPM --width
640 --height 480`.  Its scene is authored in a logical
320×240 coordinate system and is scaled independently in each axis to the
requested output image, so a different resolution fills the new canvas rather
than leaving the scene in its upper-left quadrant.  The default remains
640×480.

### Legacy toolchains (GNU make only)

The turboc port targets legacy compilers (gcc 4.1 on Ubuntu 7.04, gcc 2.7.2
on Debian 1.1 and Turbo C++ 3.0 for DOS, see
[Gradual derivation from the cpp port](#gradual-derivation-from-the-cpp-port)). On systems without
CMake, the base library and the offline examples (the testsuite programs
that need no window system) are built with plain Makefiles:

```bash
./scripts/compileWithMake.sh                       # library and examples
./scripts/compileWithMake.sh WITH_POSIX_THREADS=1  # also WITH_JPEG=1, WITH_PNG=1, WITH_FREETYPE=1
./scripts/compileWithMake.sh clean
```

The library goes to `base/build/libvitral_base.a` and each example to the
`build/` folder of its project, so `./run.sh` works from there (without
CMake, `run.sh` rebuilds through `compileWithMake.sh`). The objects go to
`buildmk/` folders; the Makefiles do not track header dependencies, so clean
after changing headers. With gcc 2.x the Makefiles compile with
`-O0 -fhandle-exceptions -frtti -fno-inline` and force
`vsdk/toolkit/common/Gcc2TypeInfo.h` into every file: gcc 2.7.2 only
catches exceptions by a base class with RTTI (which needs `<typeinfo>`),
crashes when inlining, and its optimized exception tables refer to deleted
labels.

Floating point follows IEEE 754 in every build, as in the cpp port: the
CMakeLists add `-fno-fast-math -ffp-contract=off` for gcc and clang (no
reassociation, no finite-math or reciprocal shortcuts, no fused
multiply-add contraction), and `legacy.mk` adds the same flags for gcc 4.6
and later only, as gcc 2.7.2 and 4.1 do not know `-ffp-contract` (they
never enable fast-math by default, and their i386 and Alpha targets have no
fused multiply-add). On Alpha, `legacy.mk` also adds `-mieee`. Turbo C++
3.0 (`-f87`) needs no flag.

When OpenGL is found (`<GL/gl.h>` in `/usr/include`, `/usr/X11R6/include`
or `$GL_DIR/include`), `compileWithMake.sh` also builds the opengl1, xlib, xt
and xaw libraries and the Athena variant of SceneEditorApplication, run with
`./runXawOpenGL1.sh` from its folder; with Motif (`<Xm/Xm.h>`, i.e. LessTif
0.76 on Debian 1.1) the xm library and the Motif variant
(`./runXmOpenGL1.sh`); and with GLUT (`<GL/glut.h>`, i.e. the one of Mesa
3.0) the glut library and the programs of `testsuite/OpenGL1Examples` and
`testsuite/_APITests`. Only `testsuite/VGAExamples` needs CMake.

LessTif 0.76 implements Motif 1.2: `XmWidgetSupport.h` maps the Motif 2
render tables, toggle states and popup values the port uses to their Motif
1.2 counterparts (font lists, Booleans) when `XmVersion < 2000`. On Debian 1.1 OpenGL is Mesa, built
from its sources in `/usr/local/src` (i.e. `/usr/local/src/Mesa-3.0`, found
by `scripts/findLegacyGlDir.sh`) or given as `GL_DIR` (i.e. Mesa 2.2, the
`mesa2` and `mesa-dev` packages of Debian 1.3, unpacked in a folder):

```bash
./scripts/compileWithMake.sh               # Mesa in /usr/local/src/Mesa-*
GL_DIR=$HOME/mesa/usr ./scripts/compileWithMake.sh
cd testsuite/ApplicationCases/SceneEditorApplication && ./runXawOpenGL1.sh
```

The Makefiles do not track headers: after changing the OpenGL
implementation, `./scripts/compileWithMake.sh clean` first.

On IRIX (6.5.30, see the IRIX node of `doc/portability.md`) the same
Makefiles build the port with four compiler and ABI pairs, chosen with the
`CXX` and `IRIX_ABI` variables (environment or `make` arguments): gcc
(`-mabi=n32`, the default, or `-mabi=64`) and MIPSpro `CC` (`-n32` or
`-64`). `legacy.mk` links the libraries of the ABI (`/usr/lib32` or
`/usr/lib64`; `/usr/lib` has the old o32 ones), lists the archives three
times instead of `--start-group` and needs no `ranlib`. For MIPSpro it adds
`-ptused` (templates instantiated in the objects that use them, so plain
`ar` archives work), `-LANG:libc_in_namespace_std=off` (in their default
namespace `std` mode the IRIX 6.5.30 headers fail when `<math.h>` comes
before `<stdio.h>`, or `<stdio.h>` before `<stdarg.h>`) and replaces
`-Wall` by its default warnings, without 1682 (a partially overridden
overload set) and 1552 (a variable set but not used, for the
`(void)variable;` that gcc accepts). `compileWithMake.sh` uses `gmake` when
`make` is not GNU make, and cleans when the compiler or the ABI change
(`buildmk.config`), so give them in the environment when running the
programs too, as `run.sh` rebuilds through it:

```sh
CXX=CC IRIX_ABI=64 sh scripts/compileWithMake.sh
cd testsuite/OfflineExamples/RaytracingOfflineExample
CXX=CC IRIX_ABI=64 sh runAll.sh
```

The scripts of the legacy path (`compileWithMake.sh`,
`runTestsuiteProgram.sh`, the `run*.sh` of the testsuite) use only Bourne
shell syntax: `/bin/sh` of IRIX (and of Solaris) has no `$(...)` nor
`$((...))`.

Mesa 2.2 offers OpenGL 1.1 and GLU 1.1 (Mesa 3.0, OpenGL 1.2 and GLU 1.1):
`OpenGL1Loader` accepts OpenGL 1.1 (the toolkit then avoids its few OpenGL
1.2 enumerants), `OpenGL1GluTessellator.h` implements the GLU 1.2 tessellator over the GLU
1.1 one (without `GLU_TESS_COMBINE`), and the scene editor chooses its
visual with `glXChooseVisual` when GLX 1.3 is missing. Mesa 3.0 restores
texture bindings in `glPopAttrib` without their reference counts, so the
toolkit binds no texture while the texture attributes are saved or
restored.

X11R6.1 (XFree86 3.2) has no usable Unicode: no `Xutf8*` functions, no ISO
10646 fonts, and its `en_US.utf` locale does not decode UTF-8. The GUI texts
are UTF-8, so `XtTextEncoding` selects a UTF-8 locale when the system has
one and ISO 8859-1 otherwise, converting the texts given to X (labels,
titles, text fields, `XlibUtf8Text.h` drawing) to Latin-1. Its Xlib keeps
its own locale (`X_LOCALE`): `legacy.mk` detects it (`_Xsetlocale` in
libX11) and defines `VITRAL_X_LOCALE`. The menus use Helvetica, or the
`fixed` fonts when it is missing (Debian 1.1 installs only the misc fonts).

8-bit indexed displays (PseudoColor, i.e. the CDE console of Tru64 UNIX,
which has one visual and one installed colormap) are supported. The scene
editor shares the default colormap when its GLX visual is the default one:
under CDE, Motif takes the pixels of its widgets from the color server, as
cells of the default colormap, so a private colormap shows its texts with
the colors of other cells. The 2D Xlib drawing of the xt library (icons,
images, gizmos and the CPU renderers of both the xm and xaw variants)
converts colors with `XlibColorPalette`: masks on TrueColor visuals, and on
indexed ones the cells of a `ColorCube` (base, `render/dithering`; 5 x 9 x 5
levels, the dither palette of Mesa, so the cells are shared with the OpenGL
rendering) allocated read-only on demand, with ordered dithering for images
and the nearest color of the colormap when it is full.

Without `WITH_POSIX_THREADS=1` the Makefiles define `VITRAL_WITHOUT_PTHREADS`
for the library and the examples: `java/lang/PosixThreads.h` then replaces
pthreads with a single threaded subset (no-op mutexes and conditions, and a
`pthread_create` that fails), for systems without a usable pthreads library
such as Debian 1.1.

To keep the code compatible with those compilers, the port follows these
rules:

- No C++ standard library containers, algorithms, strings, streams or
  exceptions: the Java-like classes of `base/src/main/java` replace them
  (`String`, `StringBuilder`, `ArrayList` with `sort(Comparator)`,
  `TreeMap`, `TreeSet`, `ArrayDeque`, `HashMap`, `LinkedHashMap`,
  `LinkedHashSet`, `Optional`, `Arrays<T>`, `Collections<T>`,
  `Files::readString`, and the `Throwable` / `Exception` /
  `RuntimeException` / `IllegalArgumentException`... hierarchy).
- C library headers in their C form (`<stdio.h>`, not `<cstdio>`).
- Conventional casts and runtime type descriptions supplied by
  `java/lang/Class`.
- The language subset of Turbo C++ 3.0, through the macros of
  `vsdk/toolkit/common/VSDK.h` (included directly by every file that uses
  them):
  - No `bool`, `true` and `false`: `BOOLEAN` (an `int`), `TRUE` and
    `FALSE`. A `BOOLEAN` does not overload an `int` (i.e.
    `StringBuilder::appendBoolean`). Building with
    `EXTRA_CXXFLAGS=-DVSDK_CHECK_BOOLEAN` (gcc) makes `BOOLEAN` a class that
    only takes `bool` values, so the compiler reports any other value stored
    in one (an `int` keeps i.e. `flags & MASK` where a `bool` kept 1).
  - No initializers for the static members in a class: integral constants
    are enumerators (`enum { MAX_STEPS = 16 };`, in a 16 bit `int` on
    Turbo C++), other constants are defined in a `.cpp`.
  - No `mutable` (const methods cast `this`), no declarations in
    conditions (`if ( T* x = ... )`), and a variable declared in a `for`
    lives until the end of the enclosing block, so it is not declared
    again there (declare it before the first loop).
  - A virtual function keeps the return type of the one it overrides (no
    covariant returns): see `java/lang/Appendable.h`.
  - `long long` is a 32 bit `long` on Turbo C++: its literals are written
    `VSDK_LL(...)` / `VSDK_ULL(...)`, and overloads for both `long` and
    `long long` only declare the `long long` one with `VSDK_HAS_LONG_LONG`.
  - `explicit` and `__attribute__` are macros without effect on Turbo C++,
    and `snprintf` / `vsnprintf` are supplied there (without size checks).
  - Identifiers, including macros and include guards, are distinct within
    their first 32 characters.
  - `NAN`, `copysign`, `strcasecmp`, `gettimeofday`, `nanosleep` and
    `<unistd.h>` only behind `#ifdef __TURBOC__` alternatives
    (`Cpp98Support::nan`, `String::equalsIgnoreCase`, `ftime`, `delay`).
- No member templates, no `template <>` specializations, no `typename`
  and no static data members in class templates.
- `#include "java/lang/PosixThreads.h"` instead of `<pthread.h>`.
- No member functions of class templates that store the result of
  `new T[]` and then test it (gcc 2.7.2 crashes on them with
  `-fhandle-exceptions`): allocate through a function template, as
  `ArrayList::init` does. No `return new ...` inside a `try` block either;
  the Makefiles also compile with `-fno-inline` on gcc 2.x, as its inlining
  of functions with exception cleanups crashes. No conditional operator
  with `String` (or other class) temporaries as operands inside a larger
  expression, i.e. `f((c ? a.toString() : String("x")).c_str())` or
  `throw E(c ? String("x") : text)`: use `if` / `else` and a local. In
  long functions with exceptions, bind `list.get(i)` (a reference, valid
  until the list grows) to a `const String &` instead of copying it, to
  keep the temporaries few.
- Constructors, assignment and destructor of the container templates
  defined in the class body (calling out of class members): gcc 2.7.2 does
  not instantiate out of class members that are only used by the copy
  constructors and assignments it synthesizes.
- Template arguments spelled out in base classes, not through a typedef
  (gcc 2.7.2 takes `Comparator<IndexList>` as a type other than
  `Comparator<ArrayList<int> >`).
- Complete element types for the containers: gcc 2.7.2 instantiates every
  member of a class template where the class is named, even through a
  pointer, so a forward declaration of the element type is not enough, and
  a type cannot hold containers of itself (hold pointers instead).
- No identifier `PI` without an `#undef PI` first (libc 5 defines it as a
  macro in `<math.h>`), no `getaddrinfo` nor `getnameinfo` (use
  `gethostbyname` and `gethostbyaddr`), no
  `uint16_t` and similar `<stdint.h>` types, no C99 `INFINITY` / `NAN`
  (use `HUGE_VAL`).
- `NULL` may be `((void *)0)`: cast it when its type matters, as in
  `cond ? new A() : (A *)NULL` or as a template argument.
- X11R6 headers do not include their prerequisites: `<X11/Intrinsic.h>`
  before `<X11/StringDefs.h>`, `<X11/Shell.h>` and the Xaw / Xmu headers,
  `<X11/Xlib.h>` before `<X11/Xutil.h>`.
- Classes nested in nested classes named from their full path
  (`XtDialogHost::Form::Button`), and no `T x(U(), ...)` declarations
  (gcc 2.7.2 reads them as function declarations: name the `U` first).

### Build Options

The following CMake options are available:

```bash
cmake -DWITH_JPEG=ON -DWITH_PNG=ON -DVITRAL_BUILD_TESTS=ON ..
```

- `WITH_JPEG` (ON/OFF): Enable JPEG image format support
- `WITH_PNG` (ON/OFF): Enable PNG image format support
- `VITRAL_BUILD_TESTS` (ON/OFF): Build test suites

## Requirements

A C++ compiler of 1992 or later and either CMake 2.4.6 or GNU make. Optional
libraries: libpng, libjpeg, FreeType, OpenGL with GLU and GLUT, Xt with Motif or
Athena. On a current Debian or Ubuntu they are the packages of
[doc/install.md](../doc/install.md#c). Reading an image of a format that was left
out prints which option to recompile with.

### Xt GUI with Motif or Athena (Linux only)

The `xt` module (`vitral_xt`) is the Xt layer of the toolkit, the C++
counterpart of the Java `awt` module: the options of the window system and the
text labels (`XtSystem`), Xlib image renderers (`render/xlib`), the interfaces
of the widget sets over the Xt Intrinsics (`XtWidgetSet`, `XtPanelWidgets`,
`XtGuiRenderer`) and the Xt generic editor. It depends only on libXt and on the
`xlib` module (`vitral_xlib`), whose `XlibSystem` converts the X events of the
keyboard and the mouse to vitral ones: it needs only libX11, and the programs
with their own window use it too, as the ones with Motif or Athena.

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

## Turbo C++ 3.0 / DOS maintenance notes

The `turboc/` port is built on MS-DOS with Borland Turbo C++ 3.0. It is a
working legacy target. Keep these rules in mind when changing sources that
reach it:

- Transform every changed source and header with `turboc/scripts/map_to_83.py`
  before copying it to DOS. The guest uses mapped 8.3 paths, rewritten includes,
  and shortened class identifiers.
- Transferred sources and batch files must use **CRLF**. Verify the generated
  text and the mounted floppy image before executing a batch file.
- Do not use class temporaries in conditional (`?:`) expressions. TCC cannot
  reliably destroy them; use default construction followed by `if` assignment.
  This affects `String`, `ColorRgb`, `Vector3Dd`, and similar value types.
- Avoid `new T[count]()` and `for (int i = ...)`. Allocate normally, initialize
  elements explicitly, and declare loop indices before the loop.
- Do not name variables or parameters `near`, `far`, `huge`, `pascal`,
  `cdecl`, `interrupt` or `asm`: they are Turbo C++ keywords.
- A variable declared in a `for` header belongs to the enclosing block
  (pre-ISO scoping): two `for (int i ...)` loops in one block, or one and
  a plain `int i`, are a "Multiple declaration". No declarations inside
  `if`/`while` conditions either.
- Do not define a nested class outside its enclosing class
  (`class Outer::Inner { ... };`): make it a top-level class and name it
  inside `Outer` with a `typedef`. Legacy compilers (TCC, gcc 2.7.2) do not
  let a nested class read the private members of its enclosing class: give
  it what it needs through public members or constructor parameters.
- Vitral does not use `friend` declarations (in any port).
- No `static` function templates, and no template functions whose
  parameter must be deduced through another template (`List<T*>&`): use
  overloads, generated with a macro when there are several types.
- Overloads that take a derived pointer and `const void*` are ambiguous in
  TCC (it ranks both conversions equally); use an ellipsis fallback.
- In the definition of a static array member, qualify the constants of its
  bound (`Class::SIZE`, not `SIZE`).
- No loops in an `inline` constructor defined outside its class
  (`inline A::A(...) { for (...) ... }` in a header): TCC reports
  "Expression syntax". Define such a constructor in the `.cpp`
  (constructors with loops written inside the class body compile).
- No function template deduction from a pointer argument through
  `const T &`: add a non-template overload (i.e. `hashMapKey(const void*)`).
- Run `turboc/scripts/checkTurboCpp.py` before a transfer: it finds most
  of these constructs on the host.
- TCC rejects `delete` on const-qualified pointers. Keep a non-const local
  pointer when an owned `const T*` must be released.
- Its nested-class access rules are stricter: qualify calls to outer static
  members.
- With `VITRAL_WITHOUT_PTHREADS`, provide a synchronous path for code that
  otherwise creates `Future`, `FutureTask`, or `ExecutorService` objects.
- TCC response files need one option per line. Batch builds should print a
  compact `Compiling <source>` line, redirect successful output to a log, and
  print the log only after an error.
- DOS release batches use `-O1 -d -v- -vi-`: optimize for size, merge
  duplicate strings, explicitly omit debug records, and do not expand inline
  functions (`-vi-` after `-v-`, which enables expansion again; without it
  the code is some 15% larger, and a TLINK image must fit in 1 MB). Debug the
  corresponding source on a modern platform instead.
- The generated `BASE.BAT` compiles the objects and `BASELINK.BAT` archives
  them into `BUILD\BASE.LIB`. Run the latter separately when investigating a
  Turbo Librarian failure; it does not need to recompile the base library.

When a DOS error repeats, inspect the actual guest copy of the source before
changing the host version again.

### DOS runtime memory direction

For future DOS applications, prefer **XMS** as the backing store for code
overlays and large, pageable assets.  Keep a deliberately small conventional
memory core: application state needed at all times, the event loop, and the
active overlay buffer.  Turbo C++'s overlay manager can swap inactive code
segments through XMS; it does not make XMS directly executable.  Load file
I/O or rendering functionality only for the operation that needs it, and page
large images, meshes, and other assets rather than retaining them in the
conventional-memory model.

Splitting the base into thematic static libraries is still useful for build
and linker memory pressure, but static libraries are selected at link time.
It does not by itself make a DOS executable dynamically unloadable; that
requires overlay-aware module boundaries or an explicit runtime loader.

## Legacy C++98 Build (turboc port)

This is a legacy C++ port of the `cpp/` tree, aimed to build with old
older toolchains. The `base`, `opengl1`, `glut`,
`xlib`, `xt`, `xaw` and `xm` libraries are known to build on Ubuntu 7.04 (i686) with
CMake 2.4.6, g++ 4.1.2, Mesa 6.5.2, freeglut 2.4.0, libXt 1.0.5, libXaw7
1.0.3 and Motif 2.2.3:

```bash
scripts/compile.sh     # builds base, opengl1, glut, xlib, xt, xaw and xm, in that order,
                       # and the testsuite projects of the port (OpenGL1Examples,
                       # _APITests, SceneEditorApplication), ready for ./run.sh
scripts/clean.sh       # removes every <module>/buildtc and <module>/build
```

`compile.sh` forwards its arguments to each `cmake` call (e.g.
`scripts/compile.sh -DWITH_JPEG=ON`). Intermediate files are written to
`<module>/buildtc` and the libraries to `<module>/build/libvitral_*.so`;
the other modules link against `base/build/libvitral_base.so`, `xt` against
`xlib/build/libvitral_xlib.so` too, and `xaw` (Athena) and `xm` (Motif)
against `xt/build/libvitral_xt.so` (an application links one of them). FreeType support is disabled by default
(`-DWITH_FREETYPE=ON` to enable it).

The unit tests of `base` are not part of the CMake build, nor of the
Makefiles of `compileWithMake.sh`. `scripts/runTests.sh` builds the base
library and the test programs with `base/src/test/Makefile` and runs them in
parallel (`--slow` also runs the slow cases, `--remove` builds, runs and
removes each program in turn for small disks, and test names select some).
Each `XTest.cpp` is a program that uses `vsdk/toolkit/VitralTest.h`, and the
folders mirror the ones of `base/src/main`.

`opengl1` only uses what OpenGL 1.2 supports directly: OpenGL 1.0/1.1
functions (immediate mode, vertex arrays, texture objects), OpenGL 1.2
enumerants (`GL_CLAMP_TO_EDGE`, `GL_BGRA`, `GL_SEPARATE_SPECULAR_COLOR`,
`GL_RESCALE_NORMAL`) and GLU 1.2 (`gluBuild2DMipmaps`, tessellator). No
extensions, no function loader, no 3D textures and no compressed textures:
DXT images are decoded in the CPU and uploaded as 2D RGBA textures. Solid
textures stay in `base`, evaluated in the CPU by the software renderers.

### Implementation notes

The port keeps source code in a conservative language subset. Collections,
callbacks, exceptions and runtime type information use the Java-like layer in
`base/src/main/java`; platform services use C and POSIX facilities.

#### Numerical analysis: cubature rules and low-discrepancy sequences

`vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules` and
`vsdk/toolkit/mathCore/numericalAnalysis/lowDiscrepancySequences` give the same
doubles as the cpp port on IEEE double hosts with SSE math (the unit tests
check the cpp characterization hashes, also with `g++ -m32 -msse2
-mfpmath=sse`). Accepted deviations from the cpp port:

- `Niederreiter63` is not ported: Turbo C++ 3.0 has no 64-bit integer.
  `NiederreiterCore.txx` is the 31-bit case only, a `template <class
  IndexType>` without the non-type template parameters of the cpp class
  (the direction numbers, number of bits and skip are constructor
  arguments), and its lowest set bit is found by halving instead of a
  64-bit de Bruijn multiplication. The tests of `Niederreiter63` are not
  ported either.
- 32-bit types: the 32-bit `unsigned` of the cpp port is `unsigned long`
  and the `int` values that pass 16 bits are `long`. Where the cpp code
  relies on wrap-around modulo 2^32, the result is masked with
  `0xFFFFFFFFUL`, so LP64 hosts (64-bit `long`) give the same values.
  `Halton` and `ScrambledHalton` keep the `unsigned long long` digit
  products of the cpp port as doubles, exact below 2^53.
- `enum class` types (`CubatureDegree`, `CubatureFamily`, `FaureVariant`,
  `SobolDirectionNumbers`) are classes wrapping a plain enum, as
  `DepthBufferMode`; integral `constexpr` constants are anonymous enums,
  and the `constexpr double` constants of the rule tables are macros of the
  `.cpp` files, so the tables stay statically initialized.
- The test hash `CharacterizationHash` (FNV-1a 64) is kept in two 32-bit
  words and compared with the high and low halves of the cpp constants. Its
  initial value is the cpp one, 1469598103934665603, which lacks the last
  digit of the FNV offset basis 14695981039346656037.
- With x87 math (`-mfpmath=387`, and Turbo C++ on DOS) excess precision
  changes some `Halton`, `ScrambledHalton` and `Faure` doubles: the
  characterization hashes of those tests do not hold there.

#### Numerical analysis: pseudo-random numbers and stratified sampling

`vsdk/toolkit/mathCore/numericalAnalysis/pseudoRandomNumberGeneration` (`Rand48`,
`SplitMix64Sequence`) and `vsdk/toolkit/mathCore/numericalAnalysis/monteCarlo`
(`StratifiedSampling2D`) give the same bits as the cpp port, and `Rand48`
the same as the GNU C library, without any 64-bit integer:

- `Rand48` multiplies the three 16-bit words of its state by the three of
  the multiplier on 32-bit columns with carries, instead of the cpp
  `unsigned long long` step.
- `SplitMix64Sequence` keeps its 64-bit index in two 32-bit words and does
  the products of the mixer on 16-bit pieces. The cpp `unsigned` sequence
  number is `unsigned long`.
- The loop counts of the tests that pass 32767 are `long`.

#### Command line options

`vsdk/toolkit/common/commandLineOptions` is the cpp port's framework (see
`doc/commandLineOptions.md`): the same classes, option kinds, diagnostics and
exit statuses, and the same help, Markdown reference and configuration texts.
The unit tests (`CommandLineParserTest`, `CommandLineHelpFormatterTest`) are
the cpp ones and compare the texts byte for byte with the goldens of
`etc/commandLineOptions`. The window system options of the X11 programs are
`gui/WindowGeometry`, `gui/WindowGeometryOption` and
`gui/WindowSystemOptions` (`WindowGeometryTest`, `WindowSystemOptionsTest`);
`GlutSystem::initialize`/`createWindow` and
`XtSystem::passWindowSystemOptions` take them, as in the cpp port. The DOS
programs (BGI, VGA) run full screen and take `--video-mode NAME` instead.
Accepted deviations from the cpp port:

- `bool` is `BOOLEAN`, integral `static const` members are anonymous enums,
  and there are no namespaces, `nullptr`, C++ casts or ternaries over
  `String` temporaries.
- There is no `String::format`: the messages with counts are concatenated
  (`String::valueOf`), with the same text.
- `CommandLineStandardOptions.h` has the include guard
  `__COMMAND_LINE_STANDARD_OPTS__` (31 characters at most).
- `IntegerOption` holds an `int`, 16 bits under Turbo C++ 3.0: values that
  need more bits are `LongOption`s. The parser test that gives 2000000000 to
  an `IntegerOption` holds only where `int` has 32 bits.

#### Galerkin radiosity

`vsdk/toolkit/render/globalIllumination/galerkin` is the cpp port's
hierarchical Galerkin radiosity core (`GalerkinSolver` and its gathering,
shooting, clustering, form factor, linking, refinement and shaft culling
classes, with the `GalerkinIndirectIlluminationProvider` of the renderers),
the same classes and tables, and the discontinuity meshing solver
(`discontinuityMeshing/`, see below). Accepted deviations from the cpp port:

- Serial only: there are no threads under DOS, so the parallel Jacobi
  iteration (`PARALLEL_JACOBI`, `GalerkinState::numberOfThreads`) and the
  classes and functions only its workers use are left out
  (`RefinementRecord`, `RefinementEvent`, `RefinementTask`,
  `RefinementScheduler`, `RefinementGroup`, `ClusterTransportPlan`,
  `HierarchicalRefinementStrategy::refineInteractionsInParallel` and its
  worker and commit functions, `refineOrForkSubInteraction`,
  `Interaction::uncountedDuplicate` and the deferred "nodes too close"
  warnings of `FormFactorWorkspace`). `RefinementWorkspace` keeps the
  visibility, form factor and scratch visibility workspaces only. The
  `ReentrantLock`s of the tables stay (single threaded here), and so does the
  cache line padding of `GalerkinSolver`.
- Under `__TURBOC__` the chunks of `GalerkinElementTable`, `GalerkinLinkTable`
  and `GalerkinLinkListTable` are smaller, so that each column stays below
  the 64 KB of one allocation of the large model and every row index fits a
  16-bit `int`; Turbo C++ 3.0 has no placement new, so there the color
  columns are only cast.
- Identifiers longer than 31 characters have short names (e.g.
  `getNumOBasisFnctnORecv`, `hierRefStoreInter`, `getNumOClustTClustInters`),
  and so do some include guards (`__SCRATCH_VISIBILITY_WSPACE__`).
  `GalerkinIndirectIlluminationProvider` keeps its name in the sources and is
  renamed at 8.3 mapping time (`scripts/class_renames_32.csv`).
- `enum class` types (`GalerkinGeometryNodeKind`) are classes wrapping a plain
  enum (the other enumerations are plain enums, as in the cpp port); `double`
  and `BOOLEAN` class constants are defined in the `.cpp` files, while
  integral and enumeration ones keep their in-class initializers, as in the
  cpp port; there is no `String::format` (messages are concatenated).
- Otherwise only what C++98 forces differs: loop variables declared before
  the loop, arrays filled by loops instead of value initialization,
  `ArrayListStorage<T>::data` with its template argument, C casts (and casts
  of `NULL` in conditional expressions), `typedef`s for the cpp port's
  `extern template` lines, and no inline constructor with a loop
  (`GalerkinRayExclusions::clearExcludedFaces`).
- `PlanarFace` (`environment/geometry/element`), which the face table holds,
  is the cpp port's, including its `RayHit` class with getters and setters;
  its `Side` and `BuildStatus` scoped enums are classes wrapping a plain enum
  (`Side::Value`).

`render/globalIllumination/galerkin/discontinuityMeshing` is the cpp port's
discontinuity meshing solver (`ParallelJacobiSolver` and its clustering,
discontinuities, geometry, hierarchy, linking, reconstruction, solver and
transport classes), the same classes, phases and order of work, so its
segments, elements and images are the cpp port's at any number of cpp
threads. It brings in the Weiler-Atherton clipper
(`geometricProcessing/genericPolygonClipper`) and the polygon triangulators
(`geometricProcessing/polygonTriangulation`). Accepted deviations from the
cpp port:

- Serial only: `WorkerPool` keeps its `Task` interface but has no threads,
  locks nor conditions; `run` calls the task of each worker in turn, in the
  calling thread, and `DiscontinuityMeshingConfiguration::resolveNumberOfThreads`
  is always 1 (the configured number of threads is kept, unused). The shared
  atomic counters of `ParallelJacobiSolver` (`nextMesh`, `nextClusterLink`,
  `nextLocalNode`) are plain `long long` fields, and `takeBlock` stands for
  their `getAndAdd`. Every item writes only its own results in the cpp port,
  so the serial order gives the same values.
- `MemoryGuard` keeps the size that tripped it and the time of the next read
  in plain fields (no atomics). It reads `/proc/self/statm` and
  `sysconf(_SC_PHYS_PAGES)` where they exist (the 32-bit Linux build, where
  the 6 GiB default of the RenderPark scripts is a 64-bit `long long`); under
  DOS (`__TURBOC__`) both sizes are 0, so the default limit is 0 and the guard
  never trips, as in the minimal kernel of the cpp port.
- C++98: `ParallelJacobiSolver::Phase` and `LinkDecision` are classes wrapping
  a plain enum (`Phase::Value`); the `double` class constants are defined in
  the `.cpp` files; the file-local functions of `ClusterTransport.cpp` and
  `ClusterRefinement.cpp` (and the static sample tables of
  `ClusterTransport::samplePoint`, now `SAMPLE_U` and `SAMPLE_V`) are private
  static members; conditional expressions over `ColorRgb` temporaries or of
  mixed `BOOLEAN`/`bool` type are `if` statements; loop variables are declared
  once per block.
- 31 character names: the include guards of `ClusterEndpoint`,
  `ClusterHierarchy`, `ClusterRefinement`, `ClusterRelinkResult`,
  `ClusterTransport`, `OccluderIndex` and `DiscontinuityMeshingConfiguration`
  start with `__DISCONT_` (`__DISCONT_CLUSTER_RELINK_RES__`,
  `__DISCONT_MESHING_CONFIG__`), and `DiscontinuityMeshingConfiguration` is
  renamed at 8.3 mapping time (`scripts/class_renames_32.csv`). That table
  also renames RenderPark's `DiscontinuityMeshingRadianceMethod`, whose
  Turbo C++ port maps its sources with this table.
- 8.3 names: `discontinuityMeshing` is the folder `DM` and its subfolders
  have four letters (`CLUS`, `DISC`, `GEOM`, `HIER`, `LINK`, `RECO`, `SOLV`,
  `TRAN`), to stay within the 63 characters of a DOS path.
- Not tuned for DOS memory: the element trees, links and segments live in
  `ArrayList`s and plain `new`, without the 64 KB chunks of the Galerkin
  tables, so under DOS only very small scenes would fit (the cpp port, too,
  allows the method only for small scenes). It has been built and run only on
  the host (gcc `-std=c++98`, 32-bit Linux build of RenderPark), never with
  Turbo C++ under DOS.

#### Generic ray queries and path sampling

`environment/scene/PreparedScene`, `SceneRayQuery` and `PreparedSimpleScene`,
the face table `environment/geometry/element/PlanarFaceTable`, the CSG code
`environment/scene/csg/CsgMembershipCode` and `render/sampling` are the cpp
port's (see `doc/agents/genericRaytracerPlan.md`), with the same order of
tests, tolerances and results. Accepted deviations from the cpp port:

- The queries of the cpp port are member templates on the class of the exact
  test. Here they take abstract classes: `PrimitiveRayTest` (a virtual call per
  primitive) and `PrimitiveRangeRayTest` (one per range of primitives, a class
  that the cpp port does not have). So `BinnedSahSpatialIndex::queryWith` is
  `query`, there is no `BinnedSahSpatialIndex.txx`, and `SceneRayQuery` has a
  `.cpp`. The filter of `PlanarFaceTable::rangeHit` is the abstract class
  `PlanarFaceFilter`, asked only for the faces that are hit.
- `BinnedSahTraversal` and `QuadricRayExpansion`, classes of static member
  templates in the cpp port, are themselves the templates
  (`BinnedSahTraversal<Visitor>::traverseNodes`).
- The kind of the faces of a run (`PlanarFaceTable`) and the type of the bodies
  of a run (`PreparedSimpleScene.cpp`) are `int` parameters instead of template
  arguments.
- `CsgMembershipCode` takes expressions up to 64 levels deep, or 32 on Turbo
  C++, whose `long long` has 32 bits; the deeper ones visit the tree, as in the
  cpp port.
- `PathVertex::accmlRssnRlttFctrs` is the cpp
  `accumulatedRussianRouletteFactors` (33 characters).
- The detail masks of `SimpleRaytracer::RenderPass` are filled by `execute`, not
  by its constructor: in C++98 a nested class cannot call the private functions
  of the class that holds it.

### Xt layer (`xt`, `xaw`, `xm`)

The `String` and `Object` types of Xt collide with the vitral classes: they
are renamed `XtString` and
  `XtObject` (as `Widget` already was `XtIntrinsicWidget`) with `#define`s
  around every include of Xt, Athena and Motif headers (see
  `XtIntrinsics.h`). The modules are compiled with `XTSTRINGDEFINES` and
  `XMSTRINGDEFINES`, so the resource names (`XtNwidth`, `XmNlabelString`,
  ...) are string literals instead of casts to `String`.
- CMake 2.4 `FindX11` does not look for libXt, libXaw and libXmu: they are
  found with `find_library`. The libraries still link with
  `-Wl,--no-undefined`.

### OpenGL 1.2 / GLUT examples (`testsuite/OpenGL1Examples`)

The `OpenGL4Examples` of the `cpp/` tree (GLFW and OpenGL 4.1), migrated to
GLUT and the OpenGL 1.2 fixed function pipeline of `opengl1`:

```bash
testsuite/OpenGL1Examples/CameraExample/run.sh
testsuite/OpenGL1Examples/DoomExample/run.sh [--map NAME] [FILE.wad]
testsuite/OpenGL1Examples/ImageExample/run.sh
testsuite/OpenGL1Examples/MD2Example/run.sh             # etc/md2/samourai.md2 by default
testsuite/OpenGL1Examples/MeshExample/run.sh            # etc/geometry/cow.obj by default
testsuite/OpenGL1Examples/PolygonClippingExample/run.sh [--offline] [--fixture FIXTURE]
```

Each `run.sh` builds the examples (in `testsuite/OpenGL1Examples/buildtc`,
building the libraries first if missing, see `scripts/runTestsuiteProgram.sh`)
and runs one of them from its folder. The resources are read from `etc/` of
the VITRAL repository (`../../../../etc` from each example).

The command lines follow `doc/commandLineOptions.md`, with the option names
of the cpp versions (`vsdk/toolkit/common/commandLineOptions`): `--help`
lists the options (each example's `README.md` shows its help), and errors
exit with code 2. Every window takes the window system options
(`WindowSystemOptions`, applied by `GlutSystem::initialize` and
`GlutSystem::createWindow`): `-display NAME`, `-geometry WxH+X+Y`,
`-title TEXT` and `-iconic`.

Changes from the OpenGL 4 versions:
- GLFW -> GLUT: callbacks for display, reshape, keys (pressed and released,
  with `glutKeyboardUpFunc`), mouse and motion; the buttons down during a
  drag and the wheel (buttons 3 and 4) are tracked by `GlutSystem`. Classic
  GLUT never returns from `glutMainLoop`, so the examples release their
  resources and call `exit` when closed (ESC).
- Repaints are event driven (`glutPostRedisplay`). The animation and
  tangible interface threads of `MeshExample` only raise a flag, polled by a
  GLUT timer, since GLUT is not thread safe.
- GLSL programs, vertex array objects and buffer objects -> fixed function
  state (`OpenGL1RendererConfigurationStateSelector`) and client side vertex
  arrays (`MeshExample` renderer, polygon renderers of
  `PolygonClippingExample`).
- Labels (input gizmo boxes) are rasterized by
  `GlutSystem::calculateLabelImage` with the X11 core fonts
  (`GlutLabelImageProvider`).
- `PolygonClippingExample --offline` draws once in the back buffer of a
  normal window (GLUT has no hidden windows) and writes the `--output` file
  (`output.png` by default).
- Windows are limited to the size of the screen (i.e. 800x600 displays),
  unless `-geometry` gives their size.

`MD2Example` is the OpenGL 1 port of the Java `Jogl4Examples/MD2Example`: a
reusable `Md2AssetViewer` (a `GuiViewerController`, without a window) and a
thin GLUT host, `Md2MeshExample`, with the options of
`doc/agents/modularVisualizerPluginsPlan.md`:

```bash
testsuite/OpenGL1Examples/MD2Example/run.sh [--events FILE] [--commands FILE] \
    [--select NAME TYPE] [MODEL.md2]
```

- `--events FILE` reads the model through a `MonitoredPersistenceElement`
  and writes its events as NDJSON (`doc/persistenceEventFormat.md`), through
  a `RingBufferPersistenceEventSink` emptied into the file when it fills up.
- `--commands FILE` polls the file for `GuiViewerCommand` lines
  (`GuiViewerCommandFilePoller`) at each frame; `--select` applies one at
  start. There is no `--connect`: the base library of this port has no
  socket transport.
- The selected triangle or OpenGL command is drawn in red before and after
  the model, which is drawn with an opacity of 0.8 (`glBlendColor` of the
  imaging subset; opaque on Windows), with a HUD strip and vertex labels.

### Scene editor (`testsuite/ApplicationCases/SceneEditorApplication`)

Unlike the cpp port, only its Xt + OpenGL 1.2 variants exist: `xm_opengl1`
(Motif, default) and `xaw_opengl1` (Athena); no OpenGL 4.1 nor GTK.

```bash
testsuite/ApplicationCases/SceneEditorApplication/runXmOpenGL1.sh
testsuite/ApplicationCases/SceneEditorApplication/runXawOpenGL1.sh
testsuite/ApplicationCases/SceneEditorApplication/compileAllVariants.sh
```

Its options are the ones of the Xt variants of the cpp port
(`SceneEditorOptions`: `--gui-language`, `--gui-locale`,
`--tangible-server`, `--automation-service`, `--automation-port`, plus the
window system options and `-fn`, handed to Xt). The launchers always start
the MCP automation service. See its `README.md` for build and usage details.

### OpenGL 1.2 API tests (`testsuite/_APITests`)

```bash
testsuite/_APITests/_OpenGL1HelloWorld/run.sh              # GLUT window
testsuite/_APITests/_OpenGL1PbufferExample/run.sh          # OSMesa, writes output.ppm
testsuite/_APITests/_OpenGL1PbufferExample/run.sh --glut   # GLUT window + glReadPixels
```

`_OpenGL1HelloWorld` draws a line with the constant state of
`OpenGL1RendererConfigurationStateSelector` (the counterpart of the constant
GLSL program). `_OpenGL1PbufferExample` renders offscreen: GLUT has no
hidden windows nor pbuffers, so two ways were compared on Ubuntu 7.04 (Mesa
6.5.2), both giving the same image:
- Mesa offscreen rendering (OSMesa, the default when `GL/osmesa.h` and
  `libOSMesa` are found): Mesa renders into a buffer of the program. No X11
  display nor window is needed and every pixel is defined. `libOSMesa` is a
  whole OpenGL implementation, so this variant links it instead of `libGL`
  (only with `vitral_base`, not with `opengl1`/`glut`).
- Color buffer of a GLUT window (`--glut`): the image is drawn in the back
  buffer of a normal window and read with `glReadPixels`. It needs a display
  and shows a window; with hardware OpenGL, the pixels of covered or
  offscreen parts of the window are undefined (pixel ownership test).

A GLX pbuffer (GLX 1.3) also works there, but is slower and still needs a
display.

## Porting Notes

### Differences from Java Implementation

1. **Image I/O**: Uses native `libpng` and `libjpeg` instead of Java AWT or JNI bindings
2. **Memory management**: Explicit `new`/`delete` (no garbage collection)
3. **Build system**: GNU make (and CMake on modern hosts) instead of Gradle
4. **Collections**: Java-like collections are used throughout the port

### Design Principles

- **Minimal dependencies**: Core (`base/`) avoids external libraries where possible
- **Gradual feature enablement**: Optional features (JPEG, PNG) compile conditionally
- **Platform compatibility**: One code base for Ubuntu 7.04, Debian 1.1 and DOS, in a C++ subset common to g++ 4.1.2, gcc 2.7.2.1 and Turbo C++ 3.0, with platform-specific handling confined to a few `#ifdef`s
- **Educational value**: Code is structured for clarity and learning

## Related Documentation

- [Main README](../README.md)
- [Portability and test environment](../doc/portability.md)
- [Known bugs and technical debt](../doc/knownBugs.md)
- [C++ port](../cpp/README.md)

## Contributing

When porting features from Java or adding new capabilities:

1. Maintain architectural consistency with `java/base`
2. Follow the coding conventions established in existing C++ files
3. Use `new`/`delete` explicitly (no smart pointers per project style)
4. Preserve academic references and documentation comments
5. Test with both optional dependencies enabled and disabled

CRT Display Emulation for an XTerm-Compatible Terminal
Project idea
Build a modified, xterm-compatible terminal whose display is rendered through a GPU-based CRT model. The first target is a historically informed Tektronix 4014 graphics window. The same rendering module should also support raster text displays inspired by terminals such as the DEC VT220.

The goal is not merely to apply scanline and curvature effects to a finished screenshot. The renderer should receive display events or primitives, preserve their timing and order where relevant, simulate beam shape and phosphor response, and compose the result for a modern high-resolution display. Vulkan is the intended rendering API, while terminal protocol and behavior should remain compatible with xterm wherever practical.

This repository is a research and evaluation plan. It does not yet contain an implementation.
Keep these display models distinct
1. Tektronix 4014 storage display: vector writing onto a direct-view storage tube. The image persists through charge storage; it is not simply redrawn every video frame. View, hold, and erase behavior matter.
2. Vector arcade CRT: an X-Y beam repeatedly traces vectors. The visible image depends on redraw timing and phosphor decay. This is the closest match to MAME's vector CRT renderer.
3. Raster text CRT, such as a VT220: a raster scans the screen and a character generator produces glyph dots for each scan line. The display has refresh timing and phosphor persistence; it does not use the 4014's storage-target mechanism.
4. Consumer television, such as an NES connected to a PAL/NTSC TV: the console's raster video signal passes through analog encoding, transmission, decoding, and a television tube. This is a useful neighboring project, but it is not a vector-display model.
The implementation should share reusable beam, phosphor, optics, and composition components where appropriate, while keeping different timing and storage models explicit.
Projects to clone and evaluate
Clone these projects into separate directories. Do not modify their tracked source trees during initial evaluation; use separate worktrees or forks for experiments.
1. MAME persistent vector CRT renderer
- Project: MAME
- Renderer documentation: BGFX vector CRT renderer
- General BGFX configuration: BGFX effects
This is the strongest reference for GPU-rendered vector CRT effects. Study persistent HDR phosphor accumulation, Gaussian beam deposition, approximate scan ordering, bloom, and tone mapping. Its shader sources include SPIR-V builds. BGFX can use Vulkan on supported Windows and Linux setups. The renderer is designed for MAME's vector primitives, so evaluate its architecture and visual output rather than assuming it can be dropped directly into xterm.

Suggested evaluation:
git clone https://github.com/mamedev/mame.git
cd mame
make -j"$(nproc)" SUBTARGET=mame
Consult the official build guide for current dependencies and platform-specific options. The full build is large. After building, run a vector game available in the local MAME installation and configure the BGFX video backend and vector CRT option according to the documentation. Do not download or redistribute copyrighted game ROMs; use legally obtained files or suitable free test content.
2. Tek4010 standalone terminal emulator
- Project: rricharz/Tek4010
This emulates Tektronix 4010/4014/4013/4015 terminal behavior and specifically advertises realistic drawing speed and spot fading. It is useful for comparing protocol behavior, plotting order, drawing speed, and the storage-tube user experience.
git clone https://github.com/rricharz/Tek4010.git
cd Tek4010
Follow the current platform instructions in the repository's README and docs. On supported systems it provides a Makefile and documents a make check quick test. Record the exact commit, build instructions, runtime dependencies, and limitations encountered.
3. Tek40xx / Tek-Term emulator
- Project: Isysxp/Tek40xx
A second Tektronix 4010/4014 storage-tube emulator. Use it as an independent comparison for terminal compatibility and visual behavior. Its repository documents building with the included Makefile; inspect its README for platform details before compiling.
git clone https://github.com/Isysxp/Tek40xx.git
cd Tek40xx
4. WebGL vector phosphor engine
- Project: blucz/vectordisplay
- Earlier OpenGL implementation: blucz/Vector
This is a compact reference for vector primitives, vector-font text, WebGL shader implementation, and adjustable persistence/decay. It is useful for a small, inspectable prototype before integrating a renderer into xterm.
git clone https://github.com/blucz/vectordisplay.git
cd vectordisplay
Use the repository's package scripts and documented demo. Capture the shader pipeline, input primitive format, time-step handling, and limitations.
5. NES analog-video and CRT emulator
- Project: yaglo/mynes
MyNES models the NES composite signal and a television chain through beam, phosphor, mask, and glass. It is an example of a broader analog-display simulation pipeline and supports NTSC/PAL behavior. It does not simulate a Tektronix storage tube or vector arcade display.

The project documents a CMake build. On Linux, install the dependencies listed in its README, including Vulkan development files, then:
git clone https://github.com/yaglo/mynes.git
cd mynes
cmake -S . -B build -DMYNES_BUNDLED_SDL3=ON
cmake --build build -j"$(nproc)"
Run the emulator only with lawful game images or the test/homebrew content provided by the project. The repository documents its run command, presets, and supported mappers.
6. Libretro CRT shader collection
- Documentation: Libretro CRT shaders
Use this as a reference for established raster CRT effects: scanlines, phosphor masks, blur, curvature, interlace, and halation. These shaders generally process raster frames; they are not a substitute for a time-ordered vector beam or a Tektronix storage-target model. Evaluate shaders in a compatible Libretro/RetroArch setup if available.
7. AAE vector arcade emulator
- Project: tcottrill/AAE
This project focuses on classic vector arcade games and describes phosphor glow, beam falloff, per-vector intensity, and CRT shader controls. Its current repository documents Vulkan and OpenGL renderers. Treat it as an additional comparison candidate and verify its current build status, dependencies, and licensing before investing in integration work.
git clone https://github.com/tcottrill/AAE.git
cd AAE
Follow the current platform-specific build scripts and README rather than assuming a fixed command. Record whether the build works on the evaluation host and which renderer is selected.
XTerm source: required compatibility baseline
The intended deliverable is a modified distribution of xterm, so evaluate the upstream source early and keep the implementation compatible with xterm's terminal behavior and Tektronix 4014 protocol support.
Upstream source options
- XTerm project: xterm-x11 on GitHub
- Debian-maintained source repository: xorg-team/app/xterm on Salsa
- Debian source package instructions: Debian xterm source package
Git checkout:
git clone https://salsa.debian.org/xorg-team/app/xterm.git xterm-source
cd xterm-source
Check the repository's upstream/remotes and branch layout before making changes; this is Debian's packaging repository and may contain packaging branches and patches.

On Ubuntu, the package-source route is also possible. First enable the matching deb-src entries for the configured Ubuntu release in the system's APT sources, then run:
sudo apt update
apt source xterm
Use a disposable checkout or copy for experiments. Do not install a locally built xterm over the system binary until the modified version has been tested separately. Follow the source tree's README, INSTALL, and packaging instructions to install dependencies and build. Confirm at minimum that ordinary VT functionality, window behavior, and the Tektronix 4014 window/protocol continue to work.
Suggested evaluation workflow for the local agent
1. Record the host OS, CPU/GPU, display resolution, available Vulkan version, compiler versions, and installed graphics drivers.
2. Clone each candidate into its own directory and record the commit hash and license.
3. Build and run each project using its own documented instructions. Do not silently patch upstream projects just to make a build succeed; record any local patch separately.
4. Capture comparable screenshots or short recordings at the same output resolution and display brightness. Keep emulator settings and timestamps with each capture.
5. Evaluate vector projects with identical line scenes: isolated line, diagonal, crossing lines, high-intensity line, rapidly drawn complex outline, and erase/redraw cycle.
6. Evaluate raster projects with identical text and glyph patterns, checking scanline structure, refresh flicker, persistence, and phosphor color.
7. For Tek behavior, test drawing order/speed, stored-image retention, hold/view behavior where implemented, cursor behavior, and page erase.
8. Inspect shader code and license terms before reusing or porting code. Treat upstream projects as references until compatibility, portability, and licensing have been reviewed.
9. Produce a concise comparison report with build status, run command, renderer/API, model type, configurable parameters, visual strengths, missing behavior, performance, and integration risks.
10. Recommend a renderer architecture for xterm only after the references have been run and compared. Preserve xterm protocol and terminal behavior as the compatibility baseline; isolate the new display backend so it can be disabled or replaced during development.
Initial technical direction
A plausible renderer uses GPU-resident accumulation textures and a sequence of passes:
- Convert Tek vector commands into ordered beam segments and maintain storage state separately from visible phosphor output.
- Convert raster text into scanline-timed beam samples or a time-aware raster signal, keeping character-cell and terminal state outside the CRT shader.
- Apply beam width/profile and intensity when depositing light.
- Apply the selected phosphor's temporal response, optical spread, glass tint, edge behavior, and final display tone mapping.
- Keep Tek storage persistence, vector redraw persistence, and raster phosphor decay as separately parameterized models.
Vulkan is a rendering backend, not a physical CRT model. A visually plausible model can be implemented with shaders; physical accuracy requires calibration data or measurements and should be described with an explicit fidelity level.
Research references
- Tektronix 4014/4015 service manual
- Tektronix storage-tube graphics history
- MAME BGFX vector CRT renderer
- DEC VT220 technical manual
- VT220 technical description of raster/character generation
Notes for the evaluating agent
- Keep generated builds, screenshots, logs, and patches in a clearly named evaluation directory outside cloned source trees unless a project's own build system requires otherwise.
- Do not assume that a project found through a search result is maintained or safe to build. Inspect recent activity, release history, dependencies, license, and scripts first.
- Do not fetch ROMs or copyrighted sample data from unofficial sources.
- Do not claim physical accuracy based only on visual resemblance. Separate protocol compatibility, display-model behavior, and perceptual similarity in the report.

## First implementation in this directory: Appel hidden lines on a simulated calligraphic CRT

Before the xterm work, this directory holds a first, smaller program with a
different goal: a second, non ray tracing user of `vitral_vulkan14`, to find
out which Vulkan parts are really reusable. It is a hidden line
viewer in the spirit of vitral's `WireframeSwingExample` and of Sutherland's
Sketchpad display, without OpenGL:

- The scene (built in memory) holds only `PolyhedralBoundedSolid` bodies:
  Appel's 1967 test object (vitral fixture, built with set operations), and
  boundary representations of a box, sphere, cone, torus and a ground slab.
- The host runs Appel's algorithm (`HiddenLineRenderer`) for the camera and
  gets `Calligraphic2DBuffer` line sets (visible contour, visible non
  contour, hidden). They are compiled into a **display file**: the beam
  order (greedy chaining, few blanked jumps) and a **timestamp** for every
  stroke (writing speed, blanked moves, settling and dwell times).
- A simulated **display processor** executes the display file over simulated
  time. Refresh vector CRT: the file is repeated (refresh clock 60 Hz at
  most; a new file waits for the end of the pass). Storage tube (Tektronix
  class): the file is written once, slowly, after a page erase with its
  flash.
- Vulkan 1.4 simulates the tube face, every frame:
  1. `phosphorDecay.comp`: two component phosphor decay, persistence of
     vision, erase and burn-in requests.
  2. `beamDeposit.vert/.frag`: each stroke traced during the frame is an
     instance; the fragment shader integrates a Gaussian beam moving along
     it during the frame time window (erf along the stroke, dwell at its
     start), ages that energy with the time the beam went by, and adds it to
     two rgba16f images (stored phosphor, light seen) with additive blending.
  3. `crtCompose.frag` (through `VulkanFullscreenPass`): halation, curved
     face plate, vignette, tone mapping, face glow, burn-in ghost, erase
     flash.

Fidelity is perceptual (see "Initial technical direction" above): the
phosphor constants are plausible, not calibrated.

### Build and run

`cpp/scripts/compile.sh` builds it where there is a Vulkan 1.4 SDK. The
shaders are those of the library, in `cpp/vulkan14/build/etc/spir-v`. Then:

```bash
cd cpp/testsuite/Vulkan14Examples/CrtSimulator
./run.sh                 # refresh vector CRT, P4 white phosphor
./run.sh --storage       # direct view storage tube, P1 green
./run.sh --slow --hidden # slow motion, dashed hidden lines
./run.sh --capture out.ppm --frames 60   # no window, fixed clock
./run.sh --help
```

Keys: `SPACE` erase everything (display file, phosphor and burn-in); `0`
burn-in: the recent picture is burnt in as if it had been left on for days,
then erased, so a ghost stays; `1` slow motion (simulated time 1/1000 of the
real one by default: the beam spot traces the display file while the older
strokes fade, then the next pass refreshes them); `+` / `-` slow motion
factor; `ENTER` send the picture again (after an erase); `T` refresh / storage
tube; `C` phosphor (P4, P31, P7, P1, P7-GRAY); `H` hidden lines; mouse, arrows and the
other letters drive the vitral camera controller. The window title shows the
display file statistics (strokes, blanked jumps, pass time and refresh rate,
Appel time).

### Usage

<!-- Generated by scripts/usageDocs.sh from the help of the program: do not edit by hand -->

```text
Usage: CrtSimulator [options]

Draws a scene of solids with hidden lines removed on a simulated vector CRT,
with Vulkan 1.4.

Help options:
  -h, --help
      Print this help and exit.
  --print-configuration
      Print the value of every option, as a command line that gives the same
      configuration, and exit.

Simulator options:
  --storage
      Start as a direct view storage tube, not as a refresh vector CRT.
  --slow
      Start in slow motion.
  --slow-factor N
      Slow motion: the simulated time is 1/N of the real one. Default: 1000.0.
        Minimum: 1.0.
  --phosphor NAME
      Phosphor of the screen (with --storage, p1 unless it is given). Default:
      p4.
        p4   White
        p31  Green
        p7   Blue flash with a yellow afterglow
        p1   Green of the storage tubes
  --hidden
      Also draw the hidden lines, dashed.
  --write-speed V
      Writing speed of the refresh display, in half screen heights per second.
      Default: 3000.0.
        Minimum: 0.001.
  --refresh HZ
      Fastest refresh rate of the display file. Default: 60.0.
        Minimum: 0.001.
  --appel-threads N
      Threads of Appel's hidden line algorithm (0: one per processor, 1:
      serial). Default: 0.
        Minimum: 0.
  --[no-]vsync
      Wait for the display to present a frame. Default: on.
  --capture FILE
      Without a window: draw --frames frames of 1/60 of a second each, write
      the last one to FILE (PPM) and exit. The size is that of -geometry.
  --frames N
      Frames of --capture. Default: 60.
        Minimum: 1.

Window system options:
  -display NAME
      X display to connect to.
  -geometry WxH+X+Y
      Size and place of the window, in X11 syntax: WIDTHxHEIGHT+X+Y, any part
      may be missing, and a negative offset counts from the right or bottom
      edge of the screen. Default: 1024x768.
  -title TEXT
      Title of the window. Default: CRT simulator.
  -iconic
      Start with the window minimized.
```

<!-- End of the generated part -->

### Layout

| Directory | Contents |
|---|---|
| `src/model` | `PolyhedralScene` (only `PolyhedralBoundedSolid`) |
| `src/calligraphic` | `HiddenLineDisplayFileBuilder` (Appel to beam lines) |
| `src/simulation` | `CrtSimulation`: the host, which draws the scene again when the camera moves and submits the lines |
| `src/gui` | `WindowInteraction`: GLFW events to the simulator and the vitral camera controller |
| `src/options` | `CrtSimulatorOptions` |

The simulated display is in the libraries, for any program with lines to show:

| Directory | Contents |
|---|---|
| `cpp/base`, `vsdk/toolkit/media/crt` | No graphics library. `CrtDisplay` (what a program uses: submits, simulated clock, erase and burn-in, parameters of each `CrtFrame`), `CrtSettings`, `CrtFace` (place of the face and map of the pointer), `BeamLine`, `BeamSegment` (device layout of a stroke), `BeamDisplayFile`, `BeamOrder` and `BeamScheduler` (order and timestamps), `DisplayProcessor` (refresh / storage execution over simulated time), `BeamDraw`, `PhosphorModel` presets, `DisplayModel` |
| `cpp/vulkan14`, `vsdk/toolkit/render/vulkan14/crt` | `VulkanCrtRenderer` (frame orchestration, read back), `VulkanPhosphorDecayPass` (compute), `VulkanBeamDepositPass` (raster, two additive attachments), `VulkanBeamDisplayFileBuffers` (host visible vertex buffers retired after the frames in flight) |
| `etc/vulkanShaders/crt` | `phosphor.glsl` (image layout and slow luminance), `beam.glsl`, and the shaders above |

The program uses `vitral_vulkan14` (context, memory,
offscreen targets, swap chain frames, graphics pipeline generator, push
descriptors, fullscreen pass), `vitral_glfw` and `vitral_base`
(`HiddenLineRenderer`, `Calligraphic2DBuffer`, `PolyhedralBoundedSolid` and
its constructions, `Camera`, `CameraControllerAquynza`).

Known limits of this first version: Appel's algorithm runs on the main
thread (about 70 ms for the default scene on a desktop CPU, so camera drags
are not smooth; the double buffered display file is ready for a worker
thread); burn-in accumulates only on key `0` (a real time dose would need
more precision than rgba16f gives); no xterm / Tek protocol yet.

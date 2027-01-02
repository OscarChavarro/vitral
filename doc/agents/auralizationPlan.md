# Auralization Plan — Beam Tracing Acoustics for Vitral

Implementation plan for an agent working in the C++ port of Vitral
(https://github.com/OscarChavarro/vitral). It assimilates Funkhouser et al.
1998, "A Beam Tracing Approach to Acoustic Modeling for Interactive Virtual
Environments" [FUNK1998], as the first stage of a larger auralization
subsystem. The medium-term vision fixed by the steering committee is:
variable reproduction setups (one loudspeaker, headphones, two free loudspeakers located with AprilTag markers, 5.1, 7.1,
and laboratory arrays of e.g. 256 loudspeakers on synchronized network
nodes), a modeled head in the physical space, and professional use cases
(concert hall and opera design, large-event sound engineering, audio device
manufacturers validating products against physically correct simulation).

**State.** The subdivision that [FUNK1998] needs has its base: the package
`spatialIndex/bsp` divides space by general polygons, makes the convex cell of each
leaf, links the cells that are neighbors, and keeps lists of objects and relations
between leaves, with validators of the cells and of the links. It also finds the
leaves that a straight line can join (`R0`). In C++, `AcousticSpace` has the space
that the tool of the interiors divided, with what is in each cell: air, wall,
furniture or outside. The direct sound, without reflections, goes all the way from a
source to a wave file with what two ears hear, in physical units. The beams do not exist. The two tracks are in progress, the audio one in
one computer. Section 0.1 has the order of the work, the status of each part,
and what it waits for. Defaults that the committee has not ratified are marked
**(proposed default)** where they appear; everything else in section 0 stands.

| Ready | Where |
|---|---|
| Convex-cell BSP: tree, polyhedron of each cell, lists of objects by leaf, use as a `SpatialIndex`, sets and matrices of leaves | `environment/geometry/spatialIndex/bsp`, in Java, C++, Turbo C++ and TypeScript (section 5.6) |
| Capture, times in nanoseconds and choice of device; adapter of ALSA and simulated system | C++ `base` ([audio.md](../audio.md#recording-and-times-in-nanoseconds-c)) |
| Audio agent for one computer: playback at a given time, impulse responses, measurement of latency | `cpp/testsuite/Tools/DistributedAudioAgent`, with its [report](../../cpp/testsuite/Tools/DistributedAudioAgent/doc/latencyReport.md) |
| Tool with the two worlds (section 3.5): loudspeakers and microphones of the real one, sources and named sets of microphones of the virtual one, sounds given to them, player in the browser | `typescript/testsuite/Tools/DistributedAudioSetup` (section 10.9) |
| Builder of the BSP for general convex polygons, and its validator | `BinarySpacePartitionPolygonBuilder`, `BinarySpacePartitionSubdivision` and `BinarySpacePartitionValidator`, in the four ports |
| Links between cells, open or covered by polygons, and their validator | `BinarySpacePartitionLink`, `BinarySpacePartitionLinks` and `BinarySpacePartitionLinkValidator`, in the four ports |
| Direct reach between cells, `R0` | `BinarySpacePartitionReachability`, in the four ports |
| Cells of air, wall, furniture and outside, read from `bsp.json`, and their validator | `environment/acoustics` (`AcousticSpace`, `AcousticSpaceValidator`) and `io/acoustics` (`AcousticSpaceReader`), only in C++ |
| Sources, receivers, heads and materials, and the scene that joins them with the divided space | `environment/acoustics` (`PreparedAcousticScene`) and `io/acoustics` (`AcousticEnvironmentReader`, `AcousticMaterialReader`), only in C++ (section 3.7) |
| Direct sound, impulse response in pascals and signals of N receivers | `render/auralization`, only in C++; program `cpp/testsuite/OfflineExamples/AuralizationOfflineExample` |
| Test environments with their acoustic polygons and their cells in `bsp.json`: the models of [FUNK1998] (Box, Rooms, Suite, Maze, Floor), a classroom and an office; sources, microphones and heads saved with them | [architecturalInteriorEnvironmentsWithBSPAndRadiosityPlan.md](architecturalInteriorEnvironmentsWithBSPAndRadiosityPlan.md), sections 9 and 11 |

No echo is heard yet, and the tool and the agent are not connected.

Read this whole plan before writing code. Section 0 is fixed by the steering
committee and is not reopened by the executing agent. Stage 2 (section 9) is
specified now so that Stage 1 contracts do not block it, and is **not**
implemented in this plan's execution.

## 0. Committee decisions (fixed)

1. **Two stages, in order.** Stage 1 implements [FUNK1998] faithfully in the
   C++ port: spatial subdivision into convex cells, beam tree per fixed
   source, path generation for a moving listener, basic binaural
   auralization. Stage 2 (variable transducer setups, physical head and
   loudspeaker modeling, AprilTag localization, networked arrays,
   professional validation) is designed in section 9 and implemented only
   after Stage 1 acceptance and a new committee decision. Do not implement
   Stage 2 features during Stage 1, and do not skip Stage 1 phases because
   Stage 2 is more attractive. "Not yet" means "not yet", not "skip the
   preparation". The audio track of section 0.1 is that preparation: its
   experiments with several loudspeakers and microphones may run beside
   Stage 1, and they are not the Stage 2 decoders.
2. **Stage 1 focus.** The center of gravity is the convex-cell BSP with its
   adjacency graph and reachability matrix (section 5), plus basic binaural
   output (cardioid ears, as in the paper). Everything else in Stage 1
   exists to prove that kernel correct.
3. **Quake generalization.** The family already has a Quake implementation
   built on Vitral, whose BSP leaves are convex cells with a
   potentially-visible-set (PVS) matrix. The analogy with [FUNK1998] is
   structurally valid (section 5.1). The BSP is first decoupled from the game
   inside Quake, its reusable part then moves to Vitral as a common
   convex-cell kernel, and only then it gains what beam tracing needs
   (section 5.5). Quake-specific contents, rendering and game logic stay in
   the Quake program; acoustic materials and events stay in the auralizer.
   Neither consumer may be broken by the extraction.
4. **Virtual propagation, synthesis and physical reproduction are separate
   contracts.** The virtual world produces acoustic paths (delay, departure
   and arrival directions, gain/filter per frequency band) from virtual
   sources to virtual receivers. Synthesis turns paths plus anechoic signals
   into impulse responses and PCM. Reproduction (Stage 2) decodes paths or
   impulse responses onto physical transducers in a real space. What a
   virtual microphone receives may be sent to a real loudspeaker, but only
   through a declared mapping (section 3.5): the sound propagates a second
   time through the real room, so a mapping says how that room is treated,
   and its result is never presented as the exact pressure of the virtual
   point.
5. **A loudspeaker is modeled once, used in both worlds.** The same device
   description (identity, pose, directivity, frequency response,
   calibration) serves as a virtual source when simulating a device in a
   virtual space and as a reproduction transducer when playing in a real
   space. Virtual microphones/listeners likewise carry pose, sensitivity
   pattern and frequency response, and there are N of them: the binaural
   listener is the set of two microphones of a head, not a special case. Stage 1 implements only the minimal
   subset (omni source, cardioid ears, scalar coefficients); the data model
   is born with identity, pose, directivity and frequency-response fields so
   Stage 2 does not redo the contracts.
6. **Faithful first version.** Stage 1 is specular reflection and
   transmission between static planar polygons, fixed sources, moving
   listener, frequency-independent coefficients, amplitude proportional to
   1/L and delay L/c, exactly the evaluated scope of [FUNK1998]. Diffraction,
   diffuse reflection, frequency-dependent and angle-dependent coefficients,
   source directivity and moving sources are later phases with their own
   gates (section 8), never silently mixed into the faithful baseline.
7. **Offline before real time.** Stage 1 produces deterministic offline
   binaural WAV with golden files before any live device path. The audio
   thread never allocates, blocks or waits on a GPU; live updates, when they
   come, arrive as immutable snapshots through a double/triple buffer.
8. **GPU per stage, Vulkan first.** Device acceleration is judged per
   pipeline stage (section 7): path generation and impulse-response
   synthesis first, beam-tree construction only if profiling justifies it,
   BSP construction stays on CPU. Vulkan compute is the first backend,
   Metal second with the same tables and semantics. CUDA is excluded unless
   a benchmark, reviewed by the committee, justifies duplicating the Vulkan
   infrastructure. No silent fallback: a requested backend, precision or
   capacity that cannot be honored is rejected by name before work begins.
9. **Toolkit boundary.** Generic acoustic contracts and prepared data live in
   the toolkit; the beam-tracing auralizer is a specific implementation in a
   framework layer (`vsdk/framework/auralizers`), following the same limit
   the committee set for raytracers. Synthesis, decoding and device handling
   stay with the media layer that already owns them.
10. **C++ port only, with two recorded exceptions.** The plan aims at a
    complete implementation in C++. The other ports are done after it is
    finished: until then they are not touched, not built and not gated. The
    exceptions are facts, not aspirations: (a) the convex-cell kernel package
    `spatialIndex/bsp` already exists in Java, C++, Turbo C++ and TypeScript,
    so extensions to that package either keep 1:1 parity in the four ports or
    are declared C++-only in the phase that adds them **(proposed default:
    parity for the kernel package, C++ only for everything acoustic)**; and
    (b) the tool of section 10.9, an Angular program over the TypeScript port,
    is the interface of the user, and every part that handles sound or time
    is in C++. The Rust port has only the Java layer today and is out of scope
    until the committee opens it. Names, data layout and ownership are
    designed portably (section 3.4) so later ports are translations, not
    redesigns.

### 0.1 Order of the work

The work goes in small steps. Two tracks advance independently.

| Part | Status | Next step |
|---|---|---|
| BSP decoupling in Quake, move to Vitral (steps 2-3) | Done, four ports | None |
| Convex cells and sections, objects in the leaves, BSP as `SpatialIndex` | Done, four ports, with the clip of convex polygons in its own class (section 5.5) | None |
| Builder for general polygons, and validator of its cells | Done, four ports | None |
| Links between cells, divided by the polygons that cover them, and their validator | Done, four ports | The five maps as a test of the Quake program |
| Direct reach between cells, `R0` | Done, four ports | The five maps as a test of the Quake program |
| Kinds of cells: air, wall, furniture, outside | Done, C++ | None |
| Acoustic simplification of a map | Not started | The gate of section 5.5 |
| Contracts, prepared scene, direct sound and binaural synthesis (phase 1) | Done, C++ | Hash of the scene, when something of it is saved (section 4.3) |
| Beam tracing and paths with reflections | Not started | Phase 3 |
| Audio device control in `base` (capture, timestamps, device choice, ALSA, simulated system) | Done for ALSA; Core Audio playback only, unheard on a Mac | Core Audio capture/times; float pipeline decision (section 10.8) |
| Distributed audio agent | One computer: timed playback, impulse responses, latency measurement | Protocol versioning and tool connection (P1/P6) |
| Distributed audio setup tool | Two worlds in the browser; not connected to agents; the virtual one is saved by the backend of the interiors, the real one is not | Shared schema and fixtures (section 3.6), then P5/P11 |
| Auralization itself | Direct sound only, to a file | Stage 1 phases 3 and 4 |

The worlds of the geometry track are made with the tool of the
[interiors plan](architecturalInteriorEnvironmentsWithBSPAndRadiosityPlan.md).

**Audio track exception ledger.** Decision 1 puts Stage 2 after Stage 1. The
audio track is a recorded exception, bounded as follows. It may build: device
control and capture, clocks and synchronization experiments, calibration
measurement, AprilTag pose intake, the tool and the agents, and playback of
signals through a declared mapping with hand-written or file-supplied
responses. It may not build: decoders that claim physical correctness,
professional validation claims, or anything that presents `h * w * p` as `p`.
Anything outside the first list waits for Stage 2 or a new committee entry in
this ledger.

**Geometry track**, each step after the previous one:

1. **See** the structures. hexViewer (`/paradigmas/master/VSDK/hexViewer`) draws
   the planes, the cell of each node and leaf, the tree, the visibility of a leaf
   and the whole matrix: it is the visual aid to understand and to check them.
2. **Decouple** in Quake: the reusable BSP is separated from the information of
   the game. Done.
3. **Move** the reusable part to Vitral. Done: it is the package
   `environment/geometry/spatialIndex/bsp`, and Quake uses it from there. How to
   use it is in section 5.6.
4. **Extend** it in Vitral with what [FUNK1998] needs and Quake does not have.
   The cells, the builder for general polygons and the links between cells are done.
   The direct reach `R0` is there too. The kinds of cells are in `environment/acoustics`; the bounded reach `Rk` is to be done.
5. **Implement** the beam tracing of [FUNK1998] over it (sections 4 to 8).

Section 5.5 details steps 2 to 4.

**Audio track**, which does not wait for the geometry track: experiments with
the computers, loudspeakers, microphones, cameras and GPUs of a local network,
to learn how well their sounds can be aligned and moved in time. Section 10 has
the scheme, the programs, what is missing in Vitral and the order of the
experiments. It starts with one computer. Its measurements are later the data of calibration
(section 3.3) and of validation (section 9.5).

## 1. Starting state (verified at `fd683135b`, re-verify in phase 0)

Public `main` already declares the subsystem in the README
architecture: component **D: Auralization**, today containing only FM
synthesis, OPL chip emulation, recorded-instrument synthesis, PC speaker
tones and mixing with volume and panning. Connector **4 (A → D)** states the
gap explicitly: the scene has no sound sources, and distance and occlusion
do not change what is heard. This plan is what changes connector 4.

Already present and reusable:

- Scene model, bodies, `PolyhedralBoundedSolid` half-edge solids with Euler
  operators and booleans, CSG, polygon triangulation and Weiler-Atherton
  clipping, binned-SAH BVH, `PreparedScene`/`SceneRayQuery` (closest hit, any
  hit, all crossings), `PlanarFaceTable` and its GLSL expression.
- Galerkin radiosity with flat-table snapshots and a Vulkan Jacobi solver;
  the snapshot pattern (producer exports immutable tables, consumer depends
  on data alone) is the model for acoustic tables.
- `cpp/vulkan14`: session, packers, geometry shader modules, shader cache,
  tracked allocator with peak-memory reporting, `--gpu-*` option family in
  `doc/gpuCommonOptions.md`, single/double precision variants.
- Audio layer: models and logic in `base` (`media/sound`), thin adapters per
  platform. `PcmSound` is multichannel interleaved PCM; `WavPersistence`
  reads and writes WAV; `SoundSource.fill` is the pull interface the device
  thread calls; `SoundDevice` adapters exist for ALSA (`cpp/alsa`), Core
  Audio (`cpp/coreaudio`) and OSS (`cpp/oss`), selected through
  `NativeSoundDevice::create` and the `vitral_audio` CMake target.
- BSP trees of Doom maps are declared among the acceleration structures, and
  the convex-cell kernel `environment/geometry/spatialIndex/bsp` exists in the
  four ports: `BinarySpacePartitionTree` (planes, nodes, leaves, boxes,
  parents, several roots; point location and box sides),
  `BinarySpacePartitionCell` (the polyhedron of a node or of a leaf, and the
  section of a plane in it), `BinarySpacePartitionLeafObjects` and
  `BinarySpacePartitionSpatialIndex` (objects in the leaves, and rays over
  them), `BinarySpacePartitionLeafSet` and `BinarySpacePartitionLeafMatrix`.
  It has a builder for boxes, with planes across the axes, and one for general
  convex polygons, with a validator, and the links between the cells, with
  another (section 5.5).
- `java/testsuite/Tools/ArchitecturalInteriorSpaceBackend` and its web page: the tool
  that makes the virtual worlds. Each environment is a folder with `environment.json`
  (walls, furniture, materials, sources, microphones, heads); on request the
  backend derives its acoustic polygons and the cells, in `bsp.json`.
- Audio device control in `base`: `SoundSystem` enumerates outputs and inputs
  and creates devices by id; `SoundDevice` and `SoundCaptureDevice` report
  format, timestamps in nanoseconds, underruns and lost frames;
  `ScheduledSoundMixer` plays at a chosen time in one channel or all;
  `SoundRecorder`, `SoundArrivalDetector`, `SoundResampler`,
  `ImpulseResponse`/`SoundConvolver` with fractional delays, and
  `LoopbackSoundSystem` without hardware. ALSA is the adapter with capture,
  times and device choice; Core Audio is playback only and unheard on a Mac.
- `cpp/testsuite/Tools/DistributedAudioAgent`: one-computer agent with timed
  playback, impulse responses and latency measurement, with its report.
  `typescript/testsuite/Tools/DistributedAudioSetup`: two-world tool in the
  browser. Tool and agent are not connected, and the real world is not saved yet.
- The Quake implementation that uses Vitral is not declared in the README. It
  is a local repository, `/paradigmas/master/algoritmos_basicos_3d/quake`. Its
  dependencies go Vitral, then hexViewer (the models and the readers of the
  files), then Quake (the structures of the running game). It only loads
  compiled maps: `qbsp` and `vis`, which build the tree and the PVS, are not
  part of it. The sources of the maps, with their brushes, are in its
  `etc/mapSources`, and hexViewer reads them.

Known gaps and untested parts, to be confirmed in phase 0:

- No reachability over the BSP kernel, no
  acoustic material, source, listener or path model in `base`. The tool's
  TypeScript room models are not yet those contracts (section 3.6).
- `SoundMixer` mixes in stereo and spreads the result over the device
  channels; there is no multichannel float mixer with per-transducer gains,
  and the device pipeline is 16-bit because `SoundSource.fill` gives `short`
  (section 10.8).
- Core Audio is written but still has to be built, tested and heard on a
  Mac (`doc/audio.md`). Do not claim macOS audio works until phase 0 or a
  later phase verifies it on hardware.
- The elements of audio that the experiments with several computers need
  (capture, times of the device, Windows): section 10.3.
- `doc/references` has [FUNK1998]. It still needs [HECK1984] (beam tracing),
  [TELL1992] (visibility in densely occluded polyhedral environments) and
  [NAYL1993] (partitioning trees).

Nothing in this section is a substitute for phase 0: counts, paths and class
names are re-verified against the tree the agent actually receives, and any
discrepancy is recorded in the phase 0 report instead of being improvised
around.

## 2. Architecture

### 2.1 Layers and packages

Package names follow the Java reference naming the other ports mirror; C++
paths are `cpp/base/src/main/vsdk/toolkit/...` unless stated otherwise.

| Layer | Package / module | Contents |
|---|---|---|
| Toolkit, model | `environment/acoustics` | `AcousticMaterial`, `AcousticSource`, `AcousticReceiver`, `AcousticListener` (head + two ear receivers), `DirectivityPattern`, `FrequencyResponse`, `AcousticPose`, band set definition |
| Toolkit, prepared data | `environment/acoustics` | `PreparedAcousticScene`: flat indexed tables of acoustic faces, materials, sources, receivers; derivation from a visual scene (section 4) |
| Toolkit, geometry kernel | `environment/geometry/spatialIndex/bsp` | Convex-cell BSP: the tree, its cells, point location, the matrix of bits, the lists of objects of the leaves, the builder for polygons, the links and the direct reach (section 5). No acoustic or game semantics |
| Toolkit, query contract | `render/auralization` | `AcousticPath`; `Auralizer`, which finds the paths; `DirectSoundAuralizer`; `AcousticSynthesizer`, from paths to an `ImpulseResponse`; `ReceiverSignals`. The declared capabilities and the configuration are added with the second method |
| Framework | `vsdk/framework/auralizers/beamTracing` (C++ module beside `base`) | [FUNK1998] implementation: beam tree, path generation, binaural impulse response |
| Media | `media/sound` | `ImpulseResponse`, convolution, fractional delay, multichannel mixing, WAV output through existing persistence; Stage 2 decoders |
| Device | `cpp/vulkan14`, later `cpp/metal` | GPU expression over the same flat tables (section 7) |
| Application | `cpp/testsuite` offline example | Corpus scenes, golden WAV, reports, visualization of cells/beams/paths |
| Tools | `typescript/testsuite/Tools/DistributedAudioSetup` and its agent in C++ | Physical environment: loudspeakers, microphones and cameras of a network (section 10.9) |

The README component D is then split in documentation as D.1 propagation
(beam tracing), D.2 synthesis (existing FM/OPL/sampled/PC speaker) and D.3
reproduction decoding (Stage 2), and connector 4 becomes: the scene names
its acoustic sources, materials and listener; distance, occlusion,
reflection and transmission determine what is heard. Documentation is
updated only when the corresponding code exists (phase 7), never ahead of
it.

### 2.2 The three contracts

**Virtual propagation** consumes a `PreparedAcousticScene`, fixed
`AcousticSource`s and the poses of N `AcousticReceiver`s, and produces
`AcousticPath`s: source id, receiver id, ordered link/event sequence,
polyline vertices, length, delay, departure direction, arrival direction,
incidence angles, and gain per frequency band (scalar replicated in Stage
1). Paths are the intermediate representation every later stage consumes.

**Synthesis** consumes paths and anechoic source signals and produces an
`ImpulseResponse` per receiver (sparse taps with fractional delay and
per-band filters) and PCM by convolution: one signal per receiver. The code is
written for N receivers; the acceptance of Stage 1 is binaural, with two ear
receivers of cardioid directivity, as in the paper.

**Physical reproduction** (Stage 2, section 9) consumes paths, impulse
responses or the signals of the receivers (section 3.5), plus a physical setup — head pose in the room, transducer
identities, poses, frequency responses, calibration, device/node/channel
assignment — and produces one signal per transducer. Stage 1 defines the
setup data model (section 3.3) and implements none of its decoders.

### 2.3 Capabilities as orthogonal axes

An auralizer declares capabilities per pipeline stage, on three independent
axes, never as one flat list. The stages are beam-tree construction, path
generation, and synthesis/convolution; each stage declares its own
combination, so mixed pipelines (serial beam construction, GPU path
generation, CPU synthesis) are expressible and selectable without knowing the
implementation:

- Execution, per stage: `serial`, `parallel`, `gpu`.
- Device API, per stage: `none`, `vulkan`, `metal` (CUDA only if the committee reopens
  decision 8).
- Propagation backend: `beamTracing` (this plan); later backends (image
  source, acoustic ray tracing, wave-based) declare themselves the same way.

The host selects a combination without knowing the implementation, and a
combination the platform cannot provide is rejected by name. Stage 1
acceptance requires all-serial and parallel-CPU combinations with identical
golden output; GPU combinations are gated in phase 6 only where a Vulkan 1.4
device exists, stage by stage.

### 2.4 Lifecycle and ownership

| Object | Created by | Destroyed by | Notes |
|---|---|---|---|
| `PreparedAcousticScene` | Application / derivation step | Application | Immutable snapshot; invalidated by hash change (section 4.3) |
| Convex-cell BSP + reachability | Builder, from prepared scene | Owner of the prepared scene | Persisted with the scene hash; rebuilt, never patched, on change |
| Beam tree (per source) | Auralizer | Auralizer | Invalidated when its source or the scene moves/changes |
| `AcousticPath` list / `ImpulseResponse` | Auralizer query | Caller | Immutable snapshot; safe to hand to synthesis/audio thread |
| Auralizer instance | Host, through contract factory | Host, through contract `dispose()` | If loaded as a dynamic module in C++, the ABI has create **and** destroy entry points and a versioned host-services table; the host destroys the instance before unloading the library |
| GPU tables/session | Device backend | Device backend | Residency routes in section 7.3 |

Ownership follows the project rules: conventional pointers with `new`/`delete`,
no `unique_ptr`, no STL containers in `base` (the `java::` layer instead),
strict encapsulation with `inline` accessors, ownership comment on every
pointer naming who deletes it or its validity scope, and the `Ref` postfix
for pointers that are references rather than owned aggregates. Tables use
typed indices into arenas, not pointer graphs, so the future Rust port and
the GPU expression consume the same layout.

## 3. Data model (born ready for Stage 2, minimal in Stage 1)

### 3.1 Units, frames, bands

SI units throughout: meters, seconds, hertz, watts, pascals. Speed of sound
is a configuration parameter (default 343 m/s at 20 °C), never a literal
scattered in code. Every pose is position plus orientation in a named
coordinate frame (`AcousticPose`: frame id, position, orientation as
rotation matrix or quaternion per existing Vitral math conventions); Stage 2
adds timestamps and covariance for tracked poses without changing the type.
Frequency bands are defined once (octave bands, center frequencies recorded
in the configuration); Stage 1 runs a single broadband band with scalar
coefficients, and every per-band array in the contracts is sized by the band
set so widening the physics does not change signatures.

#### Physical quantities

The propagation has to give results in physical units, not only relative gains. For an
omnidirectional source of power `P` at a distance `L`, with `rho` the density of the air
(1.204 kg/m3 at 20 °C) and `c` the speed of sound:

```
I     = P / (4 * pi * L^2)        intensity, W/m2: the inverse square law
p_rms = sqrt(I * rho * c)         pressure, Pa: falls as 1/L
Lp    = 20 * log10(p_rms / 20e-6) sound pressure level, dB
```

So the 1/L of the paths and the inverse square law are the same law, in pressure and in
power: twice the distance is 6 dB less. As a check, 1 W at 1 m gives 5.7 Pa, 109 dB.

- `L` is the length of the whole path, with its reflections, and not the straight line.
- Signals and responses carry **pressure**: arrivals are added as pressures, with their
  delays, and power is computed after. Tables of materials give absorption of
  energy `alpha`: the factor of the pressure in a reflection is `sqrt(1 - alpha)`.
- A sample of a file has no unit. Each virtual source declares its power, or its level at
  1 m, for a stated level of its file.
- A virtual microphone gives pascals. A loudspeaker and a physical microphone convert between
  samples and pascals by their sensitivity, which is measured; without it, levels are
  only relative, and the program says so.
- The names of attributes, options and fields of files tell the quantity and its unit
  where it could be mistaken (power or pressure, linear or dB, seconds or samples).
- A scene from other program declares its meters per unit when it is imported, and nothing
  after that uses the original unit. A scale wrong by a factor `k` changes every delay by
  `k` and every level by `20 * log10(k)` dB, so it is part of the hash of the scene.
- The point source has no limit at `L = 0`: a minimum distance is a parameter, and paths under it are
  reported.

Tests: level at 1, 2 and 4 m, a reflection of known `alpha`, and two equal arrivals that
add 6 dB in phase and cancel in opposition.

Coefficient units, fixed before any formula uses them: reflection and
transmission coefficients are **pressure-amplitude multipliers** applied once
to a path; absorption and scattering are **energy fractions** and are never
multiplied again under another name. Where a material table gives only
absorption `alpha` and the face neither transmits nor scatters, the pressure
factor is `sqrt(1 - alpha)`; in general the inputs must satisfy the passive
check `|R|^2 + |T|^2 + absorption + scattering <= 1` within tolerance, per
band and per side, and inputs that violate it are rejected by name. The
anechoic signal of a source is calibrated as reference pressure at 1 m for a
stated file level. Every corpus case records sample rate, the reference
pressure mapped to WAV full scale, and the clipping count; WAV output is never
silently normalized.

### 3.2 Virtual entities

- `AcousticMaterial`: per band and per face side — absorption coefficient,
  reflection coefficient (magnitude; phase added when frequency-dependent
  materials land), transmission coefficient, scattering coefficient. Never
  derived from the Phong/visual material; one face may carry both.
- `AcousticSource`: stable string id, pose, directivity pattern (Stage 1:
  omni), power spectrum per band, reference to its anechoic signal kept
  outside the physical model. A modeled loudspeaker (section 3.3) can be
  placed as an `AcousticSource` with its measured directivity and frequency
  response.
- `AcousticReceiver`: stable id, pose, sensitivity pattern (omni, cardioid,
  figure-eight, measured table later), frequency response. A virtual
  microphone is a receiver; an ear is a receiver.
- `AcousticReceiverSet`: a name, not repeated in the scene, and its
  receivers. Each receiver is in one set at most. A set has its own frame, and
  moves and turns as one body. A microphone array is a set.
- `AcousticListener`: the set of a head, with two ear receivers at fixed offsets in
  the head frame (Stage 1 cardioid, as in the paper; HRTF data is Stage 2).

Moving receivers redoes only path generation, never the beam trees.

### 3.3 Physical setup model (specified now, implemented in Stage 2)

- `AcousticTransducer`: stable id, kind (loudspeaker, headphone driver,
  subwoofer), pose in the room frame or in the head frame for headphones,
  directivity, complex frequency response (magnitude and phase versus
  frequency, with measurement provenance), sensitivity, calibration (gain,
  delay, polarity, EQ), maximum SPL and limiter settings, and assignment to
  output node/device/channel.
- `ListenerHead`: pose in the physical room frame, ear offsets, optional
  head geometry/HRTF set reference. Headphones attach their transducers to
  the head frame; free loudspeakers stay in the room frame; the decoder
  works from the relative geometry, recomputed when either moves.
- `ReproductionSetup`: a named set of transducers plus head plus decoder
  choice. Presets are data, not code paths: 1 loudspeaker; headphones;
  2 free loudspeakers; 5.1; 7.1; arbitrary N (laboratory array). A subwoofer
  is a transducer with a low-frequency role and bass-management crossover,
  not a directional channel.
- `OutputNode`: a computer/device driving a subset of transducers (e.g. 8
  channels of a SoundBlaster-class card), with clock identity, latency and
  synchronization state (section 9.4).

Stage 1 writes these types only insofar as the binaural path needs them
(listener, ears, ids, poses, patterns, frequency-response container). It
does not write decoders, AprilTag adapters, network synchronization or
preset setups. Dead speculative code is a defect; specified-but-unbuilt
Stage 2 behavior lives in this document, not in the tree.

### 3.4 Portability rules for new code

C++11, `java::` layer instead of STL in `base`, one class/enum per module
with file name equal to class name, include guards in project style, no
`friend`, strict encapsulation. The minimal kernel build must keep passing:
new `base` code includes only headers the kernel's C++ library provides, and
anything needing a library the kernel lacks is excluded in the kernel build
with the reason recorded, following `cpp/README.md`. The framework auralizer
module is optional: a program that does not auralize links none of it.

### 3.5 Two worlds, and the mapping between them

There are two worlds at once, each one with its own frame, in meters:

| | Virtual world | Real world |
|---|---|---|
| What it is | A scene that exists only in the computer, for example a level of Quake | The room where the user is; the program keeps a copy of it |
| Sources of sound | Virtual sources, each one connected to a file of the collection (section 10.10) | Loudspeakers |
| Microphones | Virtual microphones, alone or in named sets | Physical microphones, to measure and to correct |
| Propagation | Computed: cells, portals, reachability, beam trees, paths ([FUNK1998]) | Done by the air and the walls. It is measured, not chosen |

```
files --> virtual sources --> [virtual world: paths, delays, responses] --> N virtual microphones
                                                                                   |
                                                                                mapping
                                                                                   |
    user and physical microphones <-- [real room: its own echoes] <-- M loudspeakers
                   |                                                               ^
                   |_________________ measurement, correction _____________________|
```

#### Model

With `*` for convolution, `x_s` the signal of the source `s`, and `p_ns` the impulse
response from it to the virtual microphone `n`:

```
v_n = sum over s of   p_ns * x_s        what the virtual microphone n receives
d_m = sum over n of   w_mn * v_n        what is sent to the loudspeaker m
y_q = sum over m of   h_qm * d_m        what arrives at the point q of the real room
```

- `p_ns` is computed. Each path of the virtual world adds one arrival: a delay `L/c`,
  a gain, and later a filter per band.
- `w_mn` is the **mapping**, chosen by the user. The first one is one to one: a
  virtual microphone, a loudspeaker, and between them a gain and a delay. The general
  one has filters, and lets a microphone be heard in several loudspeakers.
- `h_qm` is the real room, with the loudspeaker and the physical microphone inside. It
  is measured (A8).

**What is heard is `h * w * p`, not `p`.** The room adds its echoes and its filter
to the virtual ones, and each loudspeaker is heard at both ears. The program shows
this and does not hide it. These are the ways to treat the room, from less to more:

| Treatment | What it does | What remains |
|---|---|---|
| None | Each signal goes to its loudspeaker | The whole room |
| Alignment | Gain and delay of each loudspeaker, so that all of them arrive equal at a point | Echoes and color of the room |
| Equalization | A smooth filter per loudspeaker, for its color and part of the one of the room | Echoes; it is better near the measured point and may be worse at others |
| Inversion | Filters `w` that make `h * w` near a delay at some control points, with regularization. Crosstalk cancellation is this, with the two ears | Works in a small zone, mostly in low frequencies, and only while the room and the head do not move. It needs at least as many loudspeakers as control points |

A dry room with near loudspeakers needs less treatment; headphones have no room and
almost no crosstalk, and are the reference to compare with. A real room can not be made drier than
it is by a filter for every point, so a virtual space with less
reverberation than the real one is not reproduced well with loudspeakers.

#### What a mapping can mean

- **A window.** A set of virtual microphones with the same relative places as the
  loudspeakers, each one looking out of the group with a directional pattern. Each
  loudspeaker gives what comes from its side, and the user in the middle hears
  the virtual world around. The set needs a frame that corresponds to the one of
  the real room. An omnidirectional pattern would send the same sound to all the
  loudspeakers and lose the directions.
- **A head.** The two ears go to headphones directly, or to two loudspeakers with
  crosstalk cancellation. Without it the result is a stereo, and is named so.
- **Free.** Any microphone to any loudspeaker: installations, experiments. There
  is no claim about directions.

The decoders of section 9.2 that work from the directions of the paths (VBAP,
Ambisonics) do not pass through virtual microphones. They are other ways to
get `d_m`, compared with this one by the error that is measured.

#### Data

- `ReceiverMapping`: the id of the virtual microphone, the id of the transducer, a gain, a
  delay and an optional filter.
- `WorldCorrespondence`: which set corresponds to which `ReproductionSetup`, and the
  rigid transformation between their frames. The scale is 1 by default: with other
  one, the differences of time between loudspeakers are not the ones of the virtual world.
- A virtual microphone without a mapping is computed only if it is asked for, to be
  saved. A loudspeaker without a mapping is silent, and the program says it.

#### What it costs

The beam trees belong to the sources, so all the microphones share them: one more
microphone adds its search of paths and its responses. The convolutions
are `S x N`, plus the filters of the mapping, and each one is independent
from the others: that is the work for the threads and for the GPU (section
10.7). The signals of a set must keep their relative times, so the
nodes that play them share the time `T` and the correction of the clocks (section
10.4). An error of 0.1 ms between two loudspeakers is like moving one of them 3.4 cm.

### 3.6 Shared schema between tool, agents and auralizer

The two tracks meet in files and messages, so their format is fixed before
either side grows its own model. The base for the virtual world exists: it is
`environment.json`, with its version, that the backend of the interiors writes and
the browser reads, and `bsp.json`, with the planes, nodes, leaves and
acoustic polygons of the same world. The C++ auralizer reads these two files, and
what is missing is added to them (**proposed default**), not to a second format. One versioned schema describes an
environment: virtual sources and receiver sets (3.2), physical setup (3.3),
mapping and world correspondence (3.5), units and frames (3.1), and the
provenance of every measured quantity. The same schema is read by the
TypeScript tool and by the C++ agent and auralizer; golden fixtures in the
repository are parsed by both sides in their tests, and a schema change that
breaks a fixture breaks both builds. Messages between tool and agents carry
the schema version; different versions refuse by name instead of working by
chance. Impulse responses exchanged as files (A11/P11 before the auralizer
exists) use the same discipline: sample rate, channel-to-receiver mapping,
reference pressure, fractional-delay convention and hash of the environment
they belong to. The tool's room models migrate onto this schema; they do not
become a second contract.

### 3.7 What exists, and how it is used

```
bsp.json, materials.json, environment.json --> PreparedAcousticScene
PreparedAcousticScene --> Auralizer::findPaths(source, receiver) --> AcousticPath
AcousticPath --> AcousticSynthesizer::makeResponse --> ImpulseResponse
ImpulseResponse and the samples of a file --> ReceiverSignals --> PcmSound
```

- A gain of a response is in pascals for a sample of 1 of the sound of the source, which has
  its pressure at 1 m. `environment.json` does not say how strong a source is: the
  reader gives 1 Pa to all of them (**proposed default**: a field for it in the file).
- The ears are cardioid and look to the sides of the head, 8.75 cm from its middle, as the
  tool of the interiors puts them. The pressure of a sound in front of the head is half of
  the one of an omnidirectional receiver.
- `etc/acoustics/materials.json` has one band, with usual values near 1 kHz, which are not
  measured. They have no effect until there are reflections.
- A material is the same in both sides of its polygon. A source or a receiver inside
  something solid, a polygon without its material, and a material that gives back more energy
  than it receives are refused by name.
- `DirectSoundAuralizer` tries all the polygons, without the cells. It is the reference for the
  paths without reflections of the beam tracer.
- `ReceiverSignals` adds in pascals with double precision. The wave file is made at the
  end, with the pressure of the full scale that is asked and the count of samples that were cut.

## 4. Prepared acoustic scene

The visual scene is not the acoustic scene. [FUNK1998] used 80,372 visual
polygons against 184 acoustic ones; detail that is harmless visually
creates false specular events and false diffraction edges acoustically.

### 4.1 Derivation

From a Vitral scene, derive planar acoustic faces with:

- Only acoustically significant surfaces: large planar polygons; small
  detail below a size threshold tied to the shortest wavelength of the band
  set is dropped or merged, with the threshold and every dropped/merged
  face reported.
- Coplanar merging, crack sealing, consistent orientation, and
  classification of each face side as reflecting, absorbing, transmissive or
  transparent portal, with its `AcousticMaterial`.
- Curved, analytic and CSG bodies enter only through polygonal export
  (`PolyhedralBoundedSolid`) with a stated tolerance; the export is reported
  per body, and a body that cannot be exported is named and rejected, never
  silently omitted.
- Static geometry only in Stage 1. A moving body is excluded by name or
  stops the derivation; it is never baked in as if static.

### 4.2 Tables

`PreparedAcousticScene` is flat indexed tables (structure of arrays):
vertices, faces (vertex range, plane, material index per side, source body
id), materials per band, sources, receivers. No pointers between rows;
indices are typed by table. This is the layout the BSP builder, the CPU
auralizer, the GPU packers and later ports all consume.

The tables that exist are the polygons of the divided space, the material of each one, the
sources and the sets of receivers. The polygons come from `bsp.json`, already derived by the tool of the
interiors; the derivation from any Vitral scene does not exist.

### 4.3 Persistence and invalidation

Nothing of this section exists: the scene is read again each time.

The prepared scene, its BSP and its reachability matrix persist together
with a hash of geometry, materials, band set and derivation parameters. Any
change to those inputs invalidates the whole artifact; it is rebuilt, not
patched. A beam tree additionally hashes its source pose and propagation
parameters (maximum order, length and attenuation thresholds). Stale output
is a defect: a moved source or edited scene must produce a rebuild or a
named error, never yesterday's paths.

## 5. Convex-cell BSP, adjacency and reachability matrix

This is the kernel Stage 1 is centered on, and the piece shared with Quake.

### 5.1 Quake and [FUNK1998]: what is common and what is not

**Conclusion.** Both start from the same structure, a BSP whose leaves are
convex cells, and that part can be one implementation in Vitral. On top of it
each one precomputes something different: Quake, a visibility matrix between
leaves; [FUNK1998], a beam tree for each source. The links between cells, which
[FUNK1998] traverses, are not in the compiled maps of Quake, but they can be
rebuilt from them.

#### How Quake works

- **Brushes.** A brush is a convex solid given by planes. Brushes exist only in
  the sources of the maps (`.map`). The map compiler turns them into the tree,
  and the running game has no brushes. The parts of the map that move are
  submodels, each one with a tree of its own.
- **Tree.** A node has a plane, two children and the faces that lie
  on its plane. A leaf has contents (empty, solid, water, slime,
  lava, sky), a box and the list of faces seen from inside. **Its convex
  polyhedron is implicit**: it is the intersection of the half-spaces of its
  branch. The box is not a substitute, as it can be larger than the cell.
- **Clipping hulls.** Collisions of bodies use other trees, already grown by
  the size of the body. They have planes and contents but no leaves with an
  identity. They are not useful for sound.
- **PVS.** Each leaf has a row of bits, compressed by runs of zeros: bit `i` is
  leaf `i + 1`. The matrix is computed offline, and the game only reads it, to
  choose which leaves to draw and which entities the server sends.

#### How [FUNK1998] works

- **Subdivision.** The polygons of the scene split space with a BSP until no
  polygon crosses the interior of a cell.
- **Cell adjacency graph.** Two neighbor cells have one link for each convex
  polygon of their shared boundary that is entirely transparent or entirely
  opaque.
- **Beam tree.** From the cell of a source, a depth-first traversal clips a
  pyramidal beam at each link. A transparent link continues in the neighbor
  cell; a reflecting one mirrors the apex and stays in the cell. Each step is a
  node of the tree, and each cell keeps the list of its beam nodes.
- **Query.** The BSP gives the cell of the receiver. Each beam of that cell
  that contains the receiver is a path, and its ancestors give the sequence of
  reflections and transmissions, the length and the attenuation.

#### Comparison

| Element | Quake | [FUNK1998] | Common kernel |
|---|---|---|---|
| Planes and nodes | Yes | Yes | Yes |
| Leaves are convex cells | Yes, implicit | Yes | Yes |
| Point location by descent | Yes | Yes | Yes |
| Polygons between cells | Not in the compiled map | Essential | Yes, rebuilt or built |
| Builder | External tool | Part of the system | Yes, new code |
| Input | Brushes: closed solids | Loose polygons | Polygons; brushes through an adapter |
| Solid space | One shared leaf, number 0 | Cells like the others | Each solid cell with its identity |
| Precomputation | Matrix, leaf × leaf | Beam tree, one per source | Only the bit matrix as a container |
| Depends on the source | No | Yes | No |
| Answer | "It may be seen" (conservative) | Exact paths, with length and attenuation | None: it belongs to each consumer |
| Reflections | No | Yes | No |
| Moving parts | Submodels with trees of their own | Not allowed: rebuild | Static; one tree per rigid part |

#### What the PVS can do for acoustics

The PVS is the zero-reflection case, seen from a whole cell instead of a point.
It can discard cells for the direct sound, with the exceptions below. It
**cannot** discard cells for reflected sound: a reflection reaches cells that
are not visible from the source. And it never replaces the beam tree, as it
knows no paths.

#### Evidence from real maps

The links of five maps (`start`, `e1m1`, `e1m2`, `e1m3`, `e1m5`) can be rebuilt
from their planes and nodes alone: the polygon of each node plane is cut by its
branch and then by both subtrees. A temporary program over the public interface of
the package gives these same counts of leaves, portals and wall links; the tests of
the kernel must reproduce them.

| Map | Leaves | Portals | Wall links | Average PVS row |
|---|---|---|---|---|
| `start` | 1,128 | 3,194 | 5,362 | 112 |
| `e1m1` | 1,148 | 3,312 | 4,729 | 118 |
| `e1m2` | 1,109 | 3,213 | 4,952 | 98 |
| `e1m3` | 967 | 2,630 | 4,373 | 88 |
| `e1m5` | 932 | 2,483 | 4,409 | 63 |

- **The links are complete.** The area of the wall links, plus both sides of
  the portals between different contents, equals the area of the faces of the
  world in the file. Also cell by cell: the links of each cell, solid ones
  included, cover its walls, except the ones on the domain box, and the volumes of
  the cells add up to that box.
- **They are cheap.** The cells and links of one map take less than 0.1 s, with
  11,000 to 13,500 links, the ones between two solid cells included.
- **They agree with the PVS.** The two leaves of every portal between equal
  contents see each other, and no leaf sees another one that is not connected
  through such portals. No portal between different contents is in the PVS.
- **Beams agree too.** From 30 source positions, six per map, no direct beam
  reached a leaf outside the PVS of the source.
- **The cost grows fast.** Per source, the beam tree had 36 to 2,081 nodes
  without reflections, 577 to 20,250 with one and 4,291 to about 100,000 with
  two, without limits of length or attenuation. Two of the 30 sources reached
  the time limit with two reflections, so their real count is larger.

#### Differences that the design must resolve

1. **Solid space.** Quake merges all solid space in leaf 0. Transmission through
   a wall needs a cell for each solid branch, with its two sides.
2. **Water.** The PVS treats the surface of a liquid as opaque. For sound it is
   a link that reflects and transmits.
3. **Doors, lifts and other submodels.** They are not in the tree of the world:
   neither the PVS nor a beam finds them. The first version ignores them by
   name; a door that opens is a change of the scene.
4. **Visual detail.** The maps have thousands of faces, many of them coplanar
   pieces cut for their textures. Each piece multiplies the reflected beams.
   Acoustics needs merged and simplified surfaces (section 4), so for the same
   map it may need **another instance** of the same structure.
5. **Points on a plane.** The kernel has one rule: they are behind it. The
   collisions of Quake (`World::hullPointContents`) send them to the front, in
   their own code.
6. **Units.** Quake uses its own units; acoustics uses meters. The scale is a
   parameter of the adapter.

What is shared is the type of structure, and not always the same instance.
Doom's 2D BSP is a different structure and is not forced into this kernel.

### 5.2 Builder

Input: planar polygons (acoustic faces, or Quake structural brushes through
its adapter). Recursive binary splitting by candidate planes, following
[NAYL1993] heuristics adapted and measured on the corpus (section 6):
split-plane scoring balances cell count, link count and polygon splits, and
the chosen policy is recorded in the artifact. Splitting continues until no
input polygon intersects the interior of any cell. Output invariants, all
checked by a validator in tests:

- The computational domain is a bounded box, recorded in the artifact. Every
  cell is convex and cells tile the domain without overlap. "Exterior" is a
  classification over one or several convex cells, never a single assumed-
  convex exterior cell: the outside of a non-convex building is not convex.
  Domain-boundary facets terminate propagation; they are not links to an
  exterior cell. A point outside the domain is rejected by name, never
  clamped inward.
- An opening is the absence of an acoustic face; transparent portals are
  created by the subdivision, not declared as transparent faces.
- Every link is a convex polygon shared by exactly two cells, is homogeneous
  per side, lies in a single plane, and carries its payload per side, because
  the two sides can differ (material, contents, event).
- Adjacency is symmetric: if cell A lists link L to cell B, B lists L to A.
- Every input polygon is covered by links whose payload references it;
  coverage area matches the input within tolerance.
- Point location by BSP descent agrees with brute-force cell containment on
  random points, including points on planes (tie rule stated and tested).

Robustness is the risk: coplanar faces, T-junctions, cracks below tolerance,
sliver cells and near-degenerate splits. The builder uses the project's
exact-predicate experience from polygon triangulation where predicates
decide topology, states its epsilon policy in one place, and reports
rejected or repaired input by face id. A scene that cannot be subdivided
fails with a named reason; it never produces a quietly wrong subdivision.

### 5.3 Tables

Planes, BSP nodes (plane, children), cells (bounds, link range, payload
index), links (vertex range, node, cell pair, payload index), vertices.
Payloads are indices into consumer tables (Quake leaf contents, acoustic
link material/event), so the kernel tables are identical in shape for both
consumers. The tree has the first three; the links and the vertices are tables
beside it. A packer reads them all by index and writes the buffers of the GPU.

### 5.4 Reachability matrix

Two matrices, both bitsets with one row per cell, stored with the artifact:

- **Portal reachability** `R0`: cell B is reachable from cell A through a
  sequence of transparent/transmissive links whose portal sequence admits a
  non-empty beam (geometric feasibility, not mere graph connectivity). It has
  the shape of Quake's PVS, with "potentially audible without reflection" in
  place of "potentially visible", but not its values: liquids and doors
  differ (section 5.1). The PVS of a map is never loaded as `R0`.
- **Bounded acoustic reachability** `Rk`: cell B is reachable from A with at
  most k reflection/transmission events, path length at most Lmax and
  cumulative attenuation at most Amax, for the (k, Lmax, Amax) recorded with
  the matrix. Derived from beam-tree exploration or bounded graph search
  with beam feasibility; it is a conservative pruning device.

Semantics, with quantifiers: both matrices are **existential over endpoints**.
`R0[A][B]` is true iff there exist points in A and B joined by a beam-feasible
transparent portal sequence; `Rk[A][B]` likewise under its recorded bounds.
False therefore proves impossibility under those bounds; true only marks
potential. `BinarySpacePartitionReachability` gives `R0`, and it is such a superset.
For each link that can be crossed, it goes on through the links after it, and cuts
each one by the planes that separate the two before it ([TELL1991]). A
way that leaves nothing of a link is discarded. Measured in C++, in series:

| Space | Cells with air | Links crossed | Time | Pairs reached, of all |
|---|---|---|---|---|
| Rooms | 3 | 2 | < 0.1 ms | 9 of 9 |
| Maze | 78 | 79 | 8 ms | 772 of 6,084 |
| Floor | 195 | 159 | 28 ms | 2,767 of 38,025 |
| Suite | 118 | 271 | 0.26 s | 4,830 of 13,924 |
| Classroom | 137 | 360 | 1.0 s | 10,499 of 18,769 |
| Five maps of Quake | 932 to 1,148 | 2,390 to 3,116 | 9 to 37 s | 7 % to 10 % |

With random lines through the links of the environments, no pair that a line joins is
missing, and the pairs that no line proved are less than 0.5 %. In the maps, with the
links between equal contents, the average row has up to 0.8 leaves fewer than the one
of the PVS, and at most 22 pairs of a map (0.02 %) are not in the PVS: with a tolerance of 0.1 units
they are 4 or fewer, so nearly all of them go through openings thinner than that.

An implementation may store a conservative superset (for example
graph connectivity without beam feasibility) only if it declares itself as
one, with the extra true entries counted in the report.

Rules: a matrix may prune work (skip cells, sources or beam subtrees that
cannot contribute under the recorded bounds) and may answer design queries
(which seats can hear a stage source within k reflections), but it never
asserts that a concrete path to a concrete receiver exists; only path
generation asserts that. Pruning is gated by identical output with pruning on
and off. Symmetry is checked where the physics is symmetric and reported
where attenuation bounds break it. Matrix size is cells² bits; the report
states cells, matrix bytes and build time per corpus scene, and a scene whose
matrix exceeds a declared capacity is rejected by name with required versus
available bytes, not truncated. `R0` belongs to phase 2c; `Rk` is derived in
phase 3, because it depends on the beam exploration that phase builds.

### 5.5 Decoupling the BSP of Quake and moving it to Vitral

**Steps 1 and 2 are done.** The package is `spatialIndex/bsp`; its classes and its
rules are in section 5.6. What each side has is:

| In Vitral | In Quake |
|---|---|
| `BinarySpacePartitionTree`: planes, nodes with two children, leaves, boxes, parents, several roots; point location, sides of a box | `MapNode`: range of faces. `MapLeaf`: contents, marked faces, entity fragments, ambient sound levels |
| `BinarySpacePartitionElement`: typed index of a node or of a leaf | `VisibleLeaves`: marks of the frame, of the renderer |
| `BinarySpacePartitionCell`: the polyhedron of a node, of a leaf or of a solid branch. `BinarySpacePartitionSpatialIndex`: rays over the objects of the leaves | Nothing: the game does not need them |
| `BinarySpacePartitionLeafMatrix`, `BinarySpacePartitionLeafSet`: bits by leaf | `MapTreeLoader`: the adapter. It fills the package from the models of the file, which stay in hexViewer (`QuakeMapNode`, `QuakeMapLeaf`, `QuakeMapPlane`), opens the runs of zeros and sets the "everything visible" row of leaf 0 |
| | `ClippingHull`: the trees of the collisions. They only take the planes from the tree |

The rows of the PVS that Quake reads equal the ones of the file bit by bit, in all
its maps, and its golden output did not change.

**Is the package ready for the links and beams of [FUNK1998]?** Yes as a base: the
tree, the cells and the use as a `SpatialIndex` do not change, and what is missing
is added beside them. A temporary program made the links and traced beams with the
public interface alone:

| Check | Result |
|---|---|
| Room of six walls: cells, links | 7 and 18, as in table 1 of [FUNK1998] |
| Room: beams with 0, 1, 2 and 4 reflections | 1, 7, 37 and 473, as in its table 2 |
| Room: paths with up to 4 reflections, 300 random pairs of source and receiver | The number and the lengths of the method of images, in all of them |
| Wall between two rooms, with its own cell | One path if the beam goes through walls, none if not |
| Five maps of Quake | The counts, areas and agreement with the PVS of section 5.1; no direct beam reaches a leaf outside the PVS |

The classes of the package give the same room and the same counts of the five maps,
and the area of the faces of each map with an error below 0.00001%. For the
environments of the tool, with each wall as one polygon and with its two
faces (the validator finds no problem in any of them):

| Environment | Polygons | Cells | Links | Open links | Same four, walls with two faces |
|---|---|---|---|---|---|
| Box | 6 | 7 | 18 | 12 | 12, 13, 48, 24 |
| Rooms | 20 | 17 | 56 | 34 | 26, 23, 101, 48 |
| Suite | 354 | 288 | 1,410 | 751 | 402, 314, 1,651, 780 |
| Maze | 494 | 366 | 1,619 | 1,024 | 716, 534, 2,763, 1,386 |
| Floor | 1,213 | 796 | 3,583 | 2,159 | 1,267, 725, 3,653, 1,813 |
| Classroom | 368 | 353 | 1,561 | 551 | 381, 372, 1,679, 581 |
| Office | 65 | 66 | 306 | 145 | 77, 73, 363, 155 |

They take less than 0.03 s each. [FUNK1998] has 12 cells and 43 links in its
Rooms, 98 and 581 in its Suite: its polygons are not published, so the models are of
the same kind and not the same.

| What [FUNK1998] needs | State | Where it goes |
|---|---|---|
| Convex cells, point location | Done | `BinarySpacePartitionCell`, `findLeaf` |
| Polygon of a plane inside a cell | Done | `getSection` |
| Clip of polygons | Done | `ReentrantPolygonClipper::clipToHalfSpace`, for the links and the beams (see "The polygon clipper" below) |
| Links between cells | Done | `BinarySpacePartitionLinks`, beside the tree: for each link its polygon, its node, its two leaves and the polygons that cover it; for each leaf, its links |
| An identity for each solid cell | The links refuse a tree without it | The reader or the builder adds a leaf for each solid branch. The tree with one shared leaf, as the one of Quake, stays as it is |
| Opaque or transparent, material, by side | To be done | Tables of the program, by the index of the link or of its polygons |
| Builder for polygons | Done | `BinarySpacePartitionPolygonBuilder`. `_BinarySpacePartitionBuilder` is only for boxes |
| Beams, beam tree, beams of each cell | To be done | The auralizer: they depend on the source, and are not part of the package |

#### The polygon clipper

**`ReentrantPolygonClipper` is the clipper of the links, the builder and the beams.**
It is the algorithm of [SUTH1974b], in
`geometricProcessing/polygonClippers/convexPolygonClipper`. What it cuts and what it
gives are convex polygons in space, in `double`, without a limit of corners, and it
is the one that `BinarySpacePartitionCell` uses, so the links and the cells agree.

| Step | Operation | Clipper |
|---|---|---|
| Section of a node plane in its cell | The square of the plane by each wall | `getSection`, which uses `ReentrantPolygonClipper` |
| 2c1: links | The section goes down both subtrees: two calls at each node, with the plane and with its opposite | `ReentrantPolygonClipper::clipToHalfSpace` |
| 2c3: a face that crosses a plane of the tree | The same two calls | `ReentrantPolygonClipper::clipToHalfSpace` |
| 2c3: a link that a face covers in part | For each edge of the convex face, the plane that contains it and the normal of the link: the outer part is a transparent link, and the inner part goes on to the next edge. The last inner part is the opaque link | `ReentrantPolygonClipper::clipToHalfSpace` |
| Beams, `R0`, `Rk` | The link by each side plane of the beam; the corners that remain and the apex make the new beam | `ReentrantPolygonClipper::clipToHalfSpace`, with the tolerance of the beams |
| Simplification: coplanar faces with the same material | Union in the coordinates of the plane | `WeilerAthertonPolygonClipper::unionPolygons`. The result can be concave or have holes, so it is divided into convex faces before the builder |
| Tests of 2c3: covered area | Intersection, by a different algorithm | `WeilerAthertonPolygonClipper::clipPolygons` |

`WeilerAthertonPolygonClipper` does not divide the links, because a link has to be
convex. A temporary program covered in part about 20,000 random convex links of up
to 6 m with random convex faces:

| | `ReentrantPolygonClipper`, by the edges of the face | `WeilerAthertonPolygonClipper` |
|---|---|---|
| Transparent part | Always convex pieces | Not convex in 77% of the cases; with a hole in 26% |
| Pieces of a link | 5 on average, 9 at most | They need another division |
| Tolerance | A length, chosen by the caller | A fraction of the diagonal of both operands, chosen by the caller; here the default one, 0.0001 |
| Largest error of area | 1e-14 m² with a tolerance of 0.000001; 0.002 m² with 0.001 | 0.0015 m² |
| Time of a case | 6 µs | 39 µs |

If the last inner part is empty, the face does not cover the link: the cuts are
discarded and the link stays whole. Otherwise each face would divide links that it
does not touch, and each piece multiplies the beams. A concave face is divided into
convex ones first.

The others are not for this: `ConvexWindowPolygonClipper` and `BoxPolygonClipper` are
for the screen, with 10 corners at most; `HomogeneousPolygonClipper` clips to the view
volume, without tolerance; `PlanarPolygonClipper` works in 2D, with the needs of its
callers; and `ReentrantPolygonClipper::clipByPlane` has no tolerance, so it leaves
polygons without area.

Rules for these additions:

- **Nothing of what exists changes its interface or its results.** The game of Quake
  uses the tree, the elements, the sets and the matrices, and neither the cells nor
  the index.
- **The link names its node**, and not only its plane, because several nodes can
  have the same plane. The wall of a cell has the index of the plane alone.
- **Tolerance.** It is a length, and the clip discards polygons thinner than it, so a
  narrow beam can disappear: in the room in meters, with 0.001, 33 beams of 141,900 were
  lost with four reflections, and with 0.000001 none. No path was lost. The
  tolerance of the beams is a parameter apart from the one of the cells, and what is
  discarded is counted.
- **The beam planes are unit planes through the apex**, and are not planes of the tree.

**Step 3: extend, in Vitral, in three gated sub-steps.** Quake does not need
any of them to run, and does not pay for them.

- **2c1, links from an existing tree.** Done (`ofTree`). For each node, the section of
  its plane in its cell goes down the front subtree, and each piece goes down the back
  subtree; each final piece is a link between two leaves. A piece that is on
  the plane of a node below goes only to the side where the space of its branch is, so
  no link is repeated. For a map, the adapter makes another tree with a leaf for each
  solid branch, since a link needs the identity of both sides. To be done: the
  five maps of section 5.1 as a test of the Quake program, which has the files, with
  the agreement with the PVS.
- **2c2, solid and exterior identity.** Done. A tree with a shared leaf is refused.
  `AcousticSpace` (C++) has the kind of each cell, over convex cells inside the
  bounded domain (section 5.2), as the backend of the interiors gives it in
  `bsp.json`; `AcousticSpaceValidator` compares the kinds with the polygons: what
  is open joins equal kinds or is an opening to the outside, what is behind a polygon is
  solid, and what touches the sides of the domain is outside. Without the outer side
  of the walls, a cell can have a wall and the outside, so transmission needs a space
  with whole walls. The tests cross the wall between two rooms, and walk the outside
  of a building, which is not convex.
- **2c3, links of general polygons, and `R0`.** Done (`ofSubdivision` and
  `BinarySpacePartitionReachability`, section 5.4): a link is divided by the edges of each
  polygon that covers only part of it ("The polygon clipper"), so each one is
  entirely open or covered by the same polygons. To be done: the builder policy
  recorded in the artifact, when its persistence exists (section 4.3).

**Acoustic simplification gate, before beam tracing on real maps.** The
beam-node counts of section 5.1 (about 100,000 nodes at two reflections,
unbounded, on visual-detail maps) make simplification a precondition, not an
optimization: coplanar merging, material assignment by contents, named
exclusion of submodels/doors, and termination bounds are applied to at least
one Quake map, with cells, links and beam nodes reported before and after.
Phase 3 does not start on map-scale scenes until that table exists.

A PVS computed by the kernel is compared with the one of the file, but is not
required to be equal: the original tool is not here, and its result is not even
exactly symmetric. Each difference is explained.

hexViewer is the visual check of each step. Its views are in TypeScript, where
`QuakeMapCell` computes the cell of a leaf, and they keep their code until the
C++ implementation is complete. `BinarySpacePartitionCell` gives the same walls as
it in the 44,531 cells of the 21 maps of the shareware pack: all their nodes,
leaves and solid branches. A view of
the links of a cell, and later one of the beams of a source, are its natural
extensions.

### 5.6 How to use the package `spatialIndex/bsp`

The center of the package `vsdk/toolkit/environment/geometry/spatialIndex/bsp` is a
tree that divides space with planes, and nothing more. What is in a leaf is beside
the tree, and there are two ways to see it:

- **A volume**: the convex cell of the leaf, for a program with a BSP of its own (a
  game with compiled maps, a hidden surface algorithm, a beam tracer), which
  replaces its geometry with the package and keeps only its data.
- **A list of objects**: the ones that touch the leaf. With it the tree is a
  `SpatialIndex`, as the hierarchy of boxes and the grid.

The same tree can be used in both ways at once. The package exists in the Java,
C++, Turbo C++ and TypeScript ports. The examples here are in C++.

| Class | What it is |
|---|---|
| `BinarySpacePartitionTree` | The whole interface: construction, planes, structure, and queries of points and boxes |
| `BinarySpacePartitionElement` | How a program names a node or a leaf: its kind and its index, or no element. A value of the size of an `int` |
| `BinarySpacePartitionCell` | The convex polyhedron of a node or of a leaf, with the plane of each wall |
| `BinarySpacePartitionLeafObjects` | The list of objects of each leaf, by their boxes |
| `BinarySpacePartitionSpatialIndex` | The tree with those lists as a `SpatialIndex`: the closest object that a ray hits, or any one |
| `BinarySpacePartitionLeafSet` | A set of leaves, one bit for each one |
| `BinarySpacePartitionLeafMatrix` | A relation between leaves: a `BinarySpacePartitionLeafSet` for each leaf |
| The ones whose names start with `_` | Internal: no program includes them |

**When to use it.** For space that is divided by planes and does not change, when
the program asks where a point is, what a box touches, or in which order things
are seen. For rays alone, `BinnedSahSpatialIndex` is faster and is made sooner: the
index of this package is for a program that has the tree already, or that asks the
tree other things too. The 2D BSP of Doom is another structure
(`environment/geometry/doom`).

**Construction.** Planes, nodes and leaves are added in any order, and each
`add...` returns the index of what it adds. A node can name children that are not
there yet. `finish` checks everything and computes the parents: from then on the
tree does not change, and several threads can read it.

```cpp
BinarySpacePartitionTree tree;
const int wall = tree.addPlane(InfinitePlane(1, 0, 0, -4));   // x = 4
const int floor = tree.addPlane(InfinitePlane(0, 0, 1, 0));   // z = 0
// The node 0 is the root. In front of the wall, the leaf 0; behind it, the node 1
tree.addNode(wall, BinarySpacePartitionElement::ofLeaf(0), BinarySpacePartitionElement::ofNode(1), bounds);
tree.addNode(floor, BinarySpacePartitionElement::ofLeaf(1), BinarySpacePartitionElement::ofLeaf(2), bounds);
for ( int i = 0; i < 3; i++ ) {
    tree.addLeaf(leafBounds[i]);
}
tree.finish();
```

- The tree copies the planes that it receives, and deletes its copies. It cannot
  be copied: its owner keeps a pointer, and the others borrow it.
- `finish` throws `java::IllegalArgumentException` with an index that does not
  exist, a node with two parents, a cycle, or a node 0 that is not a root. A tree
  that is rejected is deleted. A reader of files needs no other check of the
  structure.
- A builder that splits space recursively numbers a node when it decides to split,
  beginning with 0 for the root, and adds the nodes in that order.
- Rigid parts that move (doors, lifts) are more trees over the same tables. Their
  roots are the nodes without a parent, and the program keeps them. `getRoot()`
  is the root of the first one.

**Queries.**

| Question | Answer |
|---|---|
| Leaf of a point | `findLeaf(point)`, or `findLeaf(point, root)` in another tree |
| Side of a point | `getPlaneOf(node).pointDistance(point) > 0` is the front |
| Side of a box | `getSidesOfBox(node, box)`: `FRONT`, `BACK`, or both bits |
| Structure | `getRoot`, `getChild(node, side)` with 0 for the front, `getParent`, `getBounds` |

One rule holds for all of them: the front is the side that the normal points to, a
point on a plane is behind it, and a box that only touches a plane is on the side
where the box is. A program with another rule keeps it in its own code, with
`pointDistance`, and does not change the package.

A walk is a recursive function of the program. This one visits the leaves from
front to back, and it is enough for the painter's algorithm (visiting the other
side first) and for hidden surfaces:

```cpp
void visit(const BinarySpacePartitionTree &tree, const BinarySpacePartitionElement &element, const Vector3Dd &eye)
{
    if ( element.isLeaf() ) {
        drawLeaf(leaves.get(element.getIndex()));     // A table of the program
        return;
    }
    const int side = tree.getPlaneOf(element).pointDistance(eye) > 0 ? 0 : 1;
    visit(tree, tree.getChild(element, side), eye);
    drawFacesOnPlane(nodes.get(element.getIndex()));  // Another table of the program
    visit(tree, tree.getChild(element, 1 - side), eye);
}
```

**Cells.** The convex cell of a leaf is implicit in the tree: the half-spaces of its
branch, going up with `getParent`. The box of a leaf can be larger than its cell.
`BinarySpacePartitionCell` makes the polyhedron: it starts with the box of the root,
and each plane of the branch cuts it.

```cpp
const BinarySpacePartitionCell cell = BinarySpacePartitionCell::ofElement(tree, leaf, 0.001);
for ( int i = 0; i < cell.getWallCount(); i++ ) {
    // Counterclockwise from out of the cell. The plane is NO_PLANE in the sides of the box
    drawWall(cell.getWallPolygon(i), cell.getWallPlaneIndex(i));
}
```

- The tolerance is a length in the units of the scene: 0.01 is good for the maps of
  Quake, and too much for a room in meters. A cell thinner than it is empty.
- When several nodes share a leaf, as the only solid leaf of a map of Quake, that
  leaf is not a convex cell, and only one of its nodes is its parent. Each solid
  branch is `ofElement(tree, node, tolerance).cut(tree, node, side)`.
- To make all the cells, go down the tree and cut the cell of each node with `cut`:
  each cell costs one plane, and not all the ones of its branch. The largest maps
  of the pack of Quake take less than 0.1 s.
- `getSection(plane)` is the part of a plane inside a cell: the first step to find
  the links of a node.

**Links.** They are the parts of the boundaries between leaves.

```cpp
const BinarySpacePartitionLinks links = BinarySpacePartitionLinks::ofSubdivision(subdivision, polygons);
for ( int i = 0; i < links.getLinksOf(leaf).size(); i++ ) {
    const BinarySpacePartitionLink &link = links.getLink(links.getLinksOf(leaf).get(i));
    // link.isOpen(), link.getPolygons(), link.getOtherLeaf(leaf), link.getCorners()
}
```

- `ofTree(tree, tolerance)` is for a tree without polygons, as the one of a map: all its
  links are open, and the program knows by its leaves which ones are walls.
- The corners are counterclockwise from the front of the plane of the node, where the
  leaf 0 of the link is. The plane is the one of `getNodeIndex()`.
- A link that several polygons cover names all of them. A side of a polygon is not in
  the link: the program compares the normal of the polygon with the one of the node.
- The sides of the domain are not links, so a polygon on one of them has none, and the
  validator says it: the domain is larger than the scene.
- `BinarySpacePartitionLinkValidator` finds the links that are out of their cells, the
  walls and polygons whose area the links do not complete, and the links covered
  only in part.

**Direct reach.** The leaves that a straight line can join, through the links that the
program gives: the open ones, or also the ones that the sound goes through.

```cpp
java::ArrayList<int> ways;                                               // Indices of links
const BinarySpacePartitionLeafMatrix reach =
    BinarySpacePartitionReachability::findReachable(tree, links, ways, tolerance);
```

- A false is a proof: no line wider than the tolerance joins the two leaves. A true only says
  that no plane discarded it. The matrix is symmetric, and each leaf reaches itself.
- The cost grows with the links that are crossed: leave out the ones that do not matter, as
  the ones outside a building or inside its walls.

**Lists of objects.** `BinarySpacePartitionSpatialIndex` receives a box for each object
(six numbers, in the order of their indices), and the program gives the exact test
of a ray and an object, as with any other `SpatialIndex`.

```cpp
const java::ArrayList<int> unbounded;                                    // The objects without a box
const BinarySpacePartitionSpatialIndex overTheMap(tree, boxes, unbounded);  // With the tree of the program
const BinarySpacePartitionSpatialIndex alone(boxes, unbounded);             // With a tree made for the boxes
SpatialIndexWorkspace workspace(overTheMap.getWorkspaceSize());          // One for each thread
const SpatialQueryResult hit = overTheMap.query(ray, 0, 1e30, SpatialQueryMode::CLOSEST_HIT, test, workspace);
```

- `getObjects()` gives the lists, for other questions than rays: the objects that
  can be seen from a leaf are the ones in the lists of its row of the matrix.
  `BinarySpacePartitionLeafObjects` also works alone, without the index.
- An object that touches several leaves is in the list of each one, and a query tests
  it once.
- Each node that shares a leaf has a list of its own: `getList(node, side)` says which
  one. The list of the leaf is that of its parent.
- The tree does not change when the objects move: only the lists are made again.
- The tree made for the boxes has planes across the axes, where the surface area
  heuristic says. It does not follow the polygons: for that there is
  `BinarySpacePartitionPolygonBuilder`.

With the 42,398 faces of the 21 maps of Quake as objects, and 63,000 rays from inside:

| Index | Made in | A ray | Tests of a ray |
|---|---|---|---|
| Linear | | 78 µs | 2,019 |
| BSP of the maps | 84 ms | 4.4 µs | 42 |
| BSP made for the boxes | 601 ms | 1.6 µs | 5 |
| `BinnedSahSpatialIndex` | 43 ms | 0.9 µs | 3 |

The planes of a map follow its walls, but its cells are large and have many faces:
it is good to have no second structure, not to have the fastest rays.

The box of a bounded object has to be finite. An object with an infinite coordinate
goes in the list of the unbounded ones: the builder for boxes does not check it, and
its result is not defined.

**Planes.** They are the `InfinitePlane` of Vitral, with the coefficients as they
were given.

- `InfinitePlane(a, b, c, d)` is `ax + by + cz + d = 0`. A program that keeps the
  distance to the origin (`n . p = distance`) gives `d = -distance`.
- `getCoefficients()` and `getConstantCoefficient()` return the same bits.
  `getNormal()` and `signedDistance()` normalize: they cost a square root, and can
  move the last bit of a golden.
- `pointDistance()` is `n . p + d` without normalizing. It is a distance only if
  the normal is a unit vector: a program that uses it as a length (acoustics)
  gives unit normals.

**Data of the program.** It stays in tables of the program, by the index of the node
or of the leaf, and never in subclasses nor in the package. This is what each
part of a classic BSP in C becomes:

| In C | With the package |
|---|---|
| A pointer to a node that can be a leaf, a negative number for the contents | `BinarySpacePartitionElement` |
| Plane with a type for the axes, `BoxOnPlaneSide` | `InfinitePlane`, `getSidesOfBox` |
| Contents, faces, sounds, entities of a leaf | A class of the program for each leaf, in a table |
| Faces on the plane of a node | A class of the program for each node, in a table |
| Marks of the frame (`visframe`) | A class of the renderer, with a mark for each node and leaf |
| Compressed visibility (PVS) | `BinarySpacePartitionLeafMatrix`, filled by the reader, which opens the runs of zeros |
| Trees already grown by the size of a body (clipping hulls) | They stay in the program. They take the planes from the tree with `getPlane(index)` |

**Relations between leaves.** The matrix does not know what it means: visibility,
adjacency, reach of the sound. That is why it is not in the tree, which can have
several. `add(a, b)` does not add `(b, a)`. A step of reach is `addAll` with the
rows of the leaves that were reached. It takes a bit for each pair of leaves: with
`n` leaves, `n * n / 8` bytes. A program with a limit of memory checks it before.

**In the auralizer** the package is the subdivision, and what is acoustic is added
around it (sections 5.2 to 5.4). `AcousticSpaceReader::read` gives an `AcousticSpace`
from a `bsp.json`: `getKind(cell)`, `isSolid(cell)`, `findCell(point)`, which refuses a point out of
the domain, `listAirWays()` and `findDirectReach()`.

- The cell of a source and of a receiver is `findLeaf`.
- `BinarySpacePartitionPolygonBuilder` makes the tree of the polygons. It gives each
  solid cell its own leaf, so that a wall has two sides, and exterior cells
  their own leaves inside the bounded domain; there is no single exterior
  leaf. A leaf shared by several nodes, as Quake's solid leaf 0, is not a
  convex cell and has no single parent: acoustic code must not treat it as
  one.
- The links are beside the tree, and what each one does to the sound is in tables of the
  auralizer, by its index.
- The matrices of reach are each one a `BinarySpacePartitionLeafMatrix`. A PVS of a
  game is not one of them.
- The packing for a GPU and the persistence read the tables with the counts and the
  accessors, from which an equal tree can be made again.

**Gate of the adoption.** Goldens with AE = 0, and for each file of the corpus: the
leaf of many points, with whole coordinates so that some are on a plane, equal to
the one of the old descent; the planes and boxes of the file, exact; and all the
bits of the matrix. The speed is measured before and after: the walks are hot loops. The example is Quake (`MapTreeLoader` fills the package from the models
of the file, `MapNode` and `MapLeaf` have the data of the game, `VisibleLeaves` the
marks of the frame).

## 6. Corpus, oracles and golden output

The corpus is made with the tool of the interiors, so that each scene can be seen,
changed and heard in the same place. Its scenes are environments of the tool (Box,
Rooms, Suite, Maze, Floor, Classroom, Office), with materials, sources and
receivers inside. The small ones are in the repository, in
`java/testsuite/Tools/ArchitecturalInteriorSpaceBackend/etc/fixtures`; the tests of the
auralizer in C++ read their divided spaces, with whole walls, in `etc/acoustics`
(Box, Rooms and Office), and a test of the backend checks that it still writes those same
files. There, Box and Rooms also have their environment with sources and a head, and
`box.direct.wav` is the golden sound of the box without reflections. They cover:

1. **Box**: rectangular room, one source, several listener positions.
   Oracle: analytic image-source solution; the beam-tracing path set must
   equal the image-source path set up to the stated order, path by path
   (event sequence, length, gain), not merely sound similar.
2. **Two rooms with a door**: transmission through the opening, occlusion
   beside it, listener crossing the doorway.
3. **Suite, Maze, Floor**: layouts of many rooms in the spirit of the
   paper's test models, scaling cells, links and beam-tree nodes.
4. **Classroom and Office**: rooms with furniture, the daily case. **Hall**: a larger architectural scene (concert-hall-like shoebox with
   balcony or equivalent) for performance and report tables; no analytic
   oracle, gated by invariants, reciprocity and frozen golden output.
5. **Quake corpus maps** for the extraction gate of section 5.5, kept with
   the Quake program, not copied into Vitral; plus one acoustically
   simplified map with before/after counts for the simplification gate.
   Every corpus case carries a manifest: scene hash, materials, source and
   receiver placements, sample rate, reference pressure at full scale,
   clipping count, and the bounds under which its goldens were produced.

Golden artifacts per scene, in order of strictness: subdivision statistics
(cells, links, matrix bytes), beam-tree node counts per source and order,
exact path list (canonical event sequence, length and gain within stated
tolerance), impulse-response taps (fractional delay and gain per ear), and
binaural WAV. CPU serial and parallel must match exactly; GPU `float` is
compared with frozen tolerances set after one reviewed difference, with
`double` as the validation mode that must approach the CPU result.
Reciprocity is checked on propagation only: swapping source and receiver
positions gives the same path lengths and propagation gains, with source
directivity, receiver pattern and calibration excluded, because those are not
symmetric and a gate over them would be false as stated. Energy decay and
RT60 estimates, and absence of NaN/clipping are checked on every corpus
scene. Listening impressions are reported, never used as a
gate.

Canonical path identity is the ordered sequence of link ids and event kinds
(reflection/transmission), with a stated deduplication rule for receivers on
beam or link boundaries: a path found through two adjacent links at a shared
edge is emitted once, by the rule, and the corpus contains a case that
exercises it.

## 7. GPU expression (phase 6, after CPU acceptance)

### 7.1 What goes to the device

- **Path generation**: beam-containment tests for the receiver cell's beam
  nodes, path reconstruction and tap generation over flat tables.
  Embarrassingly parallel; deterministic compaction and ordering of paths;
  no floating-point atomics in impulse-response accumulation (per-receiver
  gather in path order).
- **Synthesis**: convolution for many sources/receivers offline; real-time
  use only if measured latency and transfer costs beat CPU at the stated
  channel counts.
- **Beam-tree construction**: only if phase 5 profiling shows it dominates
  and a wavefront-by-depth design with queues and compaction is prototyped
  against the CPU tree node-for-node. Irregular clipping and variable beam
  size make this a research step, not a port.
- **BSP construction**: stays on CPU.

### 7.2 Options and precision

Each stage has its own options and defaults, documented once with the
existing `--gpu-*` family: `--gpu-auralizer-paths`,
`--gpu-auralizer-convolution`, each with its precision option; shared
`--gpu-device` and `--gpu-memory-limit`. Renaming or adding options never
changes an existing default. `float` is the production precision; `double`
exists to separate rounding from error, as in the Vulkan raytracer. Beam
half-space counts and path counts have declared capacities; exceeding one
rejects by name with required versus available, before allocation.

### 7.3 Residency

Two first-class routes over the same table layout: results transferred back
to CPU (paths, impulse responses, WAV through existing persistence) or kept
resident for the next device stage (synthesis, later Stage 2 decoding).
Upload, compute and readback are timed separately; peak host and device
memory are both reported, device memory from the tracked allocator with
vendor tools as corroboration.

## 8. Stage 1 phases and gates

Every phase: C++ port only; compiles with no errors and no warnings; unit
tests for new classes in `base/src/test` folders mirroring `src/main`;
corpus gates as stated; performance table before/after where the phase
changes performance; progress table (finished / in progress / pending) at
phase close. A gate applies only to the port and stage in course: later
ports, Stage 2 and GPU are not run during CPU phases because a table lists
them. Baseline failures found in phase 0 are quarantined by name and the
gate becomes "no regression against baseline" for those, never a silently
lowered bar.

- **Phase 0 — Inventory and baseline.** Check section 5.1 and the table of
  section 5.5 against Quake and hexViewer as they are once finished; inventory
  existing BSP/portal code in Vitral
  (including Doom maps); verify audio adapters, including whether Core Audio
  builds and plays on a Mac; record build/test baseline, corpus scenes and
  oracle implementations; add the companion references of [FUNK1998] to the
  bibliography. Deliverable: inventory report with counts and the exact
  extraction seam for section 5.5. No behavior changes.
- **Phase 1 — Contracts and prepared scene.** Done: the data model, the
  prepared scene, and the direct sound to a binaural wave file (section 3.7), with
  the tests of section 3.1 on physical units and the golden sound of the box.
- **Phase 2 — Convex-cell BSP kernel.** 2a, decouple in Quake, and 2b, move to
  Vitral, are done and are not re-executed. 2c extends in three gated
  sub-steps (section 5.5): 2c1 links from an existing tree with validator, done;
  2c2 solid/exterior identity, done; 2c3 links of general polygons and `R0`, done.
  Then the acoustic simplification gate of section 5.5. This phase is the
  center of Stage 1. It does not depend on phase 1. Kernel-package extensions
  follow the parity rule of decision 10.
- **Phase 3 — Beam tree (serial).** Beam representation as apex plus
  half-spaces; clipping of the links with `ReentrantPolygonClipper`
  (section 5.5), mirroring at reflecting links,
  transmission through transparent/transmissive links; termination by
  order, length and attenuation; per-source tree with cell back-pointers.
  Gate: node counts and beam geometry against hand-computed small scenes;
  box-scene beams contain exactly the image-source regions. This phase also
  derives `Rk` (section 5.4), which depends on beam exploration, and gates
  pruning by identical output with pruning on and off.
- **Phase 4 — Path generation and binaural auralization.** Receiver cell
  lookup, beam containment, path reconstruction and validation, canonical
  identity and deduplication, impulse response with fractional delays,
  convolution, offline binaural WAV. Gates: box oracle path-for-path,
  two-rooms transmission/occlusion cases, reciprocity over propagation only
  (section 6), golden WAV on the
  whole corpus.
- **Phase 5 — Parallel CPU and visualization.** Deterministic parallel path
  generation (and beam construction if profiling warrants) with output
  identical to serial; debug visualization of cells, links, beams, paths
  and impulse response in the offline example or Scene Editor, scripted to
  terminate by itself for test harnesses. Performance report per corpus
  scene: subdivision, beam tree, path generation and synthesis times;
  cells, links, matrix bytes, beam nodes, paths found; peak memory.
- **Phase 6 — Vulkan path generation and synthesis.** Section 7, gated
  against CPU golden output with frozen tolerances and `double` validation;
  no silent fallback; capacity rejections tested. Metal is a later phase
  with the same tables and gates, opened by committee decision.
- **Phase 7 — Stage 1 acceptance and documentation.** Full corpus report;
  README component D and connector 4 updated to what now exists;
  `doc/features.md` gains the auralization row with honest per-port status
  (C++ present, others absent); `doc/audio.md` gains the propagation and
  synthesis sections; this plan archived in `doc/agents/`. Stage 2 remains
  unimplemented until the committee reopens it.

Extensions after Stage 1, each its own phase and gate, in dependency order:
frequency-dependent and angle-dependent materials with per-band filters;
source directivity; diffraction at edges; diffuse reflection and late
reverberation tail; moving sources (rebuild, interpolation or bidirectional
beam tracing, named as the new method it is); HRTF binaural rendering.
None of these may change Stage 1 golden output in its faithful mode;
approximation modes are compared separately so they cannot mask regressions
in the exact mode.

## 9. Stage 2 — Variable reproduction setups (specified, not implemented)

Stage 2 begins only after Stage 1 acceptance (phase 7) and a committee
decision. It is specified here so Stage 1 contracts carry the right
identities, poses, directivity and frequency-response data. An agent
executing Stage 1 does not write Stage 2 code.

### 9.1 Setups as data

A `ReproductionSetup` (section 3.3) describes any of: one loudspeaker;
headphones (two drivers in the head frame); two free loudspeakers anywhere
in the room; 5.1; 7.1; arbitrary N up to laboratory arrays (e.g. 256).
Presets instantiate data; no decoder branches on preset names. Every
transducer carries id, pose, directivity, complex frequency response with
measurement provenance, calibration and output assignment. The listener's
head pose in the physical room is a first-class, time-varying input; ear
positions derive from it. When head or transducers move, relative geometry
and decoder coefficients are recomputed and crossfaded; stale coefficients
are never played in silence.

### 9.2 Decoders by setup, declared as capabilities

- Headphones: binaural HRTF rendering from acoustic paths, with head
  tracking; driver-to-ear transfer included in calibration.
- Two free loudspeakers: stereo decoding with optional crosstalk
  cancellation (XTC) computed from measured/declared transducer and head
  geometry; XTC filter design states its regularization and robustness to
  head movement.
- 5.1 / 7.1 and moderate arrays: VBAP or Ambisonics decoding from path
  arrival directions, with per-transducer delay/gain/EQ calibration and
  bass management to the subwoofer.
- Dense laboratory arrays: wave-field synthesis or pressure-matching/
  beamforming decoders become candidates; the choice is made by measured
  reproduction error over a listening area, not by preference. Aliasing
  frequency, array geometry and listening-area size are reported with every
  result.
- One loudspeaker: mono rendering with declared downmix law; directionality
  claims are not made for it.

- Virtual microphones to loudspeakers, one to one or by a matrix: section 3.5,
  with the treatment of the room that was chosen. It works with any number of
  loudspeakers, and is the first one that the audio track tries.

Decoder selection is a capability axis like section 2.3: a setup whose
geometry cannot support the requested decoder (listener outside the
loudspeaker hull for VBAP, array too sparse for WFS at the stated frequency)
is rejected by name with the reason.

### 9.3 Localization of physical transducers (AprilTag)

Free loudspeakers may be located by fiduciary markers (AprilTag) attached to
each enclosure. The adapter is outside the acoustic kernel: marker id maps
to transducer id through a declared table; marker pose in camera frame is
transformed to room frame through a calibrated camera pose; the
marker-to-acoustic-center transform per transducer model is calibration
data, not a constant in code. Every pose carries timestamp and covariance;
occluded or stale markers degrade the setup state explicitly (hold last
pose with stated age, or mute the transducer, by configuration), never
silently. Manual pose entry with the same data model is always available;
AprilTag is one pose source among others (motion capture, measurement,
declared preset geometry).

### 9.4 Networked arrays and synchronization

A laboratory array distributes transducers over output nodes (e.g. 32 nodes
× 8 channels). The experiments of section 10 measure what common computers reach
without these mechanisms. Requirements, gated before any claim of synchronization:

- One sample clock domain: PTP-disciplined or word-clock distributed;
  each node's clock offset and drift are measured and reported, with a
  stated maximum inter-node sample skew (target: sub-sample at the working
  rate) verified by loopback measurement, not by configuration belief.
- Timestamped start: all nodes begin the same sample at the same scheduled
  time; per-node and per-channel latency (device, buffer, network) is
  measured and compensated in the calibration delays.
- Streaming with jitter buffers sized from measured network behavior;
  underrun, clock loss or node failure produces a named fault and a safe
  state (fade to silence on affected transducers), never unsynchronized
  continuation.
- Deterministic channel mapping: transducer id → node → device → channel
  is data, verified by an identification procedure (per-transducer test
  signal with measured or operator-confirmed response) before a session.
- Safety: per-transducer and global SPL limiting, watchdog silence on
  control-link loss, and gain staging that cannot clip the summed array
  into distortion without reporting it.

### 9.5 Professional use cases and validation

The subsystem serves concert-hall and opera designers, large-event sound
engineers and audio-device manufacturers, not only entertainment playback.
That imposes, in Stage 2:

- **Traceability**: every result records scene hash, material data and
  provenance, source/receiver/transducer calibration, band set, propagation
  parameters, software version and random seeds where applicable. A result
  that cannot be reproduced from its record is not a measurement.
- **Acoustic metrics**: impulse responses exportable in open formats;
  RT60, EDT, C50/C80, D50 and STI computed per receiver with stated band
  definitions, comparable against measured impulse responses from real
  halls and devices.
- **Validation against measurement**: corpus includes at least one space or
  device with measured impulse responses; simulation error is reported per
  band and metric with uncertainty, including where geometric acoustics
  stops holding (below the Schroeder frequency, modal behavior dominates
  and the model must say so).
- **Device testing**: a modeled loudspeaker or microphone (section 3.3)
  placed in a virtual space must reproduce its measured anechoic behavior
  within stated tolerance before in-room predictions are trusted.

### 9.6 Stage 2 phase sketch (to be planned in detail when opened)

Multichannel float mixer and calibration chain; head/transducer/setup model
with presets as data; VBAP/Ambisonics decoding; HRTF binaural with head
tracking; AprilTag pose adapter; XTC for two free loudspeakers; networked
nodes with synchronization gates; dense-array decoders; professional
metrics and measurement validation. Each with offline golden output before
live operation, as in Stage 1.

## 10. Audio track: experiments with a network of loudspeakers and microphones

### 10.1 Goal and scope

Several common computers, each one with its loudspeakers or microphones, play
sounds that must be heard at chosen times, as if one system played them all.
The question is **how well this can be controlled** without any real-time
mechanism: neither the network, nor the operating systems, nor the audio paths
guarantee a time. The system must behave like a distributed real-time operating
system, and measure how far it is from being one.

- **Latency is not a goal; alignment is.** The whole system goes at the pace of
  its slowest path. A constant delay of seconds is acceptable. A delay that
  varies and is not known is the enemy.
- **The sound does not travel through the network.** The `.wav` files are
  copied to every computer before the session. The network only carries
  commands, times and measurements.
- **The microphones are the judge.** What a system says about its own latency is
  only a first estimate; what is recorded in the air is the measurement.

These are experiments, and not the decoders of Stage 2. They give the numbers
with which section 9.4 is later designed.

### 10.2 The equipment

| Element | What there is | Consequence |
|---|---|---|
| Computers | Native Linux, macOS, and Windows with its Linux subsystem | Three audio systems and three kinds of clock |
| Network | One local network, Ethernet and Wi-Fi | Ethernet for the commands and the clock when possible; Wi-Fi is one more case to measure |
| Loudspeakers | Several, by cable and by Bluetooth | A Bluetooth loudspeaker adds a long delay, hidden from the program, which may change at each connection |
| Microphones | Several, in different computers | Each recording has the clock of its own computer |
| Markers | AprilTag on loudspeakers and on microphones | Their positions give the travel time of the sound |
| Cameras | Several | Wider coverage; they need a common frame |
| GPUs | Vulkan 1.4 compute shaders where the device has it | Signal processing (section 10.7) |

The inventory is the `audio` field of each node in `etc/portMachines/secrets.json`,
described in [portability.md](../portability.md#the-audio-field). That file has
credentials, so no program of this track reads it but one script, which writes
the list of nodes of section 10.9 with only the `id`, the address and the
`audio` field of each one. The reports name the elements by their `id`.

**The set of nodes grows one by one.** Seven physical computers will take part.
The virtual machines of `secrets.json` do not: they have no sound card of their
own. The set has now **one node**, the development machine, and everything is
first made to work there. Another computer enters only when the user decides it:
then its `audio` field is written, its agent is installed and A1 is repeated in
it. Nothing in the programs may assume that there is only one node.

The first experiments are in that machine. Its loudspeakers of the monitor are on
the sound output of the GPU, and its inputs are on the card of the motherboard:
**they have different clocks**, so A1 there already shows the drift between two cards. A2 needs both loudspeakers in
one output. A cable from the line output to the line input of the motherboard
measures the latency and the variation of the card alone, without air, and is
the best measurement of A1 without air. It has a USB headset, whose microphone is mono at
16 kHz: enough for times, not for the response of a room. It has no camera.

### 10.3 What Vitral has and what is missing

| Need | There is | Missing |
|---|---|---|
| Playback | `SoundDevice` over ALSA, with the time at which a frame is heard and the cuts, and over Core Audio (not yet heard on a Mac); `ScheduledSoundMixer` plays at a time, in one channel or in all | The same times in Core Audio; more than 16 bits |
| Capture | `SoundCaptureDevice` and `SoundSink`, with time and lost frames, over ALSA; `SoundRecorder` | Core Audio, Windows; a WAV with what was recorded |
| Choosing a device | `SoundSystem`: ALSA, and `LoopbackSoundSystem` without hardware | Core Audio |
| Windows | Nothing: `cpp` has not been tried there | Decide between the Linux subsystem and a native adapter (10.11) |
| Network | UDP and TCP in `java::net`; `WebSocketServer` | The protocol between agents, and their clock |
| Signals | WAV reading and writing; correlation (`SoundArrivalDetector`), resampling, impulse responses with fractional delays (`SoundConvolver`), all before the sound is played | Sweep; convolution while it sounds, with responses that change |
| Positions | `TangibleInterfaceMarkersDetectorServer` and its client, `TangibleInterfaceNetworkClient` | See 10.6 |
| GPU | `cpp/vulkan14`: session, memory, compute passes | Any audio processing |

### 10.4 Model of time

For a sound of loudspeaker `s`, heard by microphone `m`:

```
recorded time = start order + clock offset(s) + output latency(s)
              + distance(s, m) / c
              + input latency(m) + clock offset(m)
```

- **Two sounds in one recording.** The difference between their arrivals has
  neither the input latency nor the clock of the microphone, as both are the
  same for the two. One microphone aligns many loudspeakers without a clock in
  common with them. This is the basic measurement.
- **Distance and latency are mixed.** One microphone alone cannot tell a
  loudspeaker that is late from one that is far. The positions of the markers
  give the distance, and what remains is the latency.
- **There are two clocks in each computer.** The one of the system gives the
  order; the one of the sound card sets the real speed of playback. Two cards
  that differ by 50 parts per million separate 3 ms each minute. An alignment at
  the start is not enough: the drift is measured, and corrected with a very
  small resampling. A Bluetooth loudspeaker may have one more clock.
- **Scale.** At 48 kHz one sample is 21 µs, in which sound travels 7 mm. An
  error of 1 cm in a position is 29 µs. Two equal signals with an error of 0.5 ms
  cancel each other at 1 kHz, so the acceptable error depends on the use: an
  echo is noticed with tens of milliseconds, but joining wave fronts needs tens
  of microseconds.

### 10.5 Scheme of the system

There is one **agent** in each computer, and one of them is also the
**coordinator** of the session. The user works in a **tool**, which shows and
configures everything but has no part in the timing. Section 10.9 describes
these programs.

1. **Prepare.** The coordinator checks that each agent has the same files, by
   their hash, and that its devices are open. A node that is not ready is
   reported by name.
2. **Synchronize clocks.** Each agent exchanges times with the coordinator and
   estimates its offset and its drift. The exchanges with the shortest round
   trip are the ones that count, as the others waited in some queue. Wi-Fi can
   be slower in one direction than in the other, an error that this method does
   not see and the microphones do.
3. **Calibrate.** Each loudspeaker plays a known signal at its turn, and all the
   microphones record it. The first signal is the impulse. A sine sweep, whose
   correlation gives an equivalent impulse with much more energy, is compared
   with it: a short impulse is weak against the noise of a room. The result for
   each loudspeaker is its latency, how much it varies, its level and its
   response.
4. **Schedule.** All the orders are for a common future time `T`. It is at least
   the largest latency plus its variation, with a margin: **the slowest path
   decides**. Each agent starts earlier by its own latency, and the fast ones
   wait.
5. **Play and listen.** The microphones go on recording. The arrivals are
   compared with the expected ones, and each agent corrects its delay slowly,
   without audible jumps.
6. **Report.** Each session writes its orders, its measurements and its errors,
   to be analyzed again without the equipment.

**Moving a sound in time.** With the paths calibrated, the arrival of each sound
at a point is a parameter. The first use is that several loudspeakers arrive
together at one microphone; then, that one arrives earlier or later by an exact
amount. Alignment is valid at one point: with two microphones, two loudspeakers
can only be aligned in both if the geometry allows it. The error at the other
points is computed from the positions and reported.

**As a real-time operating system:**

| Concept | Here |
|---|---|
| Task and release time | Play this file at time `T` |
| Deadline | The last moment at which the agent can still give the samples to its device |
| Worst-case execution time | Largest latency observed in a path, with its confidence: never a guarantee |
| Barrier | All the nodes confirm before the coordinator fixes `T` |
| Admission | A path whose variation is over the limit of the session is not accepted, or only for sounds that tolerate it |
| Missed deadline | It is counted and reported. The sound is omitted or enters late but at its right position, by configuration; never displaced in silence |
| Failed node | It goes silent, and the others go on or stop, by configuration |

It is soft real time: the result of a session is a distribution of errors
(median, 95 and 99 %, maximum) and the number of missed deadlines, and not only
an average.

### 10.6 Positions with AprilTag

**One server for each camera.** Several instances of
`cpp/testsuite/Tools/TangibleInterfaceMarkersDetectorServer` run at once, in one
or in several computers. Each one has its own `--camera`, `--port`,
`--calibration` and, if used, `--debug-dir`. The server goes on being simple: it
knows one camera and nothing of the others. Joining them is the work of the
coordinator, which has one client for each server.

A server estimates the position and orientation of each group of markers in
meters, and sends them by WebSocket as `label`, `position` and `quaternion`. A
loudspeaker or a microphone is one more group in `etc/markerGroups`. For this use
it lacks:

- **The time of the image** and an estimation of the error, which section 9.3
  asks for. A message has neither.
- **Which camera it is.** The message does not say it. The coordinator knows it
  from the server that sent it: the list of nodes has the id of each camera.
- **The acoustic center.** The marker is on the case, and the sound does not
  start there. The offset is measured for each model.

The coordinator joins the servers in these steps:

1. **Place of each camera.** Each server gives positions relative to its own
   camera. A group of markers fixed in the room is the common frame: the cameras
   that see it know their place. A camera that does not see it is placed through
   a group that it shares with another one that is already placed.
2. **Joining.** A group seen by several cameras has one position, in which each
   camera counts according to its error: a far marker, or one seen at an angle,
   counts less. A camera that disagrees with the others is reported, as it was
   probably moved.
3. **Losses.** A group that no camera sees keeps its last position, with its age.
   A server that stops answering only removes its camera.

The times of the images of two computers are compared with the clock of section
10.5. For things that do not move, it is not needed.

Loudspeakers and microphones that do not move need only a measurement at the
start; following them while they move is a later experiment. The error of a
position is checked with a tape measure, at the distances of the room, before it
is used. Light and sound also check each other: the distance from the markers and
the one from the arrivals must agree.

### 10.7 Signal processing with Vulkan

As latency is not a goal, sound can be processed in large blocks and in advance,
which is what a GPU needs. The candidates, in order:

1. Correlation and deconvolution of the recordings: many microphones by many
   loudspeakers, after the session.
2. Convolution with long impulse responses, by partitions in frequency.
3. Fractional delays and resampling of many channels.
4. Filters for the whole set of loudspeakers, and beams of microphones.

Rules:

- Each one exists first on the CPU, which is the reference; the GPU result is
  compared with it with a stated tolerance.
- The thread of the device never waits for the GPU: it reads from a buffer that
  is already full. If it is not, that is a missed deadline.
- The time of upload, compute and readback is measured apart, to find the size
  from which the GPU is worth it.
- Vulkan 1.4 is checked in each node when it starts, macOS (MoltenVK) and the
  Linux subsystem included. A node without it uses the CPU, and the report says
  so. The coordinator may also compute the signals of the others before a
  session, and copy them as files.
- The transforms and filters are the same ones that the synthesis of Stage 1
  needs (sections 2.2 and 7): they are written once.

### 10.8 Steps, in order

**First, the sound of Vitral.** The contracts of capture, time and choice of device,
the simulated system and the adapter of ALSA exist
([audio.md](../audio.md#recording-and-times-in-nanoseconds-c)). They are in `base`, without
any library, so the minimal kernel goes on building. What is left:

| Step | Content |
|---|---|
| Core Audio | `SoundSystem`, capture and times; macOS asks the user for permission to use the microphone |
| Recordings | Save as WAV, with several channels, what an agent records |
| Real-time priority | The computers do not give it to a common user. Until it is decided, the periods are long (1024 frames) and each cut is reported |
| Float pipeline | `SoundSource.fill` gives `short`, so the device path is 16-bit. **(Proposed default)** decide the float (or 32-bit) source/sink contract before building decoders or live convolution on top of it; offline synthesis is float already and must not be quantized except at the device boundary, with clipping counted |

Windows waits for the decision of section 10.11.

What the measurements of one computer say
([report](../../cpp/testsuite/Tools/DistributedAudioAgent/doc/latencyReport.md)):

- A sound asked for a time `T` is heard at `T` with a deviation under 0.01 ms, by the
  clock of the card, also with the computer busy.
- What the devices do not tell (monitor, loudspeaker, air, microphone) is about
  14 to 16.7 ms, and **wanders slowly, up to 1.6 ms in one session**: with this input,
  one calibration at the start is not enough. The suspect is the time that the sound
  server gives for the microphone; the direct input is still to be measured.
- An impulse response with echoes at 50 and 120.5 ms is measured within 0.05 ms.
- From the order to the program noticing the sound there are about 29 ms with
  periods of 64 frames, and 38 with 256; an order by WebSocket takes 0.1 to 0.4 ms
  inside one computer.

**Then, the experiments.** Each one leaves its recordings, its numbers and a
decision. The limits of error are fixed by the user after A1 and A3, when the
real numbers are known.

| Experiment | Equipment | Question |
|---|---|---|
| A0. Inventory | All | What is there: devices, channels, sample rates, connections, GPUs |
| A1. One path | 1 computer, 1 loudspeaker, 1 microphone | Latency from the order to the recording, and its variation in 100 repetitions. Impulse against sweep |
| A2. Two loudspeakers, one card | 1 computer | The error of the method: here the clock is the same, so any difference is of the measurement |
| A3. Two computers | Ethernet, 1 microphone | How well two starts are aligned, with the clock of the network alone and with the correction of the microphone |
| A4. Drift | The same | How much they separate in 30 minutes, and what remains after the correction |
| A5. Difficult paths | Wi-Fi, Bluetooth, Windows | Latency and variation of each one; what changes at each connection; which ones are admitted |
| A6. Positions | Several cameras, one server for each one, and markers | Place of the cameras in one frame; error of the positions; distance by light against distance by sound |
| A7. Moving sounds in time | 3 or more loudspeakers, 2 or more microphones | Arrive together at a point, then displaced by an exact amount; error at the other points |
| A8. Response of the room | The same | Impulse response of a real room, and how repeatable it is. It is later compared with the simulation of the same room |
| A9. GPU | Nodes with Vulkan 1.4 | Same results as the CPU, and from which size it is faster |
| A10. Everything, with failures | All | A long session with a slow node, a lost one and a busy network: errors and missed deadlines |
| A11. Virtual microphones in real loudspeakers | 2 loudspeakers or more, 1 microphone, a mapping of section 3.5 | How near what is recorded is to `h * w * p`; what each treatment of the room gains at the measured point and at others. It starts with responses written by hand, without waiting for the geometry track |

A1 is repeated for each new device before it enters any other experiment.
Before A3, A1 is repeated under measurement discipline on the present machine:
loopback by cable, direct input without the sound server, measured
loudspeaker-microphone distance, controlled machine load, output and input
wander separated, and clock drift estimated in parts per million. Alignment
thresholds are fixed by use before measuring — echo (tens of milliseconds),
stereo image, wavefront joining (tens of microseconds) — so an experiment
result is a verdict against a stated tier, not a number in search of a use.
A9 can start as soon as there are recordings.

Without the equipment, the tests use simulated nodes: clocks with offset and
drift, and paths with known delay, noise and losses. The calibration must recover
the values that were put in. It is the only part of the track that runs in the
common tests.

Safety: the level starts low, the sweeps have a limited level and a soft start,
and any node can be silenced at once. Before recording in a room with people,
they are told. The agents only accept the tool and the other agents of their
session, and only in the local network (section 10.9). Installing or changing
anything in a node needs the approval of the user.

### 10.9 The programs: a tool and its agents

| Program | Language | Place | Work |
|---|---|---|---|
| `DistributedAudioSetup` | TypeScript, Angular | `typescript/testsuite/Tools/DistributedAudioSetup` | Interface of the user: build the physical environment, configure, launch, observe |
| Audio agent | C++ | `cpp/testsuite/Tools/DistributedAudioAgent` | One in each computer of the set: network, devices, clock, playback, recording, processing |

```
             browser: DistributedAudioSetup
              |            |            |        WebSocket: configuration, state, results
           agent A      agent B      agent C
         (coordinator)     |            |
              |____________|____________|        UDP and TCP: clock, orders, measurements
              |            |            |
          ALSA, GPU    Core Audio   Bluetooth    drivers of each computer
```

**The tool does not keep time.** A browser delays the timers of a hidden tab, and
has neither UDP nor a stable clock for this. The tool sends to the coordinator
what must be played, and the coordinator fixes `T` and gives the orders. If the
tool is closed, the session goes on, or stops, by configuration.

#### The tool

It helps to build a physical environment of auralization. It uses the layers of
Vitral: `base` for the scene, the cameras, the gizmos and the interaction, and
`webgl` to draw. What is reusable goes to those layers and not to the program,
which follows the conventions of `VitralWebTestsuiteContainer`.

It has the folders of the sounds, a view with a tab for each world of section 3.5,
and a player heard in the browser ([README](../../typescript/testsuite/Tools/DistributedAudioSetup/README.md)):

- **Real world**: loudspeakers and microphones, on the floor.
- **Virtual world**: sources, microphones and heads, in the air. A panel has the named sets
  of microphones. A head is a set of two, its ears.

In both, things are placed, moved and turned with gizmos, and a sound is dropped onto a
loudspeaker or a source. The virtual world has no walls yet. They are its next step:
a box written by hand waits for nothing, and a level of Quake waits for the links
(section 5.5). A sound is played as it is, there is no mapping, the tool does not talk to the agents, and nothing
is saved. These are its views; of them, only a part of "Room" and of "Virtual world" exists:

| View | Content |
|---|---|
| Nodes | The agents, found from the list of nodes: connected or not, version, devices, clock, load |
| Room | 3D scene in real units: walls, loudspeakers, microphones and cameras, moved with gizmos or placed by the markers, with the age and the error of each position |
| Virtual world | 3D scene with its geometry (first a box, then a level of Quake), sources, sets of microphones, and the paths between them |
| Mapping | Which virtual microphone goes to which loudspeaker, with its gain, its delay and the treatment of the room; the correspondence between both frames |
| Connections | Which loudspeaker or microphone is in which channel. "Identify" plays a sound in one loudspeaker, and the user confirms which one it was |
| Calibration | Launch it, see the recorded signals and the responses, accept or repeat |
| Time | The sounds on a line of time, one row for each loudspeaker, to move them; the expected and the measured arrivals |
| Session | Errors, missed deadlines, drift, and a button that silences everything |

The environment is saved as a file with the types of sections 3.2, 3.3 and 3.5
(`AcousticSource`, `AcousticReceiverSet`, `ReproductionSetup`, `ReceiverMapping`...), so
that both stages read the same description.

#### The agent

- **Connections.** Several at once: always the TCP/IP network, and in each
  computer the ones that it needs, as adapters behind the contracts of `base`:
  sound card, Bluetooth, GPU. An agent declares what it has, and an adapter that
  is missing is a capability that is absent, not an error. A Bluetooth
  loudspeaker is reached through the sound system once it is connected; the
  Bluetooth adapter is for connecting it, and for knowing when it is lost.
- **Threads.** The network, the disk and the GPU never stop the thread of the
  device.
- **Coordinator.** Any agent can be it. The tool chooses one, better by Ethernet.
  It gives the clock of reference and joins the positions of the markers.
- **Without a window**, with the options of `commandLineOptions` like every other
  program. It runs as a common user.
- **The marker servers stay as they are**, separate programs. An agent only knows
  the ones of its computer.

The agent exists for one computer: devices, sounds of its folder, playback at a time,
impulse responses and the measurement of A1, by messages of JSON; its README has
them. It has no UDP, clock between agents, coordinator, GPU nor Bluetooth, and
does not receive files. Each library of a platform is an option of its CMake, behind
an interface of `base`.

The marker server still has its own implementation of the server side of a
WebSocket: it has to use `WebSocketServer` of `base` too.

#### List of nodes, installation and security

- A script takes from `secrets.json` the `id`, the address and the `audio` field
  of the nodes that have one, and writes a file ignored by git. The tool reads
  that file. **No credential reaches the browser nor an agent.**
- The agents are installed with the deployment procedure of
  [portability.md](../portability.md#deployment-to-the-test-environment-instructions-for-ai-agents),
  from the terminal and with the approval of the user, and not from the tool. The
  first version is started by hand; as a service of the system, only later.
- Any page open in a browser could try to connect to an agent. An agent asks for
  the key of the session and checks the origin of the page. It only plays files
  of its own folder, by their hash, and offers no way to run a command.
- The tool is served by HTTP in the local network: a page served by HTTPS cannot
  open a plain WebSocket.
- Messages have a version. An agent and a tool of different versions say so and
  do not work together by chance.

#### Steps

| Step | Content | With |
|---|---|---|
| P1 | Version of the protocol, and events that the agent sends by itself | |
| P3 | Tool with the view of the nodes | A0 |
| P4 | Catalog of sounds (section 10.10), received by the network or copied; choice of sounds, connections and identification in the tool | A1, A2 |
| P5 | Both worlds saved and read; walls of the room | |
| P6 | Clock between agents, coordinator, orders at a time `T`; calibration view | A3, A4 |
| P7 | Bluetooth and the other systems | A5 |
| P8 | Positions of the markers in the room | A6 |
| P9 | Line of time; errors and missed deadlines | A7, A8, A10 |
| P10 | Processing in the GPU | A9 |
| P11 | Mapping view, and playback of the signals of the virtual microphones. The responses come from a file until the auralizer exists | A11 |

P1 to P5, and P11 with two loudspeakers of one card, are done with the one node of the present set, and with simulated agents
where several are needed: an agent with the system `loopback`, several of them in one
computer, tests the tool and the protocol without equipment. P6 needs the second
computer.

### 10.10 The sounds, and how they are played

#### The collection

The sounds of the sources of the virtual world come from a local collection of
recordings of the user. `DistributedAudioSetup` only **plays** them, with no
auralization. The association of a sound with a virtual source is the one that will
feed the auralizer.

The collection has 14,241 files and 22 GB: 11,651 WAV, 2,186 MP3 and 19 WMA; the
rest is not sound (peaks of an editor, projects of FL Studio, documents).

| Part | What it is | Use |
|---|---|---|
| Libraries of effects, about 1,000 MP3 | Animals, machines, cartoons, voices, in tracks that are often tens of seconds long and may have several effects | Sources of the virtual world |
| Samples of music programs, about 11,000 WAV | Percussion and single notes. Half of all the WAV last less than 0.4 s | Tests with short sounds |
| Bases of music, 359 WAV, 30 hours | Long loops, up to 8 minutes. They are most of the 22 GB | Continuous sources |

What the present code of Vitral does with them, from the headers of the files:

| Files | Vitral today |
|---|---|
| 11,236 WAV of PCM (8, 16, 24 and 32 bits) | Read by `WavPersistence` |
| 2,186 MP3 | Decoded by `Mpg123AudioDecoder`, a module of its own |
| 152 WAV with MP3 inside, 86 with Vorbis inside | Not read: `WavPersistence` returns null. There are decoders of both formats, but not for this case: to be tried |
| 138 WAV of ADPCM, floating point or mu-law | Not read |
| 37 WAV with a chunk longer than the file | Refused whole, even if a part of their sound is there |
| 2 empty WAV | Nothing to read |
| 19 WMA | Not read, and not planned |

So 97 % of the sounds can be used without any new reader. The others are not
needed to start, and are reported by name.

Almost all are at 44,100 Hz, and three of each four are in stereo. A source of the
virtual world is a point and needs **one channel**: for each sound it is chosen
whether both are added or one is taken, as adding them may cancel a part.

Rules for the collection:

- It is outside the repository, and its folder is an option of the programs. Many
  of its files are commercial libraries: they are not added to the repository
  nor published. The tests use sounds that Vitral generates.
- A script makes a catalog: path, hash, format, channels, rate, duration and
  whether Vitral reads it. The tool chooses sounds from the catalog.
- The work starts with a small set, chosen by hand: some short sounds, some long
  ones and some voices. Only that set is copied to the computers.

#### From a file to a loudspeaker

```
file --read or decode--> PcmSound --prepare--> samples of the device --SoundSource--> SoundDevice
           before the session                       in memory              while it is heard
```

Everything slow is done before the session: decoding, choosing the channel and
changing the rate. The thread of the device only copies samples that are already
in memory, so an MP3 and a WAV have the same behavior in time. The longest WAV
takes less than 100 MB.

`PcmSoundConverter` changes the rate by linear interpolation, enough to listen. The
agent uses `SoundResampler`, which keeps the shape of an attack.

#### Which sound interface

**Decision of the user: ALSA in Linux, behind `SoundSystem`.** No program names it but
the table of systems of the agent; Core Audio in macOS.

| Option in Linux | For | Against |
|---|---|---|
| **ALSA** | The adapter exists. It reaches the card without intermediaries, gives the time of each frame, and also records. It is in every Linux computer of the set | Alone in the card, no other program sounds |
| PulseAudio, PipeWire | Share the card; they have the Bluetooth loudspeakers | One more buffer, of variable delay. Which one there is depends on each computer |
| JACK | Low latency, several programs in one clock | Another service to install and configure; low latency is not a goal |
| A portable library (PortAudio, SDL...) | One code for all | A new dependency, which hides the times that are needed here |

ALSA serves for both ways, by the name of the device:

- `hw:...`, direct to the card. **For measuring.** Nothing changes the samples, and
  the rate and the channels must be the ones of the card.
- `default`, which in the present machine goes to PulseAudio. **For listening**
  while other programs also sound, and for Bluetooth.

Its samples have 16 bits, as `SoundSource.fill` gives `short`.

### 10.11 To be decided

- **Windows.** The sound of its Linux subsystem goes through one more layer,
  whose delay is not known, and its access to cameras and to the GPU has to be
  checked. The proposal is to measure it in A5, and to write a native adapter
  only if it is not enough.
- The number and the models of loudspeakers, microphones, cameras and sound
  cards, and which computer has each one. The inventory of section 10.2 is
  filled node by node; A0 checks it in each computer.
- Which microphone is the reference. The proposal is one by cable: one by
  Bluetooth adds its own variation to every measurement.

- Where the first virtual world with walls comes from: a box written by hand is
  enough to check paths against the method of images; the levels of Quake wait for
  section 5.5.

## 11. Acceptance matrix

| Capability | C++ Linux | C++ macOS | C++ Windows | Other ports |
|---|---|---|---|---|
| Stage 1 serial/parallel beam tracing, offline WAV | Required | Required | Only where the C++ port is verified to build; today unverified on Windows | Not in Stage 1; declared absent |
| BSP kernel package `spatialIndex/bsp`: tree, cells, objects, `SpatialIndex`, builder for polygons, links | Present | Present | Present in source; build unverified | Present in Java, Turbo C++, TypeScript; absent in Rust (Java layer only) |
| Direct reach `R0` of the kernel package | Present | Present | Present in source; build unverified | Present in Java, Turbo C++, TypeScript |
| Kinds of cells (`AcousticSpace`) | Present | Present in source | Present in source; build unverified | Not until the C++ port is complete |
| Direct sound to a binaural wave file | Present | Present in source | Present in source; build unverified | Not until the C++ port is complete |
| Bounded reach `Rk` | Required | Required | As above | Parity per decision 10 |
| Quake adapter on common kernel | Required, PVS gate | Where Quake builds | Where Quake builds | — |
| Vulkan path generation/synthesis | Where Vulkan 1.4 device exists; named rejection otherwise | MoltenVK where available; named rejection otherwise | Where device exists | — |
| Metal backend | — | Later phase, committee decision | — | — |
| Audio device control | ALSA: capture, times, choice | Core Audio playback only, unheard on a Mac; capture/times pending | Nothing; decision in section 10.11 | Web Audio in the tool only |
| Live binaural playback | Not Stage 1 acceptance; audio-track experiments only (section 0.1 ledger) | Same, after on-Mac verification | Named rejection until an adapter exists | — |
| Stage 2 setups/decoders/network | Not implemented in this plan, beyond the audio-track exception ledger | Not implemented | Not implemented | Not implemented |

## 12. Pre-delivery checklist for the executing agent

Before declaring any phase done, verify in writing:

1. Every combination of independent stages the phase requires (serial /
   parallel / GPU × device API × propagation stage) is expressible in the
   option schema, with defaults recorded before any rename.
2. Every object created in the phase has a named owner and destroyer
   (section 2.4), including GPU tables and dynamically loaded modules.
3. Gates are satisfiable in the phase where they first apply; coupling or
   removal counts that reach zero only later are monotone until then.
4. Golden comparisons cover intermediate artifacts (paths, taps), not only
   final WAV; approximation modes are compared separately from exact mode.
5. Capacities (cells, matrix bytes, beam half-spaces, paths, GPU memory)
   reject by name with required versus available, tested, not warned.
6. Documentation claims match the tree: component D, connector 4, features
   table and bibliography are updated in the phase that makes them true.
7. The progress table (finished / in progress / pending), performance
   table and corpus report are committed with the phase.
8. No acceptance row claims a capability no phase builds, and no phase
   consumes an artifact only a later phase produces (`Rk` after the beam
   tree, links before beams, simplification before map-scale beam counts).
9. Every matrix or predicate states its domain and quantifier; every
   coefficient states whether it is a pressure multiplier or an energy
   fraction, with the passive check of section 3.1 enforced.
10. Structural invariants are tested against the smallest hard case:
    non-convex exterior, opening in a wall, point outside the domain, shared
    boundary, shared solid leaf.
11. Status claims in the header, section 1 and the acceptance matrix match
    the tree at the commit the phase started from; done work is marked done
    and is not re-gated.

## References

- [[FUNK1998]](../references/%5BFUNK1998%5D_ABeamTracingApproachToAcousticModelingForInteractiveVirtualEnvironments.pdf) Funkhouser, Carlbom, Elko, Pingali, Sondhi, West, "A Beam
  Tracing Approach to Acoustic Modeling for Interactive Virtual
  Environments", SIGGRAPH 1998.
- [HECK1984] Heckbert, Hanrahan, "Beam Tracing Polygonal Objects",
  SIGGRAPH 1984.
- [TELL1991] Teller, Sequin, "Visibility Preprocessing For Interactive
  Walkthroughs", SIGGRAPH 1991.
- [TELL1992] Teller, "Visibility Computations in Densely Occluded
  Polyhedral Environments", UC Berkeley dissertation, 1992.
- [NAYL1993] Naylor, "Constructing Good Partitioning Trees", Graphics
  Interface 1993.
- Existing Vitral bibliography entries for solid modeling, clipping,
  triangulation and BVH apply unchanged; new entries are added to
  `doc/references` with the project's citation style.

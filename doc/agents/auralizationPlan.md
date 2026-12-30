# Auralization Plan — Beam Tracing Acoustics for Vitral (version 2)

Implementation plan for an agent working in the C++ port of Vitral
(https://github.com/OscarChavarro/vitral). It assimilates Funkhouser et al.
1998, "A Beam Tracing Approach to Acoustic Modeling for Interactive Virtual
Environments" [FUNK1998], as the first stage of a larger auralization
subsystem. Version 2 adds the medium-term vision fixed by the steering
committee on 2026-12-30: variable reproduction setups (one loudspeaker,
headphones, two free loudspeakers located with AprilTag markers, 5.1, 7.1,
and laboratory arrays of e.g. 256 loudspeakers on synchronized network
nodes), a modeled head in the physical space, and professional use cases
(concert hall and opera design, large-event sound engineering, audio device
manufacturers validating products against physically correct simulation).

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
   preparation".
2. **Stage 1 focus.** The center of gravity is the convex-cell BSP with its
   adjacency graph and reachability matrix (section 5), plus basic binaural
   output (cardioid ears, as in the paper). Everything else in Stage 1
   exists to prove that kernel correct.
3. **Quake generalization.** The family already has a Quake implementation
   built on Vitral, whose BSP leaves are convex cells joined by portals with
   a potentially-visible-set (PVS) matrix. The analogy with [FUNK1998] is
   structurally valid (section 5.1) and this plan generalizes that BSP into
   a common convex-cell kernel in Vitral, consumed by both Quake (PVS) and
   acoustics (beam tracing). Quake-specific contents, rendering and game
   logic stay in the Quake program; acoustic materials and events stay in
   the auralizer. Neither consumer may be broken by the extraction.
4. **Virtual propagation, synthesis and physical reproduction are separate
   contracts.** The virtual world produces acoustic paths (delay, departure
   and arrival directions, gain/filter per frequency band) from virtual
   sources to virtual receivers. Synthesis turns paths plus anechoic signals
   into impulse responses and PCM. Reproduction (Stage 2) decodes paths or
   impulse responses onto physical transducers in a real space. Never map a
   pressure computed at a virtual point directly onto a physical loudspeaker:
   it would propagate a second time through the real room.
5. **A loudspeaker is modeled once, used in both worlds.** The same device
   description (identity, pose, directivity, frequency response,
   calibration) serves as a virtual source when simulating a device in a
   virtual space and as a reproduction transducer when playing in a real
   space. Virtual microphones/listeners likewise carry pose, sensitivity
   pattern and frequency response. Stage 1 implements only the minimal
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
10. **C++ port only in Stage 1.** Other ports are not touched, not built and
    not gated during Stage 1. Names, data layout and ownership are designed
    portably (section 3.4) so later ports are translations, not redesigns.

## 1. Starting state (verified 2026-12-30, re-verify in phase 0)

Public `main` at `c88d17c` already declares the subsystem in the README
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
- BSP trees of Doom maps are declared among the acceleration structures.
  The Quake implementation that uses Vitral is **not** declared in the
  README; phase 0 locates it and inventories its BSP.

Known gaps and untested parts, to be confirmed in phase 0:

- No convex-cell BSP with adjacency graph for general scenes, no acoustic
  material, source, listener, path or impulse-response model.
- `SoundMixer` mixes in stereo and spreads the result over the device
  channels; there is no multichannel float mixer with per-transducer gains.
- Core Audio is written but still has to be built, tested and heard on a
  Mac (`doc/audio.md`). Do not claim macOS audio works until phase 0 or a
  later phase verifies it on hardware.
- `doc/agents` has no auralization plan yet and `doc/references` has no
  [FUNK1998]; this plan, once adopted, is archived as
  `doc/agents/auralizationPlan.md` and the bibliography gains [FUNK1998],
  [HECK1984] (beam tracing), [TELL1992] (visibility in densely occluded
  polyhedral environments) and [NAYL1993] (partitioning trees).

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
| Toolkit, geometry kernel | `environment/geometry/geometricProcessing/convexCells` | Convex-cell BSP: builder, cells, links/portals, adjacency, point location, reachability matrix (section 5). No acoustic or game semantics |
| Toolkit, query contract | `render/auralization` | `AcousticPath`, `ImpulseResponse`, `Auralizer` contract with declared capabilities, `AuralizationConfiguration` |
| Framework | `vsdk/framework/auralizers/beamTracing` (C++ module beside `base`) | [FUNK1998] implementation: beam tree, path generation, binaural impulse response |
| Media | `media/sound` | Convolution, fractional delay, multichannel mixing, WAV output through existing persistence; Stage 2 decoders |
| Device | `cpp/vulkan14`, later `cpp/metal` | GPU expression over the same flat tables (section 7) |
| Application | `cpp/testsuite` offline example | Corpus scenes, golden WAV, reports, visualization of cells/beams/paths |

The README component D is then split in documentation as D.1 propagation
(beam tracing), D.2 synthesis (existing FM/OPL/sampled/PC speaker) and D.3
reproduction decoding (Stage 2), and connector 4 becomes: the scene names
its acoustic sources, materials and listener; distance, occlusion,
reflection and transmission determine what is heard. Documentation is
updated only when the corresponding code exists (phase 7), never ahead of
it.

### 2.2 The three contracts

**Virtual propagation** consumes a `PreparedAcousticScene`, fixed
`AcousticSource`s and an `AcousticListener` pose, and produces
`AcousticPath`s: source id, receiver id, ordered link/event sequence,
polyline vertices, length, delay, departure direction, arrival direction,
incidence angles, and gain per frequency band (scalar replicated in Stage
1). Paths are the intermediate representation every later stage consumes.

**Synthesis** consumes paths and anechoic source signals and produces an
`ImpulseResponse` per receiver (sparse taps with fractional delay and
per-band filters) and PCM by convolution. Stage 1 synthesis is binaural:
two ear receivers with cardioid directivity, as in the paper.

**Physical reproduction** (Stage 2, section 9) consumes paths or impulse
responses plus a physical setup — head pose in the room, transducer
identities, poses, frequency responses, calibration, device/node/channel
assignment — and produces one signal per transducer. Stage 1 defines the
setup data model (section 3.3) and implements none of its decoders.

### 2.3 Capabilities as orthogonal axes

An auralizer declares capabilities on three independent axes, never as one
flat list:

- Execution: `serial`, `parallel`, `gpu`.
- Device API: `none`, `vulkan`, `metal` (CUDA only if the committee reopens
  decision 8).
- Propagation backend: `beamTracing` (this plan); later backends (image
  source, acoustic ray tracing, wave-based) declare themselves the same way.

The host selects a combination without knowing the implementation, and a
combination the platform cannot provide is rejected by name. Stage 1
acceptance requires `serial/none/beamTracing` and
`parallel/none/beamTracing` with identical golden output; GPU combinations
are gated in phase 6 only where a Vulkan 1.4 device exists.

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
- `AcousticListener`: head pose plus two ear receivers at fixed offsets in
  the head frame (Stage 1 cardioid, as in the paper; HRTF data is Stage 2).
  Moving the listener redoes only path generation, never the beam trees.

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

### 4.3 Persistence and invalidation

The prepared scene, its BSP and its reachability matrix persist together
with a hash of geometry, materials, band set and derivation parameters. Any
change to those inputs invalidates the whole artifact; it is rebuilt, not
patched. A beam tree additionally hashes its source pose and propagation
parameters (maximum order, length and attenuation thresholds). Stale output
is a defect: a moved source or edited scene must produce a rebuild or a
named error, never yesterday's paths.

## 5. Convex-cell BSP, adjacency and reachability matrix

This is the kernel Stage 1 is centered on, and the piece shared with Quake.

### 5.1 Why the Quake analogy is valid, and where it stops

| Aspect | Quake BSP | [FUNK1998] subdivision | Common kernel |
|---|---|---|---|
| Leaves | Convex cells of free space | Convex polyhedral cells | Convex cells from recursive plane splits |
| Boundaries | Portals between leaves; solid faces | Links: convex polygons, transparent or opaque | Convex polygonal links between adjacent cells, with a payload |
| Precomputation | PVS: leaf×leaf potentially-visible matrix | Beam tree per source; cell back-pointers | Reachability matrix over cells (section 5.4) |
| Query | Which leaves to draw from the camera leaf | Which beams contain the receiver | Point location, adjacency traversal, matrix lookup |
| Semantics | Boolean visibility, conservative | Reflection/transmission events with material, order, attenuation, delay | None: payloads belong to consumers |

The generalization is therefore a **geometry kernel**, not a merged game/
acoustics engine: recursive splitting into convex cells, link construction,
adjacency, point location and reachability bitsets are common; leaf contents
and PVS policy stay in Quake, link materials and beam events stay in the
auralizer. Doom's 2D BSP is a different structure and is not forced into
this kernel.

### 5.2 Builder

Input: planar polygons (acoustic faces, or Quake structural brushes through
its adapter). Recursive binary splitting by candidate planes, following
[NAYL1993] heuristics adapted and measured on the corpus (section 6):
split-plane scoring balances cell count, link count and polygon splits, and
the chosen policy is recorded in the artifact. Splitting continues until no
input polygon intersects the interior of any cell. Output invariants, all
checked by a validator in tests:

- Every cell is convex; cells tile the bounded domain without overlap; an
  explicit exterior cell represents outside.
- Every link is a convex polygon shared by exactly two cells (or one cell
  and the exterior), is acoustically/gameplay homogeneous (one payload), and
  lies in a single plane.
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
index), links (vertex range, plane, cell pair, payload index), vertices.
Payloads are indices into consumer tables (Quake leaf contents, acoustic
link material/event), so the kernel tables are identical in shape for both
consumers and uploadable to GPU unchanged.

### 5.4 Reachability matrix

Two matrices, both bitsets with one row per cell, stored with the artifact:

- **Portal reachability** `R0`: cell B is reachable from cell A through a
  sequence of transparent/transmissive links whose portal sequence admits a
  non-empty beam (geometric feasibility, not mere graph connectivity). This
  is the direct analogue of Quake's PVS, with "potentially audible without
  reflection" in place of "potentially visible".
- **Bounded acoustic reachability** `Rk`: cell B is reachable from A with at
  most k reflection/transmission events, path length at most Lmax and
  cumulative attenuation at most Amax, for the (k, Lmax, Amax) recorded with
  the matrix. Derived from beam-tree exploration or bounded graph search
  with beam feasibility; it is a conservative pruning device.

Rules: a matrix may prune work (skip cells, sources or beam subtrees that
cannot contribute under the recorded bounds) and may answer design queries
(which seats can hear a stage source within k reflections), but it never
asserts that a concrete path to a concrete receiver exists; only path
generation asserts that. Symmetry is checked where the physics is symmetric
and reported where attenuation bounds break it. Matrix size is cells² bits;
the report states cells, matrix bytes and build time per corpus scene, and
a scene whose matrix exceeds a declared capacity is rejected by name with
required versus available bytes, not truncated.

### 5.5 Quake extraction

Phase 0 inventories the existing Quake implementation: where its BSP lives,
what builds it (map compiler, loader, or both), what consumes leaves,
portals and PVS, and what golden behavior exists (map loads, PVS contents,
rendered frames). Extraction then proceeds consumer-first:

1. The common kernel lands in Vitral with its own tests, built from
   synthetic polygon input, before Quake code moves.
2. A Quake adapter expresses its brushes/leaves/portals through the kernel
   tables; Quake behavior is gated identical (PVS bit-for-bit on the corpus
   maps, or every difference explained and accepted in writing).
3. Only then is duplicated BSP code in the Quake program deleted, in the
   same commit that starts using the kernel.

If phase 0 finds the Quake BSP is only a loader for precompiled maps (no
builder), the kernel still generalizes the tables, point location and
reachability, and the builder is new code validated against Quake map
structure; the plan does not pretend a builder exists where it does not.

## 6. Corpus, oracles and golden output

Corpus scenes are small, owned by the project and committed under
`etc/acoustics/` with their materials and source/listener placements:

1. **Box**: rectangular room, one source, several listener positions.
   Oracle: analytic image-source solution; the beam-tracing path set must
   equal the image-source path set up to the stated order, path by path
   (event sequence, length, gain), not merely sound similar.
2. **Two rooms with a door**: transmission through the opening, occlusion
   beside it, listener crossing the doorway.
3. **Suite / maze**: procedural multi-room layouts in the spirit of the
   paper's test models, scaling cells, links and beam-tree nodes.
4. **Hall**: a larger architectural scene (concert-hall-like shoebox with
   balcony or equivalent) for performance and report tables; no analytic
   oracle, gated by invariants, reciprocity and frozen golden output.
5. **Quake corpus maps** for the extraction gate of section 5.5, kept with
   the Quake program, not copied into Vitral.

Golden artifacts per scene, in order of strictness: subdivision statistics
(cells, links, matrix bytes), beam-tree node counts per source and order,
exact path list (canonical event sequence, length and gain within stated
tolerance), impulse-response taps (fractional delay and gain per ear), and
binaural WAV. CPU serial and parallel must match exactly; GPU `float` is
compared with frozen tolerances set after one reviewed difference, with
`double` as the validation mode that must approach the CPU result.
Reciprocity (swap source and receiver, same path lengths and gains),
energy decay and RT60 estimates, and absence of NaN/clipping are checked on
every corpus scene. Listening impressions are reported, never used as a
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

- **Phase 0 — Inventory and baseline.** Locate and inventory the Quake
  implementation and its BSP; inventory existing BSP/portal code in Vitral
  (including Doom maps); verify audio adapters, including whether Core Audio
  builds and plays on a Mac; record build/test baseline, corpus scenes and
  oracle implementations; add [FUNK1998] and companion references to the
  bibliography. Deliverable: inventory report with counts and the exact
  extraction seam for section 5.5. No behavior changes.
- **Phase 1 — Contracts and prepared scene.** Section 3 data model,
  `PreparedAcousticScene` derivation and tables (section 4), direct-sound
  path only (no subdivision yet): source→listener with delay, 1/L gain,
  cardioid ears, fractional-delay impulse response, offline binaural WAV
  golden on the box scene with reflections disabled. This proves the
  synthesis chain before propagation exists.
- **Phase 2 — Convex-cell BSP kernel.** Builder, tables, validator, point
  location, adjacency and both reachability matrices (section 5), gated on
  corpus subdivisions and invariants; then the Quake adapter and extraction
  gate of section 5.5. This phase is the center of Stage 1 and may split
  into 2a kernel, 2b reachability, 2c Quake extraction, each with its own
  gate, if size demands it.
- **Phase 3 — Beam tree (serial).** Beam representation as apex plus
  half-spaces; clipping against links, mirroring at reflecting links,
  transmission through transparent/transmissive links; termination by
  order, length and attenuation; per-source tree with cell back-pointers.
  Gate: node counts and beam geometry against hand-computed small scenes;
  box-scene beams contain exactly the image-source regions.
- **Phase 4 — Path generation and binaural auralization.** Receiver cell
  lookup, beam containment, path reconstruction and validation, canonical
  identity and deduplication, impulse response with fractional delays,
  convolution, offline binaural WAV. Gates: box oracle path-for-path,
  two-rooms transmission/occlusion cases, reciprocity, golden WAV on the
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
× 8 channels). Requirements, gated before any claim of synchronization:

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

## 10. Acceptance matrix

| Capability | C++ Linux | C++ macOS | C++ Windows | Other ports |
|---|---|---|---|---|
| Stage 1 serial/parallel beam tracing, offline WAV | Required | Required | Required where the port builds | Not in Stage 1; declared absent |
| Convex-cell BSP kernel + reachability | Required | Required | Required | Not in Stage 1 |
| Quake adapter on common kernel | Required, PVS gate | Where Quake builds | Where Quake builds | — |
| Vulkan path generation/synthesis | Where Vulkan 1.4 device exists; named rejection otherwise | MoltenVK where available; named rejection otherwise | Where device exists | — |
| Metal backend | — | Later phase, committee decision | — | — |
| Live binaural playback | ALSA, after offline gate | Core Audio, only after on-Mac verification | Named rejection until an adapter exists | — |
| Stage 2 setups/decoders/network | Not implemented in this plan | Not implemented | Not implemented | Not implemented |

## 11. Pre-delivery checklist for the executing agent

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

## References

- [FUNK1998] Funkhouser, Carlbom, Elko, Pingali, Sondhi, West, "A Beam
  Tracing Approach to Acoustic Modeling for Interactive Virtual
  Environments", SIGGRAPH 1998.
- [HECK1984] Heckbert, Hanrahan, "Beam Tracing Polygonal Objects",
  SIGGRAPH 1984.
- [TELL1992] Teller, "Visibility Computations in Densely Occluded
  Polyhedral Environments", UC Berkeley dissertation, 1992.
- [NAYL1993] Naylor, "Constructing Good Partitioning Trees", Graphics
  Interface 1993.
- Existing Vitral bibliography entries for solid modeling, clipping,
  triangulation and BVH apply unchanged; new entries are added to
  `doc/references` in phase 0 with the project's citation style.

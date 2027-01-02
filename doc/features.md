# Features by port

What the production code of each port has today. ✅ present, ◐ in part (see the note), — absent.
The names of packages and classes are the ones of Java; the other ports keep them.

The Rust port ([rust/README.md](../rust/README.md)) is not in the tables: it has only the Java
layer under them (`java`, `javax`, `jackson`, `org`), and nothing of `vsdk` yet.

## Core (no window system, no GPU)

| Feature | Java | C++ | Turbo C++ | TypeScript |
|---|---|---|---|---|
| Linear algebra, polynomial solvers, statistics, symbolic algebra (`mathCore`) | ✅ | ✅ | ✅ | ✅ |
| Scenes, cameras, lights, materials, solid textures | ✅ | ✅ | ✅ | ✅ |
| Boundary representation solids: Euler operators, booleans, slicing | ✅ | ✅ | ✅ | ✅ |
| Skin of a solid: named surfaces, and their division in patches | ✅ | ✅ | ✅ | ✅ |
| Constructive solids, quadrics, polynomials, blobs, height fields, voxels | ✅ | ✅ | ✅ | ✅ |
| NURBS curves and surfaces: evaluation with derivatives, knots, degree, segments | ✅ | ✅ | ✅ | ✅ |
| NURBS as lines, `PolyhedralBoundedSolid` and triangles to draw; `nurbs` blocks of MIT scenes | ✅ | ✅ | ✅ | ✅ |
| Polygon triangulation and clipping | ✅ | ✅ | ✅ | ✅ |
| Bounding volume hierarchies (binned SAH) | ✅ | ✅ | ✅ | ✅ |
| Binary space partitions of convex cells (`spatialIndex/bsp`) | ✅ | ✅ | ✅ | ✅ |
| Binary space partition by the planes of general convex polygons, with its validator | ✅ | ✅ | ✅ | ✅ |
| Polyhedra of the cells of a binary space partition | ✅ | ✅ | ✅ | ✅ |
| Links between the cells of a binary space partition, open or covered by polygons, with their validator | ✅ | ✅ | ✅ | ✅ |
| Cells of a binary space partition that a straight line can join through its links | ✅ | ✅ | ✅ | ✅ |
| Divided space of an environment for the sound: cells of air, wall, furniture and outside, read from `bsp.json` | — | ✅ | — | — |
| Direct sound of virtual sources in the ears of a head or in N microphones, in pascals, to a wave file (`AuralizationOfflineExample`) | — | ✅ | — | — |
| Binary space partition as a `SpatialIndex`, with lists of objects in its leaves | ✅ | ✅ | ✅ | ✅ |
| Drawing of a binary space partition as a binary tree (`BinaryTreeLayout`, `BinaryTreePainter`) | ✅ | ✅ | ✅ | ✅ |
| Catalogs, panels of modes and states of the commands in the definitions of GUI (`gui/widget`) | ✅ | ✅ | ✅ | ✅ |
| Animation events | ✅ | ✅ | — | ✅ |

## Rendering

| Feature | Java | C++ | Turbo C++ | TypeScript |
|---|---|---|---|---|
| Wireframe, hidden lines, hidden surfaces with shadows | ✅ | ✅ | ✅ | ✅ |
| Software shaders: constant to Cook-Torrance, bump mapping | ✅ | ✅ | ✅ | ✅ |
| Raytracing | ✅ threads | ✅ threads | ✅ threads, serial on DOS | ✅ Web Workers |
| Raymarching of signed distances ([sdf.md](sdf.md)) | — | ✅ CPU and GPU | — | — |
| Galerkin radiosity (library only) | ✅ threads | ✅ threads, GPU | ✅ serial | ✅ Web Workers |
| Tone mapping: five operators | ✅ | ✅ | ✅ | ✅ |
| Path tracing, photon maps | — | — | — | — |
| OpenGL | ✅ JOGL 2 and 4, Android | ✅ 1.2 and 4.1 | ◐ 1.2, without every kind of solid | ✅ WebGL 2 |
| Vulkan 1.4 ([vulkan.md](vulkan.md)) | — | ✅ | — | — |

[rpkCpp](https://github.com/OscarChavarro/rpkCpp) has path tracing, photon maps
and a command line program for the radiosity library, all over Vitral.

## Files

| Format | Java | C++ | Turbo C++ | TypeScript |
|---|---|---|---|---|
| OBJ, 3DS, PLY, VRML, MD2, MIT, MGF, altimetry, Doom WAD (read) | ✅ | ✅ | ✅ | ✅ |
| MGF (write) | ✅ | ✅ | ✅ | ✅ |
| GTS, VTK (read) | ✅ | — | — | ✅ |
| ASE, Need for Speed (read) | ✅ | — | — | ✅ only in Node.js (`fs`) |
| OBJ, GTS, VTK, VRML (write) | ✅ | ✅ | ✅ | ✅ |
| STEP | ◐ reads a part, writes | ◐ reads a part | — | ◐ reads a part, writes |
| STL (write) | ✅ | ✅ | — | ✅ |
| XML scenes | ✅ | — | — | ✅ |

## Sound, music and video

| Feature | Java | C++ | Turbo C++ | TypeScript |
|---|---|---|---|---|
| Playback ([audio.md](audio.md)) | ✅ Java Sound | ✅ ALSA, Core Audio, OSS | — | ✅ Web Audio |
| Recording, and playback at chosen times | — | ◐ ALSA only | — | — |
| FM synthesis | ✅ | ✅ | ◐ computed, not played | ✅ |
| Recorded instruments ([waveTables.md](waveTables.md)) | ✅ | ✅ | ◐ read, not played | ✅ |
| MP3, Ogg Vorbis | — | ✅ | — | ✅ decoded by the browser |
| VP6 video | — | ✅ | — | — |

## Scene Editor

| Java | C++ | Turbo C++ | TypeScript |
|---|---|---|---|
| Swing with OpenGL or AWT | Motif, Athena, GTK 4, X11 framebuffer, kernel without an operating system | Motif, Athena; menus only on DOS | web page |

The gaps between ports, with the plan to close them, are in
[agents/portParityPlan.md](agents/portParityPlan.md).

## Where each thing is

Paths under `java/base/src/main/vsdk/toolkit`; the other ports mirror them.

| Area | Package |
|---|---|
| Mathematics | `mathCore` |
| Color, data structures, command line options | `common` |
| Cameras, lights, materials, scenes, geometry | `environment` |
| Half-edge solids | `environment/geometry/volume/polyhedralBoundedSolid` |
| Booleans, slicing, triangulation, clipping | `environment/geometry/geometricProcessing` |
| CPU renderers | `render` |
| Images, sound, music, fonts | `media` |
| Readers and writers | `io` |
| Viewports, gizmos, events, controllers | `gui` |

The adapters are modules beside `base`: `java/awt`, `java/jogl4`, `cpp/opengl4`,
`cpp/alsa`, `typescript/webgl` and others. They hold only the calls to their technology.

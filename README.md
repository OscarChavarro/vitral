# Vitral

Vitral supports the study of computer graphics through source code that can be
read, run and modified. It implements several published algorithms for each
problem over the same scene model, so that their results can be compared. The
toolkit exists in four languages: Java, C++, TypeScript and a C++ dialect that
compiles on MS-DOS.

![Six solids drawn by the raytracer](doc/images/raytracing.jpg)

*A constructive solid, a quartic, a blob, a torus, a prism and a glass sphere, in
[one scene file](doc/images/readmeShowcase.ray). Raytracing solves each
intersection; raymarching walks along signed distances. Their images of this scene
differ in 28 of 921,600 pixels.*

## Vitral architecture

The packages of Vitral form a graph. Boxes are components, identified by letters;
arrows are the flows of data between them, identified by numbers.

![Vitral architecture: six components and eleven connectors](doc/images/architecture.svg)

### Components

| Component | Methods |
|---|---|
| **A: Scene model** | **A.1 Geometry.** 0D: point clouds. 1D: polylines, parametric curves (Hermite, Bézier, B-spline), NURBS curves. 2D: triangle and quad meshes, polygons, bicubic patches, NURBS surfaces, extrusions, elevation grids, explicit functions. 3D: parametric primitives (sphere, box, cone, tube, torus, prism), quadrics, quartics and other polynomials, blobs, height fields, voxels.<br><br>**A.2 Solid modeling.** Boundary representation with half edges and Euler operators [\[MANT1988\]](doc/references/%5BMANT1988%5D_AnIntroductionToSolidModeling), boolean operations and slicing; constructive solid geometry over any solid [\[ROTH1982\]](doc/references/%5BROTH1982%5D_RayCastingForModelingSolids.pdf).<br><br>**A.3 Geometric processing.** Triangulation by monotone decomposition [\[SEID1991\]](doc/references/%5BSEID1991%5D_ASimpleAndFastIncrementalRandomizedAlgorithmForComputingTrapezoidalDecompositionsAndForTriangulatingPolygons.pdf) and constrained Delaunay with refinement [\[RUPP1995\]](doc/references/%5BRUPP1995%5D_ADelaunayRefinementAlgorithmForQuality2DimensionalMeshGeneration.pdf); polygon clipping [\[SUTH1974b\]](doc/references/%5BSUTH1974b%5D_ReentrantPolygonClipping.pdf), [\[WEIL1977\]](doc/references/%5BWEIL1977%5D_HiddenSurfaceRemovalUsingPolygonAreaSorting.pdf); voxelization.<br><br>**A.4 Acceleration structures.** Bounding volume hierarchies with binned surface area heuristic [\[WALD2007\]](doc/references/%5BWALD2007%5D_OnFastConstructionOfSAHBasedBoundingVolumeHierarchies.pdf), hierarchies of uniform grids [\[SNYD1987\]](doc/references/%5BSNYD1987%5D_RayTracingComplexModelsContainingSurfaceTessellations.pdf), octrees of implicit surfaces (C++), KD-trees of points, BSP trees of Doom maps.<br><br>**A.5 Appearance.** Phong [\[PHON1975\]](doc/references/%5BPHON1975%5D_IlluminationForComputerGeneratedPictures.pdf), Cook-Torrance [\[COOK1982\]](doc/references/%5BCOOK1982%5D_AReflectanceModelForComputerGraphics.pdf) and energy-conserving materials; image, normal and procedural solid textures [\[PERL1985\]](doc/references/%5BPERL1985%5D_AnImageSynthesizer.pdf); ambient, directional, point and spot lights; cube and sphere map backgrounds.<br><br>**A.6 Persistence.** Reads `.obj`, `.3ds`, `.ply`, `.wrl`, `.md2`, `.mgf`, `.step` and `.wad`; writes `.obj`, `.wrl`, `.gts`, `.vtk` and `.stl`. [Formats by port](doc/features.md#files). |
| **B: Media** | **B.1 Raster images.** 8 bit, indexed, high dynamic range and block-compressed images, depth buffers; PNG, JPEG, TGA, GIF, PCX, DDS, OpenEXR and Radiance files; tone mapping [\[TUMB1993\]](doc/references/%5BTUMB1993%5D_ToneReproductionForRealisticImages.pdf), [\[WARD1994\]](doc/references/GraphicsGems4.pdf#page=424), [\[FERW1996\]](doc/references/%5BFERW1996%5D_AModelOfVisualAdaptationForRealisticImageSynthesis.pdf).<br><br>**B.2 Calligraphic draw commands.** Lists of 2D and 3D lines; Tektronix 4014 streams, vector fonts, and simulation of the beam and phosphor of a cathode ray tube (C++).<br><br>**B.3 Sound.** PCM samples, WAV files, tones of the PC speaker; MP3 and Ogg Vorbis (C++).<br><br>**B.4 Music.** MIDI sequences; banks of FM instruments and of recorded instruments (Gravis UltraSound patches).<br><br>**B.5 Video.** VP6 decoding (C++). |
| **C: Visualization** | **C.1 Lines.** Wireframe; calligraphic hidden line [\[APPE1967\]](doc/references/%5BAPPE1967%5D_TheNotionOfQuantitativeInvisibilityAndTheMachineRenderingOfSolids.pdf).<br><br>**C.2 Surfaces.** Calligraphic hidden surface with shadows [\[WEIL1977\]](doc/references/%5BWEIL1977%5D_HiddenSurfaceRemovalUsingPolygonAreaSorting.pdf); polygon scan conversion; flat, Gouraud, Phong [\[PHON1975\]](doc/references/%5BPHON1975%5D_IlluminationForComputerGeneratedPictures.pdf) and Cook-Torrance [\[COOK1982\]](doc/references/%5BCOOK1982%5D_AReflectanceModelForComputerGraphics.pdf) shading, bump mapping [\[BLIN1978b\]](doc/references/%5BBLIN1978b%5D_SimulationOfWrinkledSurfaces.pdf).<br><br>**C.3 Rays.** Raytracing [\[WHIT1980\]](doc/references/%5BWHIT1980%5D_AnImprovedIlluminationModelForShadedDisplay.pdf); raymarching of signed distances [\[HART1996a\]](doc/references/%5BHART1996a%5D_SphereTracingAGeometricMethodForTheAntialiasedRayTracingOfImplicitSurfaces.pdf), interval and Lipschitz searches (C++).<br><br>**C.4 Global illumination.** Radiosity [\[GORA1984\]](doc/references/%5BGORA1984%5D_ModelingTheInteractionOfLightBetweenDiffuseSurfaces.pdf) in its Galerkin form, by gathering or shooting [\[COHE1993\]](doc/references/%5BCOHE1993%5D_RadiosityAndRealisticImageSynthesis.pdf), with form factors by cubature rules [\[BEKA1996\]](doc/references/%5BBEKA1996%5D_ErrorControlForRadiosity.pdf), hierarchical refinement and clustering [\[SILL1995a\]](doc/references/%5BSILL1995a%5D_FeatureBasedControlOfVisibilityErrorAMultiResolutionClusteringAlgorithmForGlobalIllumination.pdf), [\[SILL1995b\]](doc/references/%5BSILL1995b%5D_AUnifiedHierarchicalAlgorithmForGlobalIlluminationWithScatteringVolumesAndObjectClusters.pdf), shaft culling [\[HAIN1991\]](doc/references/%5BHAIN1991%5D_ShaftCullingForEfficientRayTracedRadiosity.pdf) and discontinuity meshing [\[BAUM1991\]](doc/references/%5BBAUM1991%5D_MakingRadiosityUsableAutomaticPreprocessingAndMeshingTechniquesForTheGenerationOfAccurateRadiositySolutions.pdf), [\[LISC1992\]](doc/references/%5BLISC1992%5D_DiscontinuityMeshingForAccurateRadiosity.pdf), [\[LISC1993\]](doc/references/%5BLISC1993%5D_CombiningHierarchicalRadiosityAndDiscontinuityMeshing.pdf).<br><br>**C.5 Graphics hardware.** OpenGL, WebGL 2 and Vulkan 1.4 with ray queries (C++).<br><br>**C.6 Stereo.** Anaglyphs, wiggle images and autostereograms. |
| **D: Auralization** | FM synthesis; emulation of the OPL sound chip; synthesis from recorded instruments; synthesis of PC speaker tones; mixing of simultaneous sounds with volume and panning. |
| **E: Human machine interaction** | **E.1 Interface.** Sets of viewports, menus, dialogs and property editors, described in files that every window system reads.<br><br>**E.2 Interaction techniques.** Camera controllers (orbit, walk, Blender, Google Earth and others); translation, rotation and scale gizmos; picking with rays; tangible interfaces over the network.<br><br>**E.3 Devices.** Swing, Motif, Athena, GTK 4, Cocoa, web pages and framebuffer; Java Sound, ALSA, OSS, Core Audio and Web Audio.<br><br>**E.4 Remote control.** Commands to the Scene Editor by the Model Context Protocol (Java and C++). |
| **F: Model update** | **F.1 Animation.** Clock events at 24 per second, MD2 character poses, camera turns.<br><br>**F.2 Collision detection.** A moving body against the walls, steps and openings of a Doom map.<br><br>**F.3 Physics.** Thrust, friction and gravity of a walking body, in steps of 1/35 s, and playback of recorded games. |

### Connectors

| Connector | Flow | Methods |
|---|---|---|
| **1** | B&nbsp;→&nbsp;A | Images become textures, normal maps and backgrounds; glyphs of fonts become parametric curves. |
| **2** | A&nbsp;→&nbsp;C | Each renderer takes what it needs from the model: a prepared scene with its acceleration structure for rays, polyhedra for hidden lines and surfaces, triangles for the graphics hardware. |
| **3** | C&nbsp;→&nbsp;B | Raster renderers write images and depth buffers; calligraphic renderers write lists of lines. |
| **4** | A&nbsp;→&nbsp;D | The model names its songs and sounds: each Doom map has its song. The scene has no sound sources, and distance and occlusion do not change what is heard. |
| **5** | B&nbsp;→&nbsp;D | MIDI sequences, instrument banks and recorded sounds feed the synthesizers and the mixer. |
| **6** | D&nbsp;→&nbsp;B | The synthesizers fill buffers of PCM samples as the device asks for them. |
| **7** | B&nbsp;→&nbsp;E | Images and lines go to a window or a framebuffer; PCM samples go to the sound device, with conversion of rate, bits and channels. |
| **8** | E&nbsp;→&nbsp;F | Key, mouse and network events become commands: walk, turn, play, pause. |
| **9** | F&nbsp;→&nbsp;A | The update writes camera positions, character poses and heights of floors and ceilings. |
| **10** | A&nbsp;→&nbsp;F | Collision detection reads the walls near the body from a grid of blocks, and the floors from the BSP tree. |
| **11** | E&nbsp;→&nbsp;A | Gizmos, menus and dialogs create, select, transform and delete bodies; camera controllers move the camera; settings choose the renderer of each viewport. |

## Comparison of algorithms on the same scene

The Scene Editor gives each viewport its own algorithm. Here, clockwise from the
top left: hidden surfaces with shadows [\[WEIL1977\]](doc/references/%5BWEIL1977%5D_HiddenSurfaceRemovalUsingPolygonAreaSorting.pdf), raytracing
[\[WHIT1980\]](doc/references/%5BWHIT1980%5D_AnImprovedIlluminationModelForShadedDisplay.pdf), hidden lines [\[APPE1967\]](doc/references/%5BAPPE1967%5D_TheNotionOfQuantitativeInvisibilityAndTheMachineRenderingOfSolids.pdf) and raymarching.

![Scene Editor with four rendering algorithms](doc/images/sceneEditor.png)

| Raymarching with refraction | 40 boolean subtractions on one solid |
|:---:|:---:|
| ![Glass solids by raymarching](doc/images/raymarching.jpg) | ![Kurlander bowl lit from inside](doc/images/booleanOperations.jpg) |

## Scope

- **Solid modeling.** Boundary representations are built with Euler operators and
  combined with boolean operations. Quadrics, polynomials, blobs, voxels and
  height fields share the same scenes.
- **Visualization.** On the CPU, with no graphics library: wireframe, hidden lines,
  hidden surfaces, raytracing and raymarching (C++). On the GPU: OpenGL, WebGL
  and Vulkan 1.4 (C++).
- **Global illumination.** A Galerkin radiosity library, with five tone mapping
  operators. [rpkCpp](https://github.com/OscarChavarro/rpkCpp) is the program built on it.
- **Sound, music and video.** Synthesis of FM and recorded instruments, and
  decoding of MP3, Ogg Vorbis and VP6 (C++).
- **Interaction.** Cameras, gizmos, viewports and event controllers are independent
  of the window system: Swing, Motif, Athena, GTK 4, Cocoa or a web page.
- **Portability.** The same scene editor runs in a browser, on a Unix
  workstation and on [a kernel that boots without an operating system](cpp/x86_64_smp_kernel/README.md).

The code cites the papers it implements, and [doc/references](doc/references)
keeps the bibliography. [doc/features.md](doc/features.md) lists what each port has today.

## First run

On Linux or macOS with JDK 17 and Gradle 9, these commands open the Scene Editor:

```bash
git clone https://github.com/OscarChavarro/vitral.git
cd vitral/java/testsuite/ApplicationCases/SceneEditorApplication
./run.sh
```

[doc/install.md](doc/install.md) has the packages for C++, TypeScript, sound, video and GPU.

## Ports

| Port | Purpose |
|---|---|
| [`java/`](java) | Reference implementation; the other ports keep its class and method names |
| [`cpp/`](cpp/README.md) | Widest set of features; native programs without the STL |
| [`typescript/`](typescript/README.md) | Scenes and assets in web pages; rendering in Node.js |
| [`rust/`](rust/README.md) | Safe Rust without external crates; only the Java layer so far |
| [`turboc/`](turboc/README.md) | Compilers from 1992 to 2007: MS-DOS, Debian 1.1, IRIX, Tru64 |

## Documentation

- [Installation](doc/install.md), [features by port](doc/features.md) and
  [supported systems](doc/portability.md)
- [Raymarching](doc/sdf.md), [computing on the GPU](doc/vulkan.md),
  [shader programming](doc/shaderStandards.md), [audio](doc/audio.md) and
  [command line options](doc/commandLineOptions.md)
- [Plans and design reports](doc/agents), for people and AI agents who change the code

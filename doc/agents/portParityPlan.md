# Port parity plan

What the `cpp`, `turboc` and `typescript` ports still lack of the Java
reference, and the plan to close it. The cores (`base`) are close to parity:
geometry, scenes, CSG, boolean operations, triangulation, raytracing, hidden
lines and surfaces, global illumination, widgets, dialogs and viewports are in
the four ports. The gaps are in file formats, OpenGL 1.2 adapters and Java-only
applications.

The comparison is by name of class and public method (production code only). A
class that exists with other name, or inside other file, can look absent:
confirm each item in the code before working on it. A primitive renderer, a
shader or a JNI wrapper that does not make sense in a technology is not a gap.

## What exists

| Feature | java | cpp | turboc | typescript |
|---|---|---|---|---|
| Readers of `EnvironmentPersistence` | OBJ, 3DS, PLY, VRML, GTS, VTK, ASE, Need for Speed | OBJ, 3DS, PLY, VRML | OBJ, 3DS, PLY, VRML | as Java |
| Other readers (MIT, MGF, MD2, altimetry, Doom WAD, curves, patches) | yes | yes | yes | yes |
| Writers OBJ, GTS, VTK, VRML | yes | yes | yes | yes |
| STEP: read, write | yes, yes | yes, no | no, no | yes, yes |
| STL: write (no port reads it) | yes | yes | no | yes |
| XML importer | yes | no | no | yes |
| Animation events | yes | yes | no | yes |
| Sound playback | Java Sound | ALSA, Core Audio, OSS | silent | Web Audio |
| MP3, Ogg Vorbis | model only | yes (mpg123, libvorbis) | no | model only |
| Music: FM synthesis | yes | yes | yes, without sound | yes |
| Music: wave tables | yes | yes | model and reader | FluidSynth in WebAssembly |
| VP6 video | no | yes (`cpp/avcodec`) | no | no |
| GPU | JOGL 2 and 4, Android | OpenGL 1.2 and 4.1, Vulkan 1.4 | OpenGL 1.2 | WebGL 2 |
| Raymarching of distance fields | no | yes | no | no |
| Scene editor | Swing | Xt (Athena, Motif), GTK 4, framebuffer, kernel | Xt (Athena, Motif); menus only in DOS | web |

### Differences that stay

- `NativeLibraryLoader`, `NativeImageReaderWrapper` and `_DecodedImage` are JNI
  glue of Java. C++ and Turbo C++ link libpng and libjpeg, or the ones of
  `pkgs/`.
- The primitive lists (`ArrayListOfInts`...) are not needed where the templates
  of the `java::` layer exist.
- Turbo C++ has no `Niederreiter63` (no 64-bit integer), no GLSL classes, no
  parallel hidden line renderer and no sound device.
- TypeScript names its GPU texture `WebGLImageTexture`, because the browser has a
  `WebGLTexture`, keeps the files in `@vitral/fs`, and has no window options
  (`gui/window`), which are of native programs.
- A `.dds` or Targa image that can not be read is a null in C++ and Turbo C++,
  and an `ImageNotRecognizedException` in Java and TypeScript.
- Java, Turbo C++ and TypeScript read half-float OpenEXR scanlines without
  compression or with PIZ. C++ reads the rest with the OpenEXR library
  (`WITH_OPENEXR`).
- The nested classes of Java are classes of their own in the other ports
  (`WidgetDialog.Element` is `WidgetDialogElement`).
- Trigonometric functions of the C library and of Java may differ in the last
  digit, so an angle read from a VRML file (`texturedBox.wrl`) may too.
- `cpp/opengl1` is `cpp/opengl4` without shaders, so the shader classes do not
  apply to it.

## Limits

### Absent classes of the core

| Classes | Absent in |
|---|---|
| `ReaderAse`, `ReaderBinNeedForSpeed`, `ReaderGts`, `ReaderVtk`, `ViewpointBinaryPersistence`, `_CScanf` | cpp, turboc |
| `StepWriter` and its emitters | cpp, turboc |
| `StepReader`, `StlWriter`, with their helpers | turboc |
| `XmlImporter`, `XmlNode`, `XmlNodeParam` | cpp, turboc |
| `ImagePersistenceSGI`, `ImagePersistenceHelper`, `ImageNotRecognizedException`, `ShapeDescriptorPersistence` | cpp, turboc |
| `NAryTree` and its nodes, `FundamentalEntity`, `ModelElement` | cpp, turboc |
| `SignalProcessing`, `SolverPolynomialQuarticBairstow`, `RenderingStatistics`, `SpharmonicKitWrapper`, `LzwWrapper` | cpp, turboc |
| `LinearAlgebraBackend`, `StrategySelector`, `MatrixAlgorithmsSupport` | cpp, turboc |
| `InformationDialog` | cpp, turboc |
| `AnimationEvent`, `AnimationEventGenerator`, `AnimationListener`, `Md2AnimationListener` | turboc |
| `WavPersistence`, `AudioCompressed` and its persistence, `SampledSynthesizer` | turboc |
| `Component`, the shape descriptor generators | cpp, turboc, typescript |

### Absent methods, in C++ and Turbo C++

- `Camera`: `calculateNearPlane`, `calculateFarPlane`, `calculateUPlane`,
  `calculateVPlane` and their `AtPixel` variants, `getBoundingPlanes`,
  `boundingConvexPolyhedraIsVisible`, the Cohen-Sutherland line clipping,
  `convertViewportPointToUnitSquare`, `viewport2UnitSquareTransform`.
- `ComputationalGeometry.cohenSutherlandLineClipping2D`.
- `ImagePersistence`: `exportBMP`, `exportGIF`, `exportJPG`, `exportPNM`,
  `exportPNG_24bitRgb`.
- Images: `ZBuffer.getZ` and `setZ`, the pixel accessors of
  `RGBAImageCompressed`, `exportToRgbImage`, `getRawImageSizeInBytes`,
  `getPixel8bitGrayScale`, `NormalMap.exportToRgbaImage`.
- `VSDK`: `formatByteAsHex`, `formatIntAsHex`, `formatNumberWithinZeroes` and
  other conversions.
- `LinearAlgebraEngine`: choice of strategies; `QuadMesh.doContainmentTest`;
  `PolyhedralBoundedSolidDebugger.execute`.
- Turbo C++ only: `HiddenLineRenderer.executeAppelAlgorithmWithDiagnostics` and
  `edgeTypeName`.

TypeScript has no significant method gap.

### Adapters

| Adapter | Lacks, against `jogl4` or `awt` |
|---|---|
| `cpp/opengl4` | `ShaderLoader` (check if other class does it) |
| `cpp/opengl1` | cube map background, chained renderer, MD2 mesh, debug view of boundary representation, simple material, solid texture, and the Doom renderers |
| `turboc/opengl1` | box, cone, torus, tube, infinite plane, height field, implicit solid, quadric, voxels, boundary representation, triangle and quad meshes, strips, mesh groups, explicit surfaces, patches, curves, simple material, solid texture |
| `typescript/webgl` | nothing |
| 2D drawing, C++ and Turbo C++ | `Calligraphic2DBuffer`, `IndexedColorImage` and `RGBColorPalette` renderers, and `CollapsablePanel` |
| 2D drawing, TypeScript | `IndexedColorImage` renderer, and a dialog host like `SwingDialogHost` |

`java/jogl2` has classes that `jogl4` and the other ports lack: the nine stereo
strategies, fixed and simple backgrounds, HUD icons, percentage wheel, progress
monitor, z-buffer, projected view, simple bodies, shape matching and tesselator
routines. Until stage 1 decides about them they are out of the target.

### Scene editor and testsuite

- Web editor: one class has the MCP protocol instead of `MCPJson`,
  `MCPSceneTools`, `MCPViewportTools` and `MCPSceneSerializer`. It has no
  `XmlManager`, no classes of `application/commands`, no
  `SceneHierarchyPresenter` or `SceneSelectionOperation`, and no panel for
  functional explicit surfaces.
- Turbo C++ editor: no `MCPSceneSerializer` or `RenderTechnology`; its Xlib
  renderer has the code of `ProjectedLinesViewBuilder`.
- Offline examples: `KurlanderBowlBuilder` and
  `PolyhedralBoundedSolidExpotImportExample` are only in Java,
  `SoundPlayerExample` in Java and C++, `ImageOfflineExample` is missing in
  TypeScript.
- GPU examples: Turbo C++ has no boundary representation or solid texture
  example. The one of shaders does not apply.
- Only Java: `AndroidVitralSceneEditor`, `CommandServer`, `SciVisApplication`,
  `SearchEngineFor3DModels`, `Jogl2Examples`, `Techniques`, `Benchmarks`,
  `VSDKExamples`, `DistributedExamples`. Only C++: `Vulkan14Examples`, Sketchpad
  and `AudioNoteSynth`.

## Future work

Port each Java class literally, with the same names and order of methods, and
compare its output with Java. `turboc` starts from the C++ file. A gap that is
accepted moves to "Differences that stay".

1. **Decisions that remove work.** For each JOGL 2 class: move it to `jogl4` or
   retire it. Which Java-only programs are worth having in other ports. If the
   XML importer goes to C++ (it has a DOM) or stays in Java and TypeScript. If
   the readers of ASE and Need for Speed go to C++.
2. **Core of C++ and Turbo C++.** The methods listed above, starting with
   `Camera` and the images; then `NAryTree`, `SignalProcessing`,
   `SolverPolynomialQuarticBairstow` and `RenderingStatistics`; the animation
   events in Turbo C++. Done when their Java tests pass, translated.
3. **Formats.** C++: `StepWriter`, `ReaderGts`, `ReaderVtk`,
   `ImagePersistenceSGI`, and the export of BMP and PNM. Turbo C++: the same,
   with `StlWriter` and `StepReader`. No external library is needed. Done when
   the files written are byte for byte the ones of Java, and the readers give the
   same dump for the models of `etc/`.
4. **Adapters.** The primitive renderers of `turboc/opengl1`, copied from
   `cpp/opengl1`; the missing ones of `cpp/opengl1`; the three 2D renderers over
   Xlib; the dialog host of HTML. The projected drawing of
   `XlibDrawingAreaRenderer` already has most of the code of the first of the
   2D ones.
5. **Automatic check.** `scripts/checkPortParity.py`: the comparison of names of
   this document, with an allow list of "Differences that stay", which fails
   when a gap appears that is not in the list. It ignores accessors of records
   and enums (`value`, `getCode`), `assign`, and nested types.
6. **Scene editors.** Split the MCP class of the web editor and add what it
   lacks; `MCPSceneSerializer` and `RenderTechnology` in Turbo C++. In C++ and
   Turbo C++, write in each Xt class which AWT class of Java it replaces.
7. **Offline examples.** `KurlanderBowlBuilder` and
   `PolyhedralBoundedSolidExpotImportExample` (after `StepWriter`), and
   `ImageOfflineExample` in TypeScript.

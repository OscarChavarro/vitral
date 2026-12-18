# Thin adapters plan

## Goal

The libraries that bind Vitral to a technology (the *adapters*) must be as
thin as possible, and everything they could share must live in `base`:

| Port | Adapters |
|---|---|
| Java | `awt`, `jogl2`, `jogl4` |
| C++ | `opengl1`, `opengl4`, `glut`, `glfw`, `gtk4`, `xt`, `xaw`, `xm` |
| Turbo C++ | `opengl1`, `glut`, `xt`, `xaw`, `xm` |
| TypeScript | `webgl` (it follows `jogl4`, as `@vitral/webgl`) |

**Rule.** A method stays in an adapter only if it uses the technology of that
adapter (its API calls, its types, its resources). Anything else moves to
`base`:

- Decisions about *what* to present: which elements, in which order, with
  which colors, which ones are translucent, which labels are visible, where a
  HUD element is placed. These belong to the model class (for example
  `TranslateGizmo`), or to a painter of `base` that turns the model into a
  list of primitives.
- Geometry built for presentation: vertex, normal, texture coordinate and
  color arrays, line sets, tessellations, cache keys of those tessellations.
- Algorithms with no technology in them: image decompression, layout,
  clipping, text decoding, numeric routines.

The adapter keeps only the translation of those primitives to its API: buffer
uploads, state changes, draw calls, widget creation, event conversion.

Code repeated inside one adapter (for example the uniform setters of the
`jogl4` renderers) is gathered in one helper of that adapter.

## Model: draw lists

`base` already has this design for 2D gizmos: the painters of
`vsdk.toolkit.render.gizmo` (`TranslateGizmo2DPainter`,
`InputGizmo2DPainter`...) turn a gizmo into a `Gizmo2DDrawList`, and the
backends (`AwtGizmo2DDrawListRenderer`, `XlibGizmo2DDrawListRenderer`,
`HtmlGizmo2DDrawListRenderer`) only walk the list. This plan extends it:

- **3D primitives.** A technology independent list of world space primitives
  (triangles, strips, fans, lines, points; each with its color, opacity and
  width, and whether it is drawn in the translucent pass), produced by the
  3D painters of the gizmos. The OpenGL 1 adapters draw it in immediate mode,
  the OpenGL 4 and WebGL adapters with their colored primitive renderers.
- **Overlay primitives in OpenGL.** The overlay primitives of
  `Gizmo2DDrawList` (rectangles, lines, labels) get an OpenGL backend, so the
  input gizmo and the other HUD elements use the same painters in every
  adapter. Labels are images created by the window system adapter (the label
  image providers), drawn as textures.
- **Vertex arrays.** One builder of triangle meshes (positions, normals,
  texture coordinates; frustums, disks, quads, back sides) and one builder of
  line sets (positions and colors), replacing the `MeshBuilder` classes and
  the `addLine`/`addVertex`/`toArray` helpers repeated in the renderers.

## Inventory

Found with a static analysis of every method (does it use the technology of
its adapter, directly or through another method of its class?), plus a
reading of the renderers whose methods mix both kinds of code. The C++ and
Turbo C++ adapters follow the Java ones (`opengl1` follows `jogl2`, `opengl4`
follows `jogl4`), so each item applies to all of them.

### 1. Gizmos

- `Jogl2TranslateGizmoRenderer`, `Jogl2RotateGizmoRenderer`,
  `Jogl2ScaleGizmoRenderer`, `Jogl4TranslateGizmoRenderer`,
  `Jogl4RotateGizmoRenderer`, `Jogl4ScaleGizmoRenderer`,
  `Jogl4ReferenceFrameGizmoRenderer`, `Jogl4InfinitePlaneGizmoRenderer` (and
  the `opengl1`, `opengl4` and `webgl` ones): the elements drawn, their order,
  the opaque and translucent passes, the darker base of the cones, the lit
  elements of the 3ds Max style. They become 3D painters of `base`.
- `Jogl4InputGizmoRenderer` repeats the layout of `InputGizmo2DPainter` line
  by line; it becomes that painter plus the OpenGL overlay backend.
- `Jogl4CameraControlGizmoRenderer`: the area of the HUD in the viewport,
  the surface configuration, the edge colors, and the rule of the visible
  face labels (`MIN_LABEL_VISIBILITY`) go to `CameraControlGizmo`.
- `Jogl4RayGizmoRenderer`: the default light, the surface configuration, the
  roll indicator matrix and material go to `RayGizmo`.
- `Jogl2CurvedArrowOverPlaneRenderer` and
  `Jogl4PolyhedralBoundedSolidDebugRenderer` repeat `curveFactor` and
  `curveSlope`.

Done in the four ports. The shared code is in `base`:

- `vsdk.toolkit.render.gizmo`: the 3D painters (`TranslateGizmo3DPainter`,
  `RotateGizmo3DPainter`, `ScaleGizmo3DPainter`,
  `ReferenceFrameGizmo3DPainter`, `InfinitePlaneGizmo3DPainter`,
  `CameraControlGizmo3DPainter`) write to a `GizmoPrimitiveSink`: the
  `Gizmo3DDrawList` of the depth buffer adapters, or the `Gizmo2DProjector`
  that turns the same primitives into a `Gizmo2DDrawList`, so the 2D
  painters reuse them (only their labels are their own, see `paintLabels`
  and `paintArcLabel`). `ReferenceFrameGizmo2DPainter` lays out the labels
  of the axes.
- `vsdk.toolkit.render`: `HomogeneousClipper` (points, segments and
  polygons against the clip volume), used by `ThickLineTessellator` (wide
  lines as triangles, for the core profiles), `ClipSpaceLineProjector` (the
  hidden line and projected views) and `Gizmo2DProjector`;
  `CurvedArrowOverPlaneBuilder`; `LabelImageProvider` and `LabelImageCache`
  (the label images drawn as textures, and the text measurer of the 2D
  painters).
- `RayGizmo` and `InfinitePlaneGizmo`: the lights, surface configuration,
  roll indicator matrix and material, and the frame of the plane.

Each OpenGL and WebGL adapter keeps a `Gizmo3DDrawListRenderer`, a
`Gizmo2DDrawListRenderer` (overlay of labels, lines and polygons), the
`CameraControlGizmoRenderer` (HUD viewport and depth) and the
`RayGizmoRenderer` (the indicator mesh in GPU buffers); the per gizmo
renderers and the adapter label image providers are gone. The uniform
setters of the GL4 and WebGL renderers are in `Jogl4ShaderUniforms`,
`OpenGL4ShaderUniforms` and `WebGLShaderUniforms`.

### 2. GUI elements drawn by OpenGL

- `Jogl2HudIconRenderer`, `Jogl2PercentageWheelWidgetRenderer` (sector
  geometry, label placement), `Jogl2ProgressMonitorRenderer`.
- `Jogl4ViewportWindow` and `Jogl4ViewportSetRenderer`: grid lines, frame and
  label layout of the viewports.
- `Jogl4PolyhedralBoundedSolidDebugHUDRenderer`: vertex grouping, projection
  and visibility of the vertex labels.

Done in the four ports. The shared code is in `base`:

- `vsdk.toolkit.render.viewport.ViewportDecorationPainter`: the border of a
  viewport (into a `GizmoPrimitiveSink`, in normalized device coordinates),
  the reference grid (turned to face the orthogonal side views) and the
  title (into a `Gizmo2DDrawList`, informing the viewport of its area).
- `vsdk.toolkit.render.PolyhedralBoundedSolidDebugHUDPainter`: the labels of
  the selected face and of the vertices of the solid debugger, into a
  `Gizmo2DDrawList`.
- `vsdk.toolkit.render.feedback.ProgressMonitorPainter`: the frame,
  interior and bar of a `ProgressMonitor`.
- `vsdk.toolkit.render.visualAnalytics.PercentageWheelWidgetPainter`: the
  layers of the wheel, and the placement of the sector texts and the title
  (`TextPlacement`), which each adapter draws with its own fonts.

The viewport windows and set renderers of `jogl4`, `opengl4`, `opengl1`
and `webgl` draw those lists with their `Gizmo3DDrawListRenderer` and
`Gizmo2DDrawListRenderer`; the debugger HUDs of the examples draw the
labels with `AwtGizmo2DDrawListRenderer`, `OpenGL4LabelCanvas::drawLabels`
and `HtmlGizmo2DDrawListRenderer`, and the per adapter
`PolyhedralBoundedSolidDebugHUDRenderer`s are gone. In `jogl2`,
`Jogl2ProgressMonitorRenderer` and `Jogl2PercentageWheelWidgetRenderer`
draw the painters' primitives with
`Jogl2Gizmo3DDrawListRenderer.drawWithCurrentMatrices`, and
`Jogl2HudIconRenderer` lost its overload with hard-coded image paths (it
had no callers).

### 3. Vertex arrays

- `Jogl2MeshBuilder`, `Jogl4MeshBuilder`, `OpenGL1MeshBuilder`,
  `OpenGL4MeshBuilder`, `WebGLMeshBuilder`: the same primitives.
- Line set helpers in `Jogl4CameraRenderer`, `Jogl4ViewportWindow`,
  `Jogl4Polygon2DRenderer`, `Jogl4PolyhedralBoundedSolidDebugRenderer`,
  `Jogl4SimpleCorridorSample`, `Jogl4Md2MeshRenderer`, `Jogl4ArrowRenderer`.

Done in the four ports: `vsdk.toolkit.render.TriangleArrayBuilder` builds
the triangle arrays (positions, normals, texture coordinates and, when
asked, tangent frames; double sided copies; frustums and disks), and the
mesh builders of `jogl2`, `jogl4`, `opengl1`, `opengl4` and `webgl` only
copy its arrays into their meshes. The line sets of the camera volume, the
bounding box and the selection mark, the axes of a matrix and the light
gizmo (part of stage 4) are painted into a `Gizmo3DDrawList` by
`CameraVolumePainter`, `BoundingBoxPainter`, `MatrixAxesPainter` and
`gizmo.LightGizmo3DPainter`; the line renderers draw such a list with
`drawLineList` (`Jogl2Gizmo3DDrawListRenderer.drawWithCurrentMatrices` in
`jogl2`). The other line sets of the list above are built by
`PolyhedralBoundedSolidDebugPainter` (with points in `Gizmo3DDrawList`),
`Polygon2DPainter`, `Md2FrameBuilder` and the arrow mesh of
`GeometryTessellator`; `Jogl4ViewportWindow` was already thin.

### 4. Geometry built for presentation

- Camera frustum and light patterns (`Jogl4CameraRenderer`,
  `Jogl4LightRenderer`), bounding boxes (`Jogl4MinMaxRenderer`), normals
  (`Jogl4MeshRenderer`), parametric curves (`Jogl4ParametricCurveRenderer`),
  the arrow mesh (`Jogl4ArrowRenderer.buildArrowMesh`), torus points and
  normals, the shown extent of infinite planes, MD2 frames.
- Boundary representations: smoothed vertex normals, flat shaded triangles
  and colors (`Jogl4PolyhedralBoundedSolidRenderer`), the debug line sets
  (`Jogl4PolyhedralBoundedSolidDebugRenderer`), the boundary-only faces
  decision (`Jogl2PolyhedralBoundedSolidFaceRenderer`).
- Tessellation cache keys (`meshKey`/`keyOf` of about twenty renderers).

Done in the four ports: `GeometryTessellator` (meshes and cache keys of the
geometries, shown extent of infinite planes), `MeshNormalLines`,
`TorusPainter`, `ParametricCurvePainter`, `PolyhedralBoundedSolidShading`
and `LightGizmo3DPainter.paintCross`. Kept in the adapters: the GLU face
tessellation of the GL4 boundary representation renderer and the vertex
normals of the `jogl2` geometry and sphere renderers.

### 5. Images

- DXT decompression (`Jogl4RGBAImageCompressedRenderer` and its `opengl1`
  and `opengl4` equivalents) goes to the compressed image of `base`.

Done in the four ports: `RGBAImageCompressed.decompressToRgba()`.

### 6. Stereo and framework

- The parameters and channel matrices of the stereo strategies
  (`Jogl2StereoStrategy*Renderer`) go to a technology independent model.
- `ShapeDescriptor3DGenerator` (spherical harmonics, unit cube posing,
  primitive counts) goes to the framework of `base`.

Done: `vsdk.toolkit.render.stereo` (`StereoChannel`, `StereoAnaglyphModel`,
`StereoWiggleSchedule`, `AutoStereogramParameters`) in the four ports;
`ShapeDescriptor3DGenerator` is in the Java framework of `base`, with its GL
methods in `Jogl2ShapeDescriptor3DGenerator` (the other ports have no shape
matching). The PBuffer, quad buffer and cyclopean strategies only make GL
calls.

### 7. Window system adapters

- Label images: the composition of the glyph coverage into an RGBA image
  and the UTF-8 decoding (`GlfwSystem.calculateLabelImage`), shared by the
  label image providers.
- Row flattening of the tree views (`XtTreeView`, `Gtk4TreeView`) and the
  form logic of the dialog hosts (`XtDialogHost`, `Gtk4DialogHost`,
  `SwingDialogHost`).
- Locale name rules of `XtTextEncoding`, channel arithmetic of
  `XlibColorPalette`.

Done in the four ports: `DialogFormLayout`, `LabelImageComposer` and
`DialogTreeRows` (used by `SwingDialogHost`, `GlfwSystem`, `XtTreeView`,
`Gtk4TreeView` and the HTML dialog host). Kept: the form building of
`XtDialogHost` and `Gtk4DialogHost`, which accept tree and action elements
that `DialogFormLayout.flattenFormElements` rejects; `XtTextEncoding` and
`XlibColorPalette` (only in the C++ ports, with no Java reference).

### 8. Fixtures

- The geometry of the `SimpleCorridorSample` fixtures (`jogl2`, `jogl4`,
  `opengl1`, `opengl4`) goes to `base`.

Done in the four ports: `vsdk.toolkit.fixtures.SimpleCorridorSample`.

### 9. Media player and audio

- The states and the positions of the player, the conversion of the samples,
  the thread of the devices and the clicks of the bar were in the adapters
  (`WebAudioPcmSoundPlayer`, `JavaSoundPcmSoundPlayer`) and in
  `DoomAssetViewer`.

Done in Java and TypeScript: `PcmSoundPlayer`, `StreamedPcmSoundOutput`,
`BlockingSoundDevice` (not in TypeScript, which has no threads that wait),
`MediaPlayerBarController` and `DoomSoundLumpPersistence` in `base`; the
adapters are `WebAudioPcmSoundOutput` and `JavaSoundDevice`. In C++ the
classes of sound, with `AlsaSoundDevice` and `CoreAudioSoundDevice`. The
bar and its renderers are also in C++ and Turbo C++, which plays in silence.
Pending: its renderers for `jogl4` and `jogl2` (`doc/audio.md`, section 8).

## Procedure

For each item, in this order:

1. Java: move the code to `base` (or to the model class), with its tests in
   `java/base`; make every Java adapter use it; check that the adapters keep
   their output (the testsuite programs, and the offscreen renderings where
   there are some).
2. The same in `cpp/base` and the `cpp` adapters, `turboc/base` and the
   `turboc` adapters (Turbo C++ restrictions, 8.3 names), and `typescript/base`
   with `typescript/webgl`, with the tests mirrored 1:1.
3. Compile every adapter (`clean.sh` and `compile.sh` of each port) and run
   the parallel test suites.

The stages follow the inventory: gizmos and GUI elements first (sections 1
and 2), then vertex arrays (3), which the remaining geometry sections use,
then sections 4 to 8.

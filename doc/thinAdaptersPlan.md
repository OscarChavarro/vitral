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

### 2. GUI elements drawn by OpenGL

- `Jogl2HudIconRenderer`, `Jogl2PercentageWheelWidgetRenderer` (sector
  geometry, label placement), `Jogl2ProgressMonitorRenderer`.
- `Jogl4ViewportWindow` and `Jogl4ViewportSetRenderer`: grid lines, frame and
  label layout of the viewports.
- `Jogl4PolyhedralBoundedSolidDebugHUDRenderer`: vertex grouping, projection
  and visibility of the vertex labels.

### 3. Vertex arrays

- `Jogl2MeshBuilder`, `Jogl4MeshBuilder`, `OpenGL1MeshBuilder`,
  `OpenGL4MeshBuilder`, `WebGLMeshBuilder`: the same primitives.
- Line set helpers in `Jogl4CameraRenderer`, `Jogl4LineRenderer`,
  `Jogl4InfinitePlaneGizmoRenderer`, `Jogl4ViewportWindow`,
  `Jogl4Polygon2DRenderer`, `Jogl4PolyhedralBoundedSolidDebugRenderer`,
  `Jogl4SimpleCorridorSample`, `Jogl4Md2MeshRenderer`, `Jogl4ArrowRenderer`.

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
- Clipping of lines to the clip volume (`Jogl4LineRenderer`).
- Tessellation cache keys (`meshKey`/`keyOf` of about twenty renderers).

### 5. Images

- DXT decompression (`Jogl4RGBAImageCompressedRenderer` and its `opengl1`
  and `opengl4` equivalents) goes to the compressed image of `base`.

### 6. Stereo and framework

- The parameters and channel matrices of the stereo strategies
  (`Jogl2StereoStrategy*Renderer`) go to a technology independent model.
- `ShapeDescriptor3DGenerator` (spherical harmonics, unit cube posing,
  primitive counts) goes to the framework of `base`.

### 7. Window system adapters

- Label images: the composition of the glyph coverage into an RGBA image
  and the UTF-8 decoding (`GlfwSystem.calculateLabelImage`), shared by the
  label image providers.
- Row flattening of the tree views (`XtTreeView`, `Gtk4TreeView`) and the
  form logic of the dialog hosts (`XtDialogHost`, `Gtk4DialogHost`,
  `SwingDialogHost`).
- Locale name rules of `XtTextEncoding`, channel arithmetic of
  `XlibColorPalette`.

### 8. Fixtures

- The geometry of the `SimpleCorridorSample` fixtures (`jogl2`, `jogl4`,
  `opengl1`, `opengl4`) goes to `base`.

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

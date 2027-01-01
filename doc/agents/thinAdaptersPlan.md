# Thin adapters

The libraries that bind Vitral to a technology (the *adapters*) are as thin as
possible, and what they can share is in `base`. This is the state of the four
ports for gizmos, GUI elements, vertex arrays, presentation geometry, images,
stereo, dialogs, fixtures and sound. One piece is left: the renderer of the
media player bar for JOGL.

| Port | Adapters |
|---|---|
| Java | `awt`, `jogl2`, `jogl4` |
| C++ | `opengl1`, `opengl4`, `vulkan14`, `glut`, `glfw`, `gtk4`, `xlib`, `xt`, `xaw`, `xm`, `cocoa`, `svgalib`, and for media `alsa`, `coreaudio`, `oss`, `vorbis`, `mpg123`, `avcodec` |
| Turbo C++ | `opengl1`, `glut`, `xlib`, `xt`, `xaw`, `xm`, `bgi` |
| TypeScript | `webgl` (it follows `jogl4`), `fs` |

`opengl1` follows `jogl2`, and `opengl4` follows `jogl4`.

## The rule

A method stays in an adapter only if it uses the technology of that adapter: its
API calls, its types, its resources. Everything else goes to `base`:

- **What to present**: which elements, in which order, with which colors, which
  ones are translucent, which labels are visible, where a HUD element goes. It
  belongs to the model class, or to a painter that turns the model into a list
  of primitives.
- **Geometry made for presentation**: vertex, normal, texture coordinate and
  color arrays, line sets, tessellations and the keys of their caches.
- **Algorithms without technology**: decompression of images, layout, clipping,
  decoding of text, numeric routines.

The adapter translates primitives to its API: uploads, changes of state, draw
calls, creation of widgets, conversion of events. Code repeated inside one
adapter goes in one helper of it.

## What exists

Packages are under `vsdk/toolkit` in `base`, with the same classes in the four
ports unless said otherwise.

**Draw lists.** A painter writes to a `GizmoPrimitiveSink`: a `Gizmo3DDrawList`
(world space triangles, lines and points with color, opacity, width and pass) or a
`Gizmo2DProjector`, which turns the same primitives into a `Gizmo2DDrawList`
(rectangles, polygons, lines and labels of the overlay). An adapter needs one
renderer for each list (`*Gizmo3DDrawListRenderer`, `*Gizmo2DDrawListRenderer`),
and no renderer for each gizmo.

| Subject | In `base` |
|---|---|
| Gizmos | `render/gizmo`: `TranslateGizmo3DPainter`, `RotateGizmo3DPainter`, `ScaleGizmo3DPainter`, `ReferenceFrameGizmo3DPainter`, `InfinitePlaneGizmo3DPainter`, `CameraControlGizmo3DPainter`, `LightGizmo3DPainter`, and the 2D painters, which reuse them and add only their labels |
| Clipping and wide lines | `geometricProcessing/polygonClippers/homogeneousPolygonClipper`: `HomogeneousPolygonClipper`, used in `render` by `ThickLineTessellator`, `ClipSpaceLineProjector` and `Gizmo2DProjector` |
| Labels | `render`: `LabelImageProvider` and `LabelImageCache` (images drawn as textures, and the measurer of the painters); `LabelImageComposer` (coverage of the glyphs to RGBA) |
| Viewports | `render/viewport/ViewportDecorationPainter`: border, reference grid and title |
| Widgets | `render/feedback/ProgressMonitorPainter`, `render/visualAnalytics/PercentageWheelWidgetPainter` (the adapters draw its texts with their own fonts) |
| Solids | `PolyhedralBoundedSolidDebugPainter`, `PolyhedralBoundedSolidDebugHUDPainter`, `PolyhedralBoundedSolidShading` |
| Triangle arrays | `render/TriangleArrayBuilder`: positions, normals, texture coordinates, tangents, back sides, frustums, disks. The mesh builders of the adapters only copy its arrays |
| Line sets | `CameraVolumePainter`, `BoundingBoxPainter`, `MatrixAxesPainter`, `Polygon2DPainter`, `MeshNormalLines`, `TorusPainter`, `ParametricCurvePainter`, `CurvedArrowOverPlaneBuilder` |
| Meshes and cache keys | `GeometryTessellator`, `Md2FrameBuilder` |
| Images | `RGBAImageCompressed.decompressToRgba()` |
| Stereo | `render/stereo`: `StereoChannel`, `StereoAnaglyphModel`, `StereoWiggleSchedule`, `AutoStereogramParameters` |
| Dialogs | `DialogFormLayout`, `DialogTreeRows` |
| Fixtures | `fixtures/SimpleCorridorSample` |
| Sound | `PcmSoundPlayer`, `StreamedPcmSoundOutput`, `BlockingSoundDevice`, `MediaPlayerBarController` and `DoomSoundLumpPersistence` (`doc/audio.md` has the ports of each one) |

**What stays in an adapter on purpose:**

- The `*CameraControlGizmoRenderer` (viewport and depth of the HUD) and the
  `*RayGizmoRenderer` (mesh of the indicator in buffers of the GPU).
- The uniform setters, in one class for each adapter: `Jogl4ShaderUniforms`,
  `OpenGL4ShaderUniforms`, `WebGLShaderUniforms`.
- The GLU tessellation of faces of the OpenGL 4 renderer of boundary
  representations, and the vertex normals of the geometry and sphere renderers of
  `jogl2`.
- The stereo strategies of PBuffer, quad buffer and cyclopean image, which only
  make OpenGL calls.
- The form building of `XtDialogHost` and `Gtk4DialogHost`: they take tree and
  action elements, which `DialogFormLayout.flattenFormElements` rejects.
- `XlibColorPalette` (`cpp/xt`, `turboc/xt`) and `XtTextEncoding` (`turboc/xt`),
  which have no equivalent in Java.
- `ShapeDescriptor3DGenerator` is only in Java, in `base`, with its OpenGL
  methods in `Jogl2ShapeDescriptor3DGenerator`; the other ports have no matching
  of shapes.

## Limits

- `java/android` is out of the Gradle build and does not use the draw lists: it
  has renderers of its own, such as those of the HUD icon and of the progress
  monitor.

## Future work

1. **Media player bar in JOGL.** Write `Jogl4MediaPlayerBarRenderer` and
   `Jogl2MediaPlayerBarRenderer` over `MediaPlayerBar` and `MediaPlayerBarPainter`
   of `java/base`, as `OpenGL4MediaPlayerBarRenderer` and
   `OpenGL1MediaPlayerBarRenderer` are in C++, and use the first one in
   `java/testsuite/Jogl4Examples/DoomExample`, with `JavaSoundDevice`. *Check:*
   `--select wad.contents.Sounds.DSPISTOL` shows the bar and plays the sound.

To move anything else that breaks the rule: Java first, with its tests in
`java/base` and the output of every Java adapter unchanged; then `cpp`, `turboc`
(its language subset and 8.3 names) and `typescript`, with the tests mirrored
1:1.

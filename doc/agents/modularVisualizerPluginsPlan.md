# Modular visualizer plugins

One viewer of a complex format can be used in three ways: alone, in a small
program that opens a file; driven by an external tool (hexViewer, a structure
browser, a debugger) that tells it which element of the file to show; and
embedded in an area of another application. The first two work in the four
ports for MD2 models and Doom WAD files, and in TypeScript also for 3DS scenes
and GUS patches. Embedding in `SceneEditorApplication`, and viewers as library
components out of TypeScript, are future work.

Related documents: `doc/assetViewerContract.md` (viewers of `@vitral/webgl`,
element paths of every viewer), `doc/persistenceEventFormat.md` (events of
`MonitoredPersistenceElement`), `doc/agents/thinAdaptersPlan.md` (what goes in
`base` and what in a technology library).

## What exists

### Controller and listener (`base`, `vsdk/toolkit/gui/controllers`)

| Class | Role |
|---|---|
| `GuiViewerController` | What a host tells a viewer: `selectElement(elementName, type)`, `unselectAllElements()`, `setGuiViewerListener(listener)` |
| `GuiViewerListener` | What a viewer asks its host: `unselectAllElementsRequested()`, `selectElementRequested(elementName, type)` |

- Every method does nothing by default, so a host may call any of them on any
  viewer, and a viewer overrides only what it understands. In Java
  `GuiViewerController` is an interface with default methods, so that a viewer
  that already extends a class can implement it. In C++ and Turbo C++ it is a
  class that extends `Controller`, with empty virtual methods. In TypeScript it
  is an abstract class, because its interfaces have no default bodies, and
  hosts look for it with `instanceof`.
- An element path is a list of segments joined by dots, from the format of the
  file down to the element, with indexes in brackets:
  `md2.triangles.triangle[66]`. The segments are the labels that the reader of
  the format gives in its persistence events, so a host can build the paths
  from the events. Each viewer documents the paths that it understands.
- A path that names nothing removes the highlight; it is not an error.
- A request that arrives before the file is loaded is kept, and applied when it
  is.
- A pick is a request: the host selects the element in its own views and then
  sends `selectElement` as usual. The viewer does not select it by itself.

### Messages between processes (Java, C++, Turbo C++)

`GuiViewerCommand` (host to viewer) and `GuiViewerRequest` (viewer to host) are
one NDJSON line each, in UTF-8, with the fields in this order:

```json
{"command":"selectElement","elementName":"md2.triangles.triangle[66]","type":"int[][]"}
{"command":"unselectAllElements"}
{"request":"selectElementRequested","elementName":"wad.contents.Levels.E1M1.Geometry.vertices.vertex[7]","type":"Vector2Di"}
{"request":"unselectAllElementsRequested"}
```

- `toJson()` writes the line without its end, `fromJson(line)` reads it, and
  `applyTo(...)` calls the method. A malformed line, or an unknown command or
  request, gives null and a warning in `Logger`: never an exception, in any port.
- `GuiViewerCommandQueue`: a transport pushes commands, and the thread that
  draws applies them once per frame with `applyPending(controller)`. It has a
  lock in Java and C++; Turbo C++ has no threads.
- `GuiViewerCommandFilePoller`: each `poll(queue)` reads the complete lines
  appended to a file since the last one. A partial last line waits, a file that
  got shorter is read again from its start, and a missing file gives nothing. It
  works on DOS, which has no TCP/IP out of Windows for Workgroups.
- `GuiViewerRequestFileWriter`: a listener that appends each request to a file,
  which it opens and closes for each one.
- `SocketGuiViewerCommandReceiver` (`vsdk/toolkit/io`, Java and C++): commands
  from a TCP socket, in a thread.

### Selection model of MD2

`Md2ViewerSelection`, `Md2ViewerElementPath` and `Md2ViewerSelectionGeometry`
are in `base` (`vsdk/toolkit/gui/viewer/md2`) in Java, C++ and Turbo C++, with
unit tests, and in `typescript/webgl` in TypeScript, without them.

- `Md2Mesh.glCmdIsStrip` keeps the order of the OpenGL commands of the file, one
  entry for each one without the final count of zero. The mesh keeps strips and
  fans in two lists, so without it a command of the file can not be found.
- The geometry is the one of the pose shown (`Md2FrameBuilder.selectFrames`), so
  the highlight stays on the animated model.
- The center is computed when the selection is applied, and the camera stays
  there while the animation goes on.

### Viewer components and hosts

| Port | MD2 | Doom |
|---|---|---|
| Java | `testsuite/Jogl4Examples/MD2Example` | `testsuite/Jogl4Examples/DoomExample` |
| C++ | `testsuite/OpenGL4Examples/MD2Example` | `testsuite/OpenGL4Examples/DoomExample` |
| Turbo C++ | `testsuite/OpenGL1Examples/MD2Example` (not in the DOS build) | `testsuite/OpenGL1Examples/DoomExample` |
| TypeScript | `Md2AssetViewer` of `@vitral/webgl` | `DoomAssetViewer` of `@vitral/webgl` |

`Md2AssetViewer` is a component without a window in the four ports: `init`,
`display`, `reshape`, key and mouse events, `load`, `dispose`. Its host makes the
window, reads the command line and connects the transports. In the Doom
programs the program itself is the controller, over `DoomMapViewer`.

Options of the hosts:

| Option | MD2 | Doom | Meaning |
|---|---|---|---|
| `--commands FILE` | yes | yes | Poll the file for commands |
| `--select` | `NAME TYPE` | `PATH`, with `--select-type TYPE` | One `selectElement` at start |
| `--events FILE` | yes | no | Write the persistence events of the reading |
| `--connect HOST:PORT` | Java, C++ | no | Events out and commands in, on one socket |
| `--requests FILE` | no | yes | Append the requests of the viewer; without it Escape ends the program |

Differences between the ports:

- Errors: Java throws. `Md2Persistence` returns false and keeps the reason in
  C++ (`getReadStatus`, `getReadProblem`) and Turbo C++ (`getStatus`,
  `getProblem`). `Md2AssetViewer::load` throws `java::IOException` in C++, and
  returns FALSE with `getLoadProblem()` in Turbo C++.
- Events: Java reports them while it reads (`SocketPersistenceEventReporter`),
  C++ writes them once the model is read (`ConcurrentPersistenceEventQueue`), and
  Turbo C++ each time that its `RingBufferPersistenceEventSink` fills up. The
  lines are the same.
- Turbo C++: the header fields of `Md2Mesh` are `long`, as `int` has 16 bits
  there.

## Limits

- The base of Turbo C++ has no sockets, so files are its only channel.
- On Windows the Turbo C++ viewer draws the model opaque under the highlight:
  its 80 % opacity needs `glBlendColor`, which that system does not export.
- The TypeScript selection classes of MD2 have no tests, because the `webgl`
  workspace has no test runner.
- MD2 elements other than triangles and OpenGL commands select nothing.

## Future work

Each step keeps the paths, messages and texts equal in the four ports, with Java
as the reference.

1. **TypeScript parity.** Move `Md2ViewerSelection`, `Md2ViewerElementPath` and
   `Md2ViewerSelectionGeometry` from `typescript/webgl` to `typescript/base`
   (`vsdk/toolkit/gui/viewer/md2`), with re-exports in `@vitral/webgl` for
   hexViewer. Add `GuiViewerCommand`, `GuiViewerRequest` and
   `GuiViewerCommandQueue`, so that a host in another window or a worker sends
   the same objects with `postMessage`, as `PostMessagePersistenceEventReporter`
   does with the events. *Check:* the Java tests of `gui/controllers` and
   `gui/viewer/md2` translated 1:1 pass, and hexViewer still highlights
   `triangle[66]`.
2. **Viewers as library components.** Move `Md2AssetViewer` with its renderers
   from the examples to `java/jogl4`, `cpp/opengl4` and `turboc/opengl1`
   (`vsdk/toolkit/gui/viewer/md2`). Add to the three `base` an `AssetViewer`
   (`init`, `display`, `reshape`, input events, `load(AssetViewerContext)`,
   `dispose`), a descriptor (formats, extensions, entity classes) and an
   `AssetViewerRegistry`. `load` takes `(PersistenceElement, primaryName, folder)`
   until then. The window toolkit only forwards events and swaps buffers.
   *Check:* the examples are hosts without renderers of their own.
3. **`DoomAssetViewer` in Java, C++ and Turbo C++.** Take the controller out of
   the `DoomExample` programs to a component as the one of `@vitral/webgl`, and
   give the programs `--events` (through `DoomWadPersistence`, whose events are
   already the same in the four ports) and, in Java and C++, `--connect`, which
   also carries the requests. *Check:* the events of the three programs for
   `doom.wad` are equal to those of TypeScript.
4. **Embedded viewers in `SceneEditorApplication`.** The modify panels
   (`AwtModifyPanel`, `XtModifyPanel` and the one of GTK 4) edit every entity with
   `GenericEditor`. For composite entities (`TriangleMesh`, `QuadMesh`,
   `PolyhedralBoundedSolid`, `Md2Mesh`) they take a viewer from the registry.
   - `AssetViewerContext` gives the viewer an entity in place of bytes; its paths
     start with the class (`triangleMesh.triangles[k]`,
     `polyhedralBoundedSolid.faces[k].loops[j]`).
   - The panel shares textures and buffers with the viewports where the toolkit
     allows it (JOGL shared contexts, `glXCreateContext` with a share list);
     otherwise the viewer owns its resources and releases them in `dispose`.
   - The viewer stays while the selection moves inside one entity.
   *Check:* a script selects a face of a solid through the editor, and the
   viewer shows it.
5. **Picking in the MD2 viewer.** The triangle under the mouse becomes a
   `selectElementRequested` with its path, as the Doom viewer does with
   vertices, lines, sides, sectors and leaves; add `--requests` to the MD2 hosts.
   *Check:* a click writes the path of the triangle that `--select` highlights.
6. **A viewer in place of a viewport.** Split a viewer in what it draws in a
   scene (a `ViewportContent` that gets the camera, the rectangle and the
   renderer configuration of the viewport) and what it has only when it is alone
   (camera, orbiter, HUD strip). `ViewportWindow` gets an optional content in
   place of the drawing of the scene, and the camera moves of the viewer become
   requests to the camera of the viewport. *Check:* one viewer passes the same
   selection commands in both modes.
7. **Later.** Frames (show it and stop the animation), vertices of a frame and
   texture coordinates of MD2; viewers for `TriangleMesh`, `QuadMesh` and
   `PolyhedralBoundedSolid`, over `PolyhedralBoundedSolidDebugPainter`; editing
   commands with undo (`GuiEditorController`: move a vertex, delete a face); and
   the C++ and Turbo C++ examples in the test environment (`doc/portability.md`).

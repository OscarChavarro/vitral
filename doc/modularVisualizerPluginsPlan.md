# Modular visualizer plugins plan

Status: **stage 1 done** (Java, C++ and Turbo C++ ports of the TypeScript
commit "MD2 controller allows visualization integration with external
tools"; see 2.7 for what differs between ports). Stages 2 to 8 are planned,
not started.

Related documents: `doc/guiControllersPlan.md` (the TypeScript design this plan
continues), `doc/assetViewerContract.md` (TypeScript viewers and their element
paths), `doc/persistenceEventFormat.md` (NDJSON events of
`MonitoredPersistenceElement`), `doc/thinAdaptersPlan.md` (what goes in base
and what goes in a technology library).

## 1. Goal

Today the viewers of complex formats are separate programs in the testsuites
(`java/testsuite/Jogl4Examples/MD2Example`, its TypeScript port
`Md2AssetViewer` hosted by `WebGLExamples/MD2Example` and by hexViewer). The
goal is that one viewer can be used in three ways:

1. **Standalone:** a small program that opens a file and shows it (what the
   testsuite examples are today).
2. **Driven by an external tool:** another program (hexViewer, a structure
   browser, a debugger) receives the persistence events produced while the
   viewer reads the file, shows the structure of the file, and sends the
   viewer commands such as "select triangle 66". In TypeScript the host calls
   the viewer in the same page; in Java and C++ the host is another process,
   so the same commands travel as NDJSON messages.
3. **Embedded:** an area inside another application. In
   `SceneEditorApplication` simple entities (a sphere, a box) are edited by
   `GenericEditor`, which builds dialogs from the control specifications of
   the `Entity`. Composite entities (`TriangleMesh`, `QuadMesh`,
   `PolyhedralBoundedSolid`, `Md2Mesh`) will instead get an extra OpenGL/JOGL
   panel with the viewer embedded, and the selection commands let the rest of
   the editor (a tree, a table, a script) select their elements from outside
   the viewer. Later a viewer may also take the place of a viewport.

## 2. Stage 1: contract shared by the Java, C++ and Turbo C++ ports

Stage 1 brings the three ports to the design of the TypeScript commit, and
adds a message channel so that the host can be another process. Names, paths,
messages and tests are the same in the three ports; only the transport and the
technology of the drawing change.

### 2.1 `GuiViewerController` (base)

| Port | File | Form |
|---|---|---|
| Java | `java/base/src/main/vsdk/toolkit/gui/controllers/GuiViewerController.java` | `interface` with `default` methods that do nothing (a viewer that already extends a class can implement it) |
| C++ | `cpp/base/src/main/vsdk/toolkit/gui/controllers/GuiViewerController.h/.cpp` | class extending `Controller`, empty virtual methods |
| Turbo C++ | `turboc/base/src/main/vsdk/toolkit/gui/controllers/GuiViewerController.h/.cpp` | as C++, within the Turbo C++ 3.0 subset |

Methods: `selectElement(elementName, type)` and `unselectAllElements()`, with
the meaning of `doc/assetViewerContract.md` ("GUI viewer controller"). Element
paths are those of that document.

### 2.2 GL command order in `Md2Mesh`

`Md2Mesh.glCmdIsStrip` (Java `ArrayList<Boolean>`, C++ and Turbo C++ the
`java::ArrayList`/`ArrayList` of the port): one entry per OpenGL command in
the order of the file, without the final count of zero. `Md2Persistence`
appends `strip` for each command it adds.

The C++ and Turbo C++ ports have `Md2Mesh` and `Md2FrameBuilder` but no
`Md2Persistence`: stage 1 ports it 1:1 from Java, with the same labels (see
`doc/persistenceEventFormat.md`, "Labels of `Md2Persistence`"), reading
through `PersistenceElement` so that `MonitoredPersistenceElement` reports the
same events, and ports `Md2PersistenceTest`.

### 2.3 Selection model (base, technology free)

These classes are in `webgl` in TypeScript; in the other ports they go in
base, so they get unit tests (the webgl workspace has none):

- `vsdk.toolkit.gui.viewer.md2.Md2ViewerSelection`: immutable value with
  `kind` (`TRIANGLE`, `GL_COMMAND`), `index`, `corner` (-1 when none),
  `elementName`, `type`.
- `Md2ViewerElementPath`: `ROOT = "md2"`, `isRoot(elementName)`,
  `parse(elementName, type, mesh)` giving a selection or null, with the table
  of `doc/assetViewerContract.md` (long and short forms, a path below an
  element selects the element, corner `j` only below `vertexIndices` or
  `texCoordIndices`, indices out of range and the terminator GL command give
  null).
- `Md2ViewerSelectionGeometry`: `build(mesh, selection)` for the pose of
  `Md2FrameBuilder.selectFrames(mesh)` (interpolated vertices), giving the
  selected triangles, the edges, the corner labels (at most 16 for a GL
  command), the description of the HUD, the center and the area weighted
  normal (turned to the side of the vertex normals); and
  `commandList(mesh, command)` giving the strip/fan list and the index inside
  it. Same algorithm and texts as the TypeScript class.

### 2.4 Messages between a host and a viewer (base)

`vsdk.toolkit.gui.controllers.GuiViewerCommand`: one command, written as one
NDJSON line (UTF-8, `\n` after it), with the fields in this order:

```json
{"command":"selectElement","elementName":"md2.triangles.triangle[66]","type":"int[][]"}
{"command":"unselectAllElements"}
```

- `toJson()` writes the line without the `\n`; `fromJson(line)` reads it.
  Unknown commands, missing fields or text that is not a JSON object give
  null and a warning in `Logger` (no exception in any port, so the three
  behave the same; C++ uses `ObjectMapper` and `getReadProblem()`).
- `applyTo(GuiViewerController)` calls the method of the command.
- `GuiViewerCommandQueue`: commands pushed by a transport and applied by the
  thread that draws, once per frame, with `applyPending(controller)` (returns
  how many were applied). Java and C++ lock it (a transport may run in its
  own thread); Turbo C++ has no threads and does not.
- `GuiViewerCommandFilePoller`: reads, on each `poll(queue)`, the complete
  lines appended to an NDJSON file since the previous poll (a partial last
  line waits for the next poll; a file that got shorter is read again from
  the start; a missing file gives no commands). It works everywhere,
  including DOS, which has no TCP/IP outside Windows for Workgroups.
- Java and C++ also read commands from a TCP socket in a thread
  (`vsdk.toolkit.io.SocketGuiViewerCommandReceiver`), the reverse of
  `SocketPersistenceEventReporter`.

### 2.5 The MD2 viewer of each port

| Port | Where | Drawing |
|---|---|---|
| Java | `java/testsuite/Jogl4Examples/MD2Example` | JOGL 4 |
| C++ | `cpp/testsuite/OpenGL4Examples/MD2Example` (new) | OpenGL 4 |
| Turbo C++ | `turboc/testsuite/OpenGL1Examples/MD2Example` (new) | OpenGL 1 (not in the DOS build) |

Each example is split in two:

- **`Md2AssetViewer`**: the viewer component. It implements (Java) or extends
  (C++) `GuiViewerController`, owns the model, the renderers, the orbiter and
  the selection, and exposes a lifecycle that does not depend on a window:
  `init`, `display`, `reshape(width, height)`, key and mouse events,
  `load(...)`, `dispose`. In Java it is a `GLEventListener` that can be added
  to any `GLCanvas`/`GLJPanel`.
- **The host** (`Md2MeshExample` in Java, `main` in C++): creates the window,
  plugs the component, parses the command line and connects the transports.

Behavior, as in TypeScript: a first pass of the selected element in red, then
the surface of the model at 80 % opacity while something is selected (so the
parts the model hides show through it), then the element again: its
triangles in translucent red and its edges in red where they are visible (no
vertex points); a HUD strip at the bottom with the
description and labels at the vertices; a camera move of 250 ms to the center
of the element, looking along its normal, keeping its distance and the model
vertical (z up), and back to the origin on `unselectAllElements`; a request
that arrives before the model is loaded is applied once it is.

Command line of the hosts (in addition to the model file):

| Option | Meaning |
|---|---|
| `--events <file>` | read the model through `MonitoredPersistenceElement` and write its events as NDJSON (`doc/persistenceEventFormat.md`) to the file |
| `--commands <file>` | poll the file for `GuiViewerCommand` lines |
| `--connect <host>:<port>` | Java and C++: connect to an external tool; the events go out and the commands come in on the same socket |
| `--select <elementName> <type>` | apply one command at start (handy for tests and for scripts) |

### 2.6 Tests (Java first; C++ and Turbo C++ translate them 1:1)

- `GuiViewerControllerTest`: a controller that overrides nothing ignores both
  commands; one that overrides `selectElement` records only the selection.
- `Md2PersistenceTest`: given a fan, then a strip, then the count of zero,
  `glCmdIsStrip` is `[false, true]` and the strip holds `[0, 1, 2]` (the small
  model of the TypeScript test).
- `Md2ViewerElementPathTest`: every row of the table, the bounds and the
  terminator GL command.
- `Md2ViewerSelectionGeometryTest`: a hand-made mesh with one strip and one
  fan: number of triangles, windings, center, interpolation at `t = 0.5`.
- `GuiViewerCommandTest`: `toJson`/`fromJson` round trip of both commands,
  malformed lines give null, `applyTo` calls the right method.
- `GuiViewerCommandQueueTest` and `GuiViewerCommandFilePollerTest`: order of
  application, partial last line kept for the next poll.

### 2.7 Differences between the ports (stage 1 as built)

- **Errors.** Java throws where TypeScript does. C++ and Turbo C++
  `Md2Persistence` return false and give the reason (`getReadStatus()` /
  `getReadProblem()` in C++, `getStatus()` / `getProblem()` in Turbo C++);
  the C++ `Md2AssetViewer::load` throws `java::IOException` like Java, the
  Turbo C++ one returns FALSE and gives `getLoadProblem()`.
- **Events.** Java reports them while reading, through
  `QueuePersistenceEventSink` and `SocketPersistenceEventReporter`. C++ has no
  reporter thread: they go to a `ConcurrentPersistenceEventQueue` and are
  written as NDJSON once the model is read. Turbo C++ writes them from a
  `RingBufferPersistenceEventSink` (4096 events) whenever it fills and at the
  end. The lines are the same.
- **Transports.** Turbo C++ has no `--connect` (no sockets in its base); the
  command file is its only channel. The command file is polled every 100 ms in
  Java (Swing `Timer`) and C++ (window loop), and 24 times per second in Turbo
  C++ (GLUT timer).
- **Window toolkit.** The Java component plugs into any AWT
  `Component & GLAutoDrawable`; the C++ and Turbo C++ hosts turn GLFW and GLUT
  input into `KeyEvent`/`MouseEvent` and call the component.
- **`load`** takes `(PersistenceElement, primaryName, folder)` until stage 3
  brings an `AssetViewerContext`.
- **Turbo C++:** the header fields of `Md2Mesh` are `long` (`int` is 16 bits
  there); the 80 % opacity of the model uses `glBlendColor`, which Windows does
  not export, so there the model stays opaque under the overlay.
- **Fixed on the way:** `FilePersistenceElement::readInt16LE/BE` of C++ and
  Turbo C++ did not extend the sign (-8 was read as 65528); they now cast
  through `short`, as Java does.
- Not yet covered by a test: `SocketGuiViewerCommandReceiver` (checked by
  hand over a socket and a pipe in Java).

## 3. Stage 2: TypeScript parity

- Move `Md2ViewerSelection`, `Md2ViewerElementPath` and
  `Md2ViewerSelectionGeometry` from `webgl` to `@vitral/base`
  (`vsdk/toolkit/gui/viewer/md2/`), keeping the exports of `@vitral/webgl`
  as re-exports while hexViewer moves.
- Add `GuiViewerCommand` and `GuiViewerCommandQueue` to `@vitral/base`, so
  that a host in another window or in a Web Worker sends the same NDJSON
  objects with `postMessage` (the counterpart of
  `PostMessagePersistenceEventReporter`).
- Translate the Java tests of section 2.6.

## 4. Stage 3: viewers as library components

The examples become thin hosts of components that live in the technology
libraries, as `Md2AssetViewer` already does in `@vitral/webgl`:

- Java: `java/jogl4/src/main/vsdk/toolkit/gui/viewer/md2/` (and `jogl2` if a
  JOGL 2 version is wanted: `Jogl2Examples/MD2Example` is still a separate
  program).
- C++: `cpp/opengl4/.../gui/viewer/md2/`; Turbo C++: `turboc/opengl1/...`.
- A common `AssetViewer` contract in base for the non-web ports (the web one is
  in `doc/assetViewerContract.md`): `init`, `display`, `reshape`, input
  events, `load(AssetViewerContext)`, `dispose`, and a descriptor (formats,
  file extensions, entity classes it can show). The window toolkit (Swing,
  GLFW, GLUT, Xm, GTK 4) only forwards events and swaps buffers, so the same
  component goes in a frame of its own or in a panel of another application.
- `AssetViewerRegistry` in base: finds the viewer of a format or of an entity
  class.
- The Doom viewer is the second one: in TypeScript `DoomAssetViewer`
  (`@vitral/webgl`, `viewer/doom/`) is a `GuiViewerController` that hosts
  `DoomMapViewer`, and hexViewer describes the WAD with the events of
  `DoomWadPersistence`. Java, C++ and Turbo C++ already have
  `DoomWadPersistence` (byte-identical events in the four ports; Turbo C++
  splits reads of more than 16 KB) and `DoomMapViewer.setMode`; they still
  need their `DoomAssetViewer` component (a `GuiViewerController`) and, in
  the `DoomExample` hosts, the channels of the MD2 one (`--events` through
  `DoomWadPersistence`, `--commands`, `--connect`), so that the same
  mechanisms serve a side panel, an external tool or an editor attached to
  the main GUI.

## 5. Stage 4: embedded editors in `SceneEditorApplication`

- `AwtModifyPanel` (Java) and the panels of the C++ variants choose, for the
  selected entity, between `GenericEditor` (simple entities) and an embedded
  viewer from the registry (composite entities: `TriangleMesh`, `QuadMesh`,
  `PolyhedralBoundedSolid`, `Md2Mesh`).
- A viewer that shows an entity, not a file, gets it through
  `AssetViewerContext` without reading bytes; its element paths start with the
  name of the entity class (`triangleMesh.triangles[k]`,
  `polyhedralBoundedSolid.faces[k].loops[j]`, ...). Each viewer documents its
  paths, as the MD2 one does.
- OpenGL contexts: the embedded panel shares textures and buffers with the
  viewports of the editor when the toolkit allows it (JOGL shared contexts,
  `glXCreateContext` with a share list); otherwise each viewer owns its
  resources and releases them in `dispose`.
- The editor keeps the viewer when the selection moves inside the same entity,
  and disposes of it when another entity is selected.

## 6. Stage 5: messages from the viewer to the host

Stage 5 adds the other direction, so that what the user does in the viewer
reaches the views of the host. Started (Doom viewer, the four ports):

- `GuiViewerListener` (base), registered on the viewer with
  `GuiViewerController.setGuiViewerListener`. Its first request is
  `unselectAllElementsRequested()` (the escape key); the host clears its
  selection and answers with `unselectAllElements` as usual.
- `GuiViewerRequest` (Java, C++, Turbo C++): the same NDJSON lines in the
  other direction, `{"request":"unselectAllElementsRequested"}`, with
  `toJson`, `fromJson` and `applyTo(listener)`; `GuiViewerRequestFileWriter`
  appends them to the file of `--requests` (the socket of `--connect` can
  carry them later in Java and C++).

Next:

- `selectElementRequested(elementName, type)`, when the user picks an element
  in the viewer, is in the four ports (a vertex or a line of a Doom map).
- Picking in the MD2 viewer (triangle under the mouse: the selection renderer can
  draw ids in an offscreen pass) turns into an element path.

## 7. Stage 6: a viewer in place of a viewport

A viewer should also be able to take the place of a viewport of
`ViewportSet`:

- Split the viewer in two layers: what it draws in a scene (the model, the
  highlight, the labels) as a `ViewportContent` that receives the camera, the
  viewport rectangle and the renderer configuration of the viewport; and what
  it owns only when it is standalone (its own camera, orbiter and HUD strip).
- `ViewportWindow` gets an optional content that replaces the default scene
  drawing; the camera controllers of the viewport keep working, and the camera
  moves of the viewer become requests to the viewport camera.
- The selection commands and the HUD work the same in both modes.

## 8. Stage 7 and later

- More MD2 elements: frames (show the frame and stop the animation), vertices
  of a frame, texture coordinates (highlight on the skin).
- Viewers for `TriangleMesh`, `QuadMesh` and `PolyhedralBoundedSolid`, each
  with its element paths; the half-edge structures can reuse
  `PolyhedralBoundedSolidDebugPainter`.
- Editing commands (`GuiEditorController`: move a vertex, delete a face) with
  undo, once viewing works in the editor.
- Deployment to the test environment of the C++ and Turbo C++ examples on the
  supported platforms (`doc/portability.md`).

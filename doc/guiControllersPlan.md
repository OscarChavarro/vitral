# GUI controllers plan: `GuiViewerController`

Status: **done** for TypeScript (steps 1–11); the Java, C++ and Turbo C++ parts of section 6 (interface, `glCmdIsStrip` and the MD2 example as an implementation) are done by `doc/modularVisualizerPluginsPlan.md`, stage 1. The webgl workspace has no test runner, so `Md2ViewerElementPath` and `Md2ViewerSelectionGeometry` were checked in the browser (hexViewer) instead of with tests. The rest of section 6 (more MD2 elements, other viewers) is left for later plans.

This plan covers the Vitral part. The hexViewer part (how the selections of its overlay tree and hex viewer become calls to the viewer) is in `hexViewer/doc/guiControllersPlan.md`.

## 1. Goal

A host application shows a file in two ways at once: its own views of the bytes and of the structure of the file, and a Vitral viewer that draws the content. hexViewer is the first such host, with `Md2AssetViewer` inside it.

When the user selects an element of the file in the host, the viewer should show that element: highlight it, describe it and center the camera on it. For that, viewers get a common controller interface, `GuiViewerController`. The host calls it, and a viewer that does not understand a call ignores it.

The first implementation is TypeScript only:

- `GuiViewerController` in `@vitral/base`;
- its MD2 implementation in `Md2AssetViewer` of `@vitral/webgl`.

The Java, C++ and Turbo C++ ports will be updated in later plans: the interface first, then the viewers, if this design works in hexViewer.

## 2. Rules

- Work directly on `main`, without branches. The user makes the commits: do not commit, stash, reset or check out.
- Another agent may have unrelated uncommitted changes in the repository (today in `cpp/`). Do not touch them.
- Code and documentation in English.
- Follow the conventions of the TypeScript port (`typescript/README.md`):
  - literal port style, `vsdk/toolkit/...` folders;
  - tests in `src/test/<path>/XTest.spec.ts`;
  - `strict` mode and `noImplicitOverride`.
- Verify with `./scripts/compile.sh`, `npm test` and `npm run lint` in `typescript/`.

## 3. Current state (findings)

- **Controllers** live in `base/src/main/vsdk/toolkit/gui/`:
  - `Controller` (abstract, extends `PresentationElement`);
  - `CameraController*` (in `gui/camera/`);
  - `RendererConfigurationController`.

  There is no `gui/controllers/` folder yet in any port.
- **Asset viewers:** `webgl/src/main/vsdk/toolkit/gui/viewer/AssetViewer.ts` defines `AssetViewer` (`attach`, `load`, `dispose`), `AssetViewerModule` and `AssetViewerRegistry` (see `doc/assetViewerContract.md`). `Md2AssetViewer implements AssetViewer` and extends no class.
- **`Md2AssetViewer` state and drawing:**
  - `Md2ViewerModel` holds the mesh, the camera, the lights, the quality and the object the XYZ keys move.
  - `WebGLMd2ViewerRenderer` draws the mesh (`WebGLMd2MeshRenderer`), the lights and the HUD.
  - `WebGLMd2ViewerHudRenderer` draws a black strip with white text at the top: it renders text on a 2D canvas, copies it into an `RGBImageUncompressed` and draws it with `WebGLImageRenderer` in a sub-viewport.
  - The camera is driven by a `CameraControllerOrbiter`, which has `setPointOfInterest`. It is created in the constructor of `Md2AssetViewer` and is not kept in a field today.
  - `Md2ViewerAnimationController` repaints on every animation tick.
- **`Md2Mesh`:**
  - `triangles: number[][]` holds the vertex indices of triangle `i` in `triangles[2 * i]` and its texture coordinate indices in `triangles[2 * i + 1]`. These are the 6 integers of a triangle.
  - The GL commands are split by kind into `glCmdVertIndexStrip` / `glCmdTexCoordsStrip` and `glCmdVertIndexFan` / `glCmdTexCoordsFan`. Their order in the file is lost, so "GL command 5" cannot be found today.
- **The reader:**
  - `Md2Persistence.readGlCommands` reads the commands in the label `glCommands` (`Md2GlCommand[]`), one label `glCommand` (`Md2GlCommand`) per command, including the final count of zero that ends the list.
  - `readTriangles` labels each triangle `triangle` (`int[][]`), with the labels `vertexIndices` and `texCoordIndices` (`int[]`) inside it.
- **Geometry of the current pose:**
  - `Md2FrameBuilder.selectFrames(mesh)` gives the current key frame, the next one and the interpolation factor.
  - `buildFrame` expands strips (turning every other triangle around) and fans into triangles.
- **Drawing tools:**
  - `WebGLColoredPrimitiveRenderer.draw(gl, mvp, primitiveType, positions, colors, depthBiasNdc)` draws triangles, lines and points with a color and alpha per vertex. The caller sets depth and blending.
  - `Camera.projectPoint(p)` gives viewport pixels, or null when the point is outside the viewport or behind the camera.

## 4. Design

### 4.1 `GuiViewerController` (`@vitral/base`)

File: `typescript/base/src/main/vsdk/toolkit/gui/controllers/GuiViewerController.ts`, exported by the barrel of `@vitral/base`.

```ts
/**
The commands a host application sends to a viewer about the elements of the
file the viewer shows... (Javadoc style of the port)
*/
export abstract class GuiViewerController extends Controller {
    /**
    @param elementName the path of the element the user selected, such as
    "md2.glCommands.glCommand[5]"
    @param type the type of the element as the host knows it, such as
    "Md2GlCommand" or "int[][]"
    */
    public selectElement(_elementName: string, _type: string): void {}

    /** The user selected nothing, or the whole file. */
    public unselectAllElements(): void {}
}
```

- Every method does nothing by default, so a viewer overrides only what it understands. A host may call any method on any viewer.
- **Interface or abstract class:**
  - Java will declare `GuiViewerController` as an `interface` with `default` methods, so that viewers that already extend a class can implement it.
  - TypeScript interfaces cannot carry default bodies, so in TypeScript it is an abstract class with empty methods. Viewers extend it.
  - It extends `Controller`, like the other controllers.
  - If a TypeScript viewer ever needs another base class, the plan of that viewer adds an `isGuiViewerController` type guard; it is not needed now.
- **Element paths:**
  - An element path is a dot-separated list of segments, from the root of the file down to the selected element.
  - Indices go in brackets on the element segment: `md2.triangles.triangle[66]`.
  - The host decides how it builds paths. The viewer documents the paths it understands, and the host's plan documents how it builds them.
  - The first segment is the format of the file (`md2`).
- **When the host calls:**
  - The host calls `selectElement` when its selection changes to an element.
  - It calls `unselectAllElements` when its selection becomes empty or is the whole file.
  - Calls may arrive before `load` has finished. A viewer keeps the last one and applies it when the file is loaded.

Test: `base/src/test/vsdk/toolkit/gui/controllers/GuiViewerControllerTest.spec.ts`. A subclass that overrides nothing accepts both calls without errors or side effects.

### 4.2 GL command order in `Md2Mesh`

Add `glCmdIsStrip: boolean[]` to `Md2Mesh`, with one entry per GL command in the order of the file, and without the final count of zero. `Md2Persistence.readGlCommand` pushes `strip` for each command it adds.

GL command `k` is then:

- strip number `#{i < k : glCmdIsStrip[i]}` when `glCmdIsStrip[k]` is true;
- fan number `#{i < k : !glCmdIsStrip[i]}` otherwise.

An index of 0 to `glCmdIsStrip.length - 1` is a valid command. The label of the terminator (`glCommand [240]` in `samourai.md2`) is not a command and selects nothing.

Tests:

- extend the test of `Md2Persistence`: the length and the kinds of `glCmdIsStrip` match the strips and fans;
- add a test of the mapping (see 4.4).

**Port note:** the other ports have the same field: `ArrayList<Boolean>` in Java and the `ArrayList` of the port in C++ and Turbo C++ (which also got `Md2Persistence`).

### 4.3 Element paths of the MD2 viewer

`Md2ViewerElementPath` (`webgl/.../gui/viewer/md2/`) turns an element path into an `Md2ViewerSelection`, or into null when the path names nothing the viewer can show.

| Path (prefix) | Selection |
|---|---|
| `md2` | none: same as `unselectAllElements` |
| `md2.triangles.triangle[k]` or `md2.triangles[k]` | triangle `k` (`0 <= k < numTriangles`) |
| `md2.triangles.triangle[k].vertexIndices.<any>[j]`, `md2.triangles.triangle[k].texCoordIndices.<any>[j]` | triangle `k`, with its corner `j` emphasized |
| `md2.glCommands.glCommand[k]` or `md2.glCommands[k]` | GL command `k` (`0 <= k < glCmdIsStrip.length`) |
| anything deeper below a triangle or a GL command | that triangle or command |
| anything else | null |

- Both spellings of each path are accepted: the one with the element segment (what hexViewer sends) and the short one (`md2.triangles[66]`).
- When the selection is null, the viewer removes its highlight and leaves the camera where it is. It shows nothing rather than a stale element.
- The `type` argument is not needed to decide; it is kept in the selection for the HUD.
- Frames and vertices of frames (`md2.frames.frame[f].vertices.vertex[j]`) are out of this plan. They resolve to null.

`Md2ViewerSelection` is an immutable value holding:

- `kind`: `TRIANGLE` or `GL_COMMAND`;
- `index`;
- `corner` (-1 when there is none);
- `elementName` and `type`;
- for GL commands, `strip` (boolean) and the index in its list.

Test: `Md2ViewerElementPathTest.spec.ts`, which covers every row of the table, the bounds, and the terminator command.

### 4.4 Geometry of the selection

`Md2ViewerSelectionGeometry` (`viewer/md2/`) computes, for the pose being drawn, what to highlight:

- **The pose:**
  - The positions of the vertices it needs come from `mesh.frameVertices` of the two key frames of `Md2FrameBuilder.selectFrames(mesh)`, linearly interpolated with its factor.
  - This is the same pose the mesh renderer draws, so the highlight stays on the animated model.
- **Triangle `k`:**
  - its 3 positions, taken from `triangles[2k]`;
  - its 3 vertex indices and its 3 texture coordinate indices, taken from `triangles[2k + 1]`.
- **GL command `k`:**
  - the vertex indices of its strip or fan;
  - its triangles, expanded with the windings of `Md2FrameBuilder.buildFrame`;
  - its outline edges.
- **Center:** the centroid of the selected vertices. It is computed from the current pose when the selection is applied (see 4.6).

Test: `Md2ViewerSelectionGeometryTest.spec.ts`, which checks a small hand-made mesh with one strip and one fan: the triangle count, the windings, the centroid and the interpolation at `t = 0.5`.

### 4.5 Drawing the highlight

`WebGLViewerSelectionRenderer` (`viewer/common/`, first written for the MD2 viewer as `WebGLMd2ViewerSelectionRenderer` and now shared with the mesh viewer) is called by `WebGLMd2ViewerRenderer.display` after the mesh and before the lights and the HUD. It uses `WebGLColoredPrimitiveRenderer` with the model-view-projection matrix the mesh renderer uses (the mesh has no model transformation). It draws:

1. the selected triangles filled in red at 35 % alpha, with blending, depth test `LEQUAL` and a small negative depth bias, so they cover the mesh without z-fighting;
2. their edges as opaque red lines;
3. the same edges with the depth test off at 25 % alpha, so the hidden parts of the element are still visible;
4. the vertices as points, with the emphasized corner larger.

`prepare(gl)` compiles the program in `WebGLMd2ViewerRenderer.init`, so a frame never waits for a shader. `dispose` releases what it owns.

### 4.6 HUD texts and camera

**HUD** (`WebGLMd2ViewerHudRenderer`):

- **Selection strip:**
  - When there is a selection, a second black strip at the bottom of the viewport describes it, in the style of the top strip.
  - For a triangle: `triangle 66 · vertices 12, 13, 40 · texture coordinates 5, 6, 9`.
  - For a GL command: `glCommand 5 · triangle strip of 12 vertices`.
- **Corner labels:**
  - Small black boxes with white text are placed at the projected position of each vertex (`Camera.projectPoint`, flipped to GL viewport coordinates). They are drawn the same way as the strips, each label in its own sub-viewport.
  - For a triangle, each corner shows the 2 of its 6 integers that belong to it: `v 12 · t 5`.
  - For a GL command, each vertex shows its position in the command and its vertex index (`3: v 40`), up to 16 vertices. Longer commands have only the strip.
  - Labels of points outside the viewport are not drawn.
- **Caching:** label images are cached by text, and the HUD is rebuilt only when its text or the size of the viewport changes. Positions change every frame because the model is animated.

**Camera** (`Md2AssetViewer`):

- Keep the `CameraControllerOrbiter` in a field.
- **On a new selection:**
  - compute the center (4.4) in the current pose;
  - move the camera by the difference between that center and the current point of interest, so that the camera keeps its direction and distance;
  - set the orbiter's point of interest and focus the camera on the center (`setFocusedPositionMaintainingOrthogonality`).
- **Transition:** the move takes about 250 ms, with interpolated position and focus, driven by the repaint loop of the viewer.
- **After the move:** mouse orbit and zoom then work around the element.
- **On `unselectAllElements`:** the point of interest returns to the origin, where the viewer starts, with the same kind of move.
- **Animation:** it keeps playing. The highlight and the labels follow the pose, and the camera stays on the center computed at selection time.

### 4.7 `Md2AssetViewer` as a `GuiViewerController`

- `export class Md2AssetViewer extends GuiViewerController implements AssetViewer`.
- `selectElement(elementName, type)`:
  - keeps the request;
  - if the mesh is loaded, parses it (4.3), stores the selection in `Md2ViewerModel`, starts the camera move and repaints.
- `unselectAllElements()`: clears the request and the selection, recenters the camera and repaints.
- `load` applies the kept request after the mesh is read and before the first frame.
- A new `load` clears the selection.
- `dispose` drops everything.
- `Md2ViewerModel` gets `getSelection()` / `setSelection(Md2ViewerSelection | null)`.

### 4.8 Hosts

- **hexViewer:** finds the controller with `viewer instanceof GuiViewerController`. Its `@vitral/base` and `@vitral/webgl` are links to this repository, so there is one copy of the class.
- **The testsuite host** (`WebGLExamples/MD2Example`) does not need changes.
- `doc/assetViewerContract.md` gets a section "GUI viewer controller":
  - the methods;
  - that every viewer may ignore them;
  - the element paths of the MD2 viewer (the table of 4.3).

  Its MD2 section also lists the highlight, the HUD texts and the camera move.

## 5. Steps

1. Wait until the other agent has finished and the user has committed. Check `git status` in `vitral` and touch none of its pending files.
2. `GuiViewerController` and its test. Export it from `base/src/main/index.ts`.
3. `Md2Mesh.glCmdIsStrip`, `Md2Persistence.readGlCommand` and the test of the reader.
4. `Md2ViewerSelection`, `Md2ViewerElementPath` and the test.
5. `Md2ViewerSelectionGeometry` and the test.
6. `WebGLViewerSelectionRenderer` (then `WebGLMd2ViewerSelectionRenderer`), called from `WebGLMd2ViewerRenderer`.
7. HUD strip and corner labels in `WebGLMd2ViewerHudRenderer`.
8. `Md2AssetViewer`:
   - extends `GuiViewerController`;
   - keeps the orbiter in a field;
   - camera move;
   - pending request.
9. `doc/assetViewerContract.md`.
10. In `typescript/`: `./scripts/compile.sh`, `npm test` and `npm run lint` must pass.
11. Then the hexViewer plan wires and checks the whole path in the browser:
    - `triangle [66]` highlighted with its six integers;
    - `glCommand [5]` highlighted;
    - the root and Clear unselect;
    - the camera is centered.

## 6. Later (other plans)

- **Java:** `java/base/src/main/vsdk/toolkit/gui/controllers/GuiViewerController.java`, an interface with default methods, and `Md2Mesh.glCmdIsStrip` with its reader. Then the MD2 example as an implementation, if desired.
- **C++ and Turbo C++:** the same class under `src/main/vsdk/toolkit/gui/controllers/`, with empty virtual methods, and `Md2Mesh.glCmdIsStrip`.
- **More MD2 elements:** frames (show that frame and stop the animation), vertices of a frame, texture coordinates (highlight on the skin).
- **Other viewers:** each one documents the element paths it understands.

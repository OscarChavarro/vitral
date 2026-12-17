# Asset viewers of `@vitral/webgl`

An asset viewer shows one kind of file in a web page: an MD2 model, later other formats. It is independent of any GUI framework. A host (an Angular component, a plain page, an editor) mounts it into an element, gives it the file as a `PersistenceElement`, and disposes of it at the end. The host decides where bytes come from (an HTTP URL with range requests, a WebSocket of a server that never gives the browser a URL to the file, a `File` the user dropped); the viewer only reads.

The contract lives in `webgl/src/main/vsdk/toolkit/gui/viewer/AssetViewer.ts` and is exported by the barrel of `@vitral/webgl`. The viewers themselves are not: they are loaded on demand.

## Contract

| Type | Role |
|---|---|
| `AssetViewerDescriptor` | `id` (registry key, such as `"md2"`), `name`, `formats` (format names of the host, such as `"MD2"`), `extensions` (lower case, no dot) |
| `AssetViewerModule` | What loading a viewer gives: its `descriptor` and `create(): AssetViewer` |
| `AssetViewer` | `attach(host: HTMLElement): Promise<void>` once, `load(context): Promise<void>` per file, `dispose()` at the end |
| `AssetViewerContext` | `primary` (the file, read from its start; the host closes it), `primaryName` (file name without folders), `companions`, `signal` (an `AbortSignal`: the load is no longer wanted), `reportStatus(message \| null)` |
| `CompanionResolver` | `open(role, candidates): Promise<PersistenceElement \| null>`: the first of the candidate file names, relative to the folder of the primary file, that exists; `null` when none does. The viewer closes what it gets |

Rules for viewers:

- `attach` creates the viewer's elements inside the host element, filling it, and follows its size (a `ResizeObserver`). The host gives the element its size.
- `load` throws when the file cannot be shown (`IOException` with a message for people). It stops quietly when `signal` is aborted. A missing or unreadable companion is not an error: the viewer shows the file without it, or with a placeholder.
- Viewers that need keys own the focus of their elements and leave `Escape` to the host.
- A WebGL viewer recovers its context after a loss (`WebGLContextRecovery`).
- `dispose` stops timers and animations, removes listeners, releases GL objects and removes the elements. A viewer is not reused after it.

## Registry

`AssetViewerRegistry` lists the viewers of Vitral:

```ts
AssetViewerRegistry.descriptors();             // every descriptor, no viewer code loaded
AssetViewerRegistry.findByExtension(".MD2");   // descriptor or null
AssetViewerRegistry.findByFormat("MD2");       // descriptor or null
const module = await AssetViewerRegistry.load("md2");
const viewer = module.create();
await viewer.attach(element);
await viewer.load({ primary, primaryName: "samourai.md2", companions, signal, reportStatus });
viewer.dispose();
```

Each entry is a dynamic `import()` of the viewer module, so bundlers (esbuild in Angular, Vite, Rollup) put each viewer in a chunk of its own, which a page downloads only when it shows a file of that kind. Descriptors are small modules of their own (`md2/Md2AssetViewerDescriptor.ts`), so listing viewers loads none.

A host can also import a viewer directly through the package export `@vitral/webgl/viewers/*`, which maps to `dist/vsdk/toolkit/gui/viewer/*`, for example `@vitral/webgl/viewers/md2/Md2AssetViewer.js`.

A new viewer goes in `viewer/<format>/`, with a descriptor module, a module exporting its `AssetViewerModule`, and an entry in the registry. Helpers shared by viewers go in `viewer/common/` (`ViewerCameraInteraction`, `ViewerRendererConfigurationInteraction`, `WebKeyEventConversion`, `WebGLContextRecovery`).

## GUI viewer controller

A viewer that can show an element of its file on request extends `GuiViewerController` (`base/src/main/vsdk/toolkit/gui/controllers/GuiViewerController.ts`, exported by `@vitral/base`). It is a `Controller` with two methods that do nothing by default, so a viewer overrides only what it understands and ignores the rest:

| Method | Meaning |
|---|---|
| `selectElement(elementName, type)` | Show one element of the file. `elementName` is an **element path**; `type` is the data type of the element as the host knows it (for example `Md2GlCommand`, `int[][]`, `uint16`) |
| `unselectAllElements()` | Show no element: the host selected the whole file, or nothing |

What the user asks for inside a viewer goes the other way: the host gives the viewer a `GuiViewerListener` (`base/src/main/vsdk/toolkit/gui/controllers/GuiViewerListener.ts`, Java `vsdk.toolkit.gui.controllers.GuiViewerListener`) with `setGuiViewerListener(listener)`, which does nothing by default. Its requests:

| Request | Meaning |
|---|---|
| `unselectAllElementsRequested()` | The user pressed the escape key in the viewer: the host selects nothing in its views and then sends `unselectAllElements` as usual |
| `selectElementRequested(elementName, type)` | The user picked an element in the viewer (a vertex of a Doom map): the host selects it in its views and then sends `selectElement` as usual |

A viewer without a listener leaves the escape key to its host.

Between processes (Java, C++ and Turbo C++; the web host calls the listener in process) a request travels as one NDJSON line, the mirror of `GuiViewerCommand`: `GuiViewerRequest` (`toJson`, `fromJson`, which gives null and a warning in `Logger` for a malformed line or an unknown request, and `applyTo(listener)`):

```json
{"request":"unselectAllElementsRequested"}
{"request":"selectElementRequested","elementName":"wad.contents.E1M1.vertices.vertex[7]","type":"Vector2Di"}
```

`GuiViewerRequestFileWriter` is a `GuiViewerListener` that appends each request to a file (opened, written and closed for each one, so it works on DOS too). The `DoomExample` programs take `--requests FILE` for it: the escape key then writes the request and the program goes on (without it the escape key ends the program); the host answers with `{"command":"unselectAllElements"}` in the file of `--commands`.

An element path names an element from the root of the file: segments joined by dots, the first one the name of the format (`md2`), and `[k]` after the segment of an element of an array. A viewer accepts the paths of the elements it can show and ignores any other one, which leaves it as an unselected view. Each viewer lists the paths it understands. A host checks `viewer instanceof GuiViewerController` and, when it is one, sends it the element the user selects elsewhere (a tree of the structure of the file, a hex dump).

## MD2 viewer

`Md2AssetViewer` (`viewer/md2/`) comes from `java/testsuite/Jogl4Examples/MD2Example`:

- Reads the model with `Md2Persistence.read(context.primary, null, mesh)`; a file that is not an MD2 of version 8 is an error.
- Skin: asks `companions.open("skin", candidates)` with each skin name of the header (its file name, then the same base name with `jpg`, `png`, `pcx`, `tga`) and then the base name of the model with those extensions. The bytes are decoded with `WebImagePersistence.importRGBFromBytes(bytes, mediaType, name)`, whose media type comes from the first bytes, and corrected with a gamma of 2. A skin that cannot be decoded becomes a 64x64 test pattern; no skin found draws the model without one.
- Draws on a WebGL2 canvas: the mesh lit by the first light, the three lights as billboards, and a HUD with the animation and the object the XYZ keys move.
- Is a `GuiViewerController`. It understands these element paths (the long form, with the name of each element, and the short one):

  | Path | Shows |
  |---|---|
  | `md2` | Nothing selected (as `unselectAllElements`) |
  | `md2.triangles.triangle[k]`, `md2.triangles[k]` | Triangle `k`; also from a path below it |
  | `md2.triangles.triangle[k].vertexIndices.indices[j]`, `....texCoordIndices.indices[j]` | Triangle `k`, with corner `j` (0 to 2) emphasized |
  | `md2.glCommands.glCommand[k]`, `md2.glCommands[k]` | GL command `k` (a triangle strip or fan, in file order, `Md2Mesh.glCmdIsStrip`); also from a path below it |

  Any other path, and an index out of range (such as the terminator of the GL commands), selects nothing. The selected element is drawn in the pose being shown: its triangles in translucent red and its edges in red where they are visible and, while it is selected, the surface of the model at 80% opacity over a first pass of the element in red, so the parts the model hides show through it. The HUD adds a strip at the bottom that describes it (`triangle 66 · vertices 46, 41, 47 · texture coordinates 54, 55, 57`) and a label at each vertex: for a triangle, its vertex index and its texture coordinate index (`v 46 · t 54`, red for the emphasized corner); for a strip or fan of at most 16 vertices, the position and vertex index of each one (`2: v 17`). In 250 ms the camera moves to the center of the element and turns around it, keeping its distance, until it looks at the element from the front: along the normal of its triangles (the sum of their face normals weighted by their areas, each turned to the side of the vertex normals of the model). It stays upright, with the vertical of the model (z) up, and the orbiter turns around the center. Unselecting moves it back to the origin, keeping its direction. A selection that arrives before the model is loaded is applied when it is.
- Keys: `1`/`2` previous and next animation, `3`/`4` cycle the object (camera, lights), `x`/`X`/`y`/`Y`/`z`/`Z` move the selected light, `I` prints the renderer configuration; the other keys go to the camera controller and to the renderer configuration controller (F1..F10). Mouse: orbit, wheel to zoom.

The testsuite `WebGLExamples/MD2Example` is a host of it: it opens the URL of its dialog with `WebPersistenceElement.open(new HttpRangeByteSource(url))`, resolves companions as URLs next to the model (or the texture URL of the dialog), and turns `Escape` into its `deactivate` output.

## Mesh viewer

`MeshAssetViewer` (`viewer/mesh/`, registry id `mesh`, format `3DS`, extension `3ds`) comes from `java/testsuite/Jogl4Examples/MeshExample` and its TypeScript port in the testsuite:

- Reads the scene with `Reader3ds.read(context.primary, context.primaryName, textures, scene)` of `@vitral/base`, which reads only that `PersistenceElement`. A file with no triangle meshes is an error.
- Textures: a first reading lists the texture maps the materials name; each one is asked with `companions.open("texture", [name in lower case, name])`, decoded as the MD2 skin is (a test pattern when it cannot be decoded, left out when not found), and a second reading gives them to the meshes. Files without texture maps are read once.
- Draws on a WebGL2 canvas, as the example: the bodies lit by two point lights on a blue background, the lights as billboards, and the ray gizmo (hidden until `r`). Unlike the example, the triangles of a mesh with material ranges are drawn with the material and texture of their range, so a 3DS file shows the colors of its materials. The camera starts in front of the bounding box of the scene and the orbiter turns around its center.
- Is a `GuiViewerController`. The last reading of the file goes through a `MonitoredPersistenceElement` whose events `MeshViewerChunkIndex` keeps: for each chunk of the editor (`editor.chunk[k]`) it knows whether it is an object or a material and its name, and for each object where each face of the file went in the mesh (`Reader3ds` orders the triangles by material and drops the faces no material uses). `Reader3ds` names the bodies of an object with the object's name (`SimpleBody.getName()`), so an object chunk is the body with its name (counting earlier objects with the same name). `MeshViewerElementPath` turns a path into a selection and `MeshViewerSelectionGeometry` into what is drawn:

  | Path | Shows |
  |---|---|
  | `3ds`, and paths up to the editor | Nothing (the camera returns to the center of the scene) |
  | `3ds.chunk.scene.chunk[1].editor.chunk[k]` of an object, or below it | The body of the object |
  | `...editor.chunk[k]` of a material, or below it | The triangles with that material in every body |
  | `...editor.chunk[k].object.chunk.chunk[0].triangleMesh.chunk[m].faces.face.face[j]` | Face `j` of the file, facing the camera |
  | `...faces.chunk.chunk[m]` of a material mapping | The faces of that mapping |
  | `...triangleMesh.chunk[m].vertices.vertex.vertex[v]` | Vertex `v` with a cross and its triangles, facing the camera along its normal |

  The selection is drawn with `WebGLViewerSelectionRenderer` (`viewer/common/`, shared with the MD2 viewer), with the surfaces at 80% opacity, and the camera moves with `ViewerCameraMove` (`viewer/common/`), keeping +Z up. Chunks that are neither objects with a mesh nor materials select nothing. What `Reader3ds` reads and skips of the format is in `doc/reader3dsFormatComparison.md`.
- Keys: `r`/`R` drive the ray gizmo, `I` prints the renderer configuration, the others go to the camera controller and to the renderer configuration controller (surfaces, wires, points, shading). Mouse: orbit, wheel to zoom.

## Doom viewer

`DoomAssetViewer` (`viewer/doom/`, registry id `doom`, format `WAD`, extension `wad`) hosts `DoomMapViewer`, the viewer of `java/testsuite/Jogl4Examples/DoomExample`, which moved with `DoomMapScene` from the TypeScript testsuite to `viewer/doom/`; `DoomMapThingViewer` draws in its scene the selected things of the map and the arrow of the player. The `WebGLExamples/DoomExample` host imports it from `@vitral/webgl/viewers/doom/DoomMapViewer`.

- Reads the maps of the WAD from `context.primary`, which it does not close: `DoomMapViewer` takes `inOwnsWad = false`, so the host keeps the element open until it disposes the viewer, which reads it again for each map.
- Starts in `DoomMapViewer.FREE_MODE` (`setMode`), the camera over the whole first map, and draws on a WebGL2 canvas with a frame for each animation frame while the camera walks (`isAnimated`).
- Keys: those of `DoomMapViewer` (Tab to the eyes of the player and back, Page Down and Page Up for the next and previous map, the function keys for the renderer configuration, Home to start again); Escape is left to the host. The name of the map, its place among the maps and its triangles are written over the top left corner.
- It is a `GuiViewerController` with the element paths of `DoomViewerElementPath` (base, `vsdk/toolkit/gui/viewer/doom/`, the four ports): `wad.contents.<lump>` with type `RGBColorPalette[]` selects the first palette of the lump, `wad.contents.<lump>.palette[k]` the palette k and `wad.contents.<lump>.palette[k].color[i]` (or a deeper path, such as its `red`) the palette k pointing to its color i; `wad.contents.<lump>` with type `DoomColorMaps` selects the first light map of the lump and `wad.contents.<lump>.colorMap[k]` the light map k; `wad.contents.<lump>` with type `DoomTextScreen` selects the screen of text of the lump (ENDOOM); `wad.contents.<lump>` with type `DoomDemo`, or `wad.contents.<lump>.commands` with type `DoomTicCommand[]`, plays the demo of the lump (command -1), going on from where it is when it is the demo shown, and `wad.contents.<lump>.commands.command[k]` (or deeper) pauses it after the tic of its command k (`DoomViewerDemoSelection`, `DoomMapViewer.pauseDemoAt`: the missing tics forward, the demo again from its start backwards), while any other path inside the same lump (`DoomViewerElementPath.lumpOf`) goes on with it (`resumeDemo`); any path inside a lump that is a map of the WAD (`lumpOf`, the lump itself has type `map`) shows that map (`DoomMapViewer.showMapNamed`) unless a demo plays, and other paths keep the map shown; indexes have 1 to 9 digits. Any other path, and `unselectAllElements`, removes the palette or the light map and stops the demo. A demo (`DoomDemoPersistence.importDemo`) is played by `DoomMapViewer.playDemo` (TypeScript, and the `DoomExample` programs of Java, C++ and Turbo C++): the map of the demo, the camera at the eyes of the player, which walks from the start of the first player with the commands of the player of the view (`DoomDemoPlayback`, a `WalkCommandSource` given to `CameraControllerWalker.setCommandSource`) at 35 tics per second; only the walk, so it drifts from the game where monsters, weapons or doors would change it. The demo goes on in both modes: Tab goes to the free camera over the map, where the yellow arrow walks with the player while the camera flies with the keys and the mouse (`CameraControllerAquynza`), and back; at the eyes of the player only Tab and the keys of the renderer act, and the maps do not change while it plays; `stopDemo` goes back to the mode before it. The TypeScript `DoomAssetViewer` and the `DoomExample` programs send `unselectAllElementsRequested` to their `GuiViewerListener` with the escape key. The palettes and the light maps are read once from the open WAD (`DoomPalettePersistence.importPalettes`, `DoomColorMapPersistence.importColorMaps`) and drawn over the map as a HUD. The palette A that the light maps are applied to is the first one of PLAYPAL until the host calls `setColorMapPalette(lump, palette)` (TypeScript `DoomAssetViewer`).
- `wad.contents.<map>.vertices` with type `Vector2Di[]` selects all the vertices of the map and `wad.contents.<map>.vertices.vertex[k]` (or deeper) the vertex k (the four ports): `DoomMapViewer.selectVertices` leaves only the points of the `RendererConfiguration`, goes to the plan view of `DoomViewerPlanView` (orthogonal, looking down) and draws, with `DoomMapVertexPainter` and the `DoomMapVertexRenderer` of the adapter (TypeScript `WebGL…`, Java `Jogl4…` and `Jogl2…`, C++ `OpenGL4…` and `OpenGL1…`, Turbo C++ `OpenGL1…`), the column of 3D vertices of each one (`DoomMapVertexColumn`): a white box, its red points and its index. `pickVertexAt` finds the vertex near a click in that view (`DoomMapVertexPicker`, up to 24 pixels away): one of the map is requested to the host with `selectElementRequested` and the path of `DoomViewerElementPath.pathOfVertex`, and one that only the 3D model has gets a note beside it (`BSP only, not in vertices[]`, or `Texture only...` for the pieces of the textures with holes). Any other selection gives back the configuration and the mode of the camera.
- `wad.contents.<map>.lineDefs` with type `DoomLine[]` selects all the lines of the map and `wad.contents.<map>.lineDefs.lineDef[k]` (or deeper) the line k (the four ports): `DoomMapViewer.selectLines` leaves only the wires and the points of the `RendererConfiguration`, goes to the same plan view and draws, with `DoomMapLinePainter` and the `DoomMapLineRenderer` of the adapter (the same ones as for the vertices), the frame of each line (`DoomMapLineFrame`) as yellow quadrilaterals, with the numbers of its vertices. `pickLineAt` finds the line near a click (`DoomMapLinePicker`, the ray of the pointer against a cylinder of 12 pixels around each horizontal edge): one of the map is requested with `selectElementRequested` and the path of `DoomViewerElementPath.pathOfLine`, and an edge that only the 3D model has gets a note (`BSP only, not in lineDefs[]` or `Triangulation only, not in lineDefs[]`). Any other selection gives back the configuration and the mode of the camera.
- `wad.contents.<map>.sideDefs` with type `DoomLineSide[]` selects all the sides of the lines of the map and `wad.contents.<map>.sideDefs.sideDef[k]` (or deeper) the side k (Java base and TypeScript for now): `DoomMapViewer.selectLineSides` shows them in the same plan view as oriented edges (`DoomMapLineSideFrame`): the line from its start to its end for the front side and the other way for the back one, at the heights of its own sector, with a mark from its middle into the sector, which is at its right (`DoomMapLinePainter.paintSides`). A side alone is drawn thick among the other edges of its sector, which the view frames. `pickLineSideAt` finds the line near a click (`DoomMapLinePicker.pickSide`, where a line of the map wins every edge that only the 3D model has) and gives its side where the pointer is, requested with the path of `DoomViewerElementPath.pathOfLineSide`. The plan views of the vertices (points), of the lines (wires and points) and of their sides (surfaces) impose their `RendererConfiguration` only when they are entered, so that the changes of the user stay while other elements of the same kind are selected (TypeScript for now). A side alone also shows its wall in the upper right corner, from the front and with its textures (`DoomLineSideElevation`), which are animated as those of the map (TypeScript for now). A click on a visible wall at the eyes of the player requests its side (`DoomMapWallPicker`), and a click on the selected side in the plan view requests the other side of its line (TypeScript for now).
- `wad.contents.<map>.sectors` with type `DoomSector[]` selects all the sectors of the map and `wad.contents.<map>.sectors.sector[k]` (or deeper) the sector k (the four ports): `DoomMapViewer.selectSectors` shows the map in the same plan view as the wires of its 3D model (only the wires, imposed when the view is entered), and a sector alone with its floor, its ceiling and the walls that face it (`DoomMapSurfaces.ofSector`), with their textures and without wires, among the wires of the rest (`DoomMapSurfaces.withoutSector`), framed with 256 map units around its lines. `pickSectorAt` gives the sector of the surface under the pointer (`DoomMapWallPicker.pickSector`), in the plan view and at the eyes of the player, requested with the path of `DoomViewerElementPath.pathOfSector`. A sector alone also has its ceiling over its floor in the upper left corner of the HUD (`DoomSectorFlatsPainter`, with the picture of the sky where the flat is the one of the sky). The sides and the sectors keep the mode as they keep the configuration: the plan view is entered in the free mode, and the eyes of the player stay while other elements of the same kind are selected.
- `wad.contents.<map>.nodes` with type `DoomBspNode[]` selects all the nodes of the BSP of the map and `wad.contents.<map>.nodes.node[k]` (or deeper) the node k (the four ports): `DoomMapViewer.selectNodes` shows the map in the same plan view as its wires, as the sectors, and a node alone with the sub sectors of its subtree with their surfaces (`DoomMapSurfaces.ofLeaves`) and as a figure flat in XY over the highest ceiling of the map (`DoomBspNodePainter`): the frames of its `rightBounds` and `leftBounds`, of the colors of the boxes of its children in the drawing of the tree (`DoomBspTreeLayout`) and named `right: M` and `left: N` as that drawing names them, its partition line clipped to the box of the vertices of the map (`DoomBspPartitionLine`, with `ConvexWindowClipper`), and an arrow with a flat head from the square of its `partitionOrigin` along its `partitionDirection`, framed by its two boxes. `DoomBspTree` keeps the nodes as a binary tree, with its root (the last node in every map of DOOM.WAD), and the whole array draws the root the same way, its number followed by `(root)`, with the whole map with surfaces. `DoomBspTreeLayout` and `DoomBspTreePainter` draw the nodes as a binary tree of boxes, packed, for the presenters of the hosts. The nodes keep the configuration and the mode as the sides and the sectors.
- The HUD of a palette is laid out by `RGBColorPalettePainter` (base, the four ports) in a `Gizmo2DDrawList`: one horizontal band per color in a bar 80% of the height of the view near its right edge, framed in white, with the name of the palette (`palette[k]`) over it, and, for a selected color, two white triangles beside its band and its code `#RRGGBB` (uppercase hexadecimal, `RGBColorPalettePainter.colorCode`) ending beside the left triangle, measured with the `TextMeasurer` of the adapter (its `LabelImageCache`), so that a color is always shown inside the palette that gives it its meaning. Each adapter only draws the list: `Jogl4RGBColorPaletteRenderer` (Java), `WebGLRGBColorPaletteRenderer` (TypeScript, with `prepare` to load its shaders before the first frame), `OpenGL4RGBColorPaletteRenderer` and `OpenGL1RGBColorPaletteRenderer` (C++) and `OpenGL1RGBColorPaletteRenderer` (Turbo C++).
- The HUD of a light map is laid out by `DoomColorMapPainter` (base, `vsdk/toolkit/render/doom/`, Java and TypeScript for now) with the bars of `RGBColorPalettePainter.paintBar`: the palette A at the left, the palette B that the map gives it (`DoomColorMap.remap`: band i of B is the color of A at the index the map gives to i, the color the engine draws for a texel i under that light) where the bar of a palette stands, both without triangles, and "A", a hollow arrow drawn with lines and "B" over them ("A ⇨ B"). The adapters only draw the list: `Jogl4DoomColorMapRenderer` (Java) and `WebGLDoomColorMapRenderer` (TypeScript, with `prepare`).
- A screen of text (ENDOOM, read with `DoomTextScreenPersistence.importTextScreen`) is drawn as a `VgaTextScreenDump` (base, `vsdk/toolkit/render/raster/`, Java and TypeScript for now; `DoomTextScreen.toBytes()` gives its 4,000 bytes): `computeImage(font, blinkingShown)` gives the image the VGA shows with a `VgaFont` (read by `VgaFontPersistence.importFont` from `etc/fonts/ibmVga8x16.f16`, the 8 x 16 font of the IBM VGA), and the adapters draw it centered, scaled by `getScale` (the largest whole factor that fits in the viewport) with the nearest texel: `Jogl4VgaTextScreenDumpRenderer` (Java) and `WebGLVgaTextScreenDumpRenderer` (TypeScript, with `prepare`). The TypeScript `DoomAssetViewer` fetches the font from `DoomAssetViewer.VGA_FONT_URL` (`/etc/fonts/ibmVga8x16.f16`), so its host serves Vitral's `etc/fonts` there.

`DoomWadPersistence` of base (the four ports) reads a whole WAD through a `MonitoredPersistenceElement`: the header, each lump inside a label named as the lump whose type is the class of what its reader gives (`RGBColorPalette[]` for PLAYPAL, `DoomColorMaps` for COLORMAP) or else its kind (`DoomLumpKinds`), and the directory, so that a host such as hexViewer can describe all of its bytes. `WadArchivePersistence.importHeader` and `importEntries` are the two halves of `importDirectory` that it uses. In Java, C++ and Turbo C++ `DoomMapViewer` stays in the `DoomExample` testsuite programs, with the same `setMode`. Those programs are the `GuiViewerController` there (Java `Jogl4Examples`, C++ `OpenGL4Examples`, Turbo C++ `OpenGL1Examples`): they take `--select PATH` with `--select-type TYPE` (one `selectElement` command at start) and `--commands FILE` (a file of `GuiViewerCommand` lines, polled), and `--requests FILE` (a `GuiViewerRequestFileWriter`, the requests of the viewer), and draw the palette, the light map (`DoomColorMapPainter`) and the screen of text (`VgaTextScreenDump`) over the map with the renderers of their adapter (Java `Jogl4…Renderer`; C++ `OpenGL4…Renderer` and `OpenGL1…Renderer`; Turbo C++ `OpenGL1…Renderer`), and play the demos. In Java `playDemo` takes the `GL4` context, as `keyPressed` does, since changing the map frees the previous scene on the GPU, and the selections are applied at the next frame, with the context current.

## The MD2 viewer in Java, C++ and Turbo C++

The other ports have the same `GuiViewerController`, element paths and behavior, and add a message channel so that the host can be another process. The shared contract is in `doc/modularVisualizerPluginsPlan.md`, section 2:

| Port | Controller | Viewer component | Host |
|---|---|---|---|
| Java | `vsdk.toolkit.gui.controllers.GuiViewerController`, an interface with default methods | `java/testsuite/Jogl4Examples/MD2Example/src/viewer/Md2AssetViewer.java` (JOGL 4, a `GLEventListener` for a `GLCanvas` or `GLJPanel`) | `Md2MeshExample` (Swing) |
| C++ | `cpp/base/.../gui/controllers/GuiViewerController.h`, empty virtual methods | `cpp/testsuite/OpenGL4Examples/MD2Example/src/viewer/Md2AssetViewer` (OpenGL 4) | `Md2MeshExample.cpp` (GLFW) |
| Turbo C++ | `turboc/base/.../gui/controllers/GuiViewerController.h` | `turboc/testsuite/OpenGL1Examples/MD2Example/src/viewer/Md2AssetViewer` (OpenGL 1) | `Md2MeshExample.cpp` (GLUT) |

`Md2ViewerSelection`, `Md2ViewerElementPath` and `Md2ViewerSelectionGeometry` are in base there (`vsdk/toolkit/gui/viewer/md2/`), with unit tests. The hosts take `--events <file>` (the NDJSON events of reading the model through `MonitoredPersistenceElement`), `--commands <file>` (a file of `GuiViewerCommand` lines, polled), `--connect <host>:<port>` (Java and C++: events out and commands in on one socket) and `--select <elementName> <type>`. A command line is `{"command":"selectElement","elementName":"md2.triangles.triangle[66]","type":"int[][]"}` or `{"command":"unselectAllElements"}`.

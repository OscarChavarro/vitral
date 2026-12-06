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

## MD2 viewer

`Md2AssetViewer` (`viewer/md2/`) comes from `java/testsuite/Jogl4Examples/MD2Example`:

- Reads the model with `Md2Persistence.read(context.primary, null, mesh)`; a file that is not an MD2 of version 8 is an error.
- Skin: asks `companions.open("skin", candidates)` with each skin name of the header (its file name, then the same base name with `jpg`, `png`, `pcx`, `tga`) and then the base name of the model with those extensions. The bytes are decoded with `WebImagePersistence.importRGBFromBytes(bytes, mediaType, name)`, whose media type comes from the first bytes, and corrected with a gamma of 2. A skin that cannot be decoded becomes a 64x64 test pattern; no skin found draws the model without one.
- Draws on a WebGL2 canvas: the mesh lit by the first light, the three lights as billboards, and a HUD with the animation and the object the XYZ keys move.
- Keys: `1`/`2` previous and next animation, `3`/`4` cycle the object (camera, lights), `x`/`X`/`y`/`Y`/`z`/`Z` move the selected light, `I` prints the renderer configuration; the other keys go to the camera controller and to the renderer configuration controller (F1..F10). Mouse: orbit, wheel to zoom.

The testsuite `WebGLExamples/MD2Example` is a host of it: it opens the URL of its dialog with `WebPersistenceElement.open(new HttpRangeByteSource(url))`, resolves companions as URLs next to the model (or the texture URL of the dialog), and turns `Escape` into its `deactivate` output.

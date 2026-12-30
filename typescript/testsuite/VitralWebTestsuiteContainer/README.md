# Vitral Web Testsuite Container

An Angular application that hosts the graphic examples of the TypeScript port.
The left panel has the tree of examples, and the right one the element where
the chosen example draws on its WebGL canvas.

## Structure of the examples

Each program of `java/testsuite/Jogl4Examples` is an Angular module of this
application, in `src/WebGLExamples/<NameOfTheJavaProject>/`, opened from the
tree. The module has one `<canvas>`:

| Java program                      | Angular module                                       |
| --------------------------------- | ---------------------------------------------------- |
| `init`                            | `ngAfterViewInit`                                    |
| `reshape`                         | a `ResizeObserver`                                   |
| `display`                         | the method of a frame                                |
| `dispose`                         | `ngOnDestroy`                                        |
| `KEY_ESC`, and closing the window | the output `deactivate`, which goes back to the tree |

- `scripts/sync-etc.sh` publishes the resources of `etc/` (GLSL shaders, images,
  textures) in `public/etc`, so a module uses a URL where Java uses the relative
  path of a file.
- The classes `vsdk.toolkit.render.webgl` of `@vitral/webgl` do all the drawing. A
  frame never waits for the network: `prepare(gl)` makes the GPU resources
  before.
- `MD2Example` and `DoomExample` are hosts of the viewers of `@vitral/webgl`
  (`doc/assetViewerContract.md`).

Modules:

- `src/WebGLExamples`: `CameraExample`, `DoomExample`, `ImageExample`,
  `MD2Example`, `MeshExample`, `PolygonClippingExample`,
  `PolyhedralBoundedSolidExample`, `ShadersExample` and `SolidTextureExample`
- `src/ApplicationCases`: `SceneEditorApplication`
- `src/_APITests`: `_WebGLHelloWorld`

## Requirements

- Node.js 22 or later
- npm 11 or later
- The local packages `../../base` and `../../webgl`, built
  (`typescript/scripts/compile.sh`)

## Running it

```bash
./run.sh
```

The script installs the dependencies when they are missing, and starts the
development server at `http://localhost:4200`. It passes its arguments to
Angular, for example:

```bash
./run.sh --port 4300
```

The server sends the headers of cross-origin isolation, so that the workers of
the raytracer share the scene and the image (`SharedArrayBuffer`). The sound of
the Doom viewer needs `localhost` or HTTPS.

## Checking it

```bash
npm run build
npm test -- --watch=false
```

`@vitral/base` and `@vitral/webgl` are local dependencies
(`file:../../base`, `file:../../webgl`).

# VRML 97 test scenes

These are hand-written VRML 97 scenes (ISO/IEC 14772-1:1997,
`#VRML V2.0 utf8`) for the `vsdk/toolkit/io/geometry/vrml` package. They sit
in the shared `etc/geometry` folder, so every port can read them. Each file's header
comment says what it covers and what the importer is expected to produce.

| File | Covers |
| --- | --- |
| `earth.wrl` | `Sphere` with `../../textures/miniearth.png`; sphere texture convention (seam at −Z) |
| `earthPixel.wrl` | The same sphere with an inline `PixelTexture`: texture mapping without an image decoder |
| `earth.wrl.gz` | `earth.wrl` compressed with gzip |
| `texturedBox.wrl` | `Box` texture mapping, `repeatS`/`repeatT`, URL lists, `TextureTransform` |
| `primitives.wrl` | `Box`, `Sphere`, `Cone`, `Cylinder` and `Material` fields; the default appearance |
| `capsCombinations.wrl` | Every `side`/`top`/`bottom` combination of `Cylinder` and `Cone` |
| `indexedFaceSets.wrl` | Triangle, quad, mixed and concave face sets; per-face colors; normals; texture coordinates |
| `transforms.wrl` | `Transform` with `center`, `scaleOrientation` and non-uniform `scale`; nesting; `DEF`/`USE` |
| `grouping.wrl`, `inlined.wrl` | `Group`, `Switch`, `LOD`, `Billboard`, `Collision`, `Anchor`, `Inline` |
| `prototypes.wrl`, `protoLibrary.wrl` | `PROTO`, `IS`, nesting 5 deep, a local `PROTO`, `EXTERNPROTO` |
| `elevationGrid.wrl` | `ElevationGrid` with per-vertex and per-quad colors |
| `extrusion.wrl` | `Extrusion`: defaults, surface of revolution, closed ring, orientations |
| `linesAndPoints.wrl` | `IndexedLineSet` and `PointSet` |
| `lightsAndBackground.wrl` | The three lights, two `Viewpoint`s, cube map and gradient `Background`s, `Fog`, `NavigationInfo` |
| `behaviourKept.wrl` | Sensors, interpolators, `Script`, `ROUTE`, `Sound`, `MovieTexture`: kept, not executed |
| `syntax.wrl` | Lexical and syntactic corner cases. Valid: it must give no diagnostics. |
| `errors/*.wrl` | One error each. The comment `# expect-error: line N: …` gives the line of the expected diagnostic. For an unexpected end of file, the line is where the end is found. |

URLs are relative to the scene's own URL: `../../textures/…`,
`../../cubemaps/…`, `inlined.wrl` and `protoLibrary.wrl`. Some URLs are
deliberately missing (`missing.png`, `doesNotExist.wrl`,
`missingLibrary.wrl`, `ding.wav`, `movie.mpg`): the importer must report
them and go on.

The DOS (8.3) names of these files are in
`turboc/scripts/mappings_83.csv`.

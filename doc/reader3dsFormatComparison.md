# The 3DS format against `Reader3ds`

This document compares the chunks of the 3D Studio `.3ds` format, as the
public descriptions of the format list them, with what `Reader3ds` does
with each one. The four ports read the same chunks and give them the same
labels: Java `vsdk.toolkit.io.geometry.max3ds.Reader3ds`, TypeScript `@vitral/base`
`Reader3ds`, and `Reader3ds` of `cpp` and `turboc`
(`base/src/main/vsdk/toolkit/io/geometry/max3ds`). The C++ ports answer a status
and a problem where Java throws, and take the images of the texture maps from
a function (`_Reader3dsFolderImages` in `turboc`, which has no lambdas). Each
port has a `Reader3dsTest` that checks, among the rest, that the bodies keep
the names of their objects. Autodesk never published the format; every description
was written by reverse engineering, and they disagree on details, which are
noted where they matter.

Sources:

- Paul Bourke, "3DS file format": https://paulbourke.net/dataformats/3ds/
- Jim Pitts, "3D Studio File Format (3ds)" (`3ds.spec`): https://git.pvv.ntnu.no/Projects/pvvmud/raw/branch/main/download/doc/3ds.spec
- Jochen Wilhelmy, `3dsinfo.txt`: https://files.scene.org/view/resources/code/docs/3dsinfo.txt
- Wikipedia, ".3ds": https://en.wikipedia.org/wiki/.3ds
- "3ds file format" (RTF): https://www.cis.temple.edu/~latecki/Courses/CIS601-03/Lectures/Matlab/3d/DOC/3ds-fileformat.rtf

## Structure

A 3DS file is a tree of chunks. Each chunk starts with a 16-bit id and a
32-bit length (little endian) that counts its own 6 bytes, its data and its
sub-chunks. A reader that does not know a chunk skips `length - 6` bytes, so
the format can grow without breaking old readers. `Reader3ds` does exactly
that: every chunk it does not read is skipped whole, and is reported as an
unprocessed range in the overlays of hexViewer.

## Survey of the sample files

The seven files of `etc/geometry` (`box`, `cometa`, `cow`, `dog`, `f14`,
`f17`, `impsym`) were walked chunk by chunk to see which parts of the format
they use:

| Feature | Files |
|---|---|
| Keyframer (`0xB000`) | all but `dog` |
| Local axis of meshes (`0x4160`) | all but `dog` |
| Master scale (`0x0100`) | all but `f17` |
| Smoothing groups (`0x4150`) | `box`, `cow`, `dog`, `f14`, `impsym` |
| Lights (`0x4600`) and cameras (`0x4700`) | `f14`, `impsym` |
| Mapping coordinates (`0x4140`) | `box` |
| Two-sided materials (`0xA081`) | `cometa` |
| Vertex flags (`0x4111`), mesh color (`0x4165`) | `impsym` |
| Background, ambient, fog, distance cue, default view, viewports (`0x1100`–`0x7001`) | `impsym` |
| Gamma-corrected colors (`0x0012`), float percentage (`0x0031`) | 2 files, 1 file |

## Chunk by chunk

Legend: **read** (used for the scene), **partial** (read, but part of its
meaning is lost), **reported** (skipped with a warning), **skipped**.

### File and editor

| Id | Chunk | Contents | `Reader3ds` |
|---|---|---|---|
| `0x4D4D` | Main | Root; version and editor and keyframer | read |
| `0x0002` | Version | `uint32` | skipped |
| `0x3D3D` | Editor (3D editor, "mesh data") | Materials, objects, settings | read |
| `0x3D3E` | Mesh version | `uint32` | skipped |
| `0x0100` | Master scale | `float`: units of the file | skipped |
| `0x1100`, `0x1200`, `0x1300` | Background bitmap, solid color, gradient | | skipped |
| `0x1400`–`0x1500` | Shadow settings | | skipped |
| `0x2100` | Ambient light | color | skipped |
| `0x2200`, `0x2300` | Fog, distance cue | | skipped |
| `0x3000` | Default view | | skipped |
| `0x7001` | Viewport layout | | skipped |

### Objects

| Id | Chunk | Contents | `Reader3ds` |
|---|---|---|---|
| `0x4000` | Named object | Null-terminated name, then one of mesh, light or camera | read: the name names the bodies of the object |
| `0x4010`, `0x4012`, `0x4013`, `0x4017` | Hidden, no shadow cast, matte, no shadow receive | Flags (with or without a byte, depending on the source) | skipped |
| `0x4100` | Triangle mesh | | read |
| `0x4110` | Vertex list | `uint16` count, 3 `float` each | read |
| `0x4111` | Vertex flags | `uint16` count, `uint16` each | skipped |
| `0x4120` | Face list | `uint16` count; 3 `uint16` vertex indices and `uint16` flags each | partial: the flags (edge visibility AB, BC, CA, and mapping wrap) are read and dropped |
| `0x4130` | Material mapping (sub-chunk of `0x4120`) | Material name, `uint16` count, face indices | read: triangles are reordered by material, and faces without a material are dropped |
| `0x4150` | Smoothing groups (sub-chunk of `0x4120`) | `uint32` bit mask per face | skipped: normals are averaged over all faces that share a vertex, so hard edges between groups are lost |
| `0x4140` | Mapping coordinates | `uint16` count, 2 `float` each | read |
| `0x4160` | Local axis | 4 × 3 `float`: rotation and origin of the object | skipped. Vertices are stored in world coordinates, so the static scene is right without it; it is needed only with the keyframer |
| `0x4165` | Mesh color | `uint8` palette index | skipped |
| `0x4170` | Mapping type | Planar, cylindrical, spherical, with its parameters | skipped |
| `0x4600` | Light | Position (3 `float`), color; spot `0x4610` (target, hotspot, falloff), off `0x4620`, attenuation and range `0x4659`–`0x465B` | skipped: the viewer places its own lights |
| `0x4700` | Camera | Position, target, bank angle, lens (4 + 4 `float`) | skipped: the viewer places its own camera |

### Materials

| Id | Chunk | Contents | `Reader3ds` |
|---|---|---|---|
| `0xAFFF` | Material | | read |
| `0xA000` | Name | Null-terminated string | read |
| `0xA010`, `0xA020`, `0xA030` | Ambient, diffuse, specular color | Color sub-chunks | read |
| `0xA040` | Shininess | Percentage sub-chunk | partial: the percentage becomes the Phong exponent as it is, without the conversion of 3D Studio or the strength |
| `0xA041` | Shininess strength | Percentage | skipped |
| `0xA050` | Transparency | Percentage | read, as opacity `1 - t / 100` |
| `0xA052`, `0xA053` | Transparency falloff, reflection blur | Percentage | skipped |
| `0xA081` | Two sided | Flag | read |
| `0xA083`, `0xA084` | Additive transparency, self illumination | | skipped |
| `0xA085`, `0xA087` | Wire, wire thickness | | skipped |
| `0xA08A`, `0xA08C` | Falloff "in", soften | | skipped |
| `0xA100` | Shading (flat, Gouraud, Phong, metal) | `uint16` | skipped |
| `0xA200` | Texture map 1 | Map sub-chunks | partial: only the file name `0xA300`; the strength (percentage) and the parameters are skipped |
| `0xA33A` | Texture map 2 | | reported |
| `0xA230` | Bump map | | reported |
| `0xA210`, `0xA204`, `0xA220`, `0xA33C`, `0xA33D` | Opacity, specular, reflection, shininess, self illumination maps | | skipped |
| `0xA33E`–`0xA34C` | Masks of the maps | | skipped |
| `0xA300` | Map file name | Null-terminated string (8.3 names in DOS files) | read; the file is looked for in lower case in the folder of the 3DS file (Java and Node), or as a companion file by the viewer |
| `0xA351` | Map parameters | Tiling, mirror, negative, summed area, ... (`uint16` bits) | skipped |
| `0xA353`–`0xA35C` | Blur, U and V scale, U and V offset, rotation | `float` | skipped: textures are drawn with scale 1 and offset 0 |

### Colors and percentages

| Id | Chunk | `Reader3ds` |
|---|---|---|
| `0x0010` | Color, 3 `float` | read |
| `0x0011` | Color, 3 `uint8` | read |
| `0x0012` | Gamma-corrected color, 3 `uint8` | skipped; files that have it also have `0x0011`, which is used |
| `0x0013` | Gamma-corrected color, 3 `float` | skipped |
| `0x0030` | Percentage, `uint16` | read |
| `0x0031` | Percentage, `float` | skipped: the property it belongs to is read as 0 |

### Keyframer (animation)

The keyframer (`0xB000`) is skipped whole. Six of the seven sample files have
one. It holds:

| Id | Chunk | Contents |
|---|---|---|
| `0xB00A` | Header | Revision, file name, number of frames |
| `0xB008` | Frames | `uint32` first and last frame |
| `0xB009` | Current frame | `uint32` |
| `0xB001`–`0xB007` | Nodes | Ambient, mesh object, camera, camera target, light (omni), light target, spot light |
| `0xB010` | Node header | Object name, two `uint16` flags, `int16` index of the parent node (-1 for none) |
| `0xB011` | Instance name | Name of an instance of an object |
| `0xB013` | Pivot | 3 `float` |
| `0xB014` | Bounding box | 6 `float` (sources disagree) |
| `0xB015` | Morph smooth angle | `float` |
| `0xB020`–`0xB022` | Position, rotation, scale tracks | Keys of 3 `float`, of an angle and an axis (4 `float`), and of 3 `float` |
| `0xB023`–`0xB029` | FOV, roll, color, morph, hotspot, falloff, hide tracks | |
| `0xB030` | Node id | `uint16` |

A track is a `uint16` of flags, 8 bytes that the sources do not explain, a
`uint32` number of keys, and the keys: a `uint32` frame, a `uint16` that says
which spline parameters follow (tension, continuity, bias, ease to, ease
from, one `float` each), and the value. The sources disagree on whether the
rotation keys are absolute or relative to the previous key.

What is lost without it:

- **Animation**: the position, rotation and scale of each object over time,
  and the animated cameras and lights.
- **Hierarchy**: the parent of each object (`0xB010`), so objects cannot be
  grouped or moved together.
- **Instances**: an object placed more than once is one mesh in the editor
  and several nodes with instance names (`0xB011`) in the keyframer; only the
  first is shown.
- **Pivots**: the point each object rotates and scales around, which the
  local axis (`0x4160`) also needs.

The meshes of the editor are already at their place in the first frame, so
the static scene does not need the keyframer.

## What hexViewer can show

Every chunk that `Reader3ds` skips appears in the overlay as an unprocessed
range inside its chunk label, with its bytes but without its structure. Reading one of the chunks above would give it labels in the
overlay and, if the scene keeps it, an element the mesh viewer can show.
The ones that change the picture most are, in order:

1. Smoothing groups (`0x4150`): the normals of the meshes with hard edges.
2. The map parameters (`0xA351`–`0xA35C`): tiled and offset textures.
3. The keyframer: hierarchy, instances, pivots, and then animation.
4. Lights and cameras, as scene lights and cameras.
5. The float percentage (`0x0031`) and the gamma-corrected colors.

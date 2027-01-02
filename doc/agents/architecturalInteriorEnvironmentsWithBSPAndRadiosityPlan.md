# Architectural Interior Environments with BSP and Radiosity — Plan

An interactive tool to build 3D interiors of buildings: rooms, corridors, doors,
windows, furniture, lights and sources of sound. Its environments are the test
scenes that [auralizationPlan.md](auralizationPlan.md) needs, beginning with the
models of [FUNK1998]. Each one is saved with its MGF model, its radiosity solution
and its BSP.

**State.** The model with its commands, rules and undo (section 4), and the server that saves
it and gives it (the first requests of section 8.1), exist in
[ArchitecturalInteriorSpaceBackend](../../java/testsuite/Tools/ArchitecturalInteriorSpaceBackend/README.md).
The shell, its skin and their meshes (sections 5.1 to 5.3), the furniture (5.4), the lights and the MGF model (section 6)
exist too. The page edits them in
[DistributedAudioSetup](../../typescript/testsuite/Tools/DistributedAudioSetup/README.md): the bar, its five modes, the
cameras, the views of the red figures, of the materials, of the radiosity and of the cells of the BSP, and the sources
and microphones (sections 6, 7 and 9). An AI agent edits them by the MCP of the backend (section 10). What
`base` needed for it is in the four ports. The levels of detail of the furniture are to be done (section 12). Section 2 says what can be reused, and section 13 the decisions of the owner.

## 1. Scope

| Included | Not included |
|---|---|
| Buildings of one floor, with flat floors and ceilings | Several floors, stairs, roofs, terrain. The Building model of [FUNK1998] |
| Rooms with a polygonal outline, and straight walls | Curved walls |
| Radiosity of diffuse surfaces, computed by rpkCpp | Mirrors and glass that lets light through |
| The BSP of the environment and its viewer | Links, beams, paths and impulse responses: they are of the auralization plan |
| Sources of sound, with their file | Hearing them auralized |
| Use in this computer, with an interface that can grow | Accounts, permissions and publication on the web |
| Interface in English | Other languages |

Requirements, and where each one is answered:

| # | Requirement | Section |
|---|---|---|
| 1 | Web interface in `typescript/testsuite/Tools/DistributedAudioSetup`, tab "Virtual world" | 3, 7 |
| 2 | The figures of [FUNK1998], one floor | 11 |
| 3, 4 | Booleans of `PolyhedralBoundedSolid`; rooms as shells, corridors, doors, windows | 4, 5 |
| 5 | Red view of the paper, MGF export, lights, radiosity with rpkCpp on the GPU | 6, 8 |
| | Patches as a skin over the solids, and their materials | 5.2, 5.3 |
| 6 | Simple furniture | 5.4 |
| 7 | BSP of the model, and its viewer | 9 |
| 8 | Sources of sound with a file of the side panel | 7.5 |
| 10 | MCP for AI agents | 10 |
| 11, 12 | Java backend, a folder for each environment | 8 |
| 13 | Beams, portals and paths over the model | 12 |
| 14, 15 | Interaction in the manner of The Sims, with the GUI layer of Vitral | 7 |

## 2. Starting point

What exists:

| Piece | Where | Use here |
|---|---|---|
| The tool, with a real and a virtual world | `typescript/testsuite/Tools/DistributedAudioSetup` | It grows. The virtual world is the environment of the backend |
| Booleans of solids | `PolyhedralBoundedSolidModeler`, and `src/room/SolidParts.ts` of the tool | Shell of the building, furniture |
| MGF and VRML readers and writers | `io/geometry/mgf`, `io/geometry/vrml` | The model, its checks, and reading the solution. The writer is `MgfWriter`, in the four ports |
| GUI definitions in JSON, and their HTML renderer | `gui/widget`, `GuiPersistence`, `HtmlGuiRenderer` | The bottom bar |
| Cameras, gizmos, player bar | `gui/camera`, `gui/gizmo`, `gui/media` | Views, moving objects, sounds |
| Convex-cell BSP | `environment/geometry/spatialIndex/bsp`, four ports | Tree and cells, with a builder for boxes and the one for polygons of section 9.2 |
| Drawing of a BSP as a binary tree | `BinaryTreeLayout`, `BinaryTreePainter`, `BinarySpacePartitionTreeSource` of `render`, four ports | The tree in two dimensions of the viewer (section 9.3) |
| `rpk --gpu` | `/paradigmas/master/algoritmos_basicos_3d/renderpark/rpkCpp/cpp` | Radiosity |
| Automation service of the Scene Editor | `SceneEditorApplication/MCP.md` | Style of its tools. Its transport, lines of JSON over TCP, is not one that MCP clients connect to directly |

`rpk --gpu` with Galerkin, 11 iterations and VRML output takes 1.0 s for `cube.mgf` and 2.4 s for
`office3/office.mgf`, whose file of 6.8 MB is read by `PersistenceWrl` of TypeScript in 2.1 s.

## 3. Architecture

```
Browser (TypeScript, WebGL)                                  AI agent
DistributedAudioSetup, tab "Virtual world"                      |
  bottom bar, gestures, previews, views                         |
        | HTTP: commands; meshes, files and events              | MCP over HTTP
        +-------------------------+-----------------------------+
                                  |
        ArchitecturalInteriorSpaceBackend (Java)
          model, commands, rules, undo
          shell, furniture, MGF, BSP
          folders of environments | queue of radiosity jobs
                                  |
                       rpk --gpu (process of rpkCpp)
```

Decisions:

1. **Java has the model and every computation; TypeScript has the interaction and the
   drawing.** The page is a client: it lives in the web, so that it is easy to
   publish later. No rule nor geometry of the building is written twice. Without the
   backend the tab says so, and the rest of the tool works.
2. **The parametric description is the source of truth**: `environment.json` has
   rooms, corridors, openings, furniture, lights and sources, never triangles.
   Solids, MGF, radiosity and BSP are derived from it, and can be made again.
3. **One set of commands.** A click in the bar, a tool of the MCP and a test execute
   the same command of the same Java class. Undo and redo work over those commands.
4. **Previews do not decide.** While the pointer moves, the page draws an outline and
   asks the backend to check the command without doing it. The answer is what
   makes the preview valid or red.
5. **Each derived file carries the hash of its inputs.** An edit makes it stale; a
   stale one is shown with a notice, never as current.
6. **The schema is not a second contract.** Section 3.6 of the auralization plan asks
   for one shared schema; the one here is its part for virtual geometry and sources,
   versioned, and it is written so that the other parts can be added.

What another program could use goes to Vitral: the MGF writer, the BSP builder and
the skin of the solids, the additions to the GUI and the drawing of a BSP, in the four ports, which give the same
numbers bit by bit. The model and the commands are of the backend.

## 4. Model

Units are meters and degrees, Z is up, and the floor is the plane Z = 0. Every
element has an id that does not change and is not used again. Names, commands and
examples are in the README of the backend.

| Element | Data |
|---|---|
| `Environment` | Name, schema version, wall thickness (0.15), floor and ceiling thickness, default height (2.7), materials |
| `Room` | Outline of the **inner** space, a simple counterclockwise polygon; height; materials of floor, walls and ceiling |
| `Corridor` | Axis as a polyline, inner width, height, materials. Its outline is computed |
| `Partition` | A wall inside a room: segment, thickness, height (a low one is a counter) |
| `Opening` | Door, window or plain passage; its host (an edge of a room, of a corridor or a partition), distance along it, width, height, sill, and for a door, open or closed |
| `Furniture` | Kind of the catalog, position, rotation, parameters, materials, how it enters the acoustic model (section 9.1) |
| `Light` | Ceiling panel, lamp or window with daylight; size, color, emittance |
| `SoundSource`, microphones, sets, heads | Place and orientation; the file of each source; the microphones of each set, and the head of the ones that are ears |

A new room is DX x DY of **inner** space, so what the user types is what is there.

Materials, and how a surface takes one, are in section 5.3. The acoustic values are of
`AcousticMaterial`, in the auralization plan, and are never computed from the color.

Rules that a command checks before it changes the model:

- Coordinates snap to a grid of 0.05 m (free with a key). A room that comes near
  another one snaps so that **one** wall is between them, not two with a slit.
- The inner spaces of two rooms do not overlap, and a wall fits between them, unless the
  command has `join`: then they are one air, and the environment remembers the pair
  while they touch.
- An opening is inside its wall, does not meet another one, and leaves a margin at
  the corners. A door begins at the floor.
- An opening between rooms goes through the whole wall. If there is no space at the
  other side, it is an opening to the outside, and the tool says so. One that is only
  partly in front of a room is refused.
- The corners have ids too, and a wall has the name of the corner where it begins. So it
  keeps its materials, paint and openings when another wall is divided.
- To remove a room removes its openings, partitions, paint, furniture and lights. The
  sources and the microphones stay, as they can be anywhere.
- A piece of furniture is of the catalog, with its sizes inside their limits, and whole in
  one room or corridor. It is not in a wall, a partition, other piece or a light, nor at
  less than 0.6 m of a door or a passage. The parts are compared one by one, so a chair
  can be under a table. To touch is allowed.
- A piece of a wall needs a wall behind its whole width, goes with it when it moves, and
  is not over a window.
- What is on a piece goes with it: a desk lamp moves and turns with its desk.

An invalid command gives an error that names its elements, and changes nothing.

## 5. Geometry

### 5.1 The shell of the building

    walls = union(outer volumes)
    air   = union(inner spaces - partitions, openings)
    shell = walls - air

The outer volume of a room is its inner outline grown by the wall thickness. The result is
a single solid, with one wall between neighbors, and not two shells that touch.

- **Partitions** are taken out of the air, and not added to the walls: so an oblique one
  goes into the wall where it ends, without a gap.
- **Leaves.** A window or a closed door is not cut through: 0.04 m stay in the middle of
  the wall. So its leaf is of the same solid, and closes the room for the light and the sound.
- **Walls that meet.** When two walls of a space are so near that they are one, its outer
  outline is the union of the walls, and can have courtyards. A corner that turns more than 90
  degrees has a third side, so it does not go far.
- **Edits without the whole chain.** The plan is divided by halves, always at the same places,
  until each part has one space. The walls and the air of each part are remembered, so any
  edit repeats only the parts that have it. What does not touch is put together without a
  boolean, and the openings of a part are added in only one.
- **Out of the thread of the requests.** The command answers when the model changed; the
  mesh arrives later, with its revision. Of several changes only the last one is made.
  Until then the view shows the outline of the edit.
- **Failures.** The usual case is two rooms whose walls touch only along an edge, which Vitral
  rejects by decision. As the mesh is made after the answer, the backend then undoes the
  command, without redo, and says it in `/events` with the names of the elements.
- Interactive results skip the strict validation; the MGF, the BSP and the tests use it.

Times from the request to the mesh, with a door in each room:

| Building | Whole, when it is opened | One more room, mean | One more room, the worst |
|---|---|---|---|
| 16 rooms | 0.1 s; 0.5 s the first time after the program starts | 0.05 s | 0.09 s |
| 49 rooms | 0.43 s | 0.14 s | 0.18 s |

### 5.2 The skin: from the faces of the solid to patches

This is the central design of the plan: the image, the radiosity, the sound and the
selection with the pointer all read the skin, and none of them reads the solid.

**The problem.** `_PolyhedralBoundedSolidFace` has an id, its loops and its solid, and
no material. And a face of the solid is not a surface of the building:

- `maximizeFaces` runs over both operands and over the result of each boolean, and joins
  the coplanar faces that share an edge. In the block of 4 x 4 rooms each door adds two
  faces and not three: two jambs and a lintel, less one because **the floors of the two
  rooms become one face**. So do the ceilings of an opening of full height.
- The ids of the faces change with each boolean.
- A face can be concave and have holes. The ray test of the radiosity
  (`PlanarFaceTable`) only has triangles and convex quadrilaterals.

**The decision: the skin is outside the solid.** The solid is only shape. The skin is
another object, made from the solid and from the description, and made again with it:

| | Material in the face of the solid | Skin outside (chosen) |
|---|---|---|
| Kernel of solids | Each Euler operator that makes, divides or joins faces has to carry it, in four ports | Does not change |
| `maximizeFaces` | Must not join faces of different material, so faces are not maximal, which the booleans ask of their operands | Does not change |
| A band painted on a wall | The face of the solid has to be divided | A region of the skin |
| To change a color | Touches the solid | Touches a table |
| Cost | None after the boolean | To find the owner of each part of a face |

**Levels:**

```
solid face   maximal, planar, with holes         PolyhedralBoundedSolid
   |  divided by owner
region       one slot, planar, can have holes    skin
   |  divided by shape
patch        3 or 4 corners, convex, one slot    skin -> MGF, WebGL
   |  divided by light
element      hierarchy of the solver             rpkCpp, not ours
```

**Slots.** A slot is a surface that the user can name: `room 3 / floor`,
`room 3 / wall of edge 2`, `door 5 / lintel`, `outside`. Its name is made of ids of the
description, so it survives every boolean. When a wall is divided by a new corner,
both parts begin with what it had. A wall has thickness, so each side is another face
and has its own slot.

**From faces to regions.** The description knows where each surface should be:
each element gives its *claims*, planar polygons with a normal and a slot. For each
face of the solid:

1. Take the claims with the same plane and the same side.
2. Intersect the face with each one (`WeilerAthertonPolygonClipper`, in the coordinates
   of the plane). Each part is a region.
3. What no claim covers is an error with its place. What two claims cover goes by a
   written order: paint, opening, partition, room, outside.

The claims do not say what exists, which is the work of the booleans; they only say
whose it is. So a claim can be larger than what is left of its surface, and the floor
of a room needs no care with partitions nor doors.

**From regions to patches.** There are two divisions of the same regions, because their
users want opposite things:

| | Visual patches | Acoustic polygons |
|---|---|---|
| For | MGF, radiosity, WebGL | BSP |
| Wants | Good proportions, sides that match | The fewest, convex ones |
| Regions | One for each slot | Neighbors with the same acoustic material are joined first |
| Method | Rectangles on the lines of the corners and openings of the region; the longest ones divided; triangles where there are no right angles | Largest convex pieces |
| Furniture | Complete | Boxes |

Both have the same planes and area as the regions, and a test checks it.

Rules of the visual patches, after [BAUM1991], which lists what a radiosity mesh needs:

- Corners are shared by position. A patch has no corner of another one in the middle of
  its side **inside a region**; between regions of the same face the lines are extended
  too. Between different planes it is measured first: the solver divides the
  patches anyway and makes those corners itself.
- A largest size, of 1 m by default, a proportion, and a smallest size that stops the
  divisions for the proportion. The proportion is off by default: see section 5.3.
- In the MGF model, what a piece of furniture covers of the floor or of its wall divides
  them by its outline, and is not written. Otherwise one patch is half in the dark and
  half in the light, and light leaks under the piece. Parts of less than 0.1 m, as the legs
  of a chair, do not divide.
- The faces that are never seen, as the bottom of a cabinet on the floor, are not written.
- Counterclockwise from the air, and one-sided.

**Classes**, in `java/base`, beside the solids and without changes to them, as any
program with solids can use them. They know slots as numbers, never rooms nor colors:

- `SolidSurfaceClaim`: plane, polygon with holes, slot, order.
- `SolidSkin`: made from a solid and its claims; regions, and the face of each one.
- `SolidSkinRegion`, `SolidSkinPatch`.
- `SolidSkinPatchBuilder`: one for each division of the table.
- `SolidSkinValidator`: each face is covered once, areas match, each patch is in the plane
  and in the side of its face, and no patch has two slots.

The mesh that the page receives has the slot of each patch, so a ray of the
pointer gives a wall by its name.

### 5.3 Materials

**A material** of the library of the environment:

| Part | Data | For |
|---|---|---|
| Identity | Id, name | The user and the agents |
| Visual | Diffuse reflectance in RGB, at most 0.9 | Views, `c` and `rd` of MGF |
| Acoustic | A name, as "plaster" or "carpet" | Auralization plan; its values are there |

The color and the emittance of a light are of the light, and not of the library; the MGF
writer makes its material, with `ed`. One acoustic name can have several colors: a red and a white plaster sound the same.

**Assignment.** A slot does not need a material. It takes the first that it finds:

    paint of the region -> slot -> element -> kind of surface in the environment

So a new room is complete without choosing anything, "all the walls of this room" is
one change, and a wall that was painted keeps its color when the room changes. To clear a
slot returns it to what it inherits.

**Paint** is a polygon on a wall, in the coordinates of its slot (distance along the wall and
height), with a material: the lower band of the walls of the classroom, a
blackboard. It is a region of the skin and not a solid, so it costs no boolean. If
the wall becomes shorter, it is cut.

**Furniture** uses the same mechanism: each kind has its slots (`top`, `edge`, `legs`) and
their default materials. Parts of different materials are not joined by a boolean;
they are several solids, each one with its skin.

**Color.** RGB becomes the chromaticity and the reflectance of MGF, and `rpk` gives back
colors after its tone mapping, with its own primaries and a gamma of 1.7 by default. The job
gives both explicitly, as the page needs them, and a test with a gray, a red and a
green room compares the three views.

**Measured with `rpk --gpu`**, Galerkin, 8 iterations, over Rooms with two floors, a band, a
partition and two lamps. The difference is the mean one of the image, of 255, against the
patches of 1 m with a link error threshold of 1e-7:

| Patches | Threshold 1e-5, the default | Threshold 1e-6 |
|---|---|---|
| The largest ones, 43 | 0.9; one of the floor is wrong by the door | 0.7; the same one |
| Up to 1 m, 269 | 0.7 | 0.2, in 1.3 s |
| Up to 1 m and 4 to 1, 408 | 1.3; the narrow ones are darker | 0.3 |
| Up to 0.25 m and 2 to 1, 4,327 | 31.5; most of the light between surfaces is lost | Not measured; 2.6 with 1e-7 |

So small patches do not make it better: the hierarchy of the solver has to divide. The
job of section 8.3 uses patches of 1 m and a threshold of 1e-6. Corners in the
middle of a side between different planes gave no visible fault.

**Clusters and walls.** The solver groups the patches in boxes, and a box can be at both sides of a wall. When all the
sample rays from a lamp to it are stopped, the solver of Vitral in C++ does not forget the link: it divides the box
(`FormFactorStrategy::keepHiddenCluster`, and the same in `galerkinLinks.comp`), because a part of it can be in plain
light. So Suite is the same with clusters and without them: a mean difference of 0.01 %.

### 5.4 Furniture

The references are in `etc` of rpkCpp. `hospital` has one file for each object, and is
the best example of a catalog. `office3` names the parts of its desk, its bookcases and
its chairs. `salon/classroom.mgf` and `office1` are lists of surfaces without objects,
useful for their sizes and materials.

The catalog, in low polygon counts, each piece parametric in its main sizes:

| Category | Pieces |
|---|---|
| Seats | Classroom chair, office chair, armchair, bench |
| Surfaces | Classroom table, desk, corner desk, round table, counter |
| Storage | Bookcase, drawers, wall shelf, cabinet |
| Walls | Blackboard, screen, panel, coat rack |

The lamps are lights, and are in the mode Light (section 6).

A kind is a class of `interiors.catalog` that gives its blocks, which are convex prisms with the
names of their slots. `FurnitureShape` makes one `PolyhedralBoundedSolid` with its skin for each block, once for each
kind and sizes, and leaves out what nobody can see: against the floor, the wall or other block.
The same blocks give the outlines of the collisions. The page receives the meshes, and the usual model of each kind with the
catalog. The pieces stand on the floor or hang from a wall, and turn in steps of 90 degrees (15
with Shift). Furniture is not subtracted from nor joined to the shell.

## 6. The MGF model and the views

**Writer.** `MgfWriter`, in `io/geometry/mgf` of `java/base`, writes materials, vertices,
convex faces and groups in the order of its calls. `MgfExporter` of the backend makes `scene.mgf` with it. Their rules:

- One `o` group for each element, with its id, so that the file can be read by a
  person and a face traced to its element.
- Each material is written once, with `c`, `rd`, `ed` and `sides 1`. Faces are
  counterclockwise seen from the air of the room.
- The file has no `i` (include), so an environment is one file.
- The outside of the building is not written: no light of the rooms arrives to it.
- What `MgfReader` of Vitral reads has the same faces, areas and materials, and
  `rpk` loads it without warnings. The tests check both with Box, Rooms, Suite, Classroom and Office.

**Lights.** A ceiling panel is a box of 5 cm whose lower side gives light; it is always under its ceiling, also when the
height of the room changes. A lamp is the same box, at any height; a hanging lamp adds its cord
to the ceiling, and a desk lamp its arm and its foot over what is under it. Nothing touches a light: not a wall, a partition, a piece of furniture nor
other light. Their materials are of the writer, as `light-5:emission`. A window is a closed pane, opaque for `rpk`; with daylight its
inner side also emits. An open door is a hole. An environment without lights can be exported,
but its radiosity is refused with that reason.

**Views** of the virtual world:

| View | What it shows |
|---|---|
| Red | The one of the paper: dark red surfaces with flat shading over gray, sources and lamps as small white objects |
| Materials | The colors of the materials, with a fixed light, and the direct light of the lamps when there are some. The walls stop it in the plan only, and the furniture does not, so it is an idea and not a solution |
| Radiosity | The mesh of the solution, with its color at each vertex and no more lighting. It is computed only when the user or an agent asks for it. After an edit it stays as it was, with a message that it is old; to edit, the page shows the materials |
| BSP | Section 9.3 |

The ceiling is always in the model, and the views from above hide it. The surfaces
that look away from the camera are not drawn, so the near walls do not hide the
rooms.

## 7. Interface

### 7.1 What is taken from The Sims

The five modes exist.
The gestures and the keys are in the README of the tool.

The reference is the interaction of The Sims (Maxis, 2000), as its manual describes it
[SIMS2000]; the appearance, the icons and the names are ours.

| In the manual | Here |
|---|---|
| A control panel at the bottom of the screen; most controls at its left; the mode in use is highlighted | The same division: view and modes at the left, the tools of the mode at the right |
| Modes: Live, Buy, Build, Camera, Options | Build, Furnish, Light, Sound, Analyze |
| Buy: icons of categories, and at their right the items of the chosen one | Catalog of furniture, by categories and with pages |
| Walls: drag from one grid line to another; with Shift, a closed rectangle | Rooms first: a rectangle is dragged without a key. Loose walls only divide a room |
| Control removes walls, floors, doors and windows | The same, and Delete for what is selected |
| A hand that moves and turns objects, and a pink color when the place is not valid | The same hand; invalid places are red and say why |
| Undo and redo beside the tools | The same place, and Ctrl+Z, Ctrl+Y |
| Three zooms, and turns of the view of 90 degrees | The same steps, and the free orbit that the tool has |
| Walls up, cutaway, down | The three, for the editor only |
| Money, needs, families | Nothing. In place of the price, the sizes of the piece |

### 7.2 The bar

```
+-----------+----------------+---------------+------------------------------+----------+
| zoom -  + | Build  Furnish | undo  redo    | tools or catalog of the mode | sizes of |
| turn <  > | Light  Sound   | hand  remove  | [] [] [] [] [] []  < 1/3 >   | what is  |
| walls     | Analyze        |               | name and short description   | selected |
+-----------+----------------+---------------+------------------------------+----------+
```

- The player of sounds is at the bottom of the canvas, over the bar.
- In the virtual world the bar takes the place of the upper tool bar, which only the
  real world has.
- The view and the bar fit in a window of 1280 x 720, with pages in the catalog and
  not with a scroll of the page.
- The texts are in English, and are in the messages of the definition of the GUI.
- Every button has a tooltip and a name for screen readers, and all but the ones of the
  tools of sound, the views and the materials have a key. F1 and the other
  keys that the browser takes are not used.

### 7.3 Build

| Tool | Gesture |
|---|---|
| Room | Drag a rectangle, or type DX, DY and height; the whole room appears |
| Polygonal room | A click for each corner; Enter or the first corner closes it |
| Corridor | Click a room or a point, click others; width in the panel. It opens its two ends |
| Partition | Drag along the grid |
| Door, window, passage | It follows the nearest wall under the pointer; a click puts it. It can slide along the wall later |
| Paint | Choose a material; a click gives it to a surface, which is lighted under the pointer with its name. Shift: all the walls of the room. Control: back to the inherited one. Drag on a wall: a band or a rectangle |
| Edit | Drag a wall to move it with its openings; drag a corner; move the room with what it has inside |

### 7.4 Camera

Three steps of zoom and four directions, in an orthogonal view from above as the
default; an orbit with perspective; a plan; and a walk at the height of the eyes, with
`CameraControllerWalker`.

### 7.5 Sound

The sources, microphones, heads and sets are of the environment. The page shows them with the
devices and the gizmos of the real world, and each gesture is a command, so it is saved and can be undone.
A source is put at a height over the floor, and a sound is dragged to it
from the side panel. The environment saves the path of the file relative to the
folder of `--sounds`, which the backend has too, with the same coding of names that the page uses. A file that
is not there is reported by its name, and the source stays.

Who walks always has a head, whose place and direction are the ones of the camera
(`WalkingHead`, and `InteriorEditor.getListener`). It is the listener of the auralization in first person: two ears, as
any head, which the renderer of the sound is to read at each block. It is of the page and not of the environment: it is
not drawn, selected nor saved, and it makes no commands while it moves.

### 7.6 Additions to the GUI of Vitral

The bar is a definition in the `vitral-widget-gui` format, read by `GuiPersistence`
and drawn by `HtmlGuiRenderer`. `WidgetCommand`, `WidgetButtonGroup` and
`WidgetDialog` serve as they are. What was added to `gui/widget`, in the four ports:

- `WidgetCatalog`: categories, items (command, name, description, image) and pages.
  It has the state (category, page, item) and the rules, without drawing.
- `WidgetModePanel`: a group of modes where one is active, and the content of each.
- State of a command: active, disabled with a reason, shortcut, and an icon as an outline.
- Their elements in the JSON format and, in TypeScript, their HTML elements (`HtmlWidgetPanels`). Old
  files are read as before.

The images of the furniture are drawn by the page (`FurnitureIcon`) from the models of the catalog.

## 8. Backend

`java/testsuite/Tools/ArchitecturalInteriorSpaceBackend`, a Gradle module as the other
tools, with the HTTP server of the JDK and Jackson, which `java/base` uses already. It
does not take JOGL nor AWT, which the root `build.gradle` gives to the other
modules of the testsuite.

Options, with `commandLineOptions`: `--environments`
(default `~/VITRAL/auralizationEnvironments`), `--sounds` (the same folder as the page), `--port`,
`--renderpark-home` (the folder of rpkCpp) and `--job-timeout-seconds`.

### 8.1 Interface

The requests of `/environments`, `/environments/{name}`, `commands`, `checks`, `meshes`, `sounds`, `mgf`, `radiosity`, `files`,
`jobs`, `catalog` and `events` exist, and their form is in the README of the backend. The others come with their phases.

| Request | Answer |
|---|---|
| `GET /environments` | Names, dates, state of each derived file |
| `POST /environments` | Makes one with a name |
| `GET /environments/{name}` | The description and its revision |
| `POST /environments/{name}/commands` | Executes a command, or `undo` and `redo`. It gives the new revision and what changed |
| `POST /environments/{name}/checks` | The same command, without doing it: what it would change and its outlines, or the rule and the elements that stop it |
| `GET /environments/{name}/meshes` | The surfaces with their names, materials and convex patches, in JSON, with their revision: 80 KB for 49 rooms |
| `GET /environments/{name}/sounds` | The files of the sources, and if they are there |
| `POST /environments/{name}/{mgf or bsp}` | Makes the derived file |
| `GET /environments/{name}/files` | The derived files that exist, with their hash and if they are stale |
| `GET /environments/{name}/files/{file}` | A derived file of the list of 8.2, with its hash |
| `POST /environments/{name}/radiosity` | Writes `scene.mgf`, queues a job with its quality and its device, and gives it |
| `GET /jobs` | The jobs that wait, the one that runs and the last ones |
| `GET`, `DELETE /jobs/{id}` | State, iteration and last lines of the log; cancels it |
| `GET /catalog` | Kinds of furniture, with their sizes, limits, slots, materials and usual model |
| `GET /events` | Changes of environments, meshes and jobs (server-sent events) |
| `POST /mcp` | Section 10 |

- The commands of an environment are executed one at a time. Each one carries the
  revision that it saw; if it is not the last one, 409 and nothing changes.
- An accepted command saves `environment.json`. The list of undo is in memory, and is
  lost when the backend stops.
- The file can be changed by another program: then it is read again, with a new revision,
  and the list of undo is lost.
- There is no request that deletes an environment: that is done in the folder, by the
  user.

### 8.2 The folder of an environment

```
auralizationEnvironments/<name>/
  environment.json   the description, the only file that cannot be made again
  scene.mgf          derived: visual model
  radiosity.wrl      derived: solution
  radiosity.log      command and output of rpk
  bsp.json           derived: tree and polygons (section 9.2)
  manifest.json      hash of each derived file and of its inputs, versions of the tools
```

The inputs of a derived file leave out the sources and the microphones: to move one does not make the
radiosity stale.

A file is written beside its final name and then renamed, so that a failure does not
leave half a file. The folder is out of the repository. The environments that become
test fixtures are copied to `etc/acoustics`, as section 6 of the auralization plan
says, when the owner chooses them.

### 8.3 The radiosity job

```
rpk scene.mgf --radiance-method galerkin --galerkin-iteration-method parallel-jacobi
    --iterations N --galerkin-link-error-threshold E --galerkin-min-element-area 1e-5
    --gpu --gpu-stages radiance --tone-map-gamma 2.2 --color-space-{red,green,blue,white} ...
    --save-last-only --radiance-model-output radiosity.wrl --timings
```

| Quality | Iterations | Threshold of the links |
|---|---|---|
| Draft | 6 | 1e-5 |
| Final | 10 | 1e-6 |

In Suite, in the CPU, the draft takes 4 s, has 10 MB and a mean difference of 0.5 % with a fine solution; 8 iterations
with the threshold of the final take 13 s, have 18 MB and a difference of 0.03 %. The primaries are the ones with which
the model is written, so a gray room is gray. The page shows the draft 11 s after the button, with the GPU.

- The process is started with a list of arguments, without a shell, in a temporary folder and over a copy of
  the model. Only a whole solution arrives to the environment; a failure keeps the one before.
- One job at a time. A new one for the same environment replaces the one in the queue.
- No GPU, little memory or an error of `rpk` end the job with its message. It never
  goes to the CPU by itself; the user can ask for it.
- `rpk` is used as built. The backend does not build rpkCpp nor change it.

What the solution file is, and what follows:

- It is one mesh with a color at each vertex, already tone mapped, without the
  objects. So selecting and editing use the model, and the solution is only drawn.
- Its points are the ones of `scene.mgf`, inside a turn of -90 degrees around X for the programs where Y is up. The
  page takes the points without the turn. A test compares the bounds and the colors with the ones of the model.
- The page reads the `.wrl` with `ReaderWrl` in a worker, because 10 MB take 3 s, and keeps the mesh in the GPU.
- The walls are cut with the building that was computed: the back sides and the outside of the walls are of
  the model. The triangles of an opening of an outer wall are found by their place, and hidden with the wall.

### 8.4 Access, now and when it is published

In this plan it is for one person in one computer. It listens only in 127.0.0.1 and checks
the `Host` and `Origin` headers; the page arrives by the proxy of Angular. Names are words of
letters, digits, `-` and `_`; the files are the ones of the list; the size of a
request has a limit. With `--address 0.0.0.0` the page is open to the network, so then
the proxy only passes requests that read, and the tool says that it cannot edit.

So that it can grow without being made again:

- The page uses only relative addresses and the requests of 8.1, never paths of files.
- Every request goes through one class that says who asks and what is allowed. Today
  it always answers "the local user, everything".
- The folder of the environments is given to the store by that class, and so can be one
  for each user.
- The queue of jobs has limits of length, time and size of the model.

Accounts, permissions, quotas and HTTPS are of another plan, and are needed before
anybody else can edit or use the GPU.

## 9. BSP

### 9.1 What enters

The acoustic model is not the visual one (section 4 of the auralization plan). The
input of the BSP is a list of convex polygons, each with its element and its acoustic
material:

- **Shell**: by default only the faces that look to inner air, as in the paper: its Box
  has 6 polygons and 7 cells, the room and six outside. With the walls complete,
  one room has 12 faces. Both inputs are available.
- **Doors and windows**: an open door has no polygon; a closed one and a window have one.
- **Furniture**: each piece enters as its box, and can be taken out one by one. The
  levels of detail of phase 12 will replace the boxes.
- Lights and sources do not enter.

The polygons come from the description and not from reading `scene.mgf`, which has no
acoustic names. A test checks that the shell of both has the same area and planes.

### 9.2 Builder

`BinarySpacePartitionPolygonBuilder`, of `java/base`, runs in the backend when it is asked for. It is the builder for
general polygons that the auralization plan describes in its section 5.2 and its phase 2c3: recursive division by the
planes of the polygons until none crosses a cell. Its result, `BinarySpacePartitionSubdivision`, is the tree and the
polygons of each cell. Links, `R0` and beams stay in that plan.

- The domain is a box around the building with a margin. A cell is inner air, wall or
  outside; that class is data of the program, by the index of the leaf.
- The plane with the lowest cost goes first: the polygons that it cuts, 16 times each one, plus the difference between its
  two sides, less the polygons that are on it. That weight gives few cells in all the environments; a much larger
  one gives a third less only in Maze, with a deeper tree. It is written in the file with its tolerance.
- Polygons nearer than the tolerance to one plane share it, and the plane is the one of the largest of them.
- `BinarySpacePartitionValidator` checks it: the cells fill the domain without overlap, no polygon crosses the
  inside of a cell, the area of the polygons on the walls of the cells is the one of
  the input, and `findLeaf` agrees with a search in all the cells.
- `bsp.json` has planes, nodes, leaves, polygons and classes, by index, so that C++ can
  read it.

The owner lifted the hold of the geometry track of the auralization plan for this part
alone: builder, validator and cells.

### 9.3 Viewer

In the page, in the mode Analyze, over the model. It reads `bsp.json` into the
`BinarySpacePartitionTree` of TypeScript (`DividedSpace`, `CellView`):

- The tree in two dimensions; a click selects a node or a leaf, in both views.
- The plane of a node, as its section in its cell; the cell of a leaf, as a
  solid; its polygons.
- The cell of a point, which follows the pointer over the floor at a height, and of each source.
- All the cells, separated a little from each other, with a color for each class.
- Counts: polygons, nodes, leaves, depth, and the time of the division when it is made.

The tree is drawn by `BinaryTreePainter` from a `BinaryTreeLayout`, which also says what is under a click
and where a node or a leaf is, so a selection goes from each view to the other. The colors of the two
children of a node are the same in both.

## 10. MCP

It is part of the Java backend, in `POST /mcp`, with the HTTP transport of the protocol and without sessions:
an agent is configured with its address. Its guide is
[MCP.md](../../java/testsuite/Tools/ArchitecturalInteriorSpaceBackend/MCP.md), with the Rooms model as an example. It executes the commands of the model directly, so
it works with the page closed; if the page is open with the same environment, it sees
each change by `/events`.

| Tools | |
|---|---|
| Environments | `environment_list`, `environment_create`, `environment_describe`, `environment_validate` (where each opening leads to, and what has no door or no light) |
| The model | One for each command of section 4, with its name and its arguments |
| What can be used | `material_list`, `surface_list`, `catalog_list`, `sound_list` |
| Derived | `mgf_export`, `radiosity_start`, `radiosity_status`, `radiosity_cancel`, `bsp_build`, `bsp_describe` |
| To see | `view_plan` (plan with names and sizes), `view_image` (image of `rpk` from a camera) |
| History | `undo`, `redo` |

- Each tool has its JSON schema, made from the record of its command, and its errors name the element and the rule.
- A command answers when its solid is made, so one that cannot be a solid is an error, already undone.
- The results are short: ids and what changed. The whole description is only in
  `environment_describe`.
- The page and an agent can edit the same environment: the commands have one order and
  one list of undo. The one that did not see the last change has a conflict of
  revision, reads again and repeats its command.

## 11. Test environments

Figure 12 of [FUNK1998] shows the models from above, without ceilings. The paper gives
neither their sizes nor their plans: **ours are approximations**, with sizes of
usual offices. What they keep is the number of rooms and the connections that the figure
lets us recognize. They are not adjusted to reach the counts of the paper.

| Environment | In the paper | Gate here |
|---|---|---|
| Box | 1 cube, 6 polygons, 7 cells | The same 6 polygons and 7 cells |
| Rooms | 2 rooms with a door, 20 polygons, 12 cells | 20 polygons (see below); cells reported |
| Suite | 9 rooms of offices, 184 polygons, 98 cells | 9 rooms with the same connections; counts reported |
| Maze | 16 rooms with corridors, 602 polygons, 172 cells | 16 rooms with corridors; counts reported |
| Floor | About 50 rooms, 1,772 polygons, 814 cells | About 50 rooms; time of an edit and of the BSP |
| Classroom, furnished office | None: they are of rpkCpp | Furniture and radiosity |

Our construction gives the 20 polygons of Rooms: for each room its floor, its ceiling,
three walls and the wall of the door in three convex pieces, and four more in the
opening. It is a deduction that agrees with the number, not a fact of the paper.

Each environment of the paper has 16 sources, as its experiments. The number of
cells depends on the order of the planes, so a difference is reported and not hidden
by adjusting the model.

An agent makes them with the MCP alone, from a description in words. That is the acceptance test of the MCP. Each agent
makes its own plan, so the counts of the three large ones change from one to another:

| Environment | Rooms and corridors | Polygons | Connections |
|---|---|---|---|
| Box | 1 | 6 | 0 |
| Rooms | 2 | 20 | 1 |
| Suite | 9 and 1 | 229 | 17 |
| Maze | 16 and 17 | 494 | 34 |
| Floor | 47 and 5 | 1,213 | 93 |

The cells of these environments, without the outside of the walls and without furniture, beside the ones of the paper,
whose models are others. Ours count also the cells outside of the building. The time is the one of the division alone;
the solid of the building is made before, and takes 0.7 s in Floor:

| Environment | Cells | In the paper | Cells of air | Depth | Time |
|---|---|---|---|---|---|
| Box | 7 | 7 | 1 | 6 | < 1 ms |
| Rooms | 17 | 12 | 3 | 7 | 1 ms |
| Suite | 173 | 98 | 28 | 11 | 3 ms |
| Maze | 366 | 172 | 77 | 11 | 9 ms |
| Floor | 796 | 814 | 148 | 13 | 25 ms |

In Floor an edit takes 2 s until its solid and its mesh are ready; the page draws the outline before.

## 12. Phases

Phases 0 (parity of the ports), 1 (model), 2 (backend), 3 (shell and skin), 4 (interface), 5 (MGF and lights), 6 (radiosity), 7 (furniture), 8 (sound), 9 (MCP), 10 (BSP) and 11 (ports) are done. Each phase ends with its gate. The tests of the backend and of the tool go with their
phase.

| Phase | Work | Gate |
|---|---|---|
| 12. Levels of detail | Research, and a first implementation (below) | A report with measurements; the owner chooses what stays |

The auralization plan can use the environments and their `bsp.json` without waiting for phase 12.

**Phase 12.** The boxes of the furniture are a first answer. The question is how to have,
from one model, the levels that each use needs: many polygons for the image, few and
large ones for the sound.

- Candidates: progressive meshes, simplification by planes and volumes, and levels made
  by hand for each piece of the catalog. Their papers are not in `doc/references` yet.
- The acoustic criterion is the wavelength: a detail smaller than it does not reflect
  as a mirror. So a level belongs to a band of frequencies, and not only to a distance.
- A level has to be a closed solid, with planar faces, for the BSP.
- Measure for each level: polygons, cells and, when they exist, beams and differences in
  the paths.

**After this plan**, with the results of the auralization plan, the mode Analyze shows
them over the model with the colors of section 5.3 of the paper: input polygons in red,
sources in white, receivers in purple, boundaries of the cells in gray, beams in
green, image sources in cyan and paths in yellow, each one with its button; then the
beam tree and the impulse response in their own panels. The layers of the viewer of
section 9.3 are made so that these are more of them. Nothing of this is drawn before
there are real data: no invented beams.

### Risks

| Risk | Answer |
|---|---|
| Time of the booleans with many rooms | Parts, groups and one boolean for each edit. If 50 rooms do not reach it, the limit is written, and the preview covers the wait |
| Contacts that the booleans reject | Snapping avoids them; the rest are errors with names |
| Light that leaks at walls and corners, or too many elements in furniture | Closed solids, convex faces, lights apart from the ceiling; few sides in round pieces; presets |
| Surfaces without owner, or slivers, when a face is divided | Claims may be larger than the surface; snapping to the grid; the validator names the place |
| The page waits for the backend in each gesture | Outlines are local; only one check is on its way, and then the last one is asked. In an environment as Suite the answer takes 4 to 10 ms |
| The page and an agent at the same time | Revisions; nobody writes over a change that it did not read |
| A change in the options or the output of `rpk` | One class knows its command, and one test with the real program checks it |

## 13. Decisions of the owner

| Topic | Decision |
|---|---|
| Hold of the geometry track | Lifted for the BSP builder, its validator and its cells. Links, portals and beams remain held |
| Language of the builder | Java first |
| Model, commands and geometry | In the Java backend alone |
| TypeScript | The web interface and its WebGL views |
| MCP | In the Java backend, and it works without the page |
| Other ports | What is of `base` is in the four ports |
| Radiosity | Only when it is asked for |
| Furniture in the BSP | Boxes at first; levels of detail as the last phase |
| Publication | Local, with an interface that can grow |
| Building | Rooms first |
| Language of the interface | English |
| Models of the paper | The same connections, with our sizes |

## References

- [[FUNK1998]](../references/%5BFUNK1998%5D_ABeamTracingApproachToAcousticModelingForInteractiveVirtualEnvironments.pdf)
  Funkhouser, Carlbom, Elko, Pingali, Sondhi, West, "A Beam Tracing Approach to
  Acoustic Modeling for Interactive Virtual Environments": figure 12 (models), tables 1
  and 2 (counts), section 5.3 and figures 18 to 20 (visualization).
- [[BAUM1991]](../references/%5BBAUM1991%5D_MakingRadiosityUsableAutomaticPreprocessingAndMeshingTechniquesForTheGenerationOfAccurateRadiositySolutions.pdf)
  Baum, Mann, Smith, Winget, "Making Radiosity Usable": what the mesh of a model needs.
- [SIMS2000] Maxis, *The Sims*, manual, 2000. Text read in
  <https://archive.org/stream/The_Sims/The_Sims_djvu.txt>, in part: the details of the catalog
  come from a summary of its pages, not from a complete reading.
- [MANT1988] M. Mantyla, *An Introduction to Solid Modeling*: the booleans, in
  [polyhedralBoundedSolid.md](polyhedralBoundedSolid.md).
- MGF: `doc/references/mgfFileFormatSpecs`.

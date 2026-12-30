# Sketchpad: specification for the ports

Sketchpad for Vitral joins three systems of MIT and Lincoln Laboratory of 1963:
the constrained 2D drawing of Sutherland, the four views in space of Johnson and
the solids with hidden lines of Roberts. The C++ port is complete, with three
outputs (Tektronix 4014, simulated CRT over Vulkan 1.4, and none), scenes, demos and
an MCP server. Java, TypeScript and Turbo C++ have nothing of it yet.

This document says what a port must reproduce. The user documentation is in the
[README](../../cpp/testsuite/ApplicationCases/Sketchpad/README.md) of the
application. The C++ classes hold the details: here they are named and not repeated.

## What exists

`cpp/testsuite/ApplicationCases/Sketchpad/src` (class names lose the prefix
`Sketchpad` in this table):

| Package | Content |
|---|---|
| `environment/model` | `Model`, `Entity`, `Picture`, `Transform2D`, `Units`, `Result` |
| `environment/topology` | `TopologyEditor`: recursive delete, merge, instances, definition copies |
| `environment/constraints` | `ConstraintCatalog` (table of types), `ConstraintEvaluator` (residuals) |
| `environment/solver` | `Solver`, `SolverOptions`, `LeastSquares`, `SolveReport` |
| `environment/interaction` | `Document` (commands), `Pen`, `Session`, `Button`, `Registers`, `Mode` |
| `environment/display` | Display file, generator, picker, output contract, `CalligraphicExporter`, capture |
| `environment/threeD` | Four views, pen and commands in space |
| `environment/solids` | Builder, validator, converter, `RobertsOracle`, `AppelBackend`, their comparison |
| `environment/persistence`, `demo` | JSON drawings, scene library, demo player |
| `environment/automation` | `CommandInterpreter`: the table of commands of scripts and MCP tools |
| `environment/shell` | Keys, panel and prompts, common to the outputs |
| `common`, `headless`, `tek4014`, `vulkan14` | Options and one executable for each output |
| `test` | Tests of the kernel and of the 4014, without a device |

Parts of `cpp/base` made for it, which other programs can use and each port needs:
`media/font/VectorFont`, `render/tektronix4014`, `io/network/mcp`. The package
`media/crt` serves only the Vulkan output (and `CrtSimulator`).

Data: `etc/sketchpad/scenes` (17 scenes and the demo `historical`),
`etc/sketchpad/expected` (result of each one), `etc/sketchpad/cursors`.

### Rules of the design

- The kernel (`src/environment`) knows no window, terminal or GPU. It does not use
  the STL, only the `java::` layer.
- Entities and pictures are named by integer IDs, never by pointers. Pictures have
  their own numbers. IDs are given in order, are never used again, and 0 is none; so
  the ID is also the age. Order of tables and of adjacency is observable.
- A command is done completely or the drawing does not change. Pen, keys, panel,
  scripts and agents change it only through `SketchpadDocument`,
  `SketchpadCommands3` and `SketchpadSolidCommands`.
- What is not of 1963 is said so: the hidden lines of Appel and the solids of Vitral, the
  acceleration of the solver, undo and the constraints in space are of this program.
- `PolyhedralBoundedSolid` is not the model of the drawing: solids are faces over
  shared points, and are converted when the modeler or the renderer needs them.

### Modes

| Mode | Limits |
|---|---|
| `historical-1963` | No space, solids or undo. Texts up to 36 characters. `D` and `B` only measure. The solver does not accelerate. Numbers as five digits with sign |
| `synthesis-1963` | Adds space and solids. No undo, no boolean operations, no imported solids |
| `vitral` (default) | Everything. Numbers with decimals. Undo of up to 64 complete states |

A mode limits the commands and never changes the drawing. A command that the mode
lacks answers `NOT_IN_THIS_MODE`.

## Specification

The binding decisions fill what the theses leave open. A port follows them. A change
is written here with its reason, and increases `LEDGER_VERSION` of
`SketchpadPersistence`: every saved drawing says which version it follows (field
`ledger`, now 1).

### Units

- 1 unit of the page is 1 inch. The scope is -1..1 in both axes and shows 3.5 units
  to each side at the start, the 7 inches of the TX-2. Its address grid is 1024.
- `scope = (page - center) / halfSize`. The window moves and scales, does not turn;
  `halfSize` goes from 1e-3 to 1e4. Zoom is exponential, around the pen.
- "Show all" uses 0.55 of the largest extent.

### Entities

All kinds have the same structure: references (what it is made of, in the order of
its kind), dependents (who references it, in the order of attachment) and values.

| Kind | References | Values |
|---|---|---|
| Point, dummy | | x, y |
| Line | start, end | |
| Arc | center, start, end; signed sweep and radius | |
| Scalar | | value |
| Text, digits, instance ("4-things") | digits: scalar; instance: master picture | s cos a, s sin a, x, y |
| Constraint | its variables | |
| Point, line, face and solid in space | line: ends; face: its loop; solid: faces | point: x, y, z |
| Instance in space | master picture | translation (3), rotation vector (3), log of the scale |

- The angle of a 4-thing is clockwise, as in the thesis: a master point `(xm, ym)` of
  natural size `sm` goes to `x = (v1 xm + v2 ym) / sm + v3`,
  `y = (-v2 xm + v1 ym) / sm + v4`.
- The size of an instance is half the extent of its square. The natural size of a
  picture is defined with its first instance and stays.
- An instance is a view of its master and never a copy: no part can be changed in one
  instance. There is no reflection, in any mode.
- Creating an arc adds an automatic constraint `C` between its ends. While it exists
  it defines the radius; if it is deleted, the arc keeps its radius and sweep. A full
  circle is an arc of a turn or more.
- A point placed over a line gets an automatic `L`; over an arc, a `C`; over an
  intersection, one for each. It is not repeated if it exists.
- Coincident points are two points. Joining is merging.
- Visibility is visible, construction or hidden.

### Delete

Recursive over the dependents. Besides:

- An arc takes away the automatic `C` of its ends.
- An instance takes away its attacher points, unless something else uses them.
- Deleting a picture leaves its instances, empty, with their attacher points.

### Merge

- Only things of the same kind and picture. The older one survives with its numbers; a
  dummy never survives. The marks fixed, designated and attacher are joined.
- What they are made of is merged too: lines by their nearest ends, instances of the
  same master by the points of the same attacher, constraints of the same type and
  variation by their variables. Faces and solids are not merged.
- All the pairs are found before the first change: if one is impossible, nothing
  changes.
- Afterwards, what uses the same thing twice disappears (`isDegenerate`), and so do
  the constraints equal to an older one in type, variation, variables and reference
  marks.

### Instances, attachers and copies

- An attacher is any entity of a master, in the order of designation. Each instance
  gets, for each attacher point, a point in its picture and an automatic `T`. The
  point of the master is for reference only: the solver never deforms a master.
- The attacher points of an instance are not attachers of the picture that has them.
- Adding or removing an attacher updates every instance. Changing the master of an
  instance keeps the points in order: the first with the first attacher; the rest are
  added or removed.
- Dismember copies one level, and the points of the instance take the place of the
  attachers. `H` and `E` are kept in turns of 0 or 90 degrees (the variation
  changes in the second), and dropped otherwise; `6` and `F` are dropped if the size
  changes.
- A picture inside itself is shown once and not expanded again; the depth limit of
  the expansion is 64. The thesis cuts it by size; this way the drawing does not
  depend on the zoom.
- **Definition copy**: internal entities are copied, references to other masters are
  shared. The attachers are merged with their targets from the last to the first. If
  the first two targets are points, the copy starts turned and scaled over them, so
  that arrows do not come out upside down; otherwise it has a quarter of the half
  size of the scope. The distances kept by `W` and `Y` are measured again if they
  touch the drawing. If targets are missing, the last attacher moves with the pen.
  The copy is not a unit afterwards.

### Constraints

`SketchpadConstraintCatalog` is the table: name, historical code, letter, kind of each
variable, reference mask, degrees of freedom and variations. The order of the types
(`SketchpadConstraintType`) and of the variations is part of the format. The 17 of
appendix A of the thesis:

| Letter | Meaning | Variations, from 0 |
|---|---|---|
| `T` | A point has in an instance the place of a point in the master | |
| `L` | Three points on a line | |
| `C` | The first point at the same distance of the others | |
| `E` | A 4-thing turned a multiple of 90 degrees | horizontal, vertical |
| `H` | Two points with the same y or x | horizontal, vertical |
| `I` | A 4-thing parallel to the line of two points | |
| `M` | Distance 1-2 = r x distance 3-4 | r: 1/3, 1/2, 1, 2, 3 |
| `S` | Size of one = r x size of other | the same |
| `D`, `B` | A number is a distance, or a size | |
| `F` | An instance with its natural size | |
| `X` | The first point in the middle of the others | |
| `6` | Absolute size | 1/32, 1/16, 1/8, 1/4, 1/2, 1 |
| `P` | Two lines | parallel, perpendicular |
| `O` | A point leaves the gap of a number beside a 4-thing | |
| `W` | A distance stays as in the last snapshot | |
| `Y` | A number is the change of a distance since the snapshot | |

In space, of this program and not attributed to Johnson: `T`, `W`, `M` (only equal),
`L`, `N` (point on the plane of three), `P`, `H` (same x, y or z), `D`.

- The residual is a length, near the displacement that would satisfy it: the solver
  depends on that balance. Port the formulas of `SketchpadConstraintEvaluator` as they
  are, with their degenerate cases (residual 0 under 1e-12).
- `O` asks for half the width of a sign and five digits, at the size of the digits,
  along their direction. The transverse distance is free.
- A new constraint has dummies in place of its variables, 0.15 of the half size around
  the pen, and the pen takes one after other to its place. Until all are real, it has no
  variation (-1), no residual, and the solver ignores it. When it is complete, the
  variation nearest to the drawing is chosen (the first one in a tie), unless the
  user gave one.
- `W` and `Y` keep their length in the entity. The snapshot command measures again
  those of the current picture.
- `D` and `B`: in the historical mode the points are for reference only. In the others,
  a number that is not fixed follows the drawing, and only a fixed one moves it;
  otherwise each measure would fight with the drawing.

### Solver

It minimizes the sum of squares of the residuals with the least change from the current
drawing. That principle decides what moves. Fixed variables and those that the pen holds
are constants.

1. **Derivatives**: central differences, step `1e-6 max(1, |v|)`, as in the thesis.
2. **One variable** (`moveVariable`): least squares of minimum norm (rank tolerance
   1e-10), up to 60 steps. If the error does not get smaller, damping starts at 1e-6 and
   grows by 10, up to 12 trials; then it stays where it was.
3. **Order of freedom** (`findFreedomOrder`): a variable is free when it can satisfy
   alone the constraints that it has left, by degrees and by rank. It takes them, and
   its neighbors are looked at again. The first candidates are the variables with fewer
   numbers. They are computed from the last to the first. The order is kept until the
   structure, the picture or what is held changes.
4. **Complete order**: one pass.
5. **Partial order** (not in the historical mode): only the part without order is
   relaxed, and the free variables adapt to it. If that is not enough, everything is
   restored and relaxed together. Without this rule, guide lines pull from what was
   already right.
6. **Relaxation**: one variable after other with the newest values, in order of
   creation and backwards in alternate sweeps. After 40 sweeps, and not in the historical
   mode, all together: up to 40 steps of damped Gauss-Newton, each one by conjugate
   gradients. The bridges need thousands of sweeps without it.

It ends with a residual of 1e-9, a change of 1e-10, 1000 sweeps, or 10 consecutive sweeps
with a growing error, and always leaves the best state found. The report has method,
state (satisfied, least squares, divergent, unfinished), iterations, greatest residual
and the five worst constraints. The interactive budget is 50 ms for each position of the
pen; what is left continues in `SketchpadSession::idle`. Scripts have no budget, so that
they do not depend on the speed of the machine.

After selecting a picture its masters are solved first, and the attacher points of its
instances follow.

### Pen

- There is no state "drawing": `draw` makes a line and leaves its end moving. `stop`
  ends a movement and merges with what is under the pen; `draw` again continues the
  chain. After a circle center, the next `draw` makes an arc whose end turns around it.
- Tolerance: 1/8 inch at the first zoom, `0.125 / 3.5` of the scope, at any zoom.
- Priority: points and dummies; lines; arcs; constraints and numbers; texts and
  digits; instances. Then distance, then the older. Over a line, the pen is pulled to an
  intersection within the tolerance.
- Inside an instance the pen finds the instance; its attacher points are found alone.
- The pen does not find what moves, nor the lines that a constraint already joins to
  it.
- Flick: more than 25 sides of the scope in a second leaves the thing without merging.
  It is off by default, and `hold` ignores one.
- `horv` applies `H` to a line, with the nearest direction.
- Two levels of input: tracking, and point and click. Every command must be possible
  with the second, and the same script gives the same drawing on any output.
- Knobs: center x and y, scale, and size or turn of what moves.
- `Escape` ends the program, the second time if there are changes to save. Cancel is
  backspace, and leaves the drawing as before the movement.
- An empty drawing shows the word INK in the middle of the scope (of the top view, with
  four views). It is only of the outputs: not of the model, the plots or the pen.

### Display file

- Strokes in the scope with the entity, the path of instances, the class (normal,
  construction, glyph, text, tracking, hidden, frame), intensity and view. What moves is
  at the end and has no tags to pick. The kernel picks with these tags; an output knows
  no entities.
- Constraints: a circle of 0.028 of the scope with its letter at the mean of its
  variables, and an arm to each; the size does not depend on the zoom. Construction lines
  have intensity 0.45, glyphs 0.7.
- Dashes of 0.022 with a period of 0.036, unless the device makes them. Arcs are
  segments with an error under 0.0004.
- An instance is not expanded beyond 1.5 times its size from the edge. The limit is
  200000 strokes, and the file says when it was reached.
- Letters are strokes of `VectorFont` on every output.
- Exports: SVG with one group for each class, PNG, and a `Calligraphic2DBuffer` for
  each class and intensity (`SketchpadCalligraphicExporter`).

### Outputs

An output implements `SketchpadDisplayOutput`: it gets the complete file and the
difference with the previous one, and declares its `SketchpadOutputCapabilities`
(retention, pointer, movement, dashes, levels, grid). What it lacks degrades the
presentation, never the commands.

- **Storage tube** (the 4014, and that of Vulkan): strokes are added. A change that
  removes strokes erases the page once, when the movement ends.
- **4014**: 12-bit addresses (4096 x 3120), or 10-bit ones by option. The scope is the
  square of 3120 in the middle; the menu and the status go in the margins. The crosshair
  is read only with a key or a button. In xterm, any drawing ends the graphic input mode, so it
  is asked for again; a mouse button sends its code plus 128, without terminator. The
  terminal is restored at the end and on signals.
- **Vulkan**: the phosphor by default is `p7-gray`, that of P7 with a gray and three
  times shorter afterglow. Interlace and twinkle work on complete strokes. What moves takes
  beam time from the rest. The refresh rate is computed from the schedule.

### Space

- Top `(x, y)`, front `(x, z)`, side `(y, z)` and perspective, all over the same model
  and selection. Each view has its window. A change of view is not undone.
- An orthographic view changes only its two coordinates. The other one comes from its
  work plane; the three planes pass through the last vertex used.
- A line that ends over a vertex takes it at any depth. A vertex moved over another is
  merged only if the depth is the same too. A point over a line stays joined only if
  the line really passes there.
- In perspective things move parallel to the view, or along the ray with `=`. In both
  cases the pen can go to other view in the middle of a movement.
- Of several things at one place (a quarter of the tolerance), the visible and then the
  nearest one is taken; the others are candidates to choose. Hidden lines can be picked.
- The solver may move any point that is not fixed.

### Solids and hidden lines

- Shapes: box, prism, pyramid, wedge, chair and house. Faces can also be made with
  points, and solids with faces. `SketchpadSolidProblem` lists the reasons to reject
  one; faces that look inwards are turned if the caller accepts it. Tolerance: 1e-6 of the
  size.
- Only the edges of solids are hidden, and only by solids. Loose lines are always seen.
  Solids that cross get no new edges there: that is for a boolean operation.
- **Appel** (`HiddenLineRenderer`) draws; **Roberts** (`SketchpadRobertsOracle`, only
  convex modules) is its reference in the tests. On convex scenes they must agree, but for
  faces seen exactly on edge, which `SketchpadVisibilityComparison` explains. An
  unexplained difference is a defect.
- An edge without a face that looks to the eye is hidden. Interval parts shorter than
  1e-9 of the edge are nothing, and those separated by less are joined.
- `HiddenLineRenderer` sends its rays to the position of the camera also in a parallel
  projection. `SketchpadAppelFrame` avoids it by changing a parallel view into the
  perspective that gives the same picture. The renderer does not divide an edge that
  passes through another solid either: the backend divides it before.
- Appel takes longer than a frame (13 ms with 16 threads for 744 edges, on two Xeon Gold
  6154), so it runs in another thread and the previous lines are shown meanwhile. The
  headless variant waits.

### Persistence, scenes and demos

- `{format: "vitral-sketchpad", version: 1, ledger: 1, mode, model, view}`. IDs, order
  and numbers are the same after saving and loading. A wrong or newer file changes nothing.
- A scene is `{title, description, drawing, start, script}`: `drawing` is the finished
  one and `start`, optional, where the script begins. A demo is `{title, description,
  scenes}`.
- Names have letters, digits, `-` and `_`, up to 64: they cannot leave the folder. Those
  that come with the program are read only. Replacing or discarding changes needs an
  explicit argument.
- A demo has its own session, and the drawing of the user is not touched. Its clock is
  given by the caller and is cut in pieces of 40 ms, so the drawings are the same at any
  speed. A scene lasts 5 s and a step 500 ms by default.
- An action of the user pauses it; `Backspace` ends it. Commands that change the drawing are
  errors while it plays.

### MCP server

- The tools are the table of `SketchpadCommandInterpreter`, the same as the command
  files of the headless variant. A new command goes there.
- Off by default; `--mcp`, port 8963. Only 127.0.0.1; another `Origin` gets 403; no
  password. The headless variant also serves by standard input and output.
- Protocol revisions with handshake from 2024-11-05 to 2025-11-25, and 2026-07-28
  without it.
- Calls wait in a queue for the main loop. While the user moves something, a tool that
  changes the drawing answers with an error. A client that disconnects does not cancel the
  call in progress.

## Limits

- Dismember and definition copy are only for flat pictures.
- No program uses `SketchpadCalligraphicExporter::exportAll`: the 2D outputs of the library
  (Xlib, framebuffer, PDF) are not connected.

## Future work

### 1. Port to Java, then TypeScript and Turbo C++

Each port gets the kernel, its tests, the 4014 encoder and one output, in this order. Every step
ends with its tests, translated from `src/test`:

1. `VectorFont`, model, topology and constraints (`SketchpadTopologyTest`).
2. Solver (`SketchpadSolverTest`).
3. Display file, document, pen, session (`SketchpadSessionTest`).
4. Persistence, commands, scenes and demos (`SketchpadAutomationTest`).
5. Space and solids (`SketchpadJohnsonTest`, `SketchpadSpace*Test`, `SketchpadSolidTest`,
   `SketchpadVisibilityTest`, `SketchpadHiddenLinesTest`).
6. The historical scenes (`SketchpadHistoricalTest`), the shell and the output.
7. `tektronix4014` and `io/network/mcp`, with their tests in `cpp/base`.

| Port | Folder | First output | To take into account |
|---|---|---|---|
| Java | `java/testsuite/ApplicationCases/Sketchpad` | AWT, over `AwtCalligraphic2DBufferRenderer` | JSON with Jackson, which `java/base` already uses |
| TypeScript | `typescript/testsuite/VitralWebTestsuiteContainer/src/ApplicationCases/Sketchpad` | Canvas, over `HtmlCalligraphic2DBufferRenderer` | A page cannot accept connections: the MCP server runs in Node and is connected with the page |
| Turbo C++ | `turboc/testsuite/ApplicationCases/Sketchpad` | DOS BGI, with `BgiPointer`; the renderer of buffers has to be written | C++98 without exceptions; `Sketchpad` has 9 letters and needs its row in `turboc/scripts/mappings_83.csv`; no `ParallelHiddenLineRenderer`; the MCP server only in the Unix builds, and in DOS scenes and demos by keyboard |

The Vulkan output stays in C++.

Done, for each port, when:

- The 17 scenes give the files of `etc/sketchpad/expected`, with the tolerance of
  `SketchpadHistoricalTest` (1e-5) and the same IDs.
- Playing a scene twice gives identical drawings, and a pen script and the equivalent tools
  give the same model.
- A drawing saved by one port is loaded by the others.
- The output passes the checks below.

### 2. More outputs

Xlib and framebuffer (their renderers are inside the C++ Scene Editor), PDF with Cairo
(inside a tool), JOGL in Java. The user decides which and when. If one needs a change in
the kernel, the contract is wrong: correct the contract. An output is accepted when:

1. Its segments for the flange and the hexagons are those of the display file, within one
   unit of its grid.
2. The point-and-click script of the flange gives the same model (outputs with a pointer).
3. The user has reviewed a capture.

The user's review of the 4014 and of the Vulkan output is pending.

To be decided by the user: moving the MCP service of the Scene Editor, JSON-RPC over plain
TCP, to `io/network/mcp`.

## Sources

When they disagree, in this order:

1. I. E. Sutherland, *Sketchpad: A Man-Machine Graphical Communication System*, MIT PhD
   thesis, 1963; electronic edition
   [UCAM-CL-TR-574](https://www.cl.cam.ac.uk/techreports/UCAM-CL-TR-574.html). Structure:
   chapters III and VI; pen, IV; display, V; copies, VII; solver, VIII and appendix F;
   constraints, appendix A; buttons, B.
2. T. E. Johnson, "Sketchpad III", AFIPS SJCC 1963, pp. 347-353, and his thesis.
3. L. G. Roberts, *Machine Perception of Three-Dimensional Solids*, TR 315, 1963.
4. Alex Warth's reconstruction ([sutherland](https://github.com/alexwarth/sutherland)). No code
   of the reconstructions is used.

Also: A. Appel [APPE1967] in [../references](../references); Tektronix, *4014 and 4014-1
Computer Display Terminal User's Manual*; xterm,
[control sequences](https://invisible-island.net/xterm/ctlseqs/ctlseqs.html);
[Model Context Protocol](https://modelcontextprotocol.io/).

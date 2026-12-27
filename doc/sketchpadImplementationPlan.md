# Sketchpad for Vitral: Complete System Specification and Implementation Plan

Status: implementation-ready specification, prepared 2026-12-25.
Primary implementation language: C++ first, following Vitral style and
port-parity conventions. The application lives in
`testsuite/ApplicationCases/Sketchpad` of each port: first in C++, then
migrated to all the other ports (Java, TypeScript and Turbo C++), which
start only after the C++ behavior is frozen by tests.

## 0. Executive decision

Build a historically informed Sketchpad environment inside Vitral as a
synthesis of three contemporary MIT/Lincoln Laboratory systems:

1. **Ivan E. Sutherland, Sketchpad (1963)** for the 2D drawing model:
   explicit topology, points, line segments, circular arcs, constraints,
   masters, live instances, attachers, definition copying, recursive
   merging, a tagged display file, light-pen interaction, push buttons,
   knobs and a continuously windowed virtual page.
2. **Timothy E. Johnson, Sketchpad III (1963)** for the 3D wireframe model
   and synchronized top, front, side and perspective views.
3. **Lawrence G. Roberts (1963)** for simple polyhedral solids,
   homogeneous/perspective transformations and hidden-line semantics for
   assemblies of convex modules.

This is not a claim that one historical program contained all three layers.
Every feature must carry a provenance tag in documentation and, where
practical, in test names:

- `SUTHERLAND_1963`
- `JOHNSON_1963`
- `ROBERTS_1963`
- `VITRAL_CHEAT`
- `MODERN_RECONSTRUCTION`

### 0.1 Authorized modern substitutions (“cheats”)

The following substitutions are explicitly authorized:

- Use Vitral `PolyhedralBoundedSolid` as the B-rep for closed polyhedral
  solids instead of reconstructing a 1963 solid data structure.
- Use Vitral `HiddenLineRenderer`, based on Appel quantitative
  invisibility (1967), as the production hidden-line backend instead of
  Roberts’ original visibility procedure.
- Use modern floating-point arithmetic, stable IDs, arenas and adjacency
  indexes instead of TX-2 fixed-point words and intrusive ring records,
  provided the observable semantics are preserved.
- Use mouse, stylus, touch and keyboard as light-pen/button/knob
  substitutes, while retaining an on-screen historical control panel.

The cheats do not erase the historical contract:

- Implement a small Roberts reference oracle for convex modules in tests or
  in a clearly separated reference module.
- On scenes inside Roberts’ domain, Appel output must match the Roberts
  visible intervals within the documented epsilon policy.
- `PolyhedralBoundedSolid` must not become the Sketchpad drawing model.
  Sketchpad topology, instances and constraints remain first-class; solids
  are a bridge target for closed polyhedral assemblies.
- Mark Appel/PBS behavior as `VITRAL_CHEAT` wherever it exceeds 1963
  capability, especially concave solids, boolean-built solids and
  silhouette/contour classification.

### 0.2 Fidelity modes

The application shall expose three modes. The model format is shared;
modes control available commands, solver diagnostics and display behavior.

| Mode | Meaning |
|---|---|
| `historical-1963` | Sutherland 2D only; one window; no undo; no reflection; no 3D; solver behavior follows the thesis as closely as known. |
| `synthesis-1963` | Sutherland 2D + Johnson 3D wireframe/views + Roberts-domain hidden lines. No Appel-only or PBS-only capability is presented as historical. |
| `vitral` | Full synthesis plus PBS solids, Appel visibility, modern diagnostics, optional undo, persistence tools and performance instrumentation. Default for development. |

Mode switching must not destroy model data. Commands unavailable in a mode
are disabled or hidden, not silently reinterpreted.

### 0.3 Display targets

Sketchpad is written against one display contract (section 9.4), never
against a window system. It must be compatible with:

1. **Tektronix 4014 (1974) through xterm on X11.** Vector output as 4014
   escape sequences, shown in the Tek window that xterm already emulates.
2. **Stand-alone Vulkan.** Its own window, with the CRT emulator included
   in Vitral (`CrtSimulator`). It needs no terminal.
3. **Any output that can draw a `Calligraphic2DBuffer`:** Xlib, AWT, web
   canvas, DOS BGI and others that appear later.

Targets 1 and 2 are built and tested in the first C++ release. The outputs
of target 3 are supported by design and are not all tested from the
start: the user adds them one at a time, and each one is listed as
untested until it passes the checks of section 15.1. The display target is
independent of the fidelity mode; the 4014 and later devices are
`MODERN_RECONSTRUCTION`, because Sketchpad ran on the TX-2 display.

## 1. Goals and non-goals

### 1.1 Goals

- Recreate the observable Sketchpad drawing language: sketch roughly,
  impose relations, solve, reuse masters, attach instances, copy
  definitions and edit structure rather than pixels.
- Preserve entity identity and topology through movement, instancing,
  merging, copying, view changes and master edits.
- Provide the complete Appendix A constraint vocabulary from Sutherland’s
  thesis, including composite definitions built from atomic constraints.
- Reproduce the display-file architecture: model -> tagged strokes/spots ->
  beam scheduling -> phosphor/CRT simulation -> picking by entity tag.
- Add Johnson’s synchronized 3D views without forking the model.
- Add Roberts-domain solid visibility, implemented in production through
  Appel and PBS.
- Make every historical demo in the acceptance suite executable as a
  deterministic test or scripted interaction.
- Keep the reusable kernel independent from Vulkan, GLFW, X11, terminals
  and the CRT presentation layer so it can be ported.
- Let AI agents use the application through an MCP server: operate it,
  store and load scenes, and present them in a demo mode (sections 13.1
  and 13.2).
- Run the same model, commands and display file on the display targets of
  section 0.3, and let a new output be connected without changing the
  kernel.

### 1.2 Non-goals

- Do not emulate the TX-2 instruction set or run original Sketchpad code.
- Do not claim bit-exact fixed-point behavior.
- Do not build a general modern CAD kernel, NURBS modeler or constraint
  sketcher beyond the specified Sketchpad/Johnson/Roberts scope.
- Do not infer a closed solid from an arbitrary wireframe automatically.
  A wireframe becomes a solid only through an explicit face/solid
  construction operation.
- Do not write a terminal emulator, nor modify xterm. The xterm with a
  Vulkan CRT described in the `CrtSimulator` README is a separate project;
  if it is built, Sketchpad uses it through the same 4014 byte stream.
- Do not require all the outputs of section 0.3 to be equal in features.
  Each one declares what it can do.
- Do not copy code from modern Sketchpad reconstructions unless its
  licence and provenance are recorded and approved. They are behavioral
  references, not source material by default.

## 2. Source hierarchy

When sources disagree, use this order:

1. Sutherland thesis for Sketchpad 2D semantics.
2. Johnson thesis/AFIPS paper for Sketchpad III.
3. Roberts thesis/TR 315 for solid/hidden-line domain semantics.
4. Historical film for interaction sequence and display appearance.
5. Sutherland/Johnson/Roberts retrospective talks for clarification.
6. Modern reconstructions, especially Alex Warth’s guided tour, for
   behavioral explanation and acceptance scripts.
7. Secondary summaries only as finding aids.

Known source limitations must be recorded in a decisions ledger rather
than hidden in code. In particular, the thesis does not fully specify
solver tolerances, constraint-variation selection, the exact snapshot
semantics of constraints W/Y, or the geometry of constraint O. Section 17
fixes reconstruction defaults for those gaps.

## 3. Proposed Vitral layout

Exact package names may be adjusted to match the repository at
implementation time, but responsibilities must remain separated.

```text
cpp/testsuite/ApplicationCases/Sketchpad/src/environment/
  model/          pictures, points, lines, arcs, instances, text, scalars
  topology/       adjacency, merge, delete, definition copying
  constraints/    atomic constraint descriptors and residuals
  solver/         freedom ordering, one-pass solve, relaxation, diagnostics
  interaction/    commands, picking, drag state, button/knob semantics
  display/        display-file generation, tagged strokes/spots, glyphs,
                  output contract, Calligraphic2DBuffer export
  threeD/         Johnson wireframe model, views, 3D instances/attachers
  solids/         Roberts oracle and PBS/Appel bridge contracts
  persistence/    versioned model serialization, scene library
  demo/           scene scripts, demo list and player
  automation/     MCP tools over the commands; no sockets

cpp/testsuite/ApplicationCases/Sketchpad/src/test/
  unit and acceptance tests, golden model/display snapshots

cpp/base/src/main/vsdk/toolkit/render/tektronix4014/
  4014 encoder and graphic input (GIN) decoder: bytes only, no terminal

cpp/testsuite/ApplicationCases/Sketchpad/
  README.md, CMakeLists.txt, run.sh
  src/application/          options, session, main loop, MCP start
  src/application/<variant> shell of each output
  src/gui/                  historical panel, status, four-view layout
```

`Sketchpad` is one application with build variants, as
`SceneEditorApplication` is, and each variant links only what it needs:

| Variant | Content |
|---|---|
| `tek4014` | terminal shell that runs inside xterm; no X11 or Vulkan dependency |
| `vulkan14` | stand-alone shell with the Vitral CRT emulator; skipped where there is no Vulkan 1.4 SDK |
| `headless` | no output; tests, MCP over stdio |
| others | one per output that the user adds (section 9.7) |

The same folder in the other ports:

| Port | Folder | First output |
|---|---|---|
| Java | `java/testsuite/ApplicationCases/Sketchpad` | AWT |
| TypeScript | `typescript/testsuite/VitralWebTestsuiteContainer/src/ApplicationCases/Sketchpad` | web canvas |
| Turbo C++ | `turboc/testsuite/ApplicationCases/Sketchpad` | DOS BGI |

`Sketchpad` has 9 letters: DOS needs its row in
`turboc/scripts/mappings_83.csv`.

The transport of the MCP server is outside `src/environment/`, in a package of
the library that the Scene Editor can use too (section 13.1).

The shells share the commands and the session of the kernel; a shell only
adds its output, its input and its main loop.

Rules:

- One public class or enum per file, file name equal to type name, following
  Vitral convention.
- Encapsulated state with inline accessors in C++ where accessors are
  needed; no public mutable graph links.
- Use Vitral `java::` containers and infrastructure instead of introducing
  STL containers in the kernel.
- No Vulkan, GLFW, terminal or window-system types in the kernel packages,
  `display/` and `interaction/` included.
- The drawing of a `Calligraphic2DBuffer` with a technology lives in the
  module of that technology, so that other programs can use it too.
- IDs are stable value types, not owning raw pointers. Cyclic topology is
  represented by arena tables plus typed IDs and maintained adjacency
  indexes.
- Every public operation that can fail returns a typed result or throws a
  documented Vitral exception consistently with neighboring code; it must
  not partially mutate the model on failure.

## 4. Core 2D model

### 4.1 Pictures and entities

A `SketchpadPicture` is a named drawing and may simultaneously be:

- the current object picture;
- a master referenced by instances;
- a definition copied by definition copying;
- a container of instances of other pictures.

Entity kinds:

| Entity | Stored state | Numeric variable |
|---|---|---|
| `SketchpadPoint` | identity, picture owner, adjacency | `(x, y)` |
| `SketchpadLine` | start point ID, end point ID | none; derived from endpoints |
| `SketchpadArc` | center, start and end point IDs, signed sweep, cached radius | none directly; endpoints/center are variables |
| `SketchpadInstance` | master picture ID, attacher bindings | `(s*cos(theta), s*sin(theta), cx, cy)` |
| `SketchpadText` | string, maximum historical length 36 in historical mode | `(s*cos(theta), s*sin(theta), cx, cy)` |
| `SketchpadDigits` | scalar ID | `(s*cos(theta), s*sin(theta), cx, cy)` |
| `SketchpadScalar` | value, display digits adjacency | `(value)` |
| `SketchpadDummyPoint` | provisional point used while creating constraints | `(x, y)` |
| `SketchpadConstraint` | type, variation, ordered variable references, reference-only flags | none; residual function |

Every entity has:

- stable ID;
- owner picture ID;
- creation sequence number, needed for deterministic merge survival and
  reproducible tests;
- visibility state: visible, construction/transparent, hidden abstraction;
- attacher designation and attacher order when applicable;
- fixed/designated/moving state where applicable;
- provenance of automatically created constraints.

### 4.2 Topology and adjacency

The model must answer, without global search in normal operation:

- lines/arcs incident to a point;
- constraints referencing a variable;
- instances of a master;
- attachers of a picture and instance-point bindings of an instance;
- digits displaying a scalar;
- entities owned by a picture;
- dependents that must be deleted or merged recursively.

Adjacency order is observable and must be deterministic. Insertions,
deletions and merges preserve the documented order unless an operation
explicitly redesignates an attacher, which moves it to the end.

### 4.3 Points, lines and arcs

- A point is an identity, not merely a coordinate. Coincident distinct
  points are not connected.
- A line is a segment between two point identities. It stores no length or
  angle.
- An arc is defined by center, start and end points plus signed sweep.
  A full circle is an arc whose absolute sweep is at least 360 degrees.
- Creating an arc automatically creates the equidistance constraint C for
  its endpoints relative to the center, tagged as automatic.
- Deleting that C constraint does not delete the arc. In that state the
  stored sweep and cached radius define display geometry; this is a
  documented reconstruction default for an ambiguity in the thesis.
- Creating or dropping a point on a line creates point-on-line constraint L
  if not already present.
- Creating or dropping a point on a circle/arc creates constraint C if not
  already present.
- Dropping a point on an intersection creates one L constraint for each
  intersecting line. Intersections are not special entities.
- Snapping to an existing point reuses that point identity instead of
  creating a coincident point.

### 4.4 Recursive delete and merge

Delete is recursive over dependents:

- deleting a point deletes incident lines/arcs and constraints using it;
- deleting a variable deletes its constraints;
- deleting a scalar deletes its digits and constraints on those digits;
- deleting a master does not silently delete instances; instances become
  empty/frame-only until changed or deleted, matching the thesis display
  behavior;
- deleting an instance deletes its host attacher points only when those
  points have no other dependents; otherwise it deletes the instance-point
  constraints and leaves the host points.

Merge is permanent in historical mode:

- merging two entities of the same kind produces one survivor;
- dependents of both are transferred to the survivor;
- merging dependent entities recursively merges corresponding
  dependencies, e.g. line endpoints with line endpoints;
- constraints on merged variables are transferred, deduplicated only when
  type, variation, ordered references and reference-only flags are
  identical;
- the numeric value of the older entity survives;
- fixed/designated/attacher flags are OR-ed, with attacher order taken
  from the survivor first and then non-duplicate transferred attachers;
- merge must be transactional: if recursive merge detects incompatible
  kinds, the model is unchanged and a diagnostic is returned.

Closing a polygon is point merge. Connecting symbols is attacher-point
merge. Applying a composite relation is definition copy plus recursive
merge.

## 5. Masters, instances and attachers

### 5.1 Instance transform

An instance is a live projection of a master picture, never a geometry
copy. Its variable vector is:

```text
v = (i1, i2, i3, i4)
i1 = s * cos(theta)
i2 = s * sin(theta)
(i3, i4) = instance center in host picture coordinates
```

For master point `(xm, ym)` and master size `sm`:

```text
xd = ( i1*xm + i2*ym) / sm + i3
yd = (-i2*xm + i1*ym) / sm + i4
```

This is a similarity transform: uniform scale, rotation and translation.
Historical mode has no non-uniform scale and no reflection. Left/right
variants require separate masters. A reflection command may exist only in
`vitral` mode and must be tagged `MODERN_RECONSTRUCTION`.

Editing a master immediately changes every instance, transitively through
nested instances. There is no per-instance override of internal geometry.
Per-instance variation is exactly:

- transform;
- external constraints on the instance variable;
- host attacher points and their connections;
- visibility of the instance as a whole.

Display expansion composes transforms recursively. If a picture is already
on the expansion stack, do not expand it again; this permits one level of
self-reference and prevents infinite recursion. Also enforce a modern
safety expansion budget in `vitral` mode and report truncation.

`Dismember` replaces one instance by an editable deep copy of one master
level, preserving transform and attacher connections. `ChangeInstance`
changes the referenced master while preserving instance transform and, when
attacher count/order permits, existing host bindings.

### 5.2 Attachers and instance-points

- Any point in a master may be designated as an attacher. Order matters.
- Creating an instance creates one real host point and one type T
  instance-point constraint per master attacher.
- Host attacher points are ordinary host points: lines may connect to them
  and they may merge with attachers of other instances.
- Host attacher points are not automatically attachers of the host picture.
  The user may redesignate a subset for the next level up.
- Type T semantics:

```text
hostPoint = instanceTransform(masterAttacherPoint)
```

- The master point is reference-only for T. The solver must not deform the
  master interior to satisfy a host connection; it moves the instance
  and/or host point.
- Dragging an instance carries its host attacher points and connected
  geometry.
- Picking inside an instance returns the instance, except attacher points,
  which are individually pickable.

### 5.3 Definition copying

A definition is any picture whose designated attachers may be points,
lines, arcs, text, digits, scalars, instances or constraints. Copying a
definition:

1. Deep-clones internal entities and internal references.
2. Keeps references to external masters shared.
3. Scales numeric values so an unmerged copy occupies about 1/16 of the
   visible area, following the thesis behavior.
4. Merges attachers with designated/pointed host entities in reverse
   designation order; the last attacher remains moving with the pen and may
   merge on termination.
5. Dissolves the copy as a unit: copied parts remain individually editable.

Canonical definitions to ship as fixtures:

- equal-length pair of lines;
- horizontal line;
- parallel-and-equal lines;
- dimension line with arrowheads, gap and live number;
- bridge beam: fixed-distance constraint plus signed-change scalar/digits;
- arrow with fixed head instance and flexible tail.

Instance and definition copy are opposite ends of one spectrum: fixed
internal structure versus fully editable copied structure. Definitions may
contain instances to obtain intermediate behavior.

## 6. Atomic constraints

### 6.1 Constraint contract

Each constraint type is registered through a descriptor containing:

- historical code and display letter;
- ordered variable roles and allowed variable kinds;
- reference-only roles;
- degrees of freedom removed;
- residual count and residual function;
- variation values and default variation selection;
- display glyph anchor calculation;
- whether it may be created automatically.

Residuals must be balanced: zero when satisfied, approximately proportional
to the displacement needed to satisfy them, with partial derivatives near
1 and below 2 in normal configurations. This balance is part of the
observable solver behavior, not an implementation detail.

Terminology:

- `p-thing`: point/dummy, or the position of a four-component thing when
  the constraint definition permits it.
- `4-thing`: instance, text or digits.

### 6.2 Complete Appendix A vocabulary

| Code | Glyph | Variables | Semantics | DOF |
|---:|---|---|---|---:|
| 43 | T | host point, instance, reference master point | Host point bears the same relation to the instance as the reference point bears to its master | 2 |
| 33 | L | p, p, p | Three points collinear on the infinite line, order-independent | 1 |
| 22 | C | center p, p, p | Distances from first point to second and third are equal | 1 |
| 24 | E | 4-thing | Orientation is a multiple of 90 degrees, selected by variation | 1 |
| 27 | H | p, p | Same x or same y according to variation | 1 |
| 30 | I | 4-thing, p, p | 4-thing orientation parallel to line through the two p-things | 1 |
| 34 | M | p, p, p, p | `dist(p1,p2) = r * dist(p3,p4)`, r in {1/3, 1/2, 1, 2, 3} | 1 |
| 42 | S | 4-thing, 4-thing | `size(a) = r * size(b)`, r in {1/3, 1/2, 1, 2, 3} | 1 |
| 23 | D | scalar, p, p | Scalar equals distance in historical inch units | 1 |
| 21 | B | scalar, 4-thing | Scalar equals 4-thing size in historical inch units | 1 |
| 25 | F | instance | Instance is at natural master size | 1 |
| 47 | X | p, p, p | First point is midpoint of the other two | 2 |
| 06 | 6 | 4-thing | Absolute size in {1/32, 1/16, 1/8, 1/4, 1/2, 1} inch | 1 |
| 37 | P | p, p, p, p | Line p1-p2 parallel or perpendicular to line p3-p4 | 1 |
| 36 | O | p, 4-thing | Point leaves a gap beside the 4-thing for a five-digit number | 1 |
| 46 | W | p, p | Distance remains at its snapshot reference length | 1 |
| 50 | Y | scalar, reference p, reference p | Scalar equals signed distance change since snapshot | 1 |

Implementation notes:

- `Horv` creates H for a pointed line, choosing horizontal or vertical by
  the 45-degree rule.
- W stores its reference length explicitly in the modern model. Y stores
  its reference distance explicitly. A global “snapshot” command updates
  all W/Y references in the current picture, reproducing the historical
  toggle action without hidden global state in saved files.
- D and B are bidirectional in `vitral` mode unless the scalar is fixed;
  in historical mode the scalar is treated as output by default. This
  resolves a thesis ambiguity and must be recorded in the ledger.
- O residual is the signed clearance error along the dimension-line axis:
  required gap equals the current five-digit display width at the digits
  size; transverse offset is not constrained by O.
- Variation defaults to the nearest valid variation for current geometry
  unless the user explicitly selects one in the panel.
- One-way/reference-only constraints are allowed, but the solver must
  detect divergent one-way cycles and stop with a diagnostic in `vitral`
  mode; historical mode stops at the iteration budget and leaves the best
  state found.

### 6.3 Constraint display

Constraints are visible, pickable model objects when abstraction display is
enabled:

- fixed-size circle on screen, independent of page zoom;
- historical letter centered at the mean of variable positions;
- arms from glyph center to each referenced variable, maximum four;
- automatic constraints may be shown with a distinct modern tint only in
  `vitral` mode; historical mode uses the same stroke style;
- deleting a glyph deletes the constraint, not its variables.

Scalars display as `#` when abstractions are shown. Digits display five
decimal digits with sign and suppressed leading zeroes in historical mode.

## 7. Solver specification

### 7.1 Variables and objective

Solver variables are numeric blocks only:

- point/dummy: 2 components;
- scalar: 1 component;
- instance/text/digits: 4 components;
- 3D extensions in section 11: point 3 components, instance similarity
  7 components in a documented parameterization.

The objective is `sum(residual_i^2)`. Among equally good solutions, choose
minimum change from the current drawing in the packed variable metric.
This minimum-change principle is essential: it determines what moves in
underdetermined drawings.

Fixed variables do not move. The variable currently dragged by the pen is
treated as fixed at the pen target during a solve, then released according
to command state. Moving an entity with the pen unfixes it, following the
thesis.

### 7.2 Linearization and SOLVE

For a selected variable or variable set:

1. Evaluate residuals.
2. Build Jacobian rows by analytic derivative where available, otherwise
   central finite differences with scale-aware epsilon.
3. Solve the linearized least-squares problem through normal equations or
   an equivalently stable factorization.
4. If the solution is not unique, choose the minimum-norm change.
5. Apply a damped step if the full step increases total residual.

The historical implementation used finite-difference linearization and a
least-squares macro attributed to Roberts. Analytic Jacobians are allowed
only if acceptance tests show the same minimum-change behavior within
tolerance.

### 7.3 One-pass freedom ordering

Preferred fast method:

1. Consider variables as places and constraints as passages.
2. A variable is free when its remaining constraints, counted by DOF and
   checked by linearization rank, can all be satisfied by reevaluating
   that variable.
3. Mark it free, remove its constraints from consideration, and propagate
   freedom to neighbors.
4. Reevaluate free variables in reverse discovery order, each using only
   the constraints it had when declared free.
5. Cache the freedom order and per-variable constraint sets until the
   constraint graph changes.

This must solve ordinary constructions and linkages exactly in one pass
when an ordering exists.

### 7.4 Relaxation fallback

If no complete freedom ordering exists, use Gauss-Seidel relaxation over
variables:

- visit variables in deterministic creation order, then reverse order on
  alternate sweeps;
- reevaluate one variable at a time with SOLVE using constraints touching
  it;
- always use newest values;
- stop when max absolute residual and max variable change are below
  tolerance, or when the iteration/time budget is exhausted;
- return residual, iteration count, method used and worst constraints.

Default tolerances, in page units unless a constraint defines inches:

```text
residual tolerance:      1e-9
variable change:         1e-10
maximum sweeps:          1000
interactive time budget: 50 ms per solve request, resumable
```

Historical mode may expose a slow-solver simulation, but correctness tests
run without artificial delay.

### 7.5 Impossible, redundant and divergent systems

- Impossible systems settle at a least-squares minimum and remain editable.
- Redundant consistent constraints are accepted.
- Redundant inconsistent constraints report residual by constraint in
  `vitral` mode.
- One-way cycles that amplify error are detected by residual growth over
  consecutive sweeps; stop and restore the lowest-residual state.
- No solve may produce NaN/Inf. Degenerate geometry, such as zero-length
  lines in angle constraints, returns a typed diagnostic and leaves the
  last valid state intact.

## 8. Interaction specification

### 8.1 Light pen model

The pen has a tracked position, a tracking cross and a pick result. Modern
pointer input maps to the same state machine:

- hover/move updates pseudo-pen position;
- snap candidates are points, attachers, lines, arcs, constraint glyphs,
  instances and intersections, in that priority order within tolerance;
- default pick tolerance is 1/8 inch at historical display scale,
  converted to scope units and clamped for modern displays;
- moving parts are excluded from picking so the pen does not snap to what
  it drags;
- a fast flick, release outside the drawing area, `Stop`, or Cancel ends
  the current moving state; `Hold` suppresses one flick termination;
- loss of tracking shows the tracking cross at last known position and,
  optionally in historical presentation, the brief `INK` acquisition label
  seen in the film.

Outputs differ in the pointer they offer, so the state machine must be
complete at two input levels:

- **Tracking:** continuous motion plus button events (Vulkan, Xlib, AWT,
  canvas, BGI mouse).
- **Point and click:** only positions given on request, each with a key or
  button (the graphic input mode of the 4014). A drag becomes two
  positions: pick, then place. Flick and `INK` do not exist here; `Stop`
  and Cancel end the moving state.

Every command must be reachable at the second level, and a script recorded
at that level must give the same model on any output.

There is no separate “drawing” state. `Draw` creates geometry and leaves
an endpoint moving with the pen; drawing is a special case of moving.

### 8.2 Historical push buttons

The on-screen panel and keyboard shortcuts shall provide:

| Command | Semantics |
|---|---|
| Draw | Create line segment, or arc if a circle center is pending; endpoint follows pen |
| Circle center | Leave center point; next Draw creates an arc |
| Move | Move pointed entity recursively; line move moves endpoints, instance move carries attachers |
| Stop | Release moving entity; merge if pointing at compatible entity |
| Delete | Recursive delete of pointed entity |
| Instance | Create instance of selected master picture |
| Copy 1-4 | Copy one of four assigned definitions |
| Constraint | Create constraint of selected type with dummy variables, then merge dummies with real variables |
| Horv | Apply horizontal/vertical H to pointed line |
| Tie | Designate pointed entity as attacher |
| Designate | Designate entity for multi-attacher definition copy |
| Fix / Unfix | Fix against solver / unfix and clear designations |
| Change instance | Replace master of pointed/moving instance |
| Dismember | Expand one instance level into editable structure |
| Text / Number | Create text or digits+scalar in moving state |
| Hold | Suppress next flick termination |
| Garbage | Recenter on pointed entity if tracking; otherwise compact/validate model |
| Library / Save / Load / Plot | Persistence and vector export |
| Delete constraints / points / picture | Guarded bulk operations with confirmation in modern UI |

Mode switches:

- solve on/off;
- show constraints/abstractions;
- instance expansion versus frame display;
- interlaced versus twinkled display order;
- construction geometry visible/transparent;
- historical/synthesis/vitral fidelity mode;
- phosphor and CRT effect controls in the application shell.

### 8.3 Knobs

Four virtual knobs, also mapped to wheel/modifier drag:

1. window center X;
2. window center Y;
3. window scale, exponential in scope half-size;
4. rotation/size of moving instance, text or digits, selected by modifier.

Window zoom range must cover at least 2000:1 magnification relative to
the full page convention. Zoom is continuous and preserves entity
identity; it is not bitmap magnification.

## 9. Display file, CRT and picking

### 9.1 Coordinate systems

- Page coordinates: dimensionless model coordinates, origin at picture
  center after archival normalization.
- Scope coordinates: origin at display center, historical address grid
  1024 x 1024 over an approximately 7 x 7 inch useful area.
- Window transform: `scope = (page - windowCenter) / scopeHalfSize`.
  The 2D window translates and scales; it does not rotate.
- Only the visible portion is generated. Lines and arcs are clipped to the
  scope square before spot/stroke generation.
- Instances whose centers are farther than 1.5 times their bounding size
  from the visible edge may be culled without expansion.

### 9.2 Tagged display file

Display generation produces an ordered display file. Each stroke/spot
carries:

- scope-space geometry;
- entity ID responsible for it;
- picture/instance expansion path;
- stroke class: normal, construction, constraint glyph, text, tracking,
  hidden-dashed, frame;
- intensity/visibility;
- timestamp assigned by beam scheduling.

Picking uses the same tags. A pick must return the semantic entity, not a
pixel or an anonymous segment. Moving entities are regenerated in a
separate tail section and excluded from pick tags.

### 9.3 Beam and phosphor presentation

Reuse the existing `CrtSimulator` architecture where practical:

- `DisplayFile` and beam scheduling with greedy chaining and blanked jumps;
- display processor executing strokes over simulated time;
- two-component phosphor decay;
- Gaussian beam deposition;
- halation, curved face, vignette and tone mapping in composition;
- refresh-vector mode as the Sketchpad default; storage-tube mode is a
  neighboring display model, not the Sketchpad default.

Historical presentation defaults:

- P7-like phosphor: blue initial flash, because the light pen was sensitive
  to it, with a gray afterglow of a third of the time of P7 (`P7-GRAY`, asked
  by the user); the yellow one of P7 can be chosen;
- tracking cross redrawn at about 100 Hz in simulation time;
- maximum spot rate parameter default 100,000 spots/second;
- refresh rate derived from display-file length and beam schedule, capped
  by the application frame rate;
- interlace 1-of-8 and random twinkle order as selectable modes;
- optional slow-motion beam tracing for inspection;
- flicker must be a consequence of schedule/load parameters, not a random
  post-effect. Film-transfer flicker must not be copied blindly.

The CRT layer is presentation only. Solver/model tests must pass with CRT
effects disabled and with a deterministic stroke-list backend.

This section applies to the stand-alone Vulkan target. The other outputs
receive the same display file without beam timing.

### 9.4 Display output contract

```text
model -> tagged display file -> SketchpadDisplayOutput
                                  |- stroke list (tests)
                                  |- 4014 byte stream -> xterm
                                  |- beam scheduler -> Vulkan CRT
                                  `- Calligraphic2DBuffer set -> any renderer
```

An output receives a complete display file and the changes since the
previous one (strokes added, strokes removed, moving tail). It declares its
capabilities, and the kernel or the shell adapts to them:

| Capability | Values |
|---|---|
| Image retention | refreshed, retained with partial redraw, storage (erase of the full page only) |
| Moving parts | continuous, only at the end of the movement |
| Line style | dashed by the device, or cut into short strokes by the display file |
| Intensity/color | levels available, down to one |
| Pointer | tracking, point and click, none |
| Resolution and aspect | addressable grid and useful area |

Rules:

- The drawing area is the scope square of section 9.1, centered and with
  the same scale in both axes. What remains outside may hold the panel.
- Picking always uses the tags of the display file in the kernel. No
  output has to know about entities.
- A missing capability degrades the presentation, never the model or the
  set of commands.
- Outputs do not call the solver or modify the model.

### 9.5 Tektronix 4014 output through xterm

The program runs inside xterm, for example `xterm -t -e <program>`, and
writes to its terminal. From a normal xterm it can switch to the Tek
window and return to the text window on exit, also after an error.

Output:

- Vectors in graph mode with 12-bit addresses (4096 x 3120 visible), and
  an option for the 10-bit addresses (1024 x 780) of terminals without
  them. The scope square takes 3120 x 3120; the side margins hold the
  command menu and the status text.
- Chained strokes share end points to save bytes. Dashed lines use the
  line types of the terminal.
- Letters and constraint glyphs are strokes, as on every output; the
  characters of the terminal are used only in menu and status.
- The 4014 is a storage tube: strokes are added and only the full page can
  be erased. New geometry is appended. A change that removes or moves
  strokes erases the page and redraws it once, when the movement ends and
  not at each position. Changes that arrive together give one redraw.
- Optional pacing at a given number of bits per second, to reproduce the
  drawing speed of a serial line. Off by default.

Input:

- Graphic input mode (GIN): the crosshair of the terminal is the pen. A
  key or mouse button returns its code and the position, so one key press
  gives command and place together.
- The decoder accepts the different GIN terminators and ignores input that
  is not a valid report. The terminal modes are restored on exit and on
  signals.

Verified with xterm 372 (built with the Tek window):

- 12-bit addresses, the line types and the text of the terminal work, but
  not the characters of size `LARGE`.
- In GIN, a mouse button sends its code plus 128 and four bytes of position,
  without terminator. The arrow keys send no position.
- `ESC ENQ` during GIN answers the position, but ends GIN. Drawing and
  erasing end it too, so it is started again after each change.
- Lines in write-through mode are stored: moving parts cannot be shown.
- The page has to be erased after entering the Tek window, and the program
  leaves that mode at the end, or the terminal remains in it.

### 9.6 Stand-alone Vulkan output

- The `vulkan14` variant of `Sketchpad`: one executable with its own GLFW
  window, usable without X terminal.
- Presentation of section 9.3: refresh vector CRT with P7 phosphor by
  default. The storage tube model of `CrtSimulator` stays selectable and
  allows a comparison with the 4014 output.
- Tracking pointer, panel and four-view layout of section 13.
- The CRT emulator is today inside
  `cpp/testsuite/Vulkan14Examples/CrtSimulator`. Phase 5 moves its
  reusable parts to a Vitral library, and both programs use them from
  there.

### 9.7 Outputs through Calligraphic2DBuffer

`Calligraphic2DBuffer` holds only 2D lines, by convention in -1..1, without
tags, style or intensity. So the display file is exported as an ordered set
of buffers, one per stroke class and intensity, with these rules:

- arcs, text and glyphs arrive already as line segments;
- a spot is a segment of one unit of the address grid, because some devices
  draw nothing for a line of zero length;
- dashed classes are already cut into short strokes;
- the tags stay in the display file, for picking.

`Calligraphic2DBuffer` itself is not extended for Sketchpad. An output is
connected with a renderer of buffers, an adapter that sets the color or
width of each class, and an input source for the pointer.

State of the outputs when this plan was written:

| Output | Port | What exists | State |
|---|---|---|---|
| Xlib | C++ | `XlibDrawingAreaRenderer`, inside the Scene Editor | to connect |
| Framebuffer | C++ | `FramebufferDrawingAreaRenderer`, inside the Scene Editor | to connect |
| PDF (Cairo) | C++ | `CairoPdfCalligraphic2DBufferRenderer`, inside a tool | to connect, no input |
| AWT | Java | `AwtCalligraphic2DBufferRenderer` | to connect |
| OpenGL (JOGL 2) | Java | `Jogl2Calligraphic2DBufferRenderer` | to connect |
| Web canvas | TypeScript | `HtmlCalligraphic2DBufferRenderer` | to connect |
| DOS BGI | Turbo C++ | `BgiFramebuffer` and `BgiPointer`; no renderer of buffers | renderer to write |

Outputs of the first release, in `cpp/testsuite/ApplicationCases/Sketchpad`:

| Output | Port | State |
|---|---|---|
| Stroke list (headless, PNG and SVG) | C++ | tested |
| Tektronix 4014 | C++ | checks 1 and 2 pass, and it was used in xterm; the user's review is pending |
| Vulkan CRT | C++ | check 1 passes; its input goes through the same shell as the 4014, and was tried with the mouse in a window; the user's review is pending |

This table is the record of what is supported: an output changes to
“tested” only with the checks of section 15.1. The outputs of Java,
TypeScript and Turbo C++ also need the kernel in that port (Phase 9).

## 10. Johnson 3D wireframe and multiple views

### 10.1 Model

Johnson layer entities:

| Entity | Stored state |
|---|---|
| `SketchpadPoint3` | `(x, y, z)`, adjacency |
| `SketchpadLine3` | start/end point IDs |
| `SketchpadInstance3` | master 3D picture ID, similarity transform, attacher bindings |
| `SketchpadPicture3` | owned points/lines/instances, attachers, optional solid constructions |

3D instance transform is uniform scale + rotation + translation.
Parameterize for solving as translation 3, rotation vector 3 and log-scale
1; expose matrix/quaternion views for rendering. Reflection is excluded
except as a `vitral` extension.

Attachers work as in 2D: host point plus instance-point constraint
`host = transform(masterAttacher)`, master point reference-only.

### 10.2 Four synchronized views

Views:

- top: `(x, y)`;
- front: `(x, z)`;
- side: `(y, z)`;
- perspective: homogeneous camera projection with controllable
  convergence/eye distance.

All views share one model and one selection identity. Editing in any view
updates all views in the same frame. Each view has independent window
center/scale; perspective additionally has camera orientation and
convergence. A single-view layout must also be available for historical
presentation.

### 10.3 Drawing and picking in 3D

Depth policy, fixed as a reconstruction decision:

- Picking an existing vertex in any view reuses that vertex.
- Creating a point in an orthographic view sets the two represented
  coordinates from the pen and the third from the active work plane.
- Work plane defaults to the coordinate plane through the last selected
  vertex, or `z = 0` / `y = 0` / `x = 0` when nothing is selected.
- Dragging in an orthographic view changes only its two coordinates.
- Dragging in perspective moves the point in the view-parallel plane
  through its current position; a modifier drag moves it along the view
  ray.
- Picking returns entity ID plus view, projected position, depth and
  candidate list when entities overlap.
- Hidden-line mode must not make hidden entities unpickable in wireframe
  editing; pick priority prefers visible entities, then nearest depth.

### 10.4 3D constraints extension

Johnson is not credited with Sutherland’s general constraint solver. The
following 3D constraints are therefore a synthesis extension, available in
`synthesis-1963` and `vitral` modes and tagged accordingly:

- fixed distance between points;
- equal length;
- point on line;
- point on plane;
- line parallel/perpendicular to line;
- horizontal/vertical plane orientation;
- instance attacher T3;
- scalar distance readout.

The same residual/solver architecture is reused. No claim is made that
these exact 3D constraint types existed in Sketchpad III.

## 11. Roberts solids, PBS bridge and Appel visibility

### 11.1 Solid construction

A solid assembly consists of one or more closed polyhedral modules.
Construction routes:

- primitive builders: box, prism, pyramid, wedge and Johnson chair/house
  fixtures;
- explicit face loops over existing 3D points, validated for planarity,
  closure and orientation;
- conversion of a validated closed wireframe/face set to
  `PolyhedralBoundedSolid`;
- PBS boolean/set-operation results imported as solid modules in `vitral`
  mode.

Arbitrary wireframes remain wireframes. The system must say why solid
conversion failed: open loop, non-planar face, inconsistent orientation,
non-manifold edge or self-intersection.

### 11.2 Roberts reference oracle

For each convex module represented as intersection of face half-spaces:

1. Remove edges whose two incident faces face away from the eye.
2. For each remaining edge `E(a) = (1-a)E1 + aE2`, `0 <= a <= 1`, consider
   rays from edge points toward the eye.
3. Intersect each ray with every other convex module by substituting the
   parameterized edge and ray into face half-space inequalities.
4. Each module produces a hidden interval of `a`; take the union over
   modules.
5. Visible output is `[0,1]` minus hidden intervals.
6. Use bounding-box/minimax rejection before exact interval tests.

Domain limits:

- convex modules only; concave solids must be decomposed for the oracle;
- planar faces and straight edges;
- no curved surfaces;
- intersecting modules do not automatically create intersection edges;
- coplanar/contact/silhouette cases follow the epsilon policy below.

Epsilon policy:

- classify face orientation with a scale-relative epsilon;
- treat intervals shorter than `1e-9` in edge parameter as empty;
- merge hidden intervals separated by less than `1e-9`;
- an edge lying in a face plane is visible unless another module hides a
  nonzero interval;
- all epsilon decisions are deterministic and covered by tests.

### 11.3 Appel production backend

Production visibility uses Vitral `HiddenLineRenderer` /
`ParallelHiddenLineRenderer` over `PolyhedralBoundedSolid` bodies and a
Vitral camera. Adapter responsibilities:

- build PBS bodies from solid modules without mutating Sketchpad topology;
- call Appel renderer for the active camera/view;
- consume visible contour, visible non-contour and optional hidden line
  sets from `Calligraphic2DBuffer`;
- attach Sketchpad entity tags where edge identity survives; where Appel
  creates contour segments without a single source edge, tag them with the
  solid module ID and contour class;
- compile results into the same tagged display file used by 2D drawing;
- support dashed hidden lines as a display option;
- run Appel off the UI thread or incrementally when scene size requires
  it, with double-buffered display files.

Acceptance requirement: for convex-module scenes, compare Appel visible
segments against Roberts oracle intervals after projection. Differences
must be explained as contour classification, epsilon policy or a bug; they
must not be waived silently.

### 11.4 Views and hidden lines

- Orthographic top/front/side views may each use wireframe, Roberts/Appel
  visible-line or dashed-hidden presentation.
- Perspective view uses the same visibility backend with its camera.
- Changing presentation must not change model topology or selection.
- Exported vector output contains visible strokes and, optionally, hidden
  dashed strokes in a separate layer.

## 12. Persistence and interchange

Save format is versioned and ID-based. It must contain:

- format version and fidelity mode;
- pictures, entities, variables, topology and adjacency order;
- attacher designation/order;
- constraints with type, variation, ordered references, reference-only
  flags, W/Y snapshot values and automatic/manual provenance;
- instance transforms and master references;
- 3D pictures, views, work planes and solid constructions;
- window/view state separately from model state;
- decisions-ledger version used for ambiguous semantics.

Requirements:

- round-trip save/load preserves IDs, order, residuals and display-file
  stroke tags;
- loading an unknown future version fails without partial mutation;
- export SVG/PDF-ready vector strokes for visible drawing;
- export JSON fixture form for tests;
- the scenes and demos of section 13.2 use this same format, with their
  script and metadata beside the model and not inside it;
- import of PBS solids is allowed in `vitral` mode; imported solids are
  marked as external modules, not as Sketchpad-native topology.

Undo/redo is a modern extension. If implemented, it must be command-based
or snapshot-based at model level and disabled in `historical-1963` mode.
Merge remains irreversible in historical mode even if undo exists in
`vitral` mode.

## 13. Application shell

There is one shell per kind of target. The stand-alone Vulkan shell is the
complete one; the terminal shell of section 9.5 offers the same commands
through keys and a menu in the margins, with one view at a time and the
status in text. Shells for other outputs start from the smallest set:
canvas, keys and status line.

Layout of the `vulkan14` variant:

- central CRT canvas or four-view grid;
- historical push-button panel;
- toggle/register panel for picture number, constraint type, definition
  slots and mode switches;
- four knob controls;
- status line showing current picture, moving entity, solver method,
  residual, display-file strokes/spots, refresh estimate and Appel time;
- optional modern inspector, hidden by default in historical presentation.

Input mapping:

- mouse/stylus/touch: light pen;
- click/tap: point/terminate according to command state;
- drag: move;
- wheel: window scale; modifier wheel: moving instance size/rotation;
- keyboard: button shortcuts, constraint type selection, solve toggle;
- gamepad/space mouse support is optional and must not enter the kernel.

The application must remain usable with CRT effects off, at 1024x1024
scope resolution, and with deterministic scripted input for tests.

### 13.1 MCP server for AI agents

Every shell can start a Model Context Protocol server, so that an AI agent
connects to the running application and works on the drawing that the user
sees. The `headless` variant offers the same tools for tests
and batch work.

Transport and lifecycle:

- Off by default; `--mcp` starts it and `--mcp-port` selects the port. It
  listens only on 127.0.0.1 and checks the `Origin` header.
- Standard Streamable HTTP transport, so that ordinary MCP clients connect
  without an adapter. Standard input and output are not used by the
  terminal shell, because there they carry the 4014 stream; the headless
  shell offers the stdio transport too.
- The Scene Editor already has an automation service
  (`SceneEditorApplication/src/application/mcp`): JSON-RPC over plain TCP,
  repeated for OpenGL 1 and 4. Take its experience and its JSON tools, not
  its transport. The new server is a common piece with one registry of
  tools; moving the Scene Editor to it is a separate decision.
- Requests arrive in network threads and are put in the queue of the main
  loop, between user commands. A tool call is one transaction: it is applied
  completely or the model does not change.
- Errors are typed results that the agent can read: unknown ID, command not
  available in this mode, solver diagnostic, scene not found.

The tools call the same commands as the panel and the keys. There is no
second way to modify the model, so the fidelity mode (section 0.2) limits
the agent as it limits the user.

| Group | Tools |
|---|---|
| Query | `session_status`, `picture_list`, `picture_get`, `entity_get`, `entity_pick` |
| Drawing | `line_create`, `arc_create`, `text_create`, `number_create`, `entity_move`, `entity_merge`, `entity_delete`, `entity_fix` |
| Structure | `picture_create`, `picture_select`, `instance_create`, `instance_change`, `instance_dismember`, `attacher_set`, `definition_copy` |
| Constraints | `constraint_types`, `constraint_create`, `constraint_delete`, `snapshot_update`, `solve` |
| View | `view_get`, `view_set`, `display_options_set`, `view_capture` |
| Pen | `pen_script`: a list of positions and buttons at the point-and-click level of section 8.1 |
| Scenes | `scene_list`, `scene_save`, `scene_load`, `scene_delete` |
| Demo | `demo_list`, `demo_save`, `demo_start`, `demo_pause`, `demo_resume`, `demo_next`, `demo_previous`, `demo_go_to`, `demo_set_speed`, `demo_stop`, `demo_status` |

Rules for the tools:

- Entities are named by their stable IDs. Creation tools return the new
  IDs, including those of automatic points and constraints.
- `solve` returns method, iterations, maximum residual and worst
  constraints.
- `view_capture` returns the visible strokes with their tags, or a PNG
  drawn in software from them. It works on every output and headless, and
  does not show CRT effects.
- 3D and solid tools are added in Phases 6 and 7 with the commands that
  they call.
- Undo of an agent action follows the undo of the mode; when there is
  none, the agent saves a scene before risky changes.

### 13.2 Scene library and demo mode

A **scene** is a named entry of the scene library and contains:

- a model file in the format of section 12, with its view state;
- title and description, for the audience and for the agent;
- optionally a script: the commands or pen steps that build or change the
  drawing, each with its duration.

A **demo** is an ordered list of scenes with the time that each one remains,
its transition and whether its script is played. A demo without scripts is
a slide show; with scripts it shows the drawing being made.

Library:

- One folder given by `--scenes`. The tools receive scene names, never
  paths, and cannot read or write outside this folder.
- `scene_save` does not replace an existing scene unless the call asks for
  it. Replacing and deleting affect only the library.
- `scene_load` reports when the current drawing has unsaved changes, and
  needs an explicit option to discard them.
- The acceptance examples of section 14 are shipped as a read-only library
  and a demo, so that an agent has something to present from the start.

Demo mode:

- Can be started and controlled from the MCP and from the user interface,
  with the same commands: start, pause, resume, next, previous, go to a
  scene, speed, stop.
- Plays on a separate session. When it stops, the drawing and the view that
  the user had before come back unchanged.
- User input pauses the demo; Cancel (backspace) stops it, and Escape ends the program. The status line says that a
  demo is running, which scene it is, and who started it.
- While a demo runs, the tools that modify the model answer with an error;
  queries, `view_capture` and the demo tools continue to work.
- `demo_status` gives scene, step, position in time and state. An agent can
  wait for the end of a scene or step, to comment on it.
- Time comes from a clock that tests can replace. The same demo gives the
  same models in the same order at any speed.
- On a storage output (section 9.5) a script shows only the end of each
  movement, and scene changes erase the page once.

## 14. Acceptance examples

Each example becomes a scripted test with model assertions and, where
visual, a golden display-file snapshot. Reference fixtures are in the
accompanying `examples/` folder.

1. **Flange and rivet.** Rough flange, perpendicular/horizontal/vertical
   constraints, guide lines, collinear dashed hole lines, hide guides,
   continuous zoom out, rivet crossbars/arc, merge endpoints, mutual
   perpendicularity, perturb, solve, master/instance, edit master,
   attach center.
2. **Hexagonal pattern.** Six segments closed by merge, construction
   circle, vertices moved onto circle, equal sides, delete circle,
   attachers, seven instances joined by merged corners, group as master,
   larger pattern, master changed to semicircle/fish-scale lattice.
3. **Square.** Careless quadrilateral, equal sides, one right angle, one
   length; minimum-change square.
4. **Peaucellier linkage.** Fixed-length members; observed point remains
   on a vertical line; live number remains constant.
5. **Three-bar and conic linkages.** Instance with attachers, fixed
   lengths, point-on-line constraints, traced observed points.
6. **Dimension lines.** Definition copy onto triangle sides; arrowheads
   keep size, number remains centered and correct while scaling.
7. **Truss/arch/cantilever bridges.** Beam definition with W/Y, repeated
   bays, fixed supports, central load, signed force indicators; relaxation
   fallback case.
8. **BCD clock wedge.** Angle subdivision by equal chords, wedge master
   with three attachers, repeated to 60 radial lines.
9. **Zigzag delay line.** Repeated instance joined by one attacher plus
   upright/equal-size constraints.
10. **Circuit symbols.** Transistor/resistor masters, wiring merged to
    attachers, move component and wiring follows, edit master updates all.
11. **Face substitution.** Base face, interchangeable eye/mouth instances,
    change-instance and scale.
12. **Johnson chair/house.** Build wireframe in top view, edit in front
    view, verify side/perspective, pick same edge in all views.
13. **Roberts blocks.** Single convex box, overlapping convex blocks,
    concave decomposition, Appel-versus-Roberts interval comparison.
14. **CRT display file.** Same model rendered as stroke list, interlaced
    spots, twinkled spots and P7 phosphor; picking tags unchanged.
15. **Edge cases.** Empty instance frame, self-recursive picture cut-off,
    recursive delete scalar->digits->constraints, merge transferring
    constraints, impossible triangle leaving least-squares residual.
16. **Agent session.** An MCP client draws the square of example 3 with
    basic tools, adds constraints, solves, saves it as a scene, loads it
    again and gets the same IDs and residuals.
17. **Demo from the MCP.** An MCP client stores a demo of three scenes, one
    with a script, starts it, pauses, goes to the next and to the first
    scene, changes the speed and stops; the previous drawing is intact.

## 15. Testing and quality gates

Every phase must pass all applicable gates before the next phase starts:

- C++ build with no errors and no warnings in touched targets.
- Unit tests for new model/solver/display behavior.
- Acceptance tests for completed historical examples.
- Golden snapshots for model JSON and display-file strokes; image goldens
  only with a stated similarity metric and threshold.
- Solver residual report: max residual, method, iterations and worst
  constraints.
- Determinism: same scripted input produces same IDs, order, residuals
  and display file on repeated runs.
- No repository-wide formatting or unrelated refactoring.
- Documentation updated with provenance tags and ledger decisions.

Performance targets for the C++ application on a desktop CPU:

- 2D solve for flange/hexagon/truss fixtures: interactive, under 50 ms
  after warm-up;
- display-file generation for 10,000 visible strokes: under 16 ms in
  stroke mode, excluding CRT shader composition;
- Appel visibility for the default CrtSimulator-like scene: measured and
  reported; if above 16 ms, it runs asynchronously with double buffering;
- picking: no linear scan over all entities in the normal path; use
  display tags plus a spatial index for candidate generation.

These are engineering targets, not historical claims. Record machine,
build type, scene and thread count with every measurement.

### 15.1 Checks of a display output

An output is declared tested when it passes:

1. **Same picture:** the segments that it receives for the flange/rivet and
   hexagon fixtures are those of the stroke-list backend, within one unit
   of its address grid.
2. **Same model:** the point-and-click script of the flange gives the same
   model, IDs and residuals as on the stroke-list backend. Outputs without
   input skip this check.
3. **Visual review:** one capture reviewed by the user.

For the 4014 the first two checks need no terminal: golden byte streams,
decoded again to segments, and recorded GIN reports. A session in a real
xterm, on a virtual X server, completes them. The Vulkan target is checked
with the display file and with captures.

### 15.2 Checks of the MCP server

- Each tool has a test of its result and of its main error, without
  network, on the tool registry.
- Protocol tests with a client over HTTP: start, tool list, calls, invalid
  requests, disconnection in the middle of a call.
- Drawing the flange with tools gives the same model as drawing it with the
  pen script.
- Names with path separators or `..` are rejected, and nothing outside the
  library folder changes.
- Calls that arrive while the user drags an entity do not break the drag
  or the model.
- One session with a real MCP client, reviewed by the user.

## 16. Implementation phases

### Phase 0: Baseline and fixtures

- Record Vitral commit, build commands, compiler, Vulkan SDK and test
  commands actually used.
- Inventory existing `PolyhedralBoundedSolid`, `HiddenLineRenderer`,
  `ParallelHiddenLineRenderer`, `WireframeRenderer`,
  `Calligraphic2DBuffer`, camera and `CrtSimulator` components by reading
  headers/tests; do not refactor them yet.
- Convert accompanying JSON examples into test fixture format.
- Create decisions ledger with section 17 defaults.
- Try the 4014 mode of the installed xterm with a small manual test and
  record the answers to the questions of section 9.5.

Gate: baseline build/test status recorded; no behavior change.

### Phase 1: 2D topology kernel

- Pictures, points, lines, arcs, scalars, text, digits, dummies.
- Stable IDs, arenas, adjacency indexes, recursive delete/merge.
- Automatic L/C constraints on creation/drop.
- Persistence round-trip for Phase 1 entities.

Gate: topology unit tests, merge/delete acceptance, deterministic IDs.

### Phase 2: Constraint solver

- Constraint descriptors and residuals for all 17 atomic types.
- SOLVE linearization/least squares/minimum change.
- One-pass freedom ordering with cache invalidation.
- Relaxation fallback, diagnostics, degenerate handling.
- Square, hexagon construction and linkage solver tests.

Gate: residual tolerances met; impossible/redundant/divergent cases behave
as specified.

### Phase 3: Instances, attachers and definition copying

- Master/instance transform, nested expansion, self-recursion cut-off.
- Attacher designation/order, host points, type T.
- Dismember and change-instance.
- Definition copy with recursive merge and external master sharing.
- Flange/rivet, hexagonal pattern, dimension line and circuit fixtures.

Gate: master edit propagation and attacher tests pass at nesting depth at
least three.

### Phase 4: Interaction and display file

- Command state machine for buttons, pen, flick/stop/hold, knobs, window.
- Tagged display-file generation, clipping, glyphs, frames, construction
  visibility, picking.
- Display output contract, capabilities and the two input levels.
- Deterministic stroke backend and golden snapshots.
- Export to `Calligraphic2DBuffer` sets.
- `cpp/testsuite/ApplicationCases/Sketchpad`, with its variants in the
  build of `ApplicationCases`.
- 4014 encoder, GIN decoder and terminal shell: the first interactive
  Sketchpad, without CRT effects of its own.

Gate: scripted flange/rivet and hexagon interactions pass end to end; the
4014 output passes section 15.1 in xterm.

### Phase 4b: MCP server, scene library and demo mode

- Tool registry over the commands of Phases 1-4; HTTP and stdio
  transports; headless shell.
- Scene library, scripts, demo list and player with replaceable clock.
- Demo controls in the terminal shell.
- Later phases add their own tools: a new command is not complete without
  its MCP tool.

It depends on Phase 4 and not on Phase 5, so both can advance in parallel.

Gate: acceptance examples 16 and 17 pass headless and in xterm; checks of
section 15.2.

### Phase 5: CRT presentation

- Reuse/extract CrtSimulator display processor, beam scheduler, phosphor
  and composition components behind stable interfaces, in a Vitral
  library that `CrtSimulator` uses too, without change in its images.
- Stand-alone Vulkan shell over the output contract of Phase 4.
- P7 default, interlace/twinkle, spot-rate budget, tracking cross,
  slow-motion inspection.
- Compare model picking and stroke output with effects on/off.

Gate: CRT presentation does not change model/display-file semantics;
refresh estimate is reported from schedule, not invented; the Vulkan output
passes section 15.1.

### Phase 6: Johnson 3D wireframe and views

- 3D points/lines/pictures/instances/attachers.
- Top/front/side/perspective views, work planes, depth policy, picking.
- 3D constraint extension using the same solver architecture.
- Chair/house acceptance fixtures.

Gate: edit in each view updates all views with shared identity.

### Phase 7: Roberts oracle, PBS bridge and Appel backend

- Convex-module Roberts interval oracle.
- Face/solid validation and conversion to `PolyhedralBoundedSolid`.
- Appel adapter to tagged display file, dashed hidden option, async
  execution when needed.
- Convex-scene Appel-versus-Roberts comparison suite.

Gate: agreement within epsilon on Roberts-domain scenes; PBS/Appel-only
capabilities tagged `VITRAL_CHEAT`.

### Phase 8: Complete application and historical demos

- Historical panel, toggles/registers, four knobs, four-view layout.
- Demo controls in the panel, and the historical examples as a complete
  demo that an agent can present.
- All section 14 acceptance examples scripted.
- Save/load, vector export, fixture export.
- User documentation with provenance and fidelity modes.

Gate: full acceptance suite, no warnings, performance report, golden
display snapshots reviewed.

### Phase 9: Migration to all the ports

- Freeze C++ behavior and fixture format.
- Migrate kernel, solver, display generation, scenes, demo mode and the
  `Sketchpad` application to Java, TypeScript and Turbo C++ according to
  Vitral parity rules. The output contract, the `Calligraphic2DBuffer`
  export and the 4014 encoder are part of the kernel and are migrated too.
- Order: Java, then TypeScript and Turbo C++, which can advance in
  parallel. Each port goes through the gates of Phases 1-4b, 6, 7 and 8 with
  the same fixtures.
- Each port starts with the output of the table in section 3. The
  `vulkan14` variant remains C++-only unless separately decided.
- The MCP tools are the same in every port; the server depends on the
  platform. A web page cannot accept connections, so in TypeScript the
  server runs in Node and is connected with the page. Plain DOS has no
  network: there the scenes and the demo are controlled from the keyboard,
  and the server is only in the Unix builds of Turbo C++.
- Rust port, when opened, consumes the same ID/arena design rather than
  transliterating pointer graphs.

Gate: same fixtures and residuals across ports within documented numeric
tolerance; `Sketchpad` runs in the four ports, and a scene saved by one is
loaded by the others.

### Additional outputs (open list, after Phase 4)

Not a phase: the user decides which output is added and when. The C++ ones
can start after Phase 4, the others after their port. Each one needs a
renderer, an adapter, an input source, the checks of section 15.1 and its
row in the table of section 9.7. If an output needs a change in the kernel,
the contract is wrong: correct the contract and record it in the ledger.

## 17. Reconstruction defaults and open decisions

The decisions taken during the C++ port, with their reasons, are in
[sketchpadDecisionsLedger.md](sketchpadDecisionsLedger.md).

These defaults are binding unless Javier changes them. Record any change
in the decisions ledger with date and reason.

| Gap | Default |
|---|---|
| Solver tolerance/stopping | Section 7.4 values; resumable interactive budget |
| Constraint variation selection | Nearest valid variation to current geometry, explicit panel override |
| W/Y snapshot | Explicit stored reference values; global snapshot command updates current picture |
| D/B directionality | Scalar output by default in historical mode; bidirectional in vitral mode unless fixed |
| Constraint O geometry | Clearance along dimension axis equals five-digit width at current digits size |
| Arc after deleting C | Stored sweep/radius define display; endpoints/center remain editable variables |
| Merge flag survival | OR flags; older numeric value survives; deterministic attacher order |
| Fixed variable in one-pass | Fixed/dragged variables are removed from freedom ordering and treated as constants |
| Picking tolerance | 1/8 inch historical equivalent, clamped for modern display |
| Johnson depth creation | Active work plane through last selected vertex; orthographic drag changes two coordinates |
| 3D constraints | Synthesis extension, tagged, not attributed to Johnson |
| Hidden-line epsilon | Section 11.2 scale-relative policy |
| Application folder | `testsuite/ApplicationCases/Sketchpad` in every port; C++ first |
| Display target | One build variant of `Sketchpad` per target; `run.sh` starts `vulkan14` where it was built, otherwise `tek4014` |
| Moving parts on a storage tube | Shown only at the end of the movement, with one erase and redraw |
| MCP server | Off by default, local connections only, same commands and limits as the user |
| Scene | Model, view and metadata, with an optional script |
| User input during a demo | Pauses the demo; Cancel stops it and restores the previous drawing; Escape ends the program |
| Undo | Modern extension only; disabled in historical mode |
| Reflection | Modern extension only; disabled in historical/synthesis modes |

Open decisions for Javier, not blocking Phase 0-3:

- Whether PBS/Appel scenes should be editable solids or view-only modules
  in the first release. Recommendation: view/transform/attach first;
  boolean editing later.
- Whether the Scene Editor moves to the common MCP server.
  Recommendation: yes, after Phase 4b, in the four ports.
- Whether to implement a TX-2 fixed-point arithmetic emulation mode.
  Recommendation: no, unless a later fidelity study needs it.

## 18. Bibliography and source map

Primary sources:

- Ivan E. Sutherland, *Sketchpad: A Man-Machine Graphical Communication
  System*, MIT PhD thesis, January 1963.
- Ivan E. Sutherland, “Sketchpad: A Man-Machine Graphical Communication
  System,” AFIPS Spring Joint Computer Conference, 1963, pp. 329-346.
  DOI: https://doi.org/10.1145/1461551.1461591
- Cambridge electronic edition UCAM-CL-TR-574:
  https://www.cl.cam.ac.uk/techreports/UCAM-CL-TR-574.html
- Timothy E. Johnson, “Sketchpad III: A Computer Program for Drawing in
  Three Dimensions,” AFIPS Spring Joint Computer Conference, 1963,
  pp. 347-353. DOI: https://doi.org/10.1145/1461551.1461592
- Timothy E. Johnson, *Sketchpad III, Three-Dimensional Graphical
  Communication with a Digital Computer*, MIT S.M. thesis, June 1963.
- Lawrence G. Roberts, *Machine Perception of Three-Dimensional Solids*,
  MIT Lincoln Laboratory Technical Report 315, 1963.
- Arthur Appel, “The Notion of Quantitative Invisibility and the Machine
  Rendering of Solids,” ACM National Meeting, 1967.
- Ivan E. Sutherland, Robert F. Sproull and Robert A. Schumacker, “A
  Characterization of Ten Hidden-Surface Algorithms,” *ACM Computing
  Surveys* 6(1), 1974.

Display device references:

- Tektronix, *4014 and 4014-1 Computer Display Terminal User's Manual*:
  escape sequences, addresses and graphic input.
- xterm, *XTerm Control Sequences*, Tektronix 4014 mode:
  https://invisible-island.net/xterm/ctlseqs/ctlseqs.html
- `cpp/testsuite/Vulkan14Examples/CrtSimulator/README.md`: display models
  and other 4014 emulators to compare with.

Automation references:

- Model Context Protocol specification: https://modelcontextprotocol.io/
- `java/testsuite/ApplicationCases/SceneEditorApplication` and its C++ port:
  the present automation service of Vitral.

Institutional and reconstruction references:

- Computer History Museum, Sketchpad film catalog 102706673:
  https://www.computerhistory.org/collections/catalog/102706673/
- Computer History Museum, Sutherland Sketchpad talk catalog 102639871:
  https://www.computerhistory.org/collections/catalog/102639871
- Computer History Museum, Sketchpad listings catalog 102726903:
  https://www.computerhistory.org/collections/catalog/102726903/
- Alex Warth, `sutherland` reconstruction, MIT licence:
  https://github.com/alexwarth/sutherland
- Ink & Switch Sketchpad project:
  https://www.inkandswitch.com/project/sketchpad/
- TX-2 simulator/transcription project:
  https://tx-2.github.io/
- Sketchpad Redux, with explicit conjecture marking:
  https://sketchpadredux.app/about.html
- CamSketchpad:
  https://www.zarkonnen.com/camsketchpad/

Feature traceability:

| Feature | Primary source |
|---|---|
| Ring/topology, merge, delete | Sutherland thesis Ch. III, VI |
| Light pen and tracking | Sutherland thesis Ch. IV; film |
| Display file, window, twinkle | Sutherland thesis Ch. V |
| Instances and attachers | Sutherland thesis Ch. I, VI |
| Definition copying | Sutherland thesis Ch. VII |
| Atomic constraints | Sutherland thesis Appendix A |
| Solver | Sutherland thesis Ch. VIII, Appendix F |
| Push buttons | Sutherland thesis Appendix B |
| TX-2 parameters | Sutherland thesis Appendix G |
| Four 3D views | Johnson AFIPS 1963 and thesis |
| Convex hidden lines | Roberts TR 315 |
| PBS/Appel backend | Vitral existing code; Appel 1967; tagged cheat |

## Appendix A. Video links for offline archiving

The following list was collected on 2026-12-25. It includes historical
footage, duplicate uploads, interviews, the complete Alex Warth guided tour
known at collection time, and secondary context. Inclusion does not grant
redistribution rights. Download only where rights and service terms
permit; record URL, title, channel, date and checksum for any archived
copy.
## Historical / primary

- [Computer Sketchpad, complete copy commonly circulated](https://www.youtube.com/watch?v=6orsmFndx_o) — Sketchpad 2D + Johnson 3D + Roberts hidden lines; Johnson about 11:30, Roberts about 14:42.
- [Computer Sketchpad, part 1 of 2](https://www.youtube.com/watch?v=USyoT_Ha_bA) — Coons about 0:35-3:20; demo from about 3:20; constraints about 9:00.
- [Computer Sketchpad, part 2 of 2](https://www.youtube.com/watch?v=BKM3CmRqK2o) — Roberts about 5:54-9:25; hidden lines about 6:21.
- [Sketchpad, by Dr. Ivan Sutherland with comments by Alan Kay](https://www.youtube.com/watch?v=495nCzxM9PI) — Best compact flange/rivet sequence; INK/tracking about 2:08.
- [Sketchpad, Computer History Museum copy](https://www.youtube.com/watch?v=fC4nW2o-Rwk) — CHM catalog 102706673; silent film with technical voice-over.
- [Sketchpad, Bill Buxton copy](https://www.youtube.com/watch?v=57wj8diYpgY) — Widely cited copy of the short Sutherland demonstration.
- [Ivan Sutherland's Sketchpad](https://www.youtube.com/watch?v=5RyU50qbvzQ) — Another widely circulated historical demonstration copy.
- [Seed link supplied by Javier, Lincoln Lab attribution not fully verified](https://www.youtube.com/watch?v=T7dC98PNxyE) — Keep for frame-by-frame comparison against CHM, Buxton and Kay copies.
- [Sketchpad (1963) 1 of 3 - Intro and Interview](https://www.youtube.com/watch?v=FuKREmsiD9o) — VintageCG copy; Steven Coons interview.
- [Sketchpad (1963) 2 of 3 - 2D Graphics](https://www.youtube.com/watch?v=hB3jQKGrJo0) — VintageCG copy; vector scaling and instances.
- [Sketchpad (1963) 3 of 3 - 3D Graphics](https://www.youtube.com/watch?v=t3ZsiBMnGSg) — VintageCG copy; Sketchpad III.
- [Sketchpad by Ivan Sutherland, Bay Area Computer History Perspectives, 1994](https://www.youtube.com/watch?v=k_cevebLO-A) — Sutherland narrates film and comments on display flicker/jump.
## Historical / duplicates

- [Computer Sketchpad, alternate complete upload](https://www.youtube.com/watch?v=3wrn9cxlgls) — Probably same film family as 6orsmFndx_o.
- [Alan Kay presenting Sketchpad, overlapping extract](https://www.youtube.com/watch?v=mOZqRJzE8xg) — Treat as duplicate/overlap, not a separate demo.
## Historical / related

- [Lincoln Lab TX-2 Circuit Sketch Demo (silent)](https://www.youtube.com/watch?v=PZrA6Uqwyy0) — Related Rand Tablet circuit-sketching film, circa 1965.
## Interviews / context

- [Oral History of Ivan Sutherland, part 1 of 2](https://www.youtube.com/watch?v=Bjr7qLeyvlw) — CHM oral history; TX-2 and Sketchpad development.
- [Sutherland on Sketchpad: TX-2 clip](https://www.youtube.com/watch?v=OathuGwN0B4) — Short CHM interview clip.
- [Ivan Sutherland on using Lincoln Lab TX-2 to create Sketchpad](https://www.youtube.com/watch?v=OhXEOmo4hXI) — Short oral-history clip.
- [Ivan Sutherland's Hall of Fame Induction](https://www.youtube.com/watch?v=SHwmlmrkAIM) — Acceptance/context, not a system demo.
## Modern reconstruction

- [A Guided Tour of Sketchpad, complete playlist](https://www.youtube.com/playlist?list=PLMogI9O83LiI) — Alex Warth; use playlist to obtain episode 10 and any later episodes.
- [Sketchpad #1: Demystifying Sutherland’s Demos](https://www.youtube.com/watch?v=ox_M5YBl-XQ) — Seed link; conceptual map.
- [Sketchpad #2: Lines, Arcs, and Constraints](https://www.youtube.com/watch?v=A9VoDavDY88) — Implicit constraints while drawing.
- [Sketchpad #3: Drawing the Flange](https://www.youtube.com/watch?v=4K3s-fhvfEg) — Guide lines and hole construction.
- [Sketchpad #4: Drawing the Rivet](https://www.youtube.com/watch?v=pZExNwxlNqk) — Merging endpoints, intersections, perturb and solve.
- [Sketchpad #5: Masters and instances](https://www.youtube.com/watch?v=RZbovHCTwMc) — Seed link; live instance projection.
- [Sketchpad #6: Attachers](https://www.youtube.com/watch?v=lwxIEVIKAQM) — Instance points and attachment.
- [Sketchpad #7: The Hexagonal Pattern](https://www.youtube.com/watch?v=GffVq_Dv_FY) — Thesis Figure 1.5 reconstruction.
- [Sketchpad #8: The Fish Scale Pattern](https://www.youtube.com/watch?v=eI0UMa5mcJY) — Master edit propagates through lattice.
- [Sketchpad #9: A Building Block for the Truss Bridge](https://www.youtube.com/watch?v=o-pAtDRsW6U) — Fixed-distance members and displayed change.
- [Sketchpad #10: Truss, Arch, and Cantilever Bridges](https://www.youtube.com/playlist?list=PLMogI9O83LiI) — Direct video ID was not verified in search; episode is in this playlist.
- [Sketchpad #11: Text](https://youtu.be/KDmGsFM1jNc) — Text as a Sketchpad variable/instance-like entity.
## Secondary / context

- [BBC Horizon: How Computer Graphics Will Change the World](https://www.youtube.com/watch?v=W8-54-9J9ns) — Historical context and later influence.
- [The Origins of Engineering Drawings](https://www.youtube.com/watch?v=47w39tH_FJ8) — Ends with Sketchpad/CAD context.
- [Worth Eighty IQ Points: 60 Years of GUI Ideas](https://www.youtube.com/watch?v=5SBGlnipi0g) — Modern explanatory reconstruction/context.
- [The 1963 Program That Changed Computer Drawing (Short)](https://www.youtube.com/shorts/DaWMciDuuJ4) — Short secondary summary; not evidence.
## Secondary / duplicates

- [Virtual Reality course: Sketchpad Demo Part 2](https://www.youtube.com/watch?v=Ha0X_H31mfk) — Course re-upload/extract.
- [Virtual Reality course: Sketchpad Demo Part 4 (Short)](https://www.youtube.com/shorts/JRaskaGNTEc) — Course re-upload/extract.

## Offline archive note

The companion `youtube-urls.txt` contains one URL per line. Download only material whose rights and service terms permit an offline copy; for institutional material, prefer the Computer History Museum or MIT record when available. Record the source URL, download date, title, channel and checksum beside any archived file.

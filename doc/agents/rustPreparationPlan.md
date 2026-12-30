# Encapsulation and memory ownership rules

Vitral states in its code who owns each piece of memory and keeps every
attribute private, so that a future Rust port can be written without `unsafe`.
The rules hold in the four ports (`java`, `cpp`, `turboc`, `typescript`). There
is no Rust code; its plan is [rustPortMigrationPlan.md](rustPortMigrationPlan.md).

## What exists

### Strict encapsulation

1. Every attribute is `private`, also in plain records such as `RGBPixel`.
   Exceptions: attributes that the JDK has public in the `java` layer,
   `PersistenceLabel::NONE`, the names of the exceptions of TypeScript and, in
   Turbo C++, the aggregates with static initialization.
2. Access is through getters and setters with the names of
   [attributesGettersAndSettersNames.md](../attributesGettersAndSettersNames.md),
   the same in all ports. In C++ the trivial ones are inline in the header;
   they cost nothing measurable, so no hot loop is a reason for a public
   attribute.
3. An accessor that nobody uses is not written. A value that does not change is
   set in the constructor.
4. An accessor may return a pointer to memory of the object only when its
   comment says that the caller borrows it.
5. No `friend`: a class that needs the state of another one uses its accessors.

### Ownership comments

C++ and Turbo C++ use raw pointers with `new` and `delete`: no `unique_ptr`,
`shared_ptr` or STL containers. The aim is a variant of the algorithms without
garbage collector that also builds with compilers of 1992. Ownership is written
in a comment at the declaration of each pointer (attribute, local variable,
parameter or returned value) and of each attribute that is a reference:

| Tag | Meaning | Expression in Rust |
|---|---|---|
| `OWN` | This pointer owns the memory and its owner deletes it | value or `Box<T>` |
| `ARENA` | The memory belongs to a table of a named object | typed index into a `Vec` |
| `SHARED` | Shared and immutable after construction; a named owner manages it | `Arc<T>` |
| `BORROW` | Reference valid only in a stated scope (call, frame, render, or the life of another object) | `&T` / `&mut T` only when the scope is a call; the other cases are in [Readiness](#readiness-for-safe-rust) |
| `SCRATCH` | Reusable workspace of one thread, owned by a named object | owned value |

```cpp
/// OWN: this object owns the mesh; deleted in the destructor.
TriangleMesh* mesh;

/// BORROW: reference to the scene material table; valid during the
/// render call; never deleted here.
PhongMaterial* materialRef;
```

1. The comment names the owner and the moment of the deletion, or the scope of
   validity. The tag alone is incomplete.
2. Each `new` has one documented `delete`, or a documented transfer to a named
   receiver.
3. The nodes of cyclic graphs (half-edges of `PolyhedralBoundedSolid`, CSG
   trees, bodies of a scene, nodes of hierarchies, Galerkin tables) are
   `ARENA`, with the table where they live, although their links are pointers.
4. Mutable static state has a comment with its owner and what it needs to be
   used from several threads.
5. A pointer that does not fit in one tag is a design defect. It is redesigned,
   never left without a tag.

### Names

A pointer to memory of another owner (`BORROW`, `ARENA`, `SHARED`) ends in
`Ref`: `materialRef`, `parentLoopRef`. One that owns its memory (`OWN`,
`SCRATCH`) has no postfix: `mesh`. The rule covers attributes, local variables
and parameters, with the same names in the four ports. The getter of an
attribute `xRef` is `getX`. A C++ reference (`T &x`) has no postfix, because
its type already says that it is borrowed.

### Tools

| Tool | Use |
|---|---|
| `scripts/checkAttributeNames.py --all` | names of attributes and accessors |
| `scripts/ownershipMap.py` | writes [ownershipMap.md](../ownershipMap.md): each pointer or reference attribute of `cpp/base` with its tag and its expression in Rust, and the static mutable state. It ends with 1 if one has no tag, also in `turboc/base`, or a wrong name; `--check` also tells if the document is out of date |
| `cpp/scripts/valgrind.supp` | suppressions for system libraries, each with its reason. The unit tests, the offline programs and the scene editor of C++ are checked with `valgrind --leak-check=full --errors-for-leak-kinds=all` and it |

`ProcessBuilderTest` fails only under Valgrind.

## Readiness for safe Rust

No attribute of the core needs `unsafe`: each one has a tag, and each tag has
an expression in safe Rust. The adapters are not translated: they call C
libraries, and safe crates take their place
([rustPortMigrationPlan.md](rustPortMigrationPlan.md)).

Ready to translate: the Java layer, `common`, `mathCore`, `media` and
`processing`, except the pieces of [Limits](#limits). `OWN`, `ARENA` and
`SHARED` have a direct expression everywhere.

What is not decided is the `BORROW` that lasts longer than a call. In C++ it is
one more pointer; in Rust an attribute `&mut T` would block the owner while the
object lives. [ownershipMap.md](../ownershipMap.md) counts each kind:

| Case | Examples | Expression |
|---|---|---|
| Kept object that can change | camera of the controllers and gizmos, listeners, `Framebuffer` of the bars, `Viewport` of a drag | parameter of each call when the caller has it at hand; else `Rc<RefCell<T>>`, or `Weak` for listeners |
| Stream or reader inside another one | `BufferedReader.inRef`, `DataInputStream.inputRef` | the outer one takes the inner one by value, or a `&mut` that lasts one call |
| Part of the same object | `FramebufferDialog.focusRef`, cells of the Galerkin tables | index in its list, or an accessor that borrows it |
| Object that owns this one | `GalerkinElement.galerkinStateRef`, `WidgetElement.contextRef`, `_PolyhedralBoundedSolidFace.parentSolidRef` | parameter of the call; `Weak` in the scene and the widgets |
| Own object or one of the caller | `SimpleBody.materialRef`, `SceneSolid.geometry`, `TriangleMesh.materials` | `Rc<T>` for the scene; `enum` with a `Box` for the streams |
| Object that several threads change | `ParallelRaytracerTileWorker`, `ParallelHiddenLineBlockWorker` | each worker gives its result and the caller merges them; atomics for counters |

## Limits

These pieces can not be translated to safe Rust as they are:

- `_Construct`, `_Monotone` and `_RandomSegmentOrder` (monotone decomposition)
  keep their tables in static fields: one thread at a time.
- An entry of `SpherePolyhedralCache` is valid only until the next `obtain` or
  `clear`, in C++ and Turbo C++.
- The boolean set operator and other classes keep static mutable state: the
  table of [ownershipMap.md](../ownershipMap.md#static-mutable-state) lists it,
  and [knownBugs.md](../knownBugs.md), section 3, tells its effects. The
  counters of `mathCore/statistics` are already atomic.
- `SimpleBodyGroup` does not own its bodies and no class says who does; each
  program deletes them.
- `ViewportInteractionTechniques.setCamera` leaves the gizmos with a borrowed
  pointer to the first camera.
- `Future`, `CompletionStage`, `Pattern` and `HttpClient` count the owners of
  their state by hand and end it with `delete this`: they need `Arc` in Rust.
- `Rand48.seed48` returns a static table.
- Some `const` methods change their object, with `const_cast` or `mutable`
  (`doContainmentTest` of `Cone`, `Prism` and `Tube`, `LabelImageCache`,
  `DoomMapWallPicker`, `HierarchicalRefinementStrategy`): they need `&mut self`,
  or `Cell` and `RefCell`.

## Future work

1. Reentrant triangulation and sphere cache: [cleanupPlan.md](cleanupPlan.md),
   stage D. Done when the first two limits disappear.
2. Give an owner to the bodies of `SimpleBodyGroup`, and make
   `ViewportInteractionTechniques.setCamera` pass the camera to its gizmos, in
   the four ports. Done when the comments of both classes name the owner without
   an instruction for the caller.
3. Prototype in Rust the two designs that decide the rest, before the phase 4 of
   [rustPortMigrationPlan.md](rustPortMigrationPlan.md): the arena of
   `PolyhedralBoundedSolid`, with its Euler operators, and a scene with a camera
   that a controller, a gizmo and a renderer use. Done when both compile with
   `#![forbid(unsafe_code)]` and the rule for each case of the table of
   "Readiness for safe Rust" is confirmed or corrected.
4. Build `turboc/` with Turbo C++ 3.0 and gcc 2.7.2 (procedure in
   [portability.md](../portability.md)). It is not known if those compilers
   accept every private attribute and inline accessor of the current sources,
   because they are checked with a modern g++ and `checkTurboCpp.py`.

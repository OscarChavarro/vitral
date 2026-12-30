# Polyhedral boundary representation kernel

`PolyhedralBoundedSolid` is the solid modeller of Vitral: a half-edge boundary
representation with Euler operators, a splitter by a plane and the regularized
boolean operations of [MANT1988]. It exists with the same structure in Java,
C++, Turbo C++ and TypeScript, and is in use by the scene editor, the CSG
examples, the hidden line renderer and Sketchpad. It is complete for
polyhedral operands; what is pending is speed on models of thousands of faces
and concurrent operations.

Related documents: `doc/references/vitralCadKernel.md` (assessment against the
book), `doc/references/coverage_MANT1988.md` (section by section),
`doc/references/optimizationsOverMANT1988.md` (reference pairs and result
paths), `doc/agents/hiddenLineRendering.md` (visibility queries on a solid).

## What exists

Paths are relative to `<port>/base/src/main/vsdk/toolkit/environment/geometry/`.

| Part | Where |
|---|---|
| Solid, nodes, Euler operators, validation, tolerances, predicates | `volume/polyhedralBoundedSolid` |
| Public operations (sweeps, `setOp`, `split`) | `geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler` |
| Splitter | `geometricProcessing/polyhedralBoundedSolidOperators/slicing` |
| Boolean pipeline | `geometricProcessing/polyhedralBoundedSolidOperators/booleans` |
| Identifier ranges of an operation | `geometricProcessing/polyhedralBoundedSolidOperators/fallbacks/_PolyhedralBoundedSolidIdNamespace` |
| Reference solids | `geometricProcessing/polyhedralBoundedSolidOperators/fixtures` |
| List container | `common/dataStructures/CircularArrayList` (from `vsdk/toolkit`) |

### Data structure

- Solid, face, loop, half-edge, edge and vertex, as in [MANT1988] Ch. 10. The
  first loop of a face is its outer loop; the others are rings.
- All lists are `CircularArrayList`: an array in which `get` is O(1) and reading
  writes nothing, so several threads can read a solid that nobody edits. The
  elements (`ArrayLinkable`) know their position, so `next()`, `previous()` and
  `contains` are O(1). Inserting or removing in the middle is O(n). The cursor
  methods write: they are for the thread that edits.
- A wrong pivot in `insertBefore` or an index out of range in `remove` throws and
  leaves the list unchanged.
- Every vertex keeps an emanating half-edge that belongs to a loop. The half-edge
  without edge of a one-vertex loop is its own `next()`.
- Attributes of the nodes are private, with `getX`/`setX`. Moving a vertex or
  relinking a half-edge does not tell the solid, so nothing derived from the
  geometry may be cached in a face.
- `PolyhedralBoundedSolidStructuralCopy` copies a solid in linear time and keeps
  identifiers, order of the lists and start of the loops.

**Memory (C++ and Turbo C++).** A solid owns its nodes. A node that an Euler
operator unlinks is *retired* (`retireFace`, `retireLoop`, `retireHalfEdge`,
`retireEdge`, `retireVertex`), not deleted: it can still be read, and the
destructor of the solid deletes it. Never `delete` a node by hand.

### Euler operators

`PolyhedralBoundedSolidEulerOperators` has the low-level operators of the book and
their inverses (`mvfs`/`kvfs`, `lmev`/`lkev`, `lmef`/`lkef`, `lkemr`/`lmekr`,
`lkfmrh`/`lmfkrh`, `lringmv`) and the high-level ones. Contracts:

- Preconditions are checked before anything changes; a rejected call leaves the
  solid as it was.
- An operator followed by its inverse restores counts, volume and back-pointers.
- `lmef(he, he)` makes the circular face of Program 11.7. `lkemr` accepts that one
  or both resulting loops are empty.
- `lmekr` removes the loop of its second half-edge. If that was the outer loop,
  the merged loop takes the first place of the face.

### Splitter

`_PolyhedralBoundedSolidSplitter` follows Program 14.1, with its state in an object
of the call. The input is not modified. Each piece goes to the list of the side of
the plane it lies on; pieces of one side that only touch are separate solids. A
plane that does not cut the solid gives a copy on one side and an empty solid on
the other. A section pinched at a reflex vertex is divided into simple loops.
One convention holds for the sectors around a vertex: the face of a half-edge is
between the previous edge and its own.

### Boolean operations

`setOp(A, B, op)` accepts `UNION`, `INTERSECTION` and `SUBTRACT`. The operands are
copied and stay intact, also when it throws; `setOpDestructive` consumes them.
`_PolyhedralBoundedSolidSetOperator` runs:

1. **Preparation**, on the copies: `maximizeFaces`, welding of coincident
   vertices, alignment of B with A, validation of the operands.
2. **Generate** (`intersection/_PolyhedralBoundedSolidSetIntersector`): contacts
   from the smallest element to the largest one (vertex/vertex, vertex/edge,
   edge/edge, vertex/face, edge/face). An element with a contact is not tested
   again, and both solids get the same position there.
3. **Classify** (`classification/_PolyhedralBoundedSolidSetNeighborhoodClassifier`):
   the neighbourhoods of both solids at each contact give the rays of the
   intersection curve, taken in pairs; each pair is a null edge on each solid.
   Coincident surfaces follow the rule of Sec. 15.6.2.
4. **Connect** (`topology/_PolyhedralBoundedSolidSetNullEdgesConnector`): each end
   of a null edge knows its segment of the curve and is joined with the other end
   of that segment. Rings are redistributed on both solids after each division.
5. **Finish** (`topology/_PolyhedralBoundedSolidSetFinisher`): moves the parts of
   the result and glues them. A shell that no cut reaches is decided by a point
   away from the surface of the other solid. Without null edges, whole shells of
   the untouched operands are the result.
6. **Completion**: maximal faces, triangulation of faces that are not planar,
   rejection of non-manifold contacts, strict validation.

Invariants that a change must respect:

- **Contacts are decided once, in generate.** Later stages use that decision and
  never measure again whether two elements touch.
- No loose ends after connect, and each null face has exactly two loops.
- No branch for one shape. Every answer comes from this pipeline, so a boolean
  commutes with a rigid motion of both operands.
- An empty result is accepted only if the interiors of the operands do not
  overlap (`_PolyhedralBoundedSolidInteriorOverlap`, from the boundaries).
- `getLastSetOpResultPath()` answers, per thread, `normal-pipeline`,
  `no-intersection-after-classify` or `rejected-non-manifold-union`.

### Tolerances and contacts

`PolyhedralBoundedSolidNumericPolicy.ToleranceContext` holds every tolerance of an
operation. They follow the size of the model down to 10^-9, so the same pair gives
the same answer at 10^-3, 1 and 10^3. Write a new predicate with the values of the
context, comparing lengths with lengths and angles with angles.

- The reach of generate is two big tolerances. If the contacts do not agree on a
  closed curve, the whole operation is tried again with 0.1 and 0.01 of that reach.
- `_PolyhedralBoundedSolidSetOperandAligner`: a face of B parallel to a face of A
  and closer than two tolerances is put on its plane by translating B. So A u B
  and B u A can differ by that displacement.
- `PolyhedralBoundedSolidPredicates` has the point-in-solid and line-of-sight
  queries that stay right on edges, vertices and coplanar rays: a probe that grazes
  a boundary is replaced by another direction.

### Validation and failures

- `PolyhedralBoundedSolidValidationEngine`: `validateIntermediate` (topology and
  planarity) and `validateStrict` (also loops, improper contacts between faces,
  Euler characteristic by shell). Validation only reads.
- `PolyhedralBoundedSolidRepair` repairs back-pointers, on request.
- `setOp` validates its result strictly by default. The six-argument overload can
  turn it off; the non-manifold rejection stays.
- Failures derive from `PolyhedralBoundedSolidOperationException`, an
  `IllegalStateException`:

| Exception | Meaning |
|---|---|
| `InvalidOperandException` | An operand is not a valid solid |
| `NonManifoldBooleanResultException` | The parts of the result touch only along an edge or at a vertex |
| `InvalidSolidResultException` | The result fails the strict validation |
| `SolidOperationFailedException` | No result, or a lost solid |

Two decisions of the owner: a union in edge or vertex contact is rejected, not
returned as a pseudomanifold; and the intersection of two solids that share a part
of a face is a lamina (two faces, zero volume), a valid result unless its area is
below the tolerance.

### Differences by port

| Port | Difference |
|---|---|
| Java | Reference for the other ports. One lock serializes `setOp`, `setOpDestructive` and `split` |
| C++ | The same lock, recursive. Nodes are retired. `prepareSignedDistance` builds a `PolyhedralDistanceField` for ray marching |
| Turbo C++ | As C++, for compilers without STL or RTTI: the class of a failure is known by its catch clause. Built with `VSDK_WITHOUT_EXCEPTIONS`, a failure ends the program |
| TypeScript | No lock: each realm runs one call at a time. `PolyhedralBoundedSolidTransfer` sends solids to workers |

### Regression corpus

The tests are in `<port>/base/src/test`, in the folders of the packages. The oracles
(`PolyhedralBoundedSolidVolumeOracle`, `CompositeShapeOracle`) compute exact volumes
without asking the kernel; prefer them to counts copied from a result.

| Test | Checks | Must hold |
|---|---|---|
| `BooleanOracleFuzzGateTest` (slow) | Six families of box pairs | 560 of 560 |
| `BooleanCompositeOracleFuzzGateTest` | L, U, step and frame shapes; three scales; chains | 72 of 72 in five families, 36 of 36 chains |
| `BooleanVolumeIdentityFuzzGateTest` | Volume identities on prisms and star prisms | 16 of 16 in three families |
| `NearDegenerateBooleanFuzzGateTest` | Contacts displaced by -100 to 100 tolerances | 422 of 432 answered, none wrong; the rest are edge contacts |
| `BooleanCellSolidsTest`, `BooleanContactPairsOracleTest` | Every kind of contact at the same time | Exact volume or non-manifold rejection |
| `BooleansFromReferenceObjectPairsTest`, `SetOpResultPathTest` | Figures of the book | Pinned counts and paths |
| `RigidMotionInvarianceGateTest` (slow) | The figures, rotated | 36 of 36 |
| `KurlanderBowlMotifSweepRegressionTest`, `KurlanderMotif4OperationMatrixTest` | Bowl with each of its 40 motifs | 40 of 40; four operations |
| `CsgKurlanderBowlFullModelTest` (slow) | Whole bowl, 82 booleans | One shell of genus 40: F=1133, E=3396, V=2186 |
| `SplitterOracleFuzzTest`, `SplitterGeneralPlaneOracleFuzzTest` | Planes through vertices; general planes | 256 of 256; 240 of 240 |
| `EulerOperatorSequenceFuzzTest`, `SetOpDeterminismTest`, `SetOpReentrancyTest`, `ValidationDoesNotModifyTest` | Contracts above | All |

Turbo C++ has the boolean gates and contract tests, not the whole corpus. In TypeScript
the slow ones are written with `it.skip`: enable them locally to run them. The minimum
counts are ratchets: raise them, never lower them.

```bash
java/scripts/testAllWithSlowCases.sh        # or, from java/: gradle :base:test, :base:slowTest
cpp/scripts/testAllWithSlowCases.sh         # vitral_base_slow_tests has the slow ones
turboc/scripts/runTests.sh --slow
```

For one Java class: `gradle :base:test --tests '*KurlanderBowlMotifSweepRegressionTest'`.
`-Pjfr` records a profile in `java/base/build/profiling/test.jfr`.

### Performance

Measured with the Java port, strict validation on, 72 processors, JDK 17; a boolean
uses one thread:

| Workload | Time |
|---|---:|
| Whole Kurlander bowl, 82 booleans | 4.9 s |
| Two crossing cylinders of 258 faces | 0.3 to 0.4 s |
| Two crossing cylinders of 514 faces | 1.9 to 2.3 s |

These times come from the pipeline before the contacts were decided in generate;
measure again before starting on the efficiency work. The pipeline is a small part of
the time of a chain of booleans: validation, clean-up and the non-manifold check
dominate. The faces keep their planes and boxes only in a snapshot of one read-only
pass (`PolyhedralBoundedSolidFaceGeometry`); box tests may only skip pairs that cannot
touch.

## Limits

- One operation at a time per process (Java, C++, Turbo C++): the numeric context,
  the identifier namespace and the counters of edges and half-edges are static.
- About 3% of the operations with an operand turned by a tiny angle are rejected with
  a typed failure. None gives a wrong volume.
- Several passes are quadratic (see below); no model of thousands of faces has been
  measured.
- `validateStrict` accepts the empty solid; use `isEmptyResult`.
- No slicing operator (Sec. 14.9), no volume in production code (Sec. 13.3), no
  operation that returns several results at once, no curved faces.

## Future work

Every item keeps all decisions unless it says otherwise: the counts of the corpus and
the volumes must be the same to the last digit. Change Java first, then the ports.

1. **Baseline.** Add a slow test with N-sided cylinders (N = 64, 128, 256; one rotated
   0.37 rad about a skew axis) that checks the volume identities and bounds the ratio of
   times between sizes. Record the bowl and N = 512.
2. **Quadratic searches.**
   - `_PolyhedralBoundedSolidTopologicalValidator.validateTopologicalIntegrity` looks for
     the edge of each half-edge in the whole list: use its position in the list.
   - `cleanup` in `_PolyhedralBoundedSolidOperator` (`searchForEdge`, `searchForVertex`):
     use `contains`.
   - `findNonManifoldContact` in `_PolyhedralBoundedSolidSetOperator` compares all pairs
     of vertices and of edges: put the vertices in a grid with cells of one tolerance and
     look at the 27 neighbours; index the edges by their two vertices. Keep the all-pairs
     version as the oracle of a test with contacts across cell borders.
3. **Fewer validations.** `postProcessResult` runs the intermediate validation twice and
   the operand of a chain was already validated as a result. Run it once after the last
   edit; to skip a valid operand, the solid needs a counter that every Euler operator and
   every setter of a node advances.
4. **Planes kept in the faces**, valid for one value of that counter. Acceptance: after
   each Euler operator and each vertex move, the kept plane equals a new one.
5. **Point classification.** Cast the second and third ray only when the first passes
   within tolerance of an edge. This changes a decision: compare both on every pair of the
   fuzz families first.
6. **Concurrent operations.** Pass the numeric context and the identifier namespace in
   `_SetOperationContext` (and in the context of the splitter), count identifiers per
   solid, and remove the lock. Acceptance: the box and composite families run from 8
   threads give the same results as in one.
7. **Threads inside an operation**, after 6: only read-only work (validation of both
   operands, strict validation by face and by pair of faces). Failures are reported in the
   order of the serial pass and sums keep their order. Generate, connect and finish stay
   serial.
8. **Large models.** A spatial index for the edge/face pairs of generate and the face pairs
   of strict validation (`doc/agents/bvhPlan.md`), an index by identifier for the high-level
   operators, and a difference that takes a list of disjoint tools.
9. **Missing operators of the book.** Volume (Sec. 13.3; the formula is in the test
   oracle), slicing (Sec. 14.9), both results of one operation (Problem 15.7).

## References

- [MANT1986] M. Mantyla. "Boolean Operations of 2-Manifolds through Vertex Neighborhood
  Classification". ACM Transactions on Graphics 5(1), 1986.
- [MANT1988] M. Mantyla. "An Introduction to Solid Modeling". Computer Science Press, 1988.
- [EDEL1990] H. Edelsbrunner, E. Mucke. "Simulation of Simplicity". ACM Transactions on
  Graphics 9(1), 1990.

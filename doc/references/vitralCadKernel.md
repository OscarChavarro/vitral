# CAD Kernel Audit

Assessment of the polyhedral B-Rep kernel of Vitral against [MANT1988], M. Mantyla,
"An Introduction to Solid Modeling", Computer Science Press, 1988. It holds for the four
ports. How the kernel works, its contracts, its tests and its pending work are in
`doc/agents/polyhedralBoundedSolid.md`.

## 1) Scope and method

Paths are relative to `java/base/src/main/vsdk/toolkit/`:

- `environment/geometry/volume/polyhedralBoundedSolid`: solid, node classes, Euler
  operators, topology editing, validation, numeric policy, predicates.
- `environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators`: modeler
  façade, `slicing/`, `booleans/` (`intersection/`, `classification/`, `topology/`),
  `fallbacks/` (the identifier namespace), `construction/`, `fixtures/`.
- `common/dataStructures/CircularArrayList`: the container under every face, loop, edge,
  vertex and half-edge list.
- Tests: the same packages under `java/base/src/test/vsdk/toolkit/`.

Curved surfaces are outside the gap analysis. The evidence is the source code, the test
suite and two volume oracles that do not depend on the kernel: one for pairs of boxes and
splitting planes, the other for non-convex operands and chains of booleans.

## 2) MANT1988 baseline used for comparison

- Ch. 9–11: Euler operators and the half-edge structure give topological construction
  power; geometric correctness is a separate concern.
- Ch. 14: splitting must be closed, general and robust under numerical inaccuracy.
- Ch. 15: reduction → classify → connect → finish; coplanar and touching cases are central;
  2-manifolds are not closed under set operations, so the result may be a pseudomanifold
  (criterion 3′).

## 3) Assessment

### 3.1 B-Rep core

Strengths:
- Operator vocabulary and data model follow the book (`mvfs/kvfs`, `lmev/lkev`,
  `lmef/lkef`, `lkemr/lmekr`, `lkfmrh/lmfkrh`, `lringmv`).
- Euler operators, topology editing and validation are separate classes.
- The operators check their preconditions on entry and reject without side effects.
- `he.next()` and `he.previous()` are O(1).
- `PolyhedralBoundedSolidStructuralCopy` gives a linear structural copy (`scopy`) that keeps
  ids, list order and loop starts.

Weaknesses:
- Global id counters in the half-edge and edge classes.

### 3.2 Splitter (`slicing/_PolyhedralBoundedSolidSplitter`)

Strengths:
- Follows Program 14.1 (`splitGenerate`, `splitClassify`, `splitConnect`, `splitFinish`),
  with its state in a per-call context.
- General in the sense of Sec. 14.1: planes through vertices, edges and faces work, and
  sections pinched at a reflex vertex are divided into simple loops.
- The input is never modified or returned; each piece goes to the list of its side.
- `_PolyhedralBoundedSolidVertexNeighborhood` builds the neighbourhood of a vertex
  (Problem 15.4).

Weaknesses:
- A slicing-only variant (Sec. 14.9, Problem 14.3) does not exist.

### 3.3 Set operations (`booleans/`)

Strengths:
- Pipeline of Ch. 15 with no decision taken before it and no branch for a shape. The
  intersection curve is explicit: each ray knows the segment it belongs to. This is the main
  addition to the book, whose joining step sorts null edges, an order that is only enough
  on a plane.
- Correct on every family of the oracles: boxes, L, U, step and frame shapes, star prisms,
  solids made of cells of one grid; rotated, at three scales, with coplanar faces, in chains.
- The operands stay intact, failures are typed, and an empty result that the operands
  disprove is an error.

Weaknesses:
- A union touching only along an edge or at a vertex is rejected, by decision, instead of
  returning the pseudomanifold of criterion 3′.
- Two blocks sharing part of a face give a zero-volume lamina for ∩, by decision, not the
  regularised empty set.
- Inside the tolerance band the second operand is moved onto the planes of the first, so
  A ∪ B and B ∪ A can differ by that displacement.
- About 3% of the operations with an operand turned by a tiny angle are rejected.
- The numeric context, the id namespace and the id counters are global, so the public
  operations run one at a time.

### 3.4 Validation

Strengths:
- Two levels (`validateIntermediate`, `validateStrict`) with composed strategies; shells and
  adjusted Euler characteristic in `PolyhedralBoundedSolidTopologySummary`.
- Validation only reads. Repair is `PolyhedralBoundedSolidRepair`, on request.
- One numeric policy for all tolerances, scaled with the model.

Weaknesses:
- The empty solid passes `validateStrict`; `isEmptyResult` and the lost-solid check of
  `setOp` cover the case for callers.

### 3.5 Tests

Strengths:
- Independent volume oracles, seeded fuzz families with minimum counts, rigid-motion
  invariance, and contract tests.

Weaknesses:
- Many regression tests assert topology counts captured from the kernel's own output; they
  detect change, not error. Solids of many sides are checked by volume identities only.

## 4) Production readiness (curved surfaces excluded)

A robust research prototype, close to usable for polyhedral models built from boxes, prisms
and sweeps. What keeps it from production: one operation at a time, and no measurement on
models with thousands of faces.

## 5) MANT1988 problems backlog

| Problem | Evidence in code | Status | Still missing |
|---|---|---|---|
| 11.3 (`lkev`, `lkef`) | `PolyhedralBoundedSolidEulerOperators` | Implemented | — |
| 11.4 (`lmekr`) | same | Implemented | — |
| 11.5 (`lkimrh`, `lmikrh`) | aliases of `lkfmrh`/`lmfkrh` | Implemented | Argument checks |
| 12.2 (rotational sweep, endpoint on axis) | `rotationalSweepExtrudeWireAroundXAxis` | Implemented (baseline) | Strict-clean results at the poles |
| 12.3 (closed figure with edge on axis) | same | Partial | Formal constraints, corpus |
| 12.4 (`unsweep`) | — | Missing | The routine |
| 13.1 (face equation at origin) | Newell plane on the face | Implemented | — |
| 13.2 (`dropcoord`) | face projection | Implemented | — |
| 13.3 (`contfv`) | `testPointInside` | Implemented | — |
| 13.5 (ring moving) | `laringmv`, `clearRingSide` in `join` | Implemented | — |
| 13.6 (wide sector) | `_SetOperationNeighborhood`, `_PolyhedralBoundedSolidVertexNeighborhood` | Implemented | — |
| 13.3 text (volume) | only in the test oracle | Missing in production | A kernel utility |
| 14.1 (`bisector`) | operator base | Implemented | Near-colinear case |
| 14.2 (`cleanup`) | operator base | Implemented | Separate rebuild from repair |
| 14.3 (slicing) | — | Missing | Section polygons as output |
| 15.1 (containment) | whole shells in the finisher, non-intersecting classifier | Implemented | — |
| 15.2 (`maximize_faces`) | `maximizeFaces` | Implemented | Test for a face inside another |
| 15.3 (no recursion) | passes from vertices to faces in the intersector | Implemented | — |
| 15.4 (vertex/face classifier) | `_PolyhedralBoundedSolidSetNeighborhoodClassifier` | Implemented | — |
| 15.5 (`sectoroverlap`) | same; the contacts found by generate decide, not angles | Implemented | — |
| 15.6 (`revert`) | solid core | Implemented | — |
| 15.7 (both results at once) | — | Missing | The operation; the operand copy exists |
| 15.8 (2D set operations) | Weiler–Atherton clipper, separate from the kernel | Missing in the kernel | — |
| 15.9 (`A \ B` as `A ∩ reverse(B)`) | `AlgebraicIdentityRegressionTest` | Partial | Oracle-based laws |
| 16.1 (`printproperties`) | `PolyhedralBoundedSolidTopologySummary` | Implemented | — |
| 16.2 (`scopy`) | `PolyhedralBoundedSolidStructuralCopy` | Implemented | — |
| 16.4 (undo) | copy on entry in `setOp` and `split` | Partial | Operation log |

## 6) Notes for a reader of the book

What an implementation needs and the text leaves open or implicit:

- **Ch. 10–11.** The half-edge without edge of an empty loop, and the rule that an operator
  that removes the half-edge a vertex points to must redirect it.
- **Sec. 12.4.2, `loopglue`.** The start vertices of the two loops must coincide, which is not
  guaranteed after Ch. 15.
- **Sec. 13.2.** Tolerances must scale with the model. The distance to a plane is not the
  distance to a face: never move a vertex because of a plane unless it projects into the face.
- **Problem 13.5.** A ring belongs to the face whose outer loop contains it, but in the middle
  of the joining step the loops are not simple polygons, so containment does not always decide.
- **Sec. 15.4.** "No intersections found" means disjoint, contained, touching or identical.
- **Program 15.4.** The `cont == 1` branch calls `addsovv(v, f, BvsA)`; it must be `addsovf`.
- **Program 15.10.** The printed listing has lost lines around `if (nonopposite)`.
- **Sec. 15.7.** `ssortnulledges` is not defined. On a curve that is not planar the order must be
  the one along the curve.
- **Sec. 15.8.** Program 15.15 assumes two loops in every null face; check it. The operands are
  consumed: copy them first.

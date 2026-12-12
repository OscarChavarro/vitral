# Interior constraints for the polygon triangulators

Status: planned (2026-12-12). To be executed by an agent working in this
repository, in the four ports, cpp first.

## Motivation

RenderPark's discontinuity meshing radiosity (RenderPark
`doc/discontinuityMeshing.md`, after [LISC1993]) triangulates every patch
with its discontinuity segments as constraints: lines that must appear as
edges of the mesh, inside the polygon, without changing its interior. It
also needs some interior points to be vertices of the mesh (the corners of
the leaves of a hierarchical solution). The triangulators of
`environment/geometry/geometricProcessing/polygonTriangulation` cannot do
either today. This plan adds both, to all seven methods, in the four ports,
with unit tests and new cases in the `PolygonTriangulation` offline example.
It is a generic capability: nothing of radiosity enters VITRAL.

[LISC1993] Lischinski, D., Tampieri, F., Greenberg, D. P. "Combining
Hierarchical Radiosity and Discontinuity Meshing". SIGGRAPH 93, pp. 199-208.

## Current state (verified in cpp, 2026-12-12)

- `PolygonTriangulator::triangulate(const Polygon2D&)` is the only entry
  point. The interior of the polygon is defined by the even-odd rule.
- In the CGAL-based methods (`delaunay`, `conforming`, `gabriel`, `refined`,
  `optimized`), `_BoundaryExtractor::extract` inserts every loop edge as a
  constraint of an arrangement and keeps only the edges covered an odd
  number of times. A segment written as a two-vertex loop (A, B) is covered
  twice (A→B and B→A) and disappears; an isolated point (one-vertex loop) is
  inserted in the arrangement but never reaches the mesh. So there is no way
  to express an interior constraint, even if the internal
  `_ConstrainedTriangulation2::insertConstraint` supports it.
- `_MarkDomainInTriangulation` decides the domain from the constrained
  edges. Interior constraints inserted as they are would be taken as domain
  borders and break that marking.
- `earclipping` and `monotone` take simple contours only; the examples with
  contours that touch, cross or overlap are listed in
  `etc/polygons/monotoneExclusions.txt`.
- `PolygonTriangulation` gives vertices (input ones first, then added ones)
  and triangles. It does not tell which triangle edges lie on the boundary
  or on a constraint.

## Contract (additive; existing behavior unchanged)

1. New class `TriangulationConstraints` in package `polygonTriangulation`:
   an ordered list of segments and an ordered list of points, in the
   coordinates of the polygon. `addSegment(x0, y0, x1, y1)` and
   `addPoint(x, y)` return the index of what they add; getters give the
   counts and the values. Private attributes, getters, no `friend`
   (`AGENTS.md`).
2. `PolygonTriangulator` gets
   `triangulate(const Polygon2D& polygon, const TriangulationConstraints& constraints) const`.
   The existing `triangulate(polygon)` gives, with no constraints, exactly
   the result it gives today, vertex for vertex and triangle for triangle,
   in every method and every existing example (this is a gate, see below).
3. Semantics, the same for all methods:
   - The domain is still the even-odd interior of the polygon. Constraints
     never change it: a closed loop of segments inside the domain does not
     make a hole.
   - The parts of a segment outside the domain are ignored; points outside
     the domain are ignored. A segment is clipped where it crosses the
     boundary.
   - Every part of a segment inside the domain is a union of edges of the
     result. Segments that cross each other, or cross or touch the boundary,
     get a vertex at the crossing (an added vertex). Overlapping collinear
     segments share their edges. A zero-length segment is a point.
   - Every point inside the domain, or on its boundary, is a vertex of the
     result. A point on a segment or on the boundary splits it.
   - The methods that add vertices (`conforming`, `gabriel`, `refined`,
     `optimized`) may split a constraint segment, never cross it.
     `optimized` (Lloyd smoothing) does not move the vertices that lie on a
     constraint segment, nor the constraint points.
4. `PolygonTriangulation` additions:
   - Vertex order: the polygon vertices, loop by loop (unchanged), then the
     endpoints of the segments (2 per segment, in segment order) and the
     points (in order), then the added vertices. A constraint vertex at the
     position of an earlier vertex takes its index, as input vertices do
     today. `getSegmentVertexIndex(segment, end)` and
     `getPointVertexIndex(point)` give the index, or -1 for what lies
     outside the domain.
   - Edge provenance: `isTriangleEdgeOnBoundary(triangle, corner)` and
     `getTriangleEdgeSegment(triangle, corner)` (the edge from corner `i`
     to corner `i + 1`); the latter gives the index of the constraint
     segment the edge lies on, the lowest one when several overlap, or -1.
     Without this a caller cannot tell constraint edges apart (RenderPark
     needs it to keep value discontinuities along some of them).
5. Robustness: the CGAL-derived methods keep their exact predicates.
   `earclipping` and `monotone` keep their tolerances; nearly collinear and
   nearly coincident cases are part of the new examples.

## Implementation guidance (the agent decides the details)

- **CGAL-based methods.** Extract the boundary as now, build the mesh, then
  insert the clipped segments and the points as constraints in the same
  mesh (`buildMesh` receives them). Mark the domain from the boundary only:
  for example mark it before inserting the interior constraints and carry
  the mark to the faces they split, or let the flood fill cross constraints
  that are not boundary edges. `conforming` and `gabriel` treat interior
  constraints as subsegments for their splitting rules; `refined` treats
  them as subsegments for encroachment; `optimized` freezes their vertices.
  Follow the CGAL 6.3-beta1 behavior wherever CGAL already has it (CGAL
  supports interior constraints in all these algorithms), and record new
  names in `doc/cgalNameEquivalences.md`.
- **`earclipping` and `monotone`.** A shared preprocessing (in
  `basicTriangulationRoutines`, so that both use it) splits the domain into
  faces along the segments that cross a face from boundary to boundary; the
  dangling parts of segments and the isolated points become zero-width
  slits joined to the face boundary by a bridge, as ear clipping already
  does for holes. Each face is then triangulated by the method. The new
  constraint examples must not be added to `monotoneExclusions.txt`; if a
  category is impossible for a method, stop and ask the owner before
  excluding it, and record the reason in a new
  `etc/polygons/constraintExclusions.txt` read by the tests and `runAll.sh`.
- C++ code must keep compiling in `cpp/x86_64_smp_kernel` (no STL, the
  `java::` layer; see `AGENTS.md`).

## Example file format and new examples

Extend the `.polygon` format, backwards compatible: after the contours, two
optional sections,

```
segments N
x0 y0 x1 y1        (N lines)
points M
x y                (M lines)
```

in this order, each optional. Readers: the example's `PolygonReader`, the
tests' `PolygonTestFiles`, in all four ports. Existing files do not change.

New examples, numbered on from the last one (87 at the time of writing),
with their line in the README table:

| Case | Content |
|---|---|
| Crossing segment | Square split in two by a segment from side to side |
| Dangling segment | Segment from a side to the interior |
| Floating segment | Segment entirely inside |
| Crossing pair | Two segments crossing in an X |
| Partly outside | Segments that leave the polygon, one entirely outside |
| On the boundary | Segment overlapping a side, and one ending on a vertex |
| Points | Grid of interior points, one point on a side, one outside, one on a segment |
| Hole and segments | Polygon with a hole, segments ending on the hole and crossing it |
| Closed loop | Square of segments inside: it must not become a hole |
| T-junctions | Segment ending on another segment; repeated and zero-length segments |
| Fan | Many segments from one interior point (small angles) |
| Near degenerate | Nearly collinear segments, endpoints 1e-9 apart |
| Shadow pattern | Triangle with the umbra and penumbra lines of a box lit by a square source (a realistic discontinuity mesh, many crossings) |

Drawing: both panels show the segments and points in a distinct color; the
right panel highlights the constraint edges of the result. The text output
adds the constraint edges (`constrained edge #<triangle>.<corner>: <segment>`)
before the quality summary. `runAll.sh` and `index.html` need no new
algorithm; they cover the new examples. Regenerate the usage section with
`scripts/usageDocs.sh --refresh` only if an option is added.

## Unit tests (all four ports)

For every method and every constraint example (minus documented
exclusions):

1. Valid triangulation: counterclockwise triangles, no repeated edges, total
   area equal to the domain area (`PolygonMeasurer`).
2. Every part of every segment inside the domain is covered by result edges
   that report that segment; no triangle interior crosses a segment.
3. Every constraint point inside the domain is a vertex;
   `getPointVertexIndex` and `getSegmentVertexIndex` agree with positions.
4. `delaunay`: every edge that is neither boundary nor constraint is locally
   Delaunay. `refined`: its angle bound, except near small input angles and
   near constraint junctions with small angles. `optimized`: constraint
   vertices did not move.
5. Regression: for every existing example and method, the old entry point
   and the new one with empty constraints give identical vertices and
   triangles, and those equal the current output (the
   `output/<method>/*.txt` files of the example, regenerated before the
   change and compared after it).

## Order and gates

1. cpp (reference): contract, CGAL-based methods, shared preprocessing,
   `earclipping`, `monotone`, example, tests. Gate: `./scripts/compile.sh`
   (with the kernel), the unit tests, `runAll.sh` of the example with no
   failure, the regression of test 5, `scripts/usageDocs.sh --check`.
2. Java, then TypeScript, then Turbo C++, each from cpp: same files, same
   tests, same example cases. Gate per port: its build and test suite, and
   the text output of the example (`output/<method>/*.txt`) identical to the
   cpp one for every example, as for the existing cases. Turbo C++: C++98,
   8.3 file names (`turboc/scripts/map_to_83.py` and its mapping), 31-char
   identifiers.
3. Record completion here with the VITRAL revision. RenderPark takes the
   package into its VITRAL subset (`cpp/scripts/vitralSubset.txt`) from that
   revision.

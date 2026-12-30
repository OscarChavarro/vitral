# Constraints in the triangulation of polygons

`PolygonTriangulator` accepts segments and points that the triangles must respect
inside a polygon: discontinuity lines of the illumination [LISC1993], creases,
measured points. It is complete in the C++, Java, TypeScript and Turbo C++ ports,
with the same results.

## What exists

- `TriangulationConstraints`: `addSegment`, `addPoint`. It is the optional second
  argument of `PolygonTriangulator::triangulate`.
- `PolygonTriangulation` tells where each constraint is: `getSegmentVertexIndex`,
  `getPointVertexIndex` (-1 when it is outside), `getTriangleEdgeSegment`,
  `isTriangleEdgeOnBoundary`, `getInputVertexCount`, `getConstraintVertexCount`.
- All the methods accept them: `monotone`, `earclipping`, `delaunay`, `conforming`,
  `gabriel`, `refined` and `optimized`.
- The example `PolygonTriangulation` of `testsuite/OfflineExamples` reads them from the
  sections `segments N` and `points M` of the files of `etc/polygons` (examples 87 to
  99), and draws them.
- The names of the classes against those of CGAL are in
  [../cgalNameEquivalences.md](../cgalNameEquivalences.md), and the methods in
  [../references/polygonTriangulation.md](../references/polygonTriangulation.md).

### Contract

- The inside of the polygon is that of its contours, with the even-odd rule. A
  constraint never changes it: a closed ring of segments is not a hole.
- The parts of a constraint outside of the polygon are ignored.
- Constraints that cross get a vertex at the crossing. Those that overlap share their
  edges, and an edge reports the segment of the lowest index. A segment of no length
  is a point.
- Every segment inside is a chain of triangle edges, and every point a vertex. The
  methods that refine may divide a segment, but no triangle crosses it. `optimized`
  does not move the vertices of the constraints.
- Vertices are in this order: those of the polygon, those of the constraints (ends of
  the segments, then points), those added.
- Without constraints, or with an empty set, the result is exactly that of the
  triangulation of the polygon alone: that path does not go through the code of the
  constraints.

### Implementation

In the package `basicTriangulationRoutines` of the polygon triangulation:

| Class | Work |
|---|---|
| `_BoundaryExtractor` | Contours as edges, with the odd-count rule |
| `_ConstraintArrangement`, `_ConstraintPiece` | Cuts the constraints by the contours and between them, for `monotone` and `earclipping` |
| `_InteriorConstraints` | The constraints inside, for the methods over a constrained mesh |
| `_ConstrainedFaceTriangulator` | Triangulates each face that the constraints separate |
| `_ConstrainedMesh`, `_ConstrainedMeshTriangulator` | The constrained mesh of the other five methods |
| `_TriangulationBuilder` | Result and its indices |

- In the constrained mesh, the domain is marked from the edges of the contours only,
  because the constraints are edges of the same mesh.
- An edge belongs to a segment with a relative tolerance of 1e-12, since the crossings
  are rounded. Only constrained edges of the mesh are candidates.
- The four ports print the same text for the same file: compare it after a change. The
  tests are in the `base` module of each port.

## Limits

- `monotone` and `earclipping` only respect the segments that separate faces. They
  ignore those with a loose end, those that float inside a face, and the points alone.
  The examples where this happens are listed in `etc/polygons/constraintExclusions.txt`;
  `monotoneExclusions.txt` has the polygons that `monotone` does not take.
- Two segments almost parallel and very near (1e-9) along their length make `gabriel`,
  `refined` and `optimized` divide without a practical end. The caller must join them
  before.

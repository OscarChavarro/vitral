#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_BoundaryExtractor.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_ConstrainedTriangulationPlus2.h"

// Keeps, for every edge, the number of contour edges that overlap on it.
typedef _ConstrainedTriangulationPlus2<_ConstrainedMesh> Arrangement;

static void insertContours(const Polygon2D& polygon, Arrangement& arrangement)
{
    for (long i = 0; i < polygon.getLoops().size(); ++i) {
        const java::ArrayList<Vertex2D>& loop = polygon.getLoops().get(i)->getVertices();
        java::ArrayList<Arrangement::VertexHandle> handles;
        for (long j = 0; j < loop.size(); ++j) {
            handles.add(arrangement.insert(Vector2Dd(loop.get(j).getX(), loop.get(j).getY())));
        }
        for (long j = 0; j < handles.size(); ++j) {
            const Arrangement::VertexHandle next = handles.get((j + 1) % handles.size());
            if (handles.get(j) != next) {
                arrangement.insertConstraint(handles.get(j), next);
            }
        }
    }
}

// An edge covered by an even number of contour edges does not separate the
// interior from the exterior.
static bool isBoundary(const Arrangement& arrangement, const Arrangement::Edge& edge)
{
    if (!arrangement.isConstrained(edge)) {
        return false;
    }
    const Arrangement::VertexHandle a = edge.getFirst()->vertex(Arrangement::ccw(edge.getSecond()));
    const Arrangement::VertexHandle b = edge.getFirst()->vertex(Arrangement::cw(edge.getSecond()));
    return arrangement.numberOfEnclosingConstraints(a, b) % 2 == 1;
}

java::ArrayList<_BoundaryEdge> _BoundaryExtractor::extract(const Polygon2D& polygon)
{
    java::ArrayList<_BoundaryEdge> boundary;
    Arrangement arrangement;
    insertContours(polygon, arrangement);
    if (arrangement.dimension() < 2) {
        return boundary;
    }
    for (const Arrangement::Edge& edge : arrangement.finiteEdges()) {
        if (isBoundary(arrangement, edge)) {
            boundary.add(_BoundaryEdge{
                edge.getFirst()->vertex(Arrangement::ccw(edge.getSecond()))->point(),
                edge.getFirst()->vertex(Arrangement::cw(edge.getSecond()))->point()});
        }
    }
    return boundary;
}

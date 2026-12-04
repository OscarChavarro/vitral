#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_ConstrainedMesh.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarConstructions.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarTriangle.h"

void insertBoundary(const ArrayList<_BoundaryEdge>& boundary, double edgeLength, _ConstrainedMesh& mesh)
{
    for (long edge = 0; edge < boundary.size(); ++edge) {
        const Vector2Dd& a = boundary.get(edge).start;
        const Vector2Dd& b = boundary.get(edge).end;
        int pieces = 1;
        if (edgeLength > 0.0) {
            const double length = Math::sqrt(_PlanarConstructions::squaredDistance(a, b));
            pieces = Math::max(1, (int)Math::round(length / edgeLength));
        }
        _ConstrainedMesh::VertexHandle previous = mesh.insert(a);
        for (int i = 1; i <= pieces; ++i) {
            const double t = (double)i / pieces;
            Vector2Dd point(a.x + t * (b.x - a.x), a.y + t * (b.y - a.y));
            if (i == pieces) {
                point = b;
            }
            const _ConstrainedMesh::VertexHandle current = mesh.insert(point);
            if (current != previous) {
                mesh.insertConstraint(previous, current);
            }
            previous = current;
        }
    }
}

double signedArea(const _ConstrainedMesh& mesh, _ConstrainedMesh::FaceHandle face)
{
    const _PlanarTriangle triangle = mesh.triangle(face);
    return _PlanarConstructions::signedArea(
        triangle.corners[0], triangle.corners[1], triangle.corners[2]);
}

double interiorArea(const _ConstrainedMesh& mesh)
{
    double area = 0.0;
    _Triangulation2::FiniteFaceHandles faces = mesh.finiteFaceHandles();
    _Triangulation2::FiniteFaceHandleIterator end = faces.end();
    for (_Triangulation2::FiniteFaceHandleIterator it = faces.begin(); it != end; ++it) {
        const _ConstrainedMesh::FaceHandle face = *it;
        if (face->isInDomain()) {
            area += signedArea(mesh, face);
        }
    }
    return area;
}

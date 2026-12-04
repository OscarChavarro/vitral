#include "java/util/TreeMap.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_BoundaryExtractor.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_ConstrainedMeshTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_PlanarPointKey.h"

PolygonTriangulation _ConstrainedMeshTriangulator::exportInterior(const Polygon2D& polygon,
    const _ConstrainedMesh& mesh)
{
    PolygonTriangulation result(polygon);
    // Vertices with the same position share the index of the first one.
    TreeMap<_PlanarPointKey, int> indices;
    for (long i = 0; i < result.getVertexCount(); ++i) {
        const Vector2Dd& vertex = result.getVertex(i);
        indices.putIfAbsent(_PlanarPointKey(vertex.x, vertex.y), (int)i);
    }

    _Triangulation2::FiniteFaceHandles faces = mesh.finiteFaceHandles();
    _Triangulation2::FiniteFaceHandleIterator end = faces.end();
    for (_Triangulation2::FiniteFaceHandleIterator it = faces.begin(); it != end; ++it) {
        const _ConstrainedMesh::FaceHandle face = *it;
        if (!face->isInDomain()) {
            continue;
        }
        int triangle[3];
        for (int j = 0; j < 3; ++j) {
            const Vector2Dd& point = face->vertex(j)->point();
            const int nextIndex = (int)result.getVertexCount();
            triangle[j] = indices.putIfAbsent(_PlanarPointKey(point.x, point.y), nextIndex);
            if (triangle[j] == nextIndex) {
                result.addVertex(point);
            }
        }
        result.addTriangle(triangle[0], triangle[1], triangle[2]);
    }
    return result;
}

PolygonTriangulation _ConstrainedMeshTriangulator::triangulate(const Polygon2D& polygon) const
{
    const ArrayList<_BoundaryEdge> boundary(_BoundaryExtractor::extract(polygon));
    _ConstrainedMesh mesh;
    if (!boundary.isEmpty()) {
        buildMesh(boundary, mesh);
    }
    return exportInterior(polygon, mesh);
}

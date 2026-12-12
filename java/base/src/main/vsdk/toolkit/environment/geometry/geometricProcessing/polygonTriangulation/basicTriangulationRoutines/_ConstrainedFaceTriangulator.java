package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines;

import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.PolygonTriangulation;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.PolygonTriangulator;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.TriangulationConstraints;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;

/**
Constraints for the methods that only triangulate polygons: the interior is divided in faces
along the segments (see `_ConstraintArrangement`), and the method triangulates each face. Parts
of segments that do not separate two faces, and points inside of a face, are ignored.
*/
public class _ConstrainedFaceTriangulator {
    public static PolygonTriangulation triangulate(PolygonTriangulator method, Polygon2D polygon,
        TriangulationConstraints constraints) {
        _ConstraintArrangement arrangement = new _ConstraintArrangement(polygon, constraints);
        _TriangulationBuilder builder = new _TriangulationBuilder(polygon, constraints, arrangement);
        for (int face = 0; face < arrangement.getFaceCount(); ++face) {
            Polygon2D facePolygon = new Polygon2D();
            arrangement.buildFacePolygon(face, facePolygon);
            PolygonTriangulation part = method.triangulate(facePolygon);
            for (int triangle = 0; triangle < part.getTriangleCount(); ++triangle) {
                builder.addTriangle(part.getTriangleVertex(triangle, 0), part.getTriangleVertex(triangle, 1),
                    part.getTriangleVertex(triangle, 2));
            }
        }
        return builder.build(arrangement.getPieces());
    }
}

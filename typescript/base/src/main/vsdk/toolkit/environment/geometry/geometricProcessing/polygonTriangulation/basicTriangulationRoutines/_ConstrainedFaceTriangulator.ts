import { Polygon2D } from "../../../surface/polygon/Polygon2D.js";
import type { PolygonTriangulation } from "../PolygonTriangulation.js";
import type { PolygonTriangulator } from "../PolygonTriangulator.js";
import type { TriangulationConstraints } from "../TriangulationConstraints.js";
import { _ConstraintArrangement } from "./_ConstraintArrangement.js";
import { _TriangulationBuilder } from "./_TriangulationBuilder.js";

/**
Constraints for the methods that only triangulate polygons: the interior is divided in faces
along the segments (see `_ConstraintArrangement`), and the method triangulates each face. Parts
of segments that do not separate two faces, and points inside of a face, are ignored.
*/
export class _ConstrainedFaceTriangulator {
    private constructor() {}

    public static triangulate(
        method: PolygonTriangulator,
        polygon: Polygon2D,
        constraints: TriangulationConstraints,
    ): PolygonTriangulation {
        const arrangement = new _ConstraintArrangement(polygon, constraints);
        const builder = new _TriangulationBuilder(polygon, constraints, arrangement);
        for (let face = 0; face < arrangement.getFaceCount(); ++face) {
            const facePolygon = new Polygon2D();
            arrangement.buildFacePolygon(face, facePolygon);
            const part = method.triangulate(facePolygon);
            for (let triangle = 0; triangle < part.getTriangleCount(); ++triangle) {
                builder.addTriangle(
                    part.getTriangleVertex(triangle, 0),
                    part.getTriangleVertex(triangle, 1),
                    part.getTriangleVertex(triangle, 2),
                );
            }
        }
        return builder.build(arrangement.getPieces());
    }
}

import { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import type { Polygon2D } from "../../../surface/polygon/Polygon2D.js";
import { _BoundaryEdge } from "./_BoundaryEdge.js";
import { _ConstrainedTriangulationPlus2 } from "./constrainedDelaunay/_ConstrainedTriangulationPlus2.js";
import type { _DelaunayMeshFaceBase2 } from "./constrainedDelaunay/_DelaunayMeshFaceBase2.js";
import type { _DelaunayMeshVertexBase2 } from "./constrainedDelaunay/_DelaunayMeshVertexBase2.js";
import type { _HandlePair } from "./triangulationDataStructure/_HandlePair.js";
import { _TriangulationCwCcw2 } from "./triangulationDataStructure/_TriangulationCwCcw2.js";

type Edge = _HandlePair<_DelaunayMeshFaceBase2, number>;

/**
Finds the edges that separate the interior of a polygon, defined by the even-odd
rule, from its exterior. Contours that cross or overlap are split where they do.

The arrangement of the contours keeps, for every edge, the number of contour edges
that overlap on it.
*/
export class _BoundaryExtractor {
    private constructor() {}

    private static insertContours(polygon: Polygon2D, arrangement: _ConstrainedTriangulationPlus2): void {
        /// BORROW: element of `polygon.getLoops()`; valid in this function
        for (const contourRef of polygon.getLoops()) {
            const loop = contourRef.getVertices();
            const handles: _DelaunayMeshVertexBase2[] = [];
            for (const vertex of loop) {
                handles.push(arrangement.insert(new Vector2Dd(vertex.getX(), vertex.getY())));
            }
            for (let j = 0; j < handles.length; ++j) {
                const next = handles[(j + 1) % handles.length]!;
                if (handles[j] !== next) {
                    arrangement.insertConstraint(handles[j]!, next);
                }
            }
        }
    }

    /**
    An edge covered by an even number of contour edges does not separate the
    interior from the exterior.
    */
    private static isBoundary(arrangement: _ConstrainedTriangulationPlus2, edge: Edge): boolean {
        if (!arrangement.isConstrained(edge)) {
            return false;
        }
        const a = edge.getFirst()!.vertex(_TriangulationCwCcw2.ccw(edge.getSecond()!));
        const b = edge.getFirst()!.vertex(_TriangulationCwCcw2.cw(edge.getSecond()!));
        return arrangement.numberOfEnclosingConstraints(a, b) % 2 === 1;
    }

    /** Empty if the polygon has no interior. */
    public static extract(polygon: Polygon2D): _BoundaryEdge[] {
        const boundary: _BoundaryEdge[] = [];
        const arrangement = new _ConstrainedTriangulationPlus2();
        _BoundaryExtractor.insertContours(polygon, arrangement);
        if (arrangement.dimension() < 2) {
            return boundary;
        }
        for (const edge of arrangement.finiteEdges()) {
            if (_BoundaryExtractor.isBoundary(arrangement, edge)) {
                boundary.push(
                    new _BoundaryEdge(
                        edge.getFirst()!.vertex(_TriangulationCwCcw2.ccw(edge.getSecond()!)).point(),
                        edge.getFirst()!.vertex(_TriangulationCwCcw2.cw(edge.getSecond()!)).point(),
                    ),
                );
            }
        }
        return boundary;
    }
}

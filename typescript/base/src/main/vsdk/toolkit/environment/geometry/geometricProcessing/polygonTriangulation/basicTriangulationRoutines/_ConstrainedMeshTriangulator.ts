import { TreeMap } from "../../../../../../../java/util/TreeMap.js";
import type { Polygon2D } from "../../../surface/polygon/Polygon2D.js";
import { PolygonTriangulation } from "../PolygonTriangulation.js";
import type { PolygonTriangulator } from "../PolygonTriangulator.js";
import type { _BoundaryEdge } from "./_BoundaryEdge.js";
import { _BoundaryExtractor } from "./_BoundaryExtractor.js";
import { _ConstrainedMesh } from "./_ConstrainedMesh.js";
import { _PlanarPointKey } from "./_PlanarPointKey.js";

/**
What the methods based on a constrained Delaunay triangulation have in common.
They support any polygon: its interior is defined by the even-odd rule, so holes,
islands and contours that cross or overlap are allowed. Vertices are added where
contours cross. The classification of holes of Polygon2D is not used.
*/
export abstract class _ConstrainedMeshTriangulator implements PolygonTriangulator {
    public triangulate(polygon: Polygon2D): PolygonTriangulation {
        const boundary = _BoundaryExtractor.extract(polygon);
        const mesh = new _ConstrainedMesh();
        if (boundary.length > 0) {
            this.buildMesh(boundary, mesh);
        }
        return _ConstrainedMeshTriangulator.exportInterior(polygon, mesh);
    }

    /**
    Triangulates the region enclosed by the boundary, which is not empty, and marks
    its faces as being in the domain. The mesh is new.
    */
    protected abstract buildMesh(boundary: readonly _BoundaryEdge[], mesh: _ConstrainedMesh): void;

    private static exportInterior(polygon: Polygon2D, mesh: _ConstrainedMesh): PolygonTriangulation {
        const result = new PolygonTriangulation(polygon);
        // Vertices with the same position share the index of the first one.
        const indices = new TreeMap<_PlanarPointKey, number>();
        for (let i = 0; i < result.getVertexCount(); ++i) {
            const vertex = result.getVertex(i);
            indices.putIfAbsent(new _PlanarPointKey(vertex.x, vertex.y), i);
        }

        for (const face of mesh.finiteFaceHandles()) {
            if (!face.isInDomain()) {
                continue;
            }
            const triangle: number[] = [];
            for (let i = 0; i < 3; ++i) {
                const point = face.vertex(i).point();
                const nextIndex = result.getVertexCount();
                const index = indices.putIfAbsent(new _PlanarPointKey(point.x, point.y), nextIndex) ?? nextIndex;
                triangle.push(index);
                if (index === nextIndex) {
                    result.addVertex(point);
                }
            }
            result.addTriangle(triangle[0]!, triangle[1]!, triangle[2]!);
        }
        return result;
    }
}

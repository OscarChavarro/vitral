import { Math } from "../../../../../../../java/lang/Math.js";
import { Vector2Dd } from "../../../../../common/linealAlgebra/Vector2Dd.js";
import type { _BoundaryEdge } from "./_BoundaryEdge.js";
import { _ConstrainedDelaunayTriangulation2 } from "./constrainedDelaunay/_ConstrainedDelaunayTriangulation2.js";
import type { _DelaunayMeshFaceBase2 } from "./constrainedDelaunay/_DelaunayMeshFaceBase2.js";
import { _PlanarConstructions } from "./planar/_PlanarConstructions.js";

/**
Triangulation shared by all the algorithms, and the operations on it that do
not belong to any of them.
*/
export class _ConstrainedMesh extends _ConstrainedDelaunayTriangulation2 {
    /**
    Splits long boundary edges into equal pieces close to the desired length.
    Edges are not split when the length is zero.
    */
    public static insertBoundary(boundary: readonly _BoundaryEdge[], edgeLength: number, mesh: _ConstrainedMesh): void {
        for (const edge of boundary) {
            const a = edge.start;
            const b = edge.end;
            let pieces = 1;
            if (edgeLength > 0.0) {
                const length = Math.sqrt(_PlanarConstructions.squaredDistance(a, b));
                pieces = Math.max(1, Math.round(length / edgeLength) | 0);
            }
            let previous = mesh.insert(a);
            for (let i = 1; i <= pieces; ++i) {
                const t = i / pieces;
                const point = i === pieces ? b : new Vector2Dd(a.x + t * (b.x - a.x), a.y + t * (b.y - a.y));
                const current = mesh.insert(point);
                if (current !== previous) {
                    mesh.insertConstraint(previous, current);
                }
                previous = current;
            }
        }
    }

    public static signedArea(mesh: _ConstrainedMesh, face: _DelaunayMeshFaceBase2): number {
        const triangle = mesh.triangle(face);
        return _PlanarConstructions.signedArea(triangle.corners[0], triangle.corners[1], triangle.corners[2]);
    }

    public static interiorArea(mesh: _ConstrainedMesh): number {
        let area = 0.0;
        for (const face of mesh.finiteFaceHandles()) {
            if (face.isInDomain()) {
                area += _ConstrainedMesh.signedArea(mesh, face);
            }
        }
        return area;
    }
}

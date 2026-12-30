import { Math } from "../../../../../../../java/lang/Math.js";
import { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import type { _BoundaryEdge } from "./_BoundaryEdge.js";
import type { _InteriorConstraints } from "./_InteriorConstraints.js";
import { _ConstrainedDelaunayTriangulation2 } from "./constrainedDelaunay/_ConstrainedDelaunayTriangulation2.js";
import type { _DelaunayMeshFaceBase2 } from "./constrainedDelaunay/_DelaunayMeshFaceBase2.js";
import { _MarkDomainInTriangulation } from "./constrainedDelaunay/_MarkDomainInTriangulation.js";
import { _PlanarConstructions } from "./planar/_PlanarConstructions.js";
import { _PlanarPredicates } from "./planar/_PlanarPredicates.js";
import { _HandleMap } from "./triangulationDataStructure/_HandleMap.js";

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
            const a = edge.getStart();
            const b = edge.getEnd();
            let pieces = 1;
            if (edgeLength > 0.0) {
                const length = Math.sqrt(_PlanarConstructions.squaredDistance(a, b));
                pieces = Math.max(1, Math.round(length / edgeLength) | 0);
            }
            let previous = mesh.insert(a);
            for (let i = 1; i <= pieces; ++i) {
                const t = i / pieces;
                const point =
                    i === pieces ? b : new Vector2Dd(a.x() + t * (b.x() - a.x()), a.y() + t * (b.y() - a.y()));
                const current = mesh.insert(point);
                if (current !== previous) {
                    mesh.insertConstraint(previous, current);
                }
                previous = current;
            }
        }
    }

    /** Inserts the edges as constraints, divided as `insertBoundary` does, and the points as vertices. */
    public static insertInteriorConstraints(
        interior: _InteriorConstraints,
        edgeLength: number,
        mesh: _ConstrainedMesh,
    ): void {
        _ConstrainedMesh.insertBoundary(interior.getEdges(), edgeLength, mesh);
        for (const point of interior.getPoints()) {
            mesh.insert(point);
        }
    }

    /** Even-odd rule, with the crossings of a horizontal ray to the right of the point. */
    private static isInside(boundary: readonly _BoundaryEdge[], point: Vector2Dd): boolean {
        let inside = false;
        /// BORROW: element of `boundary`; valid in this function
        for (const edgeRef of boundary) {
            const a = edgeRef.getStart();
            const b = edgeRef.getEnd();
            if (a.y() > point.y() !== b.y() > point.y()) {
                const side = _PlanarPredicates.orientation(a, b, point);
                if ((b.y() > a.y() && side > 0) || (b.y() < a.y() && side < 0)) {
                    inside = !inside;
                }
            }
        }
        return inside;
    }

    private static markRegionsInDomain(boundary: readonly _BoundaryEdge[], mesh: _ConstrainedMesh): void {
        for (const face of mesh.allFaceHandles()) {
            face.setInDomain(false);
        }
        const visited = new _HandleMap<_DelaunayMeshFaceBase2, boolean>(() => false);
        for (const start of mesh.finiteFaceHandles()) {
            if (visited.get(start)) {
                continue;
            }
            visited.set(start, true);
            const region: _DelaunayMeshFaceBase2[] = [];
            const pending: _DelaunayMeshFaceBase2[] = [];
            pending.push(start);
            let isUnbounded = false;
            let largest = start;
            while (pending.length > 0) {
                const face = pending.pop()!;
                region.push(face);
                if (_ConstrainedMesh.signedArea(mesh, face) > _ConstrainedMesh.signedArea(mesh, largest)) {
                    largest = face;
                }
                for (let i = 0; i < 3; ++i) {
                    const neighbor = face.neighbor(i);
                    if (face.isConstrained(i)) {
                        continue;
                    }
                    if (mesh.isInfinite(neighbor)) {
                        isUnbounded = true;
                    } else if (!visited.get(neighbor)) {
                        visited.set(neighbor, true);
                        pending.push(neighbor);
                    }
                }
            }
            if (
                isUnbounded ||
                !_ConstrainedMesh.isInside(
                    boundary,
                    _PlanarConstructions.centroid(
                        largest.vertex(0).point(),
                        largest.vertex(1).point(),
                        largest.vertex(2).point(),
                    ),
                )
            ) {
                continue;
            }
            for (const face of region) {
                face.setInDomain(true);
            }
        }
    }

    /**
    Marks the faces of the region enclosed by the boundary as being in the domain. Without interior
    constraints every constrained edge is on the boundary, and the even-odd rule decides. With them,
    the faces are grouped in regions separated by constrained edges, and a point of each region is
    tested against the boundary.
    */
    public static markDomain(
        boundary: readonly _BoundaryEdge[],
        interior: _InteriorConstraints,
        mesh: _ConstrainedMesh,
    ): void {
        if (interior.isEmpty()) {
            _MarkDomainInTriangulation.markDomainInTriangulation(mesh);
        } else {
            _ConstrainedMesh.markRegionsInDomain(boundary, mesh);
        }
    }

    public static signedArea(mesh: _ConstrainedMesh, face: _DelaunayMeshFaceBase2): number {
        const triangle = mesh.triangle(face);
        return _PlanarConstructions.signedArea(
            triangle.getCorners()[0],
            triangle.getCorners()[1],
            triangle.getCorners()[2],
        );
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

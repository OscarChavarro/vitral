//= References:                                                             =
//= [MANT1986] Mantyla Martti. "Boolean Operations of 2-Manifolds through   =
//=     Vertex Neighborhood Classification". ACM Transactions on Graphics,  =
//=     Vol. 5, No. 1, January 1986, pp. 1-29.                              =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

import { ArrayList } from "../../../../../../../../java/util/ArrayList.js";
import { Vector3Dd } from "../../../../../../mathCore/linealAlgebra/Vector3Dd.js";
import { InfinitePlane } from "../../../../surface/InfinitePlane.js";
import { _PolyhedralBoundedSolidFace } from "../../../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.js";
import { _PolyhedralBoundedSolidHalfEdge } from "../../../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.js";
import { _PolyhedralBoundedSolidVertex } from "../../../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.js";
import { SolidOperationFailedException } from "../../SolidOperationFailedException.js";

/**
Neighborhood of a point of the boundary of a solid ([MANT1988] Sec. 14.5 and
15.6): the sectors of the faces around a vertex, or the whole turn of a face
around a point of its interior.

<p>The neighborhood of a vertex is walked as `he.mirrorHalfEdge().next()`
does: sector `i` is the corner of the face of `spokes[i]` at the vertex, and
spoke `i` comes after it. Seen from outside the solid the walk is clockwise.
A sector is measured counterclockwise from its own spoke: its angle is the
one to the previous spoke, up to a whole turn, so wide corners need no
division. A point inside a face has one sector of a whole turn and no
spokes.</p>
*/
export class _SetOperationNeighborhood {
    private readonly position: Vector3Dd;

    /** The face, for a point inside it; null for a vertex. */
    /// ARENA: face of the solid's `polygonsList`; released with the solid
    private readonly faceRef: _PolyhedralBoundedSolidFace | null;

    /** Half-edges that start at the vertex, in walking order. */
    /// ARENA: half-edges of the operand solid; released with that solid
    private readonly spokes: ArrayList<_PolyhedralBoundedSolidHalfEdge> =
        new ArrayList<_PolyhedralBoundedSolidHalfEdge>();

    /** From the vertex to the other end of each spoke (not normalized). */
    private readonly spokeVectors: ArrayList<Vector3Dd> = new ArrayList<Vector3Dd>();

    /** Unit outward normal of each sector. */
    private readonly normals: ArrayList<Vector3Dd> = new ArrayList<Vector3Dd>();

    /** Unit direction from which each sector is measured, and its angle. */
    private readonly references: ArrayList<Vector3Dd> = new ArrayList<Vector3Dd>();
    private readonly angles: ArrayList<number> = new ArrayList<number>();

    /** Neighborhood of a vertex. */
    /// BORROW: `vertexRef`: valid during the call
    public constructor(
        vertexRef: _PolyhedralBoundedSolidVertex,
        faceNormals: Map<_PolyhedralBoundedSolidFace, Vector3Dd>,
    );
    /** Neighborhood of a point inside a face. */
    /// ARENA: `faceRef`: face of the solid's `polygonsList`; released with the solid
    public constructor(
        faceRef: _PolyhedralBoundedSolidFace,
        faceNormals: Map<_PolyhedralBoundedSolidFace, Vector3Dd>,
        position: Vector3Dd,
    );
    public constructor(
        center: _PolyhedralBoundedSolidVertex | _PolyhedralBoundedSolidFace,
        faceNormals: Map<_PolyhedralBoundedSolidFace, Vector3Dd>,
        position?: Vector3Dd,
    ) {
        if (position === undefined) {
            /// BORROW: parameter `center`; valid in this function
            const vertexRef = center as _PolyhedralBoundedSolidVertex;
            /// BORROW: result of `_PolyhedralBoundedSolidVertex.getEmanatingHalfEdge`, result of
            /// `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
            let heRef: _PolyhedralBoundedSolidHalfEdge = vertexRef.getEmanatingHalfEdge()!;
            let i: number;

            this.position = vertexRef.getPosition();
            this.faceRef = null;
            do {
                this.spokes.add(heRef);
                this.spokeVectors.add(_SetOperationNeighborhood.vectorOf(heRef));
                this.normals.add(
                    _SetOperationNeighborhood.unitNormal(heRef.getParentLoop().getParentFace(), faceNormals),
                );
                heRef = heRef.mirrorHalfEdge()!.next()!;
            } while (heRef !== vertexRef.getEmanatingHalfEdge());

            for (i = 0; i < this.spokes.size(); i++) {
                let own: Vector3Dd = _SetOperationNeighborhood.onPlane(this.spokeVectors.get(i), this.normals.get(i));
                let previous: Vector3Dd = this.spokeVectors.get(this.previousSpoke(i));
                this.references.add(own);
                let angle = _SetOperationNeighborhood.angleFrom(own, this.normals.get(i), previous);
                this.angles.add(angle > 0.0 ? angle : 2.0 * Math.PI);
            }
        } else {
            /// BORROW: parameter `center`; valid in this function
            const faceRef = center as _PolyhedralBoundedSolidFace;
            let normal: Vector3Dd = _SetOperationNeighborhood.unitNormal(faceRef, faceNormals);
            let axis: Vector3Dd = Math.abs(normal.x()) < 0.7 ? new Vector3Dd(1, 0, 0) : new Vector3Dd(0, 1, 0);

            this.position = position;
            this.faceRef = faceRef;
            this.normals.add(normal);
            this.references.add(_SetOperationNeighborhood.onPlane(axis, normal));
            this.angles.add(2.0 * Math.PI);
        }
    }

    /** From the start of the half-edge to its end. */
    /// BORROW: `heRef`: valid during the call
    public static vectorOf(heRef: _PolyhedralBoundedSolidHalfEdge): Vector3Dd {
        return heRef.next()!.getStartingVertex().getPosition().subtract(heRef.getStartingVertex().getPosition());
    }

    /// ARENA: `faceRef`: face of the solid's `polygonsList`; released with the solid
    private static unitNormal(
        faceRef: _PolyhedralBoundedSolidFace,
        faceNormals: Map<_PolyhedralBoundedSolidFace, Vector3Dd>,
    ): Vector3Dd {
        let normal = faceNormals.get(faceRef) ?? null;

        if (normal === null) {
            /// OWN: released at the end of this function
            let plane: InfinitePlane = faceRef.getContainingPlane()!;
            if (plane === null) {
                throw new SolidOperationFailedException(
                    "Boolean operation found face " + faceRef.getId() + " without a plane at a contact point",
                );
            }
            normal = new Vector3Dd(plane.getNormal()).normalized();
            faceNormals.set(faceRef, normal);
        }
        return normal;
    }

    private static onPlane(v: Vector3Dd, normal: Vector3Dd): Vector3Dd {
        return v.subtract(normal.multiply(v.dotProduct(normal))).normalized();
    }

    /** Counterclockwise angle about `normal`, in [0, 2 pi). */
    private static angleFrom(reference: Vector3Dd, normal: Vector3Dd, v: Vector3Dd): number {
        let angle = Math.atan2(normal.crossProduct(reference).dotProduct(v), reference.dotProduct(v));

        return angle < 0.0 ? angle + 2.0 * Math.PI : angle;
    }

    public numberOfSectors(): number {
        return this.normals.size();
    }

    public previousSpoke(i: number): number {
        return i === 0 ? this.spokes.size() - 1 : i - 1;
    }

    public nextSector(i: number): number {
        return i === this.normals.size() - 1 ? 0 : i + 1;
    }

    /// ARENA (return): face of the solid's `polygonsList`; released with the solid
    public faceOfSector(i: number): _PolyhedralBoundedSolidFace {
        return this.faceRef !== null ? this.faceRef : this.spokes.get(i).getParentLoop().getParentFace();
    }

    /// ARENA (return): vertex of the solid's `verticesList`; released with the solid
    public spokeEnd(i: number): _PolyhedralBoundedSolidVertex {
        return this.spokes.get(i).next()!.getStartingVertex();
    }

    public angleOfSector(sector: number): number {
        return this.angles.get(sector);
    }

    /** Angle of `direction` in the sector, as it is measured. */
    public angleInSector(sector: number, direction: Vector3Dd): number {
        return _SetOperationNeighborhood.angleFrom(this.references.get(sector), this.normals.get(sector), direction);
    }

    /**
    True when a direction that lies on the plane of the sector and along
    none of its spokes is inside the sector.
    */
    public sectorContains(sector: number, direction: Vector3Dd): boolean {
        let angle = this.angleInSector(sector, direction);

        return this.faceRef !== null || (angle > 0.0 && angle < this.angles.get(sector));
    }

    /** Unit direction at a fraction of the angle of the sector. */
    public directionInSector(sector: number, fraction: number): Vector3Dd {
        let u: Vector3Dd = this.references.get(sector);
        let v: Vector3Dd = this.normals.get(sector).crossProduct(u);
        let angle = fraction * this.angles.get(sector);

        return u.multiply(Math.cos(angle)).add(v.multiply(Math.sin(angle)));
    }

    /**
    True when `direction`, which is not on the surface of this
    neighborhood, points into the solid. The arc from the direction to a
    point inside a sector is followed up to the first sector it meets; the
    side from which it gets there is the answer.
    */
    public pointsInside(direction: Vector3Dd): boolean {
        let i: number;
        let j: number;

        if (this.faceRef !== null) {
            return direction.dotProduct(this.normals.get(0)) < 0.0;
        }
        let bestMargin = -1.0;
        let inside = false;
        for (i = 0; i < this.normals.size(); i++) {
            let target: Vector3Dd = this.directionInSector(i, 0.4142);
            let arc: Vector3Dd = direction.crossProduct(target);
            if (arc.length() < 1.0e-6) {
                continue;
            }
            arc = arc.normalized();
            let nearest = _SetOperationNeighborhood.angleFrom(direction, arc, target);
            let margin = Math.abs(direction.dotProduct(this.normals.get(i)));
            let answer = direction.dotProduct(this.normals.get(i)) < 0.0;
            for (j = 0; j < this.normals.size(); j++) {
                let hit: Vector3Dd = arc.crossProduct(this.normals.get(j));
                if (j === i || hit.length() < 1.0e-9) {
                    continue;
                }
                hit = hit.normalized();
                let t = _SetOperationNeighborhood.angleFrom(direction, arc, hit);
                if (t > Math.PI) {
                    hit = hit.multiply(-1.0);
                    t = t - Math.PI;
                }
                if (t >= nearest || !this.sectorContains(j, hit)) {
                    continue;
                }
                nearest = t;
                margin = Math.min(Math.abs(direction.dotProduct(this.normals.get(j))), this.distanceToSpokes(hit));
                answer = direction.dotProduct(this.normals.get(j)) < 0.0;
            }
            if (margin > bestMargin) {
                bestMargin = margin;
                inside = answer;
            }
        }
        return inside;
    }

    private distanceToSpokes(direction: Vector3Dd): number {
        let best = 2.0;
        let i: number;

        for (i = 0; i < this.spokeVectors.size(); i++) {
            best = Math.min(best, Vector3Dd.distance(direction, new Vector3Dd(this.spokeVectors.get(i)).normalized()));
        }
        return best;
    }

    public getPosition(): Vector3Dd {
        return this.position;
    }

    /// ARENA (return): face of the solid's `polygonsList`; released with the solid
    public getFace(): _PolyhedralBoundedSolidFace | null {
        return this.faceRef;
    }

    public getSpokes(): ArrayList<_PolyhedralBoundedSolidHalfEdge> {
        return this.spokes;
    }

    public getSpokeVectors(): ArrayList<Vector3Dd> {
        return this.spokeVectors;
    }

    public getNormals(): ArrayList<Vector3Dd> {
        return this.normals;
    }
}

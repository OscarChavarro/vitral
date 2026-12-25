import { Double } from "../../../../../../../../java/lang/Double.js";
import { Vector3Dd } from "../../../../../../common/linealAlgebra/Vector3Dd.js";
import { PolyhedralBoundedSolid } from "../../../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidEulerOperators } from "../../../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.js";
import {
    PolyhedralBoundedSolidNumericPolicy,
    ToleranceContext,
} from "../../../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.js";
import { _PolyhedralBoundedSolidFace } from "../../../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.js";
import { _PolyhedralBoundedSolidHalfEdge } from "../../../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.js";
import { _PolyhedralBoundedSolidLoop } from "../../../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.js";

/**
Divides one face of a solid in triangles with Euler operators, without new
vertices. It is for faces whose vertices are not on one plane: everything
is decided on their projection along the mean normal of the face. The rings
are joined to the outer loop with an edge first, and then the ears are cut
off one by one.
*/
export class _PolyhedralBoundedSolidFaceTriangulator {
    private readonly solid: PolyhedralBoundedSolid;
    private readonly face: _PolyhedralBoundedSolidFace;
    private readonly numericContext: ToleranceContext;
    private readonly normal: Vector3Dd | null;

    private constructor(solid: PolyhedralBoundedSolid, face: _PolyhedralBoundedSolidFace) {
        this.solid = solid;
        this.face = face;
        this.numericContext = PolyhedralBoundedSolidNumericPolicy.forFace(face);
        this.normal = _PolyhedralBoundedSolidFaceTriangulator.meanNormal(face.getBoundariesList().get(0)!);
    }

    /**
    Divides the face.
    @return the number of faces added; the face may keep more than three
    vertices when its boundary crosses itself in the projection
    */
    public static triangulate(solid: PolyhedralBoundedSolid, face: _PolyhedralBoundedSolidFace): number {
        let triangulator: _PolyhedralBoundedSolidFaceTriangulator = new _PolyhedralBoundedSolidFaceTriangulator(
            solid,
            face,
        );

        if (triangulator.normal === null || !triangulator.joinRings()) {
            return 0;
        }
        return triangulator.cutEars();
    }

    /** Unit vector of the area of the loop (Newell), null without area. */
    private static meanNormal(loop: _PolyhedralBoundedSolidLoop): Vector3Dd | null {
        let origin: Vector3Dd = loop.getBoundaryStartHalfEdge()!.getStartingVertex().getPosition();
        let area: Vector3Dd = new Vector3Dd(0, 0, 0);
        let he: _PolyhedralBoundedSolidHalfEdge = loop.getBoundaryStartHalfEdge()!;

        do {
            area = area.add(
                _PolyhedralBoundedSolidFaceTriangulator
                    .position(he)
                    .subtract(origin)
                    .crossProduct(_PolyhedralBoundedSolidFaceTriangulator.position(he.next()!).subtract(origin)),
            );
            he = he.next()!;
        } while (he !== loop.getBoundaryStartHalfEdge());
        return area.length() > 0.0 ? area.multiply(1.0 / area.length()) : null;
    }

    private static position(he: _PolyhedralBoundedSolidHalfEdge): Vector3Dd {
        return he.getStartingVertex().getPosition();
    }

    /** Twice the area of the projected triangle, positive on the left. */
    private turn(a: Vector3Dd, b: Vector3Dd, c: Vector3Dd): number {
        return b.subtract(a).crossProduct(c.subtract(a)).dotProduct(this.normal!);
    }

    //= Rings ================================================================

    /** Joins each ring with the outer loop by the shortest free segment. */
    private joinRings(): boolean {
        while (this.face.getBoundariesList().size() > 1) {
            let bestOuter: _PolyhedralBoundedSolidHalfEdge | null = null;
            let bestInner: _PolyhedralBoundedSolidHalfEdge | null = null;
            let best = Double.MAX_VALUE;
            let outerLoop: _PolyhedralBoundedSolidLoop = this.face.getBoundariesList().get(0)!;
            let i: number;
            let j: number;
            let k: number;

            for (i = 1; i < this.face.getBoundariesList().size(); i++) {
                let ring: _PolyhedralBoundedSolidLoop = this.face.getBoundariesList().get(i)!;
                for (j = 0; j < outerLoop.getHalfEdgesList().size(); j++) {
                    for (k = 0; k < ring.getHalfEdgesList().size(); k++) {
                        let outer: _PolyhedralBoundedSolidHalfEdge = outerLoop.getHalfEdgesList().get(j)!;
                        let inner: _PolyhedralBoundedSolidHalfEdge = ring.getHalfEdgesList().get(k)!;
                        let length = _PolyhedralBoundedSolidFaceTriangulator
                            .position(outer)
                            .subtract(_PolyhedralBoundedSolidFaceTriangulator.position(inner))
                            .length();
                        if (
                            length < best &&
                            this.pointsInside(outer, _PolyhedralBoundedSolidFaceTriangulator.position(inner)) &&
                            this.isFree(outer, inner)
                        ) {
                            best = length;
                            bestOuter = outer;
                            bestInner = inner;
                        }
                    }
                }
            }
            if (bestOuter === null) {
                return false;
            }
            PolyhedralBoundedSolidEulerOperators.lmekr(this.solid, bestOuter, bestInner!);
        }
        return true;
    }

    /** True when `target` is in the angle of the loop at the start of `he`. */
    private pointsInside(he: _PolyhedralBoundedSolidHalfEdge, target: Vector3Dd): boolean {
        let before: Vector3Dd = _PolyhedralBoundedSolidFaceTriangulator.position(he.previous()!);
        let corner: Vector3Dd = _PolyhedralBoundedSolidFaceTriangulator.position(he);
        let after: Vector3Dd = _PolyhedralBoundedSolidFaceTriangulator.position(he.next()!);
        let leftOfAfter = this.turn(corner, after, target) > 0.0;
        let leftOfBefore = this.turn(before, corner, target) > 0.0;

        return this.turn(before, corner, after) >= 0.0 ? leftOfAfter && leftOfBefore : leftOfAfter || leftOfBefore;
    }

    /** True when no edge of the face touches the segment between two ends. */
    private isFree(outer: _PolyhedralBoundedSolidHalfEdge, inner: _PolyhedralBoundedSolidHalfEdge): boolean {
        let a: Vector3Dd = _PolyhedralBoundedSolidFaceTriangulator.position(outer);
        let b: Vector3Dd = _PolyhedralBoundedSolidFaceTriangulator.position(inner);
        let i: number;
        let j: number;

        for (i = 0; i < this.face.getBoundariesList().size(); i++) {
            let loop: _PolyhedralBoundedSolidLoop = this.face.getBoundariesList().get(i)!;
            for (j = 0; j < loop.getHalfEdgesList().size(); j++) {
                let he: _PolyhedralBoundedSolidHalfEdge = loop.getHalfEdgesList().get(j)!;
                if (
                    _PolyhedralBoundedSolidFaceTriangulator.isEnd(he, outer, inner) ||
                    _PolyhedralBoundedSolidFaceTriangulator.isEnd(he.next()!, outer, inner)
                ) {
                    continue;
                }
                let c: Vector3Dd = _PolyhedralBoundedSolidFaceTriangulator.position(he);
                let d: Vector3Dd = _PolyhedralBoundedSolidFaceTriangulator.position(he.next()!);
                if (this.turn(a, b, c) * this.turn(a, b, d) <= 0.0 && this.turn(c, d, a) * this.turn(c, d, b) <= 0.0) {
                    return false;
                }
            }
        }
        return true;
    }

    private static isEnd(
        he: _PolyhedralBoundedSolidHalfEdge,
        outer: _PolyhedralBoundedSolidHalfEdge,
        inner: _PolyhedralBoundedSolidHalfEdge,
    ): boolean {
        return (
            he.getStartingVertex() === outer.getStartingVertex() || he.getStartingVertex() === inner.getStartingVertex()
        );
    }

    //= Ears =================================================================

    private cutEars(): number {
        let start: _PolyhedralBoundedSolidHalfEdge = this.face.getBoundariesList().get(0)!.getBoundaryStartHalfEdge()!;
        let added = 0;

        while (start.getParentLoop().getHalfEdgesList().size() > 3) {
            let ear = this.findEar(start);
            if (ear === null) {
                return added;
            }
            let next: _PolyhedralBoundedSolidHalfEdge = ear.next()!;
            if (
                PolyhedralBoundedSolidEulerOperators.lmef(
                    this.solid,
                    next,
                    ear.previous(),
                    this.solid.getMaxFaceId() + 1,
                ) === null
            ) {
                return added;
            }
            added++;
            start = next;
        }
        return added;
    }

    /**
    The first ear whose triangle has well separated sides, or else the one
    with the widest angle. The triangle of an ear is inside the face.
    */
    private findEar(start: _PolyhedralBoundedSolidHalfEdge): _PolyhedralBoundedSolidHalfEdge | null {
        let he: _PolyhedralBoundedSolidHalfEdge = start;
        let best: _PolyhedralBoundedSolidHalfEdge | null = null;
        let bestSine = 0.0;

        do {
            let sine = this.sineOfEar(he);
            if (sine > bestSine && this.isEmpty(he)) {
                if (sine > this.numericContext.unitVectorTolerance() * 10.0) {
                    return he;
                }
                bestSine = sine;
                best = he;
            }
            he = he.next()!;
        } while (he !== start);
        return best;
    }

    /** Sine of the smallest angle of the ear, 0 when it is not convex. */
    private sineOfEar(he: _PolyhedralBoundedSolidHalfEdge): number {
        let a: Vector3Dd = _PolyhedralBoundedSolidFaceTriangulator.position(he.previous()!);
        let b: Vector3Dd = _PolyhedralBoundedSolidFaceTriangulator.position(he);
        let c: Vector3Dd = _PolyhedralBoundedSolidFaceTriangulator.position(he.next()!);
        let area = this.turn(a, b, c);
        let ab = b.subtract(a).length();
        let bc = c.subtract(b).length();
        let ca = a.subtract(c).length();

        if (
            area <= 0.0 ||
            ab <= this.numericContext.epsilon() ||
            bc <= this.numericContext.epsilon() ||
            ca <= this.numericContext.epsilon()
        ) {
            return 0.0;
        }
        return area / Math.max(ab * bc, Math.max(bc * ca, ca * ab));
    }

    /** True when no other vertex of the loop is in the triangle. */
    private isEmpty(ear: _PolyhedralBoundedSolidHalfEdge): boolean {
        let previous: _PolyhedralBoundedSolidHalfEdge = ear.previous()!;
        let next: _PolyhedralBoundedSolidHalfEdge = ear.next()!;
        let he: _PolyhedralBoundedSolidHalfEdge = next.next()!;

        for (; he !== previous; he = he.next()!) {
            if (
                he.getStartingVertex() !== previous.getStartingVertex() &&
                he.getStartingVertex() !== ear.getStartingVertex() &&
                he.getStartingVertex() !== next.getStartingVertex() &&
                this.isLeftOrOn(previous, ear, he) &&
                this.isLeftOrOn(ear, next, he) &&
                this.isLeftOrOn(next, previous, he)
            ) {
                return false;
            }
        }
        return true;
    }

    private isLeftOrOn(
        a: _PolyhedralBoundedSolidHalfEdge,
        b: _PolyhedralBoundedSolidHalfEdge,
        p: _PolyhedralBoundedSolidHalfEdge,
    ): boolean {
        return (
            this.turn(
                _PolyhedralBoundedSolidFaceTriangulator.position(a),
                _PolyhedralBoundedSolidFaceTriangulator.position(b),
                _PolyhedralBoundedSolidFaceTriangulator.position(p),
            ) >=
            -this.numericContext.epsilon() *
                _PolyhedralBoundedSolidFaceTriangulator
                    .position(b)
                    .subtract(_PolyhedralBoundedSolidFaceTriangulator.position(a))
                    .length()
        );
    }
}

import { Double } from "../../../../../../../../java/lang/Double.js";
import { Vector3Dd } from "../../../../../../mathCore/linealAlgebra/Vector3Dd.js";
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
    /// BORROW: solid of the caller, edited in place; must outlive this object
    private readonly solidRef: PolyhedralBoundedSolid;
    /// ARENA: face of the solid's `polygonsList`; released with the solid
    private readonly faceRef: _PolyhedralBoundedSolidFace;
    private readonly numericContext: ToleranceContext;
    private readonly normal: Vector3Dd | null;

    /// ARENA: `faceRef`: face of the solid's `polygonsList`; released with the solid
    /// BORROW: `solidRef`: solid of the caller, read or edited in place
    private constructor(solidRef: PolyhedralBoundedSolid, faceRef: _PolyhedralBoundedSolidFace) {
        this.solidRef = solidRef;
        this.faceRef = faceRef;
        this.numericContext = PolyhedralBoundedSolidNumericPolicy.forFace(faceRef);
        this.normal = _PolyhedralBoundedSolidFaceTriangulator.meanNormal(faceRef.getBoundariesList().get(0)!);
    }

    /**
    Divides the face.
    @return the number of faces added; the face may keep more than three
    vertices when its boundary crosses itself in the projection
    */
    /// ARENA: `faceRef`: face of the solid's `polygonsList`; released with the solid
    /// BORROW: `solidRef`: solid of the caller, read or edited in place
    public static triangulate(solidRef: PolyhedralBoundedSolid, faceRef: _PolyhedralBoundedSolidFace): number {
        let triangulator: _PolyhedralBoundedSolidFaceTriangulator = new _PolyhedralBoundedSolidFaceTriangulator(
            solidRef,
            faceRef,
        );

        if (triangulator.normal === null || !triangulator.joinRings()) {
            return 0;
        }
        return triangulator.cutEars();
    }

    /** Unit vector of the area of the loop (Newell), null without area. */
    /// BORROW: `loopRef`: valid during the call
    private static meanNormal(loopRef: _PolyhedralBoundedSolidLoop): Vector3Dd | null {
        let origin: Vector3Dd = loopRef.getBoundaryStartHalfEdge()!.getStartingVertex().getPosition();
        let area: Vector3Dd = new Vector3Dd(0, 0, 0);
        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`, result of
        /// `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
        let heRef: _PolyhedralBoundedSolidHalfEdge = loopRef.getBoundaryStartHalfEdge()!;

        do {
            area = area.add(
                _PolyhedralBoundedSolidFaceTriangulator
                    .position(heRef)
                    .subtract(origin)
                    .crossProduct(_PolyhedralBoundedSolidFaceTriangulator.position(heRef.next()!).subtract(origin)),
            );
            heRef = heRef.next()!;
        } while (heRef !== loopRef.getBoundaryStartHalfEdge());
        return area.length() > 0.0 ? area.multiply(1.0 / area.length()) : null;
    }

    /// BORROW: `heRef`: valid during the call
    private static position(heRef: _PolyhedralBoundedSolidHalfEdge): Vector3Dd {
        return heRef.getStartingVertex().getPosition();
    }

    /** Twice the area of the projected triangle, positive on the left. */
    private turn(a: Vector3Dd, b: Vector3Dd, c: Vector3Dd): number {
        return b.subtract(a).crossProduct(c.subtract(a)).dotProduct(this.normal!);
    }

    //= Rings ================================================================

    /** Joins each ring with the outer loop by the shortest free segment. */
    private joinRings(): boolean {
        while (this.faceRef.getBoundariesList().size() > 1) {
            /// BORROW: `outerRef`; valid in this function
            let bestOuterRef: _PolyhedralBoundedSolidHalfEdge | null = null;
            /// BORROW: `innerRef`; valid in this function
            let bestInnerRef: _PolyhedralBoundedSolidHalfEdge | null = null;
            let best = Double.MAX_VALUE;
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            let outerLoopRef: _PolyhedralBoundedSolidLoop = this.faceRef.getBoundariesList().get(0)!;
            let i: number;
            let j: number;
            let k: number;

            for (i = 1; i < this.faceRef.getBoundariesList().size(); i++) {
                /// BORROW: result of `CircularArrayList.get`; valid in this function
                let ringRef: _PolyhedralBoundedSolidLoop = this.faceRef.getBoundariesList().get(i)!;
                for (j = 0; j < outerLoopRef.getHalfEdgesList().size(); j++) {
                    for (k = 0; k < ringRef.getHalfEdgesList().size(); k++) {
                        /// BORROW: result of `CircularArrayList.get`; valid in this function
                        let outerRef: _PolyhedralBoundedSolidHalfEdge = outerLoopRef.getHalfEdgesList().get(j)!;
                        /// BORROW: result of `CircularArrayList.get`; valid in this function
                        let innerRef: _PolyhedralBoundedSolidHalfEdge = ringRef.getHalfEdgesList().get(k)!;
                        let length = _PolyhedralBoundedSolidFaceTriangulator
                            .position(outerRef)
                            .subtract(_PolyhedralBoundedSolidFaceTriangulator.position(innerRef))
                            .length();
                        if (
                            length < best &&
                            this.pointsInside(outerRef, _PolyhedralBoundedSolidFaceTriangulator.position(innerRef)) &&
                            this.isFree(outerRef, innerRef)
                        ) {
                            best = length;
                            bestOuterRef = outerRef;
                            bestInnerRef = innerRef;
                        }
                    }
                }
            }
            if (bestOuterRef === null) {
                return false;
            }
            PolyhedralBoundedSolidEulerOperators.lmekr(this.solidRef, bestOuterRef, bestInnerRef!);
        }
        return true;
    }

    /** True when `target` is in the angle of the loop at the start of `heRef`. */
    /// BORROW: `heRef`: valid during the call
    private pointsInside(heRef: _PolyhedralBoundedSolidHalfEdge, target: Vector3Dd): boolean {
        let before: Vector3Dd = _PolyhedralBoundedSolidFaceTriangulator.position(heRef.previous()!);
        let corner: Vector3Dd = _PolyhedralBoundedSolidFaceTriangulator.position(heRef);
        let after: Vector3Dd = _PolyhedralBoundedSolidFaceTriangulator.position(heRef.next()!);
        let leftOfAfter = this.turn(corner, after, target) > 0.0;
        let leftOfBefore = this.turn(before, corner, target) > 0.0;

        return this.turn(before, corner, after) >= 0.0 ? leftOfAfter && leftOfBefore : leftOfAfter || leftOfBefore;
    }

    /** True when no edge of the face touches the segment between two ends. */
    /// BORROW: `outerRef`, `innerRef`: valid during the call
    private isFree(outerRef: _PolyhedralBoundedSolidHalfEdge, innerRef: _PolyhedralBoundedSolidHalfEdge): boolean {
        let a: Vector3Dd = _PolyhedralBoundedSolidFaceTriangulator.position(outerRef);
        let b: Vector3Dd = _PolyhedralBoundedSolidFaceTriangulator.position(innerRef);
        let i: number;
        let j: number;

        for (i = 0; i < this.faceRef.getBoundariesList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            let loopRef: _PolyhedralBoundedSolidLoop = this.faceRef.getBoundariesList().get(i)!;
            for (j = 0; j < loopRef.getHalfEdgesList().size(); j++) {
                /// BORROW: result of `CircularArrayList.get`; valid in this function
                let heRef: _PolyhedralBoundedSolidHalfEdge = loopRef.getHalfEdgesList().get(j)!;
                if (
                    _PolyhedralBoundedSolidFaceTriangulator.isEnd(heRef, outerRef, innerRef) ||
                    _PolyhedralBoundedSolidFaceTriangulator.isEnd(heRef.next()!, outerRef, innerRef)
                ) {
                    continue;
                }
                let c: Vector3Dd = _PolyhedralBoundedSolidFaceTriangulator.position(heRef);
                let d: Vector3Dd = _PolyhedralBoundedSolidFaceTriangulator.position(heRef.next()!);
                if (this.turn(a, b, c) * this.turn(a, b, d) <= 0.0 && this.turn(c, d, a) * this.turn(c, d, b) <= 0.0) {
                    return false;
                }
            }
        }
        return true;
    }

    /// BORROW: `heRef`, `outerRef`, `innerRef`: valid during the call
    private static isEnd(
        heRef: _PolyhedralBoundedSolidHalfEdge,
        outerRef: _PolyhedralBoundedSolidHalfEdge,
        innerRef: _PolyhedralBoundedSolidHalfEdge,
    ): boolean {
        return (
            heRef.getStartingVertex() === outerRef.getStartingVertex() ||
            heRef.getStartingVertex() === innerRef.getStartingVertex()
        );
    }

    //= Ears =================================================================

    private cutEars(): number {
        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`, `nextRef`; valid in this function
        let startRef: _PolyhedralBoundedSolidHalfEdge = this.faceRef
            .getBoundariesList()
            .get(0)!
            .getBoundaryStartHalfEdge()!;
        let added = 0;

        while (startRef.getParentLoop().getHalfEdgesList().size() > 3) {
            /// BORROW: result of `_PolyhedralBoundedSolidFaceTriangulator.findEar`; valid in this function
            let earRef = this.findEar(startRef);
            if (earRef === null) {
                return added;
            }
            /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
            let nextRef: _PolyhedralBoundedSolidHalfEdge = earRef.next()!;
            if (
                PolyhedralBoundedSolidEulerOperators.lmef(
                    this.solidRef,
                    nextRef,
                    earRef.previous(),
                    this.solidRef.getMaxFaceId() + 1,
                ) === null
            ) {
                return added;
            }
            added++;
            startRef = nextRef;
        }
        return added;
    }

    /**
    The first ear whose triangle has well separated sides, or else the one
    with the widest angle. The triangle of an ear is inside the face.
    */
    /// ARENA: `startRef`: half-edge of the `halfEdgesList` of its loop; released with the solid
    private findEar(startRef: _PolyhedralBoundedSolidHalfEdge): _PolyhedralBoundedSolidHalfEdge | null {
        /// BORROW: parameter `startRef`, result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
        let heRef: _PolyhedralBoundedSolidHalfEdge = startRef;
        /// BORROW: `heRef`; valid in this function
        let bestRef: _PolyhedralBoundedSolidHalfEdge | null = null;
        let bestSine = 0.0;

        do {
            let sine = this.sineOfEar(heRef);
            if (sine > bestSine && this.isEmpty(heRef)) {
                if (sine > this.numericContext.unitVectorTolerance() * 10.0) {
                    return heRef;
                }
                bestSine = sine;
                bestRef = heRef;
            }
            heRef = heRef.next()!;
        } while (heRef !== startRef);
        return bestRef;
    }

    /** Sine of the smallest angle of the ear, 0 when it is not convex. */
    /// BORROW: `heRef`: valid during the call
    private sineOfEar(heRef: _PolyhedralBoundedSolidHalfEdge): number {
        let a: Vector3Dd = _PolyhedralBoundedSolidFaceTriangulator.position(heRef.previous()!);
        let b: Vector3Dd = _PolyhedralBoundedSolidFaceTriangulator.position(heRef);
        let c: Vector3Dd = _PolyhedralBoundedSolidFaceTriangulator.position(heRef.next()!);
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
    /// BORROW: `earRef`: valid during the call
    private isEmpty(earRef: _PolyhedralBoundedSolidHalfEdge): boolean {
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.previous`; valid in this function
        let previousRef: _PolyhedralBoundedSolidHalfEdge = earRef.previous()!;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
        let nextRef: _PolyhedralBoundedSolidHalfEdge = earRef.next()!;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
        let heRef: _PolyhedralBoundedSolidHalfEdge = nextRef.next()!;

        for (; heRef !== previousRef; heRef = heRef.next()!) {
            if (
                heRef.getStartingVertex() !== previousRef.getStartingVertex() &&
                heRef.getStartingVertex() !== earRef.getStartingVertex() &&
                heRef.getStartingVertex() !== nextRef.getStartingVertex() &&
                this.isLeftOrOn(previousRef, earRef, heRef) &&
                this.isLeftOrOn(earRef, nextRef, heRef) &&
                this.isLeftOrOn(nextRef, previousRef, heRef)
            ) {
                return false;
            }
        }
        return true;
    }

    /// BORROW: `aRef`, `bRef`, `pRef`: valid during the call
    private isLeftOrOn(
        aRef: _PolyhedralBoundedSolidHalfEdge,
        bRef: _PolyhedralBoundedSolidHalfEdge,
        pRef: _PolyhedralBoundedSolidHalfEdge,
    ): boolean {
        return (
            this.turn(
                _PolyhedralBoundedSolidFaceTriangulator.position(aRef),
                _PolyhedralBoundedSolidFaceTriangulator.position(bRef),
                _PolyhedralBoundedSolidFaceTriangulator.position(pRef),
            ) >=
            -this.numericContext.epsilon() *
                _PolyhedralBoundedSolidFaceTriangulator
                    .position(bRef)
                    .subtract(_PolyhedralBoundedSolidFaceTriangulator.position(aRef))
                    .length()
        );
    }
}

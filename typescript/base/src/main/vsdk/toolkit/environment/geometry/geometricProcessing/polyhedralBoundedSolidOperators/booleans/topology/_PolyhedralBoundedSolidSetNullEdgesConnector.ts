//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

import { ArrayList } from "../../../../../../../../java/util/ArrayList.js";
import { Vector3Dd } from "../../../../../../mathCore/linealAlgebra/Vector3Dd.js";
import { PolyhedralBoundedSolid } from "../../../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidEulerOperators } from "../../../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.js";
import { _PolyhedralBoundedSolidEdge } from "../../../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.js";
import { _PolyhedralBoundedSolidFace } from "../../../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.js";
import { _PolyhedralBoundedSolidHalfEdge } from "../../../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.js";
import { SolidOperationFailedException } from "../../SolidOperationFailedException.js";
import { _PolyhedralBoundedSolidOperator } from "../../_PolyhedralBoundedSolidOperator.js";
import { _SetOperationContext } from "../_SetOperationContext.js";
import { _SetOperationCurveRay } from "../classification/_SetOperationCurveRay.js";

/**
Connect stage of the set operations (big phase 3, [MANT1988] Sec. 15.7):
joins the null edges along the intersection curve on both solids and cuts
them, which leaves one null face on each solid for every closed curve.

<p>Program 15.14 of the book finds the neighbours of a null edge by looking
for loose ends in the same face, in the order of the sorted null edges. Here
each end knows the segment of the curve it belongs to (an edge of one of the
solids, or the line of two faces that cross), so its neighbour is the other
end of that segment.</p>
*/
export class _PolyhedralBoundedSolidSetNullEdgesConnector extends _PolyhedralBoundedSolidOperator {
    private static readonly A = _SetOperationCurveRay.A;
    private static readonly B = _SetOperationCurveRay.B;

    /** Java keeps it in a `ThreadLocal`; this runtime is single-threaded. */
    private static lastLooseEndCount = 0;

    private constructor() {
        super();
    }

    /**
    Ends of the intersection curve without a neighbour in the last connect
    of the calling thread (always 0 when it did not fail).
    */
    public static getLastLooseEndCount(): number {
        return _PolyhedralBoundedSolidSetNullEdgesConnector.lastLooseEndCount;
    }

    /**
    Joins and cuts all the null edges of `ctx`, and fills `ctx.sonfa` and
    `ctx.sonfb` with the null faces: those with the same index belong to the
    same closed curve.
    @throws SolidOperationFailedException when the curve is not closed
    */
    public static connect(ctx: _SetOperationContext): void {
        let rays: ArrayList<_SetOperationCurveRay> = _PolyhedralBoundedSolidSetNullEdgesConnector.sortedBySegment(
            ctx.getRays(),
        );
        let loose: ArrayList<_SetOperationCurveRay> = new ArrayList<_SetOperationCurveRay>();
        let joined: ArrayList<_SetOperationCurveRay> = new ArrayList<_SetOperationCurveRay>();
        let i: number;

        ctx.setSonfa(new ArrayList<_PolyhedralBoundedSolidFace>());
        ctx.setSonfb(new ArrayList<_PolyhedralBoundedSolidFace>());

        i = 0;
        while (i < rays.size()) {
            if (
                i + 1 < rays.size() &&
                _PolyhedralBoundedSolidSetNullEdgesConnector.areEndsOfASegment(rays.get(i), rays.get(i + 1))
            ) {
                joined.add(rays.get(i));
                joined.add(rays.get(i + 1));
                i += 2;
            } else {
                loose.add(rays.get(i));
                i++;
            }
        }
        _PolyhedralBoundedSolidSetNullEdgesConnector.lastLooseEndCount = loose.size();
        if (!loose.isEmpty()) {
            // [MANT1988] Program 15.14: connect ends with every null edge
            // joined. A loose end means that a crossing was missed, and the
            // null faces would describe only part of the result.
            throw new SolidOperationFailedException(
                "Boolean operation could not close the intersection curve: " +
                    loose.size() +
                    " of " +
                    rays.size() +
                    " ends are loose, the " +
                    "first one at " +
                    loose.get(0).getPosition(),
            );
        }
        for (i = 0; i < joined.size(); i += 2) {
            _PolyhedralBoundedSolidSetNullEdgesConnector.joinOn(
                _PolyhedralBoundedSolidSetNullEdgesConnector.A,
                joined.get(i),
                joined.get(i + 1),
            );
            _PolyhedralBoundedSolidSetNullEdgesConnector.joinOn(
                _PolyhedralBoundedSolidSetNullEdgesConnector.B,
                joined.get(i),
                joined.get(i + 1),
            );
        }
        for (i = 0; i < ctx.getSonea()!.size(); i++) {
            _PolyhedralBoundedSolidSetNullEdgesConnector.cut(ctx.getSonea()!.get(i), ctx.getSonfa()!);
            _PolyhedralBoundedSolidSetNullEdgesConnector.cut(ctx.getSoneb()!.get(i), ctx.getSonfb()!);
            if (ctx.getSonfa()!.size() !== ctx.getSonfb()!.size()) {
                throw new SolidOperationFailedException(
                    "Boolean operation: the intersection curve closes on " +
                        "one solid only, at " +
                        ctx
                            .getRays()
                            .get(2 * i)
                            .getPosition(),
                );
            }
        }
    }

    //= Segments of the curve ==============================================

    /**
    The rays grouped by segment. Two faces can cross along several segments
    of one line: their rays are ordered along it.
    */
    private static sortedBySegment(rays: ArrayList<_SetOperationCurveRay>): ArrayList<_SetOperationCurveRay> {
        let sorted: ArrayList<_SetOperationCurveRay> = new ArrayList<_SetOperationCurveRay>(rays);

        sorted.sort({ compare: _PolyhedralBoundedSolidSetNullEdgesConnector.compareSegments });
        return sorted;
    }

    /// BORROW: `rRef`, `sRef`: valid during the call
    private static compareSegments(rRef: _SetOperationCurveRay, sRef: _SetOperationCurveRay): number {
        if (rRef.getSegmentKind() !== sRef.getSegmentKind()) {
            return rRef.getSegmentKind() < sRef.getSegmentKind() ? -1 : 1;
        }
        if (rRef.getSegmentId1() !== sRef.getSegmentId1()) {
            return rRef.getSegmentId1() < sRef.getSegmentId1() ? -1 : 1;
        }
        if (rRef.getSegmentId2() !== sRef.getSegmentId2()) {
            return rRef.getSegmentId2() < sRef.getSegmentId2() ? -1 : 1;
        }
        // Same line: along the greater component of its direction
        let axis = _PolyhedralBoundedSolidSetNullEdgesConnector.greatestComponent(rRef.getDirection());
        let order =
            _PolyhedralBoundedSolidSetNullEdgesConnector.component(rRef.getPosition(), axis) -
            _PolyhedralBoundedSolidSetNullEdgesConnector.component(sRef.getPosition(), axis);
        if (rRef.getPosition() === sRef.getPosition()) {
            // Two rays of one point: first the one that comes from behind
            order =
                _PolyhedralBoundedSolidSetNullEdgesConnector.component(rRef.getDirection(), axis) -
                _PolyhedralBoundedSolidSetNullEdgesConnector.component(sRef.getDirection(), axis);
        }
        return order < 0.0 ? -1 : order > 0.0 ? 1 : 0;
    }

    private static greatestComponent(v: Vector3Dd): number {
        let x = Math.abs(v.x());
        let y = Math.abs(v.y());
        let z = Math.abs(v.z());

        if (x >= y && x >= z) {
            return 0;
        }
        return y >= z ? 1 : 2;
    }

    private static component(v: Vector3Dd, axis: number): number {
        return axis === 0 ? v.x() : axis === 1 ? v.y() : v.z();
    }

    /// BORROW: `rRef`, `sRef`: valid during the call
    private static areEndsOfASegment(rRef: _SetOperationCurveRay, sRef: _SetOperationCurveRay): boolean {
        return (
            rRef.getSegmentKind() === sRef.getSegmentKind() &&
            rRef.getSegmentId1() === sRef.getSegmentId1() &&
            rRef.getSegmentId2() === sRef.getSegmentId2() &&
            rRef.getDirection().dotProduct(sRef.getDirection()) < 0.0 &&
            sRef.getPosition().subtract(rRef.getPosition()).dotProduct(rRef.getDirection()) > 0.0
        );
    }

    //= Null edges =========================================================

    /// BORROW: `rRef`, `sRef`: valid during the call
    private static joinOn(solid: number, rRef: _SetOperationCurveRay, sRef: _SetOperationCurveRay): void {
        /// BORROW: element of `rRef.getEnd()`; valid in this function
        let firstRef: _PolyhedralBoundedSolidHalfEdge = rRef.getEnd()[solid]!;
        /// BORROW: element of `sRef.getEnd()`; valid in this function
        let secondRef: _PolyhedralBoundedSolidHalfEdge = sRef.getEnd()[solid]!;

        if (firstRef.getParentLoop().getParentFace() !== secondRef.getParentLoop().getParentFace()) {
            throw new SolidOperationFailedException(
                "Boolean operation: the ends " +
                    rRef.getPosition() +
                    " and " +
                    sRef.getPosition() +
                    " of a segment of the intersection curve are " +
                    "in different faces of solid " +
                    (solid === _PolyhedralBoundedSolidSetNullEdgesConnector.A ? "A" : "B"),
            );
        }
        _PolyhedralBoundedSolidOperator.join(firstRef, secondRef, false);
    }

    /**
    Program [MANT1988].14.11: removes a null edge joined at both ends. The
    last one of a closed curve leaves the null face between its two copies.
    */
    /// BORROW: `eRef`: valid during the call
    private static cut(eRef: _PolyhedralBoundedSolidEdge, nullFaces: ArrayList<_PolyhedralBoundedSolidFace>): void {
        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getParentFace`; valid in this function
        let faceRef: _PolyhedralBoundedSolidFace = eRef.getRightHalf()!.getParentLoop().getParentFace();
        /// BORROW: result of `_PolyhedralBoundedSolidFace.getParentSolid`; valid in this function
        let solidRef: PolyhedralBoundedSolid = faceRef.getParentSolid();

        if (eRef.getRightHalf()!.getParentLoop() === eRef.getLeftHalf()!.getParentLoop()) {
            nullFaces.add(faceRef);
            PolyhedralBoundedSolidEulerOperators.lkemr(solidRef, eRef.getRightHalf(), eRef.getLeftHalf());
        } else {
            PolyhedralBoundedSolidEulerOperators.lkef(solidRef, eRef.getRightHalf()!, eRef.getLeftHalf()!);
        }
    }
}

//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidEulerOperators;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;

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
final class _PolyhedralBoundedSolidSetNullEdgesConnector
    extends _PolyhedralBoundedSolidOperator
{
    private static final int A = _SetOperationCurveRay.A;
    private static final int B = _SetOperationCurveRay.B;

    private static final ThreadLocal<int[]> LAST_LOOSE_ENDS =
        ThreadLocal.withInitial(() -> new int[1]);

    private _PolyhedralBoundedSolidSetNullEdgesConnector()
    {
    }

    /**
    Ends of the intersection curve without a neighbour in the last connect
    of the calling thread (always 0 when it did not fail).
    */
    static int getLastLooseEndCount()
    {
        return LAST_LOOSE_ENDS.get()[0];
    }

    /**
    Joins and cuts all the null edges of `ctx`, and fills `ctx.sonfa` and
    `ctx.sonfb` with the null faces: those with the same index belong to the
    same closed curve.
    @throws SolidOperationFailedException when the curve is not closed
    */
    static void connect(_SetOperationContext ctx)
    {
        ArrayList<_SetOperationCurveRay> rays = sortedBySegment(ctx.getRays());
        ArrayList<_SetOperationCurveRay> loose =
            new ArrayList<_SetOperationCurveRay>();
        ArrayList<_SetOperationCurveRay> joined =
            new ArrayList<_SetOperationCurveRay>();
        int i;

        ctx.setSonfa(new ArrayList<_PolyhedralBoundedSolidFace>());
        ctx.setSonfb(new ArrayList<_PolyhedralBoundedSolidFace>());

        i = 0;
        while ( i < rays.size() ) {
            if ( i + 1 < rays.size() &&
                 areEndsOfASegment(rays.get(i), rays.get(i + 1)) ) {
                joined.add(rays.get(i));
                joined.add(rays.get(i + 1));
                i += 2;
            }
            else {
                loose.add(rays.get(i));
                i++;
            }
        }
        LAST_LOOSE_ENDS.get()[0] = loose.size();
        if ( !loose.isEmpty() ) {
            // [MANT1988] Program 15.14: connect ends with every null edge
            // joined. A loose end means that a crossing was missed, and the
            // null faces would describe only part of the result.
            throw new SolidOperationFailedException(
                "Boolean operation could not close the intersection curve: " +
                loose.size() + " of " + rays.size() + " ends are loose, the " +
                "first one at " + loose.get(0).getPosition());
        }
        for ( i = 0; i < joined.size(); i += 2 ) {
            joinOn(A, joined.get(i), joined.get(i + 1));
            joinOn(B, joined.get(i), joined.get(i + 1));
        }
        for ( i = 0; i < ctx.getSonea().size(); i++ ) {
            cut(ctx.getSonea().get(i), ctx.getSonfa());
            cut(ctx.getSoneb().get(i), ctx.getSonfb());
            if ( ctx.getSonfa().size() != ctx.getSonfb().size() ) {
                throw new SolidOperationFailedException(
                    "Boolean operation: the intersection curve closes on " +
                    "one solid only, at " + ctx.getRays().get(2 * i).getPosition());
            }
        }
    }

    //= Segments of the curve ==============================================

    /**
    The rays grouped by segment. Two faces can cross along several segments
    of one line: their rays are ordered along it.
    */
    private static ArrayList<_SetOperationCurveRay> sortedBySegment(
        ArrayList<_SetOperationCurveRay> rays)
    {
        ArrayList<_SetOperationCurveRay> sorted =
            new ArrayList<_SetOperationCurveRay>(rays);

        sorted.sort(
            _PolyhedralBoundedSolidSetNullEdgesConnector::compareSegments);
        return sorted;
    }

    /// BORROW: `rRef`, `sRef`: valid during the call.
    private static int compareSegments(_SetOperationCurveRay rRef,
        _SetOperationCurveRay sRef)
    {
        if ( rRef.getSegmentKind() != sRef.getSegmentKind() ) {
            return rRef.getSegmentKind() < sRef.getSegmentKind() ? -1 : 1;
        }
        if ( rRef.getSegmentId1() != sRef.getSegmentId1() ) {
            return rRef.getSegmentId1() < sRef.getSegmentId1() ? -1 : 1;
        }
        if ( rRef.getSegmentId2() != sRef.getSegmentId2() ) {
            return rRef.getSegmentId2() < sRef.getSegmentId2() ? -1 : 1;
        }
        // Same line: along the greater component of its direction
        int axis = greatestComponent(rRef.getDirection());
        double order = component(rRef.getPosition(), axis) -
            component(sRef.getPosition(), axis);
        if ( rRef.getPosition() == sRef.getPosition() ) {
            // Two rays of one point: first the one that comes from behind
            order = component(rRef.getDirection(), axis) -
                component(sRef.getDirection(), axis);
        }
        return order < 0.0 ? -1 : (order > 0.0 ? 1 : 0);
    }

    private static int greatestComponent(Vector3Dd v)
    {
        double x = Math.abs(v.x());
        double y = Math.abs(v.y());
        double z = Math.abs(v.z());

        if ( x >= y && x >= z ) {
            return 0;
        }
        return y >= z ? 1 : 2;
    }

    private static double component(Vector3Dd v, int axis)
    {
        return axis == 0 ? v.x() : (axis == 1 ? v.y() : v.z());
    }

    /// BORROW: `rRef`, `sRef`: valid during the call.
    private static boolean areEndsOfASegment(_SetOperationCurveRay rRef,
        _SetOperationCurveRay sRef)
    {
        return rRef.getSegmentKind() == sRef.getSegmentKind() &&
            rRef.getSegmentId1() == sRef.getSegmentId1() && rRef.getSegmentId2() == sRef.getSegmentId2() &&
            rRef.getDirection().dotProduct(sRef.getDirection()) < 0.0 &&
            sRef.getPosition().subtract(rRef.getPosition()).dotProduct(rRef.getDirection()) > 0.0;
    }

    //= Null edges =========================================================

    /// BORROW: `rRef`, `sRef`: valid during the call.
    private static void joinOn(int solid, _SetOperationCurveRay rRef,
        _SetOperationCurveRay sRef)
    {
        /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
        _PolyhedralBoundedSolidHalfEdge firstRef = rRef.getEnd()[solid];
        /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
        _PolyhedralBoundedSolidHalfEdge secondRef = sRef.getEnd()[solid];

        if ( firstRef.getParentLoop().getParentFace() != secondRef.getParentLoop().getParentFace() ) {
            throw new SolidOperationFailedException(
                "Boolean operation: the ends " + rRef.getPosition() + " and " +
                sRef.getPosition() + " of a segment of the intersection curve are " +
                "in different faces of solid " + (solid == A ? "A" : "B"));
        }
        join(firstRef, secondRef, false);
    }

    /**
    Program [MANT1988].14.11: removes a null edge joined at both ends. The
    last one of a closed curve leaves the null face between its two copies.
    */
    /// BORROW: `eRef`: valid during the call.
    private static void cut(_PolyhedralBoundedSolidEdge eRef,
        ArrayList<_PolyhedralBoundedSolidFace> nullFaces)
    {
        /// ARENA: face of the solid's `polygonsList`; released with the solid.
        _PolyhedralBoundedSolidFace faceRef = eRef.getRightHalf().getParentLoop().getParentFace();
        /// BORROW: result of `_PolyhedralBoundedSolidFace.getParentSolid`; valid in this method.
        PolyhedralBoundedSolid solidRef = faceRef.getParentSolid();

        if ( eRef.getRightHalf().getParentLoop() == eRef.getLeftHalf().getParentLoop() ) {
            nullFaces.add(faceRef);
            PolyhedralBoundedSolidEulerOperators.lkemr(solidRef, eRef.getRightHalf(),
                eRef.getLeftHalf());
        }
        else {
            PolyhedralBoundedSolidEulerOperators.lkef(solidRef, eRef.getRightHalf(),
                eRef.getLeftHalf());
        }
    }
}

//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

import java.util.ArrayList;

import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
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

    static void clearLastLooseEndCount()
    {
        LAST_LOOSE_ENDS.get()[0] = 0;
    }

    /**
    Joins and cuts all the null edges of `ctx`, and fills `ctx.sonfa` and
    `ctx.sonfb` with the null faces: those with the same index belong to the
    same closed curve.
    @throws SolidOperationFailedException when the curve is not closed
    */
    static void connect(_SetOperationContext ctx)
    {
        ArrayList<_SetOperationCurveRay> rays = sortedBySegment(ctx.rays);
        ArrayList<_SetOperationCurveRay> loose =
            new ArrayList<_SetOperationCurveRay>();
        ArrayList<_SetOperationCurveRay> joined =
            new ArrayList<_SetOperationCurveRay>();
        int i;

        ctx.sonfa = new ArrayList<_PolyhedralBoundedSolidFace>();
        ctx.sonfb = new ArrayList<_PolyhedralBoundedSolidFace>();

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
                "first one at " + loose.get(0).position);
        }
        for ( i = 0; i < joined.size(); i += 2 ) {
            joinOn(A, joined.get(i), joined.get(i + 1));
            joinOn(B, joined.get(i), joined.get(i + 1));
        }
        for ( i = 0; i < ctx.sonea.size(); i++ ) {
            cut(ctx.sonea.get(i), ctx.sonfa);
            cut(ctx.soneb.get(i), ctx.sonfb);
            if ( ctx.sonfa.size() != ctx.sonfb.size() ) {
                throw new SolidOperationFailedException(
                    "Boolean operation: the intersection curve closes on " +
                    "one solid only, at " + ctx.rays.get(2 * i).position);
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

    private static int compareSegments(_SetOperationCurveRay r,
        _SetOperationCurveRay s)
    {
        if ( r.segmentKind != s.segmentKind ) {
            return r.segmentKind < s.segmentKind ? -1 : 1;
        }
        if ( r.segmentId1 != s.segmentId1 ) {
            return r.segmentId1 < s.segmentId1 ? -1 : 1;
        }
        if ( r.segmentId2 != s.segmentId2 ) {
            return r.segmentId2 < s.segmentId2 ? -1 : 1;
        }
        // Same line: along the greater component of its direction
        int axis = greatestComponent(r.direction);
        double order = component(r.position, axis) -
            component(s.position, axis);
        if ( r.position == s.position ) {
            // Two rays of one point: first the one that comes from behind
            order = component(r.direction, axis) -
                component(s.direction, axis);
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

    private static boolean areEndsOfASegment(_SetOperationCurveRay r,
        _SetOperationCurveRay s)
    {
        return r.segmentKind == s.segmentKind &&
            r.segmentId1 == s.segmentId1 && r.segmentId2 == s.segmentId2 &&
            r.direction.dotProduct(s.direction) < 0.0 &&
            s.position.subtract(r.position).dotProduct(r.direction) > 0.0;
    }

    //= Null edges =========================================================

    private static void joinOn(int solid, _SetOperationCurveRay r,
        _SetOperationCurveRay s)
    {
        _PolyhedralBoundedSolidHalfEdge first = r.end[solid];
        _PolyhedralBoundedSolidHalfEdge second = s.end[solid];

        if ( first.parentLoop.parentFace != second.parentLoop.parentFace ) {
            throw new SolidOperationFailedException(
                "Boolean operation: the ends " + r.position + " and " +
                s.position + " of a segment of the intersection curve are " +
                "in different faces of solid " + (solid == A ? "A" : "B"));
        }
        join(first, second, false);
    }

    /**
    Program [MANT1988].14.11: removes a null edge joined at both ends. The
    last one of a closed curve leaves the null face between its two copies.
    */
    private static void cut(_PolyhedralBoundedSolidEdge e,
        ArrayList<_PolyhedralBoundedSolidFace> nullFaces)
    {
        _PolyhedralBoundedSolidFace face = e.rightHalf.parentLoop.parentFace;
        PolyhedralBoundedSolid solid = face.parentSolid;

        if ( e.rightHalf.parentLoop == e.leftHalf.parentLoop ) {
            nullFaces.add(face);
            PolyhedralBoundedSolidEulerOperators.lkemr(solid, e.rightHalf,
                e.leftHalf);
        }
        else {
            PolyhedralBoundedSolidEulerOperators.lkef(solid, e.rightHalf,
                e.leftHalf);
        }
    }
}

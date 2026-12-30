//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#ifndef ___PBS_ST_NLL_EDGS_CNNCTR__
#define ___PBS_ST_NLL_EDGS_CNNCTR__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/_PolyhedralBoundedSolidOperator.h"

class _PolyhedralBoundedSolidEdge;
class _PolyhedralBoundedSolidFace;
class _SetOperationContext;
class _SetOperationCurveRay;

/**
Connect stage of the set operations (big phase 3, [MANT1988] Sec. 15.7):
joins the null edges along the intersection curve on both solids and cuts
them, which leaves one null face on each solid for every closed curve.

Program 15.14 of the book finds the neighbours of a null edge by looking
for loose ends in the same face, in the order of the sorted null edges. Here
each end knows the segment of the curve it belongs to (an edge of one of the
solids, or the line of two faces that cross), so its neighbour is the other
end of that segment.

C++ counterpart of Java's `_PolyhedralBoundedSolidSetNullEdgesConnector`.
*/
class _PolyhedralBoundedSolidSetNullEdgesConnector
    : public _PolyhedralBoundedSolidOperator {
public:
    /**
    Ends of the intersection curve without a neighbour in the last connect
    (always 0 when it did not fail).
    C++ port note: Java keeps this counter per thread (ThreadLocal).
    */
    static int getLastLooseEndCount();

    /**
    Joins and cuts all the null edges of `ctx`, and fills `ctx.sonfa` and
    `ctx.sonfb` with the null faces: those with the same index belong to the
    same closed curve.
    @throws SolidOperationFailedException when the curve is not closed
    */
    static void connect(_SetOperationContext& ctx);

    /**
    Order of the segments of the curve. Two faces can cross along several
    segments of one line: their rays are ordered along it.
    @return -1, 0 or 1
    */
    /// BORROW: `rRef`, `sRef`: valid during the call; never deleted here.
    static int compareSegments(_SetOperationCurveRay* rRef,
        _SetOperationCurveRay* sRef);

private:
    static int lastLooseEndCount;

    _PolyhedralBoundedSolidSetNullEdgesConnector();

    static int greatestComponent(const Vector3Dd& v);
    static double component(const Vector3Dd& v, int axis);
    /// BORROW: `rRef`, `sRef`: valid during the call; never deleted here.
    static BOOLEAN areEndsOfASegment(_SetOperationCurveRay* rRef,
        _SetOperationCurveRay* sRef);
    /// BORROW: `rRef`, `sRef`: valid during the call; never deleted here.
    static void joinOn(int solid, _SetOperationCurveRay* rRef,
        _SetOperationCurveRay* sRef);
    /// BORROW: `eRef`: valid during the call; never deleted here.
    static void cut(_PolyhedralBoundedSolidEdge* eRef,
        ArrayList<_PolyhedralBoundedSolidFace*>& nullFaces);
};

#endif

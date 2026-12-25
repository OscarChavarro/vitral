//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#include <cmath>

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "java/util/Comparator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidOperationFailedException.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/_SetOperationContext.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_SetOperationCurveRay.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/topology/_PolyhedralBoundedSolidSetNullEdgesConnector.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"

typedef _PolyhedralBoundedSolidSetNullEdgesConnector Connector;

namespace {

/** The rays grouped by segment. */
class CurveSegmentOrder : public java::Comparator<_SetOperationCurveRay*> {
public:
    /// BORROW: `rRef`, `sRef`: valid during the call; never deleted here.
    virtual int compare(_SetOperationCurveRay* const& rRef,
        _SetOperationCurveRay* const& sRef) const override
    {
        return Connector::compareSegments(rRef, sRef);
    }
};

}

thread_local int Connector::lastLooseEndCount = 0;

_PolyhedralBoundedSolidSetNullEdgesConnector::
    _PolyhedralBoundedSolidSetNullEdgesConnector()
{
}

int Connector::getLastLooseEndCount()
{
    return lastLooseEndCount;
}

void Connector::connect(_SetOperationContext& ctx)
{
    java::ArrayList<_SetOperationCurveRay*> rays(ctx.getRays());
    java::ArrayList<_SetOperationCurveRay*> loose;
    java::ArrayList<_SetOperationCurveRay*> joined;
    int i;

    rays.sort(CurveSegmentOrder());
    ctx.getSonfa().clear();
    ctx.getSonfb().clear();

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
    lastLooseEndCount = (int)loose.size();
    if ( !loose.isEmpty() ) {
        // [MANT1988] Program 15.14: connect ends with every null edge
        // joined. A loose end means that a crossing was missed, and the
        // null faces would describe only part of the result.
        java::String message =
            java::String("Boolean operation could not close the "
                "intersection curve: ") +
            java::String::valueOf((int)loose.size()) + " of " +
            java::String::valueOf((int)rays.size()) +
            " ends are loose, the first one at " +
            positionText(loose.get(0)->getPosition());
        throw SolidOperationFailedException(message);
    }
    for ( i = 0; i < joined.size(); i += 2 ) {
        joinOn(_SetOperationCurveRay::A, joined.get(i), joined.get(i + 1));
        joinOn(_SetOperationCurveRay::B, joined.get(i), joined.get(i + 1));
    }
    for ( i = 0; i < ctx.getSonea().size(); i++ ) {
        cut(ctx.getSonea().get(i), ctx.getSonfa());
        cut(ctx.getSoneb().get(i), ctx.getSonfb());
        if ( ctx.getSonfa().size() != ctx.getSonfb().size() ) {
            java::String message =
                java::String("Boolean operation: the intersection curve "
                    "closes on one solid only, at ") +
                positionText(ctx.getRays().get(2 * i)->getPosition());
            throw SolidOperationFailedException(message);
        }
    }
}

//= Segments of the curve ==================================================

int Connector::compareSegments(_SetOperationCurveRay* rRef,
    _SetOperationCurveRay* sRef)
{
    if ( rRef->getSegmentKind() != sRef->getSegmentKind() ) {
        return rRef->getSegmentKind() < sRef->getSegmentKind() ? -1 : 1;
    }
    if ( rRef->getSegmentId1() != sRef->getSegmentId1() ) {
        return rRef->getSegmentId1() < sRef->getSegmentId1() ? -1 : 1;
    }
    if ( rRef->getSegmentId2() != sRef->getSegmentId2() ) {
        return rRef->getSegmentId2() < sRef->getSegmentId2() ? -1 : 1;
    }
    // Same line: along the greater component of its direction
    int axis = greatestComponent(rRef->getDirection());
    double order = component(rRef->getPosition(), axis) -
        component(sRef->getPosition(), axis);
    if ( rRef->getPosition() == sRef->getPosition() ) {
        // Two rays of one point: first the one that comes from behind
        order = component(rRef->getDirection(), axis) -
            component(sRef->getDirection(), axis);
    }
    return order < 0.0 ? -1 : (order > 0.0 ? 1 : 0);
}

int Connector::greatestComponent(const Vector3Dd& v)
{
    double x = std::fabs(v.x());
    double y = std::fabs(v.y());
    double z = std::fabs(v.z());

    if ( x >= y && x >= z ) {
        return 0;
    }
    return y >= z ? 1 : 2;
}

double Connector::component(const Vector3Dd& v, int axis)
{
    return axis == 0 ? v.x() : (axis == 1 ? v.y() : v.z());
}

bool Connector::areEndsOfASegment(_SetOperationCurveRay* rRef,
    _SetOperationCurveRay* sRef)
{
    return rRef->getSegmentKind() == sRef->getSegmentKind() &&
        rRef->getSegmentId1() == sRef->getSegmentId1() && rRef->getSegmentId2() == sRef->getSegmentId2() &&
        rRef->getDirection().dotProduct(sRef->getDirection()) < 0.0 &&
        sRef->getPosition().subtract(rRef->getPosition()).dotProduct(rRef->getDirection()) > 0.0;
}

//= Null edges =============================================================

void Connector::joinOn(int solid, _SetOperationCurveRay* rRef,
    _SetOperationCurveRay* sRef)
{
    /// BORROW: element of `getEnd`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* firstRef = rRef->getEnd()[solid];
    /// BORROW: element of `getEnd`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* secondRef = sRef->getEnd()[solid];

    if ( firstRef->getParentLoop()->getParentFace() != secondRef->getParentLoop()->getParentFace() ) {
        java::String message =
            java::String("Boolean operation: the ends ") +
            positionText(rRef->getPosition()) + " and " + positionText(sRef->getPosition()) +
            " of a segment of the intersection curve are in different "
            "faces of solid " +
            (solid == _SetOperationCurveRay::A ? "A" : "B");
        throw SolidOperationFailedException(message);
    }
    join(firstRef, secondRef, false);
}

/**
Program [MANT1988].14.11: removes a null edge joined at both ends. The last
one of a closed curve leaves the null face between its two copies.
*/
void Connector::cut(_PolyhedralBoundedSolidEdge* eRef,
    java::ArrayList<_PolyhedralBoundedSolidFace*>& nullFaces)
{
    /// BORROW: result of `_PolyhedralBoundedSolidLoop::getParentFace`; valid in this function;
    /// never deleted here.
    _PolyhedralBoundedSolidFace* faceRef = eRef->getRightHalf()->getParentLoop()->getParentFace();
    /// BORROW: result of `_PolyhedralBoundedSolidFace::getParentSolid`; valid in this function;
    /// never deleted here.
    PolyhedralBoundedSolid* solidRef = faceRef->getParentSolid();

    if ( eRef->getRightHalf()->getParentLoop() == eRef->getLeftHalf()->getParentLoop() ) {
        nullFaces.add(faceRef);
        PolyhedralBoundedSolidEulerOperators::lkemr(solidRef, eRef->getRightHalf(),
            eRef->getLeftHalf());
    }
    else {
        PolyhedralBoundedSolidEulerOperators::lkef(solidRef, eRef->getRightHalf(),
            eRef->getLeftHalf());
    }
}

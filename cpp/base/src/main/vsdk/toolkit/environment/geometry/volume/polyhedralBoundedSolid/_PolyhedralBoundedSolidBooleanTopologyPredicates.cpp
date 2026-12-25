#include <cmath>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_PolyhedralBoundedSolidBooleanTopologyPredicates.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

bool _PolyhedralBoundedSolidBooleanTopologyPredicates::planesCoincidentIgnoringOrientation(
    const InfinitePlane* aRef,
    const InfinitePlane* bRef,
    double tolerance)
{
    double a1;
    double b1;
    double c1;
    double d1;
    double a2;
    double b2;
    double c2;
    double d2;
    double l1;
    double l2;

    if ( aRef == 0 || bRef == 0 ) {
        return false;
    }

    a1 = aRef->getA();
    b1 = aRef->getB();
    c1 = aRef->getC();
    d1 = aRef->getD();
    a2 = bRef->getA();
    b2 = bRef->getB();
    c2 = bRef->getC();
    d2 = bRef->getD();

    l1 = std::sqrt(a1*a1 + b1*b1 + c1*c1);
    l2 = std::sqrt(a2*a2 + b2*b2 + c2*c2);
    if ( l1 <= tolerance || l2 <= tolerance ) {
        return false;
    }

    a1 /= l1;
    b1 /= l1;
    c1 /= l1;
    d1 /= l1;
    a2 /= l2;
    b2 /= l2;
    c2 /= l2;
    d2 /= l2;

    bool sameOrientation =
        std::fabs(a2 - a1) <= tolerance &&
        std::fabs(b2 - b1) <= tolerance &&
        std::fabs(c2 - c1) <= tolerance &&
        std::fabs(d2 - d1) <= tolerance;

    bool oppositeOrientation =
        std::fabs(a2 + a1) <= tolerance &&
        std::fabs(b2 + b1) <= tolerance &&
        std::fabs(c2 + c1) <= tolerance &&
        std::fabs(d2 + d1) <= tolerance;

    return sameOrientation || oppositeOrientation;
}

bool _PolyhedralBoundedSolidBooleanTopologyPredicates::loopsCoincidentFrom(
    _PolyhedralBoundedSolidHalfEdge* startARef,
    _PolyhedralBoundedSolidHalfEdge* startBRef,
    bool reverse,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext)
{
    /// BORROW: parameter `startARef`, result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in
    /// this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* heARef;
    /// BORROW: parameter `startBRef`, result of `_PolyhedralBoundedSolidHalfEdge::previous`, result
    /// of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* heBRef;

    heARef = startARef;
    heBRef = startBRef;
    do {
        if ( !PolyhedralBoundedSolidNumericPolicy::pointsCoincident(
            heARef->getStartingVertex()->getPosition(), heBRef->getStartingVertex()->getPosition(),
            numericContext) ) {
            return false;
        }
        heARef = heARef->next();
        heBRef = reverse ? heBRef->previous() : heBRef->next();
    } while ( heARef != startARef );

    return true;
}

bool _PolyhedralBoundedSolidBooleanTopologyPredicates::loopsCoincident(
    _PolyhedralBoundedSolidLoop* aRef,
    _PolyhedralBoundedSolidLoop* bRef,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext)
{
    long int i;
    /// BORROW: result of `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* startARef;
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`, result of
    /// `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* scanBRef;

    if ( aRef == 0 || bRef == 0 ||
         aRef->getBoundaryStartHalfEdge() == 0 || bRef->getBoundaryStartHalfEdge() == 0 ) {
        return false;
    }
    if ( aRef->getHalfEdgesList().size() != bRef->getHalfEdgesList().size() ) {
        return false;
    }

    startARef = aRef->getBoundaryStartHalfEdge();
    scanBRef = bRef->getBoundaryStartHalfEdge();
    for ( i = 0; i < bRef->getHalfEdgesList().size(); i++ ) {
        if ( PolyhedralBoundedSolidNumericPolicy::pointsCoincident(
            startARef->getStartingVertex()->getPosition(), scanBRef->getStartingVertex()->getPosition(),
            numericContext) ) {
            if ( loopsCoincidentFrom(startARef, scanBRef, false, numericContext) ||
                 loopsCoincidentFrom(startARef, scanBRef, true, numericContext) ) {
                return true;
            }
        }
        scanBRef = scanBRef->next();
    }

    return false;
}

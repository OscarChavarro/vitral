//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/_PolyhedralBoundedSolidVertexNeighborhood.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

_PolyhedralBoundedSolidVertexNeighborhood::_PolyhedralBoundedSolidVertexNeighborhood()
{
}

void _PolyhedralBoundedSolidVertexNeighborhood::classify(
    _PolyhedralBoundedSolidVertex* vtxRef,
    const InfinitePlane& plane,
    ArrayList<_PolyhedralBoundedSolidSectorClassification>& neighbors)
{
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`, result of
    /// `_PolyhedralBoundedSolidVertex::getEmanatingHalfEdge`; valid in this function; never deleted
    /// here.
    _PolyhedralBoundedSolidHalfEdge* heRef = vtxRef->getEmanatingHalfEdge();

    do {
        if ( isReflexSector(heRef) ) {
            Vector3Dd bisect = inwardReflexBisector(heRef);
            _PolyhedralBoundedSolidSectorClassification c;
            c.setSector(heRef);
            c.setClassification(compareToZero(plane.pointDistance(bisect)));
            c.setWide(TRUE);
            c.setPosition(bisect);
            c.setSituation(_PolyhedralBoundedSolidSectorClassification::CROSSING_EDGE);
            neighbors.add(c);
        }
        Vector3Dd farPoint = heRef->next()->getStartingVertex()->getPosition();
        _PolyhedralBoundedSolidSectorClassification c;
        c.setSector(heRef);
        c.setClassification(compareToZero(plane.pointDistance(farPoint)));
        c.setWide(FALSE);
        c.setPosition(farPoint);
        if ( c.getClassification() ==
             _PolyhedralBoundedSolidSectorClassification::ON ) {
            c.setSituation(_PolyhedralBoundedSolidSectorClassification::INPLANE_EDGE);
        }
        else {
            c.setSituation(_PolyhedralBoundedSolidSectorClassification::UNDEFINED);
        }
        neighbors.add(c);
        heRef = heRef->mirrorHalfEdge()->next();
    } while ( heRef != vtxRef->getEmanatingHalfEdge() );
}

BOOLEAN _PolyhedralBoundedSolidVertexNeighborhood::isReflexSector(
    _PolyhedralBoundedSolidHalfEdge* heRef)
{
    Vector3Dd v = heRef->getStartingVertex()->getPosition();
    Vector3Dd a = heRef->next()->getStartingVertex()->getPosition().subtract(v);
    Vector3Dd b = heRef->previous()->getStartingVertex()->getPosition().subtract(v);
    /// OWN: deleted in this function.
    InfinitePlane* plane = heRef->getParentLoop()->getParentFace()->getContainingPlane();
    Vector3Dd n = plane->getNormal();
    delete plane;
    Vector3Dd axb = a.crossProduct(b);

    if ( axb.length() <= numericContext.unitVectorTolerance() *
             a.length() * b.length() ) {
        return FALSE;
    }
    return axb.dotProduct(n) < 0.0;
}

Vector3Dd _PolyhedralBoundedSolidVertexNeighborhood::inwardReflexBisector(
    _PolyhedralBoundedSolidHalfEdge* heRef)
{
    Vector3Dd v = heRef->getStartingVertex()->getPosition();
    Vector3Dd toNext = heRef->next()->getStartingVertex()->getPosition().subtract(v);
    Vector3Dd toPrevious =
        heRef->previous()->getStartingVertex()->getPosition().subtract(v);
    double reach = 0.5 * Math::min(toNext.length(), toPrevious.length());
    Vector3Dd a = unit(toNext);
    Vector3Dd b = unit(toPrevious);
    Vector3Dd sum = a.add(b);

    if ( sum.length() <= numericContext.unitVectorTolerance() ) {
        // Straight angle: any inward normal works.
        /// OWN: deleted in this function.
        InfinitePlane* plane =
            heRef->getParentLoop()->getParentFace()->getContainingPlane();
        sum = plane->getNormal().crossProduct(a).multiply(-1.0);
        delete plane;
    }
    return v.subtract(unit(sum).multiply(reach));
}

Vector3Dd _PolyhedralBoundedSolidVertexNeighborhood::unit(const Vector3Dd& v)
{
    double length = v.length();
    if ( length > 0.0 ) {
        return v.multiply(1.0 / length);
    }
    return v;
}

int _PolyhedralBoundedSolidVertexNeighborhood::compareToZero(double value)
{
    return PolyhedralBoundedSolidNumericPolicy::compareToZero(value,
        numericContext);
}

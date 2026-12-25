//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidRepair.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

PolyhedralBoundedSolidRepair::Report::Report(int relinkedVertices,
    int removedVertices)
    : relinkedVertices(relinkedVertices), removedVertices(removedVertices)
{
}

int PolyhedralBoundedSolidRepair::Report::getRelinkedVertices() const
{
    return relinkedVertices;
}

int PolyhedralBoundedSolidRepair::Report::getRemovedVertices() const
{
    return removedVertices;
}

bool PolyhedralBoundedSolidRepair::Report::isClean() const
{
    return relinkedVertices == 0 && removedVertices == 0;
}

java::String PolyhedralBoundedSolidRepair::Report::toString() const
{
    return java::String("Report{relinkedVertices=") +
        java::String::valueOf(relinkedVertices) +
        ", removedVertices=" + java::String::valueOf(removedVertices) + "}";
}

PolyhedralBoundedSolidRepair::Report
PolyhedralBoundedSolidRepair::remakeEmanatingHalfEdgeReferences(
    PolyhedralBoundedSolid* solidRef)
{
    int relinked = 0;
    int removed = 0;
    int i;
    int j;

    for ( i = 0; i < solidRef->getVerticesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidVertex* vRef = solidRef->getVerticesList().get(i);
        /// BORROW: result of `_PolyhedralBoundedSolidVertex::getEmanatingHalfEdge`; valid in this
        /// function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* heRef = vRef->getEmanatingHalfEdge();
        if ( heRef == 0 || heRef->getStartingVertex() != vRef ||
             heRef->getParentLoop() == 0 ||
             !heRef->getParentLoop()->getHalfEdgesList().contains(heRef) ) {
            relinked++;
        }
        vRef->setEmanatingHalfEdge(0);
    }

    for ( i = 0; i < solidRef->getPolygonsList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* faceRef = solidRef->getPolygonsList().get(i);
        for ( j = 0; j < faceRef->getBoundariesList().size(); j++ ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidLoop* loopRef;
            /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`, result of
            /// `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this function;
            /// never deleted here.
            _PolyhedralBoundedSolidHalfEdge* heRef;
            /// BORROW: `heRef`; valid in this function; never deleted here.
            _PolyhedralBoundedSolidHalfEdge* heStartRef;

            loopRef = faceRef->getBoundariesList().get(j);
            heRef = loopRef->getBoundaryStartHalfEdge();
            if ( heRef == 0 ) {
                continue;
            }
            heStartRef = heRef;
            do {
                heRef->getStartingVertex()->setEmanatingHalfEdge(heRef);
                heRef = heRef->next();
                if ( heRef == 0 ) {
                    break;
                }
            } while( heRef != heStartRef );
        }
    }

    for ( i = 0; i < solidRef->getVerticesList().size(); i++ ) {
        if ( solidRef->getVerticesList().get(i)->getEmanatingHalfEdge() == 0 ) {
            solidRef->retireVertex(solidRef->getVerticesList().get(i));
            solidRef->getVerticesList().remove(i);
            relinked--;
            removed++;
            i--;
        }
    }
    return Report(relinked, removed);
}

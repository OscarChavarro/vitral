#include "java/lang/String.h"

#include "java/util/ArrayList.txx"
#include "java/util/Collections.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_PolyhedralBoundedSolidTopologicalValidator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

namespace {
/// BORROW: string constant; never deleted.
const char* const CLASS_NAME = "_PolyhedralBoundedSolidTopologicalValidator";
}

bool _PolyhedralBoundedSolidTopologicalValidator::validateTopologicalIntegrity(
    PolyhedralBoundedSolid* solidRef)
{
    long int i;
    long int j;
    long int k;
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidEdge* eRef;
    /// BORROW: result of `_PolyhedralBoundedSolidEdge::getRightHalf`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* h1Ref;
    /// BORROW: result of `_PolyhedralBoundedSolidEdge::getLeftHalf`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* h2Ref;
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidFace* fRef;
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidLoop* lRef;

    for ( i = 0; i < solidRef->getEdgesList().size(); i++ ) {
        eRef = solidRef->getEdgesList().get(i);
        h1Ref = eRef->getRightHalf();
        h2Ref = eRef->getLeftHalf();
        if ( h1Ref == 0 || h2Ref == 0 ) {
            Logger::reportMessage(CLASS_NAME, Logger::WARNING,
                "validateTopologicalIntegrity", "Edge with null halfedge!");
            return false;
        }
        if ( h1Ref->getParentLoop()->getParentFace()->getParentSolid() !=
             h2Ref->getParentLoop()->getParentFace()->getParentSolid() ) {
            Logger::reportMessage(CLASS_NAME, Logger::WARNING,
                "validateTopologicalIntegrity",
                "Edge belonging to two different solids!");
            return false;
        }
    }

    java::ArrayList<int> edgeCount = java::Collections::nCopies<int>(solidRef->getEdgesList().size(), 0);

    for ( i = 0; i < solidRef->getPolygonsList().size(); i++ ) {
        fRef = solidRef->getPolygonsList().get(i);
        for ( j = 0; j < fRef->getBoundariesList().size(); j++ ) {
            /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`, result of
            /// `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this function;
            /// never deleted here.
            _PolyhedralBoundedSolidHalfEdge* heRef;
            /// BORROW: `heRef`; valid in this function; never deleted here.
            _PolyhedralBoundedSolidHalfEdge* heStartRef;

            lRef = fRef->getBoundariesList().get(j);
            heRef = lRef->getBoundaryStartHalfEdge();
            if ( heRef == 0 ) {
                Logger::reportMessage(CLASS_NAME, Logger::WARNING,
                    "validateTopologicalIntegrity",
                    java::String("Loop without starting halfedge\n") +
                    "Offending solid:\n" + solidRef->toString());
                return false;
            }
            heStartRef = heRef;
            do {
                heRef = heRef->next();
                if ( heRef == 0 ) {
                    Logger::reportMessage(CLASS_NAME, Logger::WARNING,
                        "validateTopologicalIntegrity", "Not closed loop!");
                    return false;
                }
                for ( k = 0; k < (long int)edgeCount.size(); k++ ) {
                    if ( heRef->getParentEdge() == solidRef->getEdgesList().get(k) ) {
                        edgeCount.get(k)++;
                        break;
                    }
                }
            } while ( heRef != heStartRef );
        }
    }

    for ( i = 0; i < (long int)edgeCount.size(); i++ ) {
        if ( edgeCount.get(i) != 2 ) {
            Logger::reportMessage(CLASS_NAME, Logger::WARNING,
                "validateTopologicalIntegrity",
                "Edges with different halfedges than 2!");
            return false;
        }
    }
    return true;
}

/**
Back-pointer invariants of the half-edge structure ([MANT1988] Sec.
10.2; Fable5.2Analysis.md Stage B step 3):
- every loop's `boundaryStartHalfEdge` is a member of the loop, and every
  member half-edge names that loop as `parentLoop`;
- every vertex has a non-null emanating half-edge that starts at the
  vertex and is a member of its loop (for the lone vertex of an empty
  loop, that is the loop's edge-less half-edge).
Validation never repairs them: see
`PolyhedralBoundedSolidRepair::remakeEmanatingHalfEdgeReferences`.
@return true when all hold; violations are appended to `msgRef`.
*/
bool _PolyhedralBoundedSolidTopologicalValidator::validateBackPointers(
    PolyhedralBoundedSolid* solidRef,
    java::String* msgRef)
{
    bool ok = true;
    int i;
    int j;
    int k;

    for ( i = 0; i < solidRef->getPolygonsList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* faceRef = solidRef->getPolygonsList().get(i);
        for ( j = 0; j < faceRef->getBoundariesList().size(); j++ ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(j);
            if ( loopRef->getBoundaryStartHalfEdge() == 0 ||
                 !loopRef->getHalfEdgesList().contains(
                     loopRef->getBoundaryStartHalfEdge()) ) {
                *msgRef += java::String("  - Face [") +
                    java::String::valueOf(faceRef->getId()) +
                    "] has a loop whose start half-edge is not" +
                    " a member of the loop.\n";
                ok = false;
            }
            for ( k = 0; k < loopRef->getHalfEdgesList().size(); k++ ) {
                if ( loopRef->getHalfEdgesList().get(k)->getParentLoop() != loopRef ) {
                    *msgRef += java::String("  - Face [") +
                        java::String::valueOf(faceRef->getId()) +
                        "] has a half-edge whose parent loop" +
                        " is another loop.\n";
                    ok = false;
                    break;
                }
            }
        }
    }

    for ( i = 0; i < solidRef->getVerticesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidVertex* vRef = solidRef->getVerticesList().get(i);
        /// BORROW: result of `_PolyhedralBoundedSolidVertex::getEmanatingHalfEdge`; valid in this
        /// function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* heRef = vRef->getEmanatingHalfEdge();
        if ( heRef == 0 ) {
            *msgRef += java::String("  - Vertex [") +
                java::String::valueOf(vRef->getId()) +
                "] has no emanating half-edge.\n";
            ok = false;
        }
        else if ( heRef->getStartingVertex() != vRef ) {
            *msgRef += java::String("  - Vertex [") +
                java::String::valueOf(vRef->getId()) +
                "] emanating half-edge starts at another" +
                " vertex.\n";
            ok = false;
        }
        else if ( heRef->getParentLoop() == 0 ||
                  !heRef->getParentLoop()->getHalfEdgesList().contains(heRef) ) {
            *msgRef += java::String("  - Vertex [") +
                java::String::valueOf(vRef->getId()) +
                "] emanating half-edge is not a member of its" +
                " loop.\n";
            ok = false;
        }
    }
    return ok;
}

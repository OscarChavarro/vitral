//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#include <math.h>

#include "java/lang/String.h"
#include "vsdk/toolkit/common/Cpp98Support.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidOperationFailedException.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/_SetOperationContext.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/_SetOperationTrace.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetNeighborhoodClassifier.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetNonIntersectingClassifier.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_SetOperationCurveRay.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/intersection/_PolyhedralBoundedSolidSetIntersector.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/topology/_PolyhedralBoundedSolidFaceTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/topology/_PolyhedralBoundedSolidSetFinisher.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidFaceGeometry.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidGeometricValidator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologyEditing.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

typedef _PolyhedralBoundedSolidSetFinisher Finisher;

int Finisher::lastTriangulatedFaceCount = 0;

static String str(long value)
{
    return Cpp98Support::toString(value);
}

static void tracePipelineSummary(const String& message)
{
    _SetOperationTrace::tracePipelineSummary(message);
}

/**
C++ port note: the face snapshots of a solid, made when they are first
needed and released with this object (Java leaves them to the garbage
collector).
*/
class FacePlanes {
private:
    /// BORROW: solid of the caller; must outlive this object; never deleted here.
    PolyhedralBoundedSolid* solidRef;
    BOOLEAN isMade;
    /// OWN: elements deleted in the destructor through
    /// `PolyhedralBoundedSolidFaceGeometry::dispose`.
    ArrayList<PolyhedralBoundedSolidFaceGeometry*> planes;

    FacePlanes(const FacePlanes& other);
    FacePlanes& operator=(const FacePlanes& other);

public:
    /// BORROW: `solidRef`: solid of the caller, read or edited in place; never deleted here.
    explicit FacePlanes(PolyhedralBoundedSolid* solidRef)
        : solidRef(solidRef), isMade(FALSE) {}

    ~FacePlanes()
    {
        PolyhedralBoundedSolidFaceGeometry::dispose(planes);
    }

    const ArrayList<PolyhedralBoundedSolidFaceGeometry*>& list()
    {
        if ( !isMade ) {
            PolyhedralBoundedSolidFaceGeometry::of(solidRef, planes);
            isMade = TRUE;
        }
        return planes;
    }
};

int Finisher::getLastTriangulatedFaceCount()
{
    return lastTriangulatedFaceCount;
}

void Finisher::triangulateNonPlanarFaces(PolyhedralBoundedSolid* solidRef)
{
    int i;
    int safetyCount;
    int maxIterations;
    int initialCount;

    lastTriangulatedFaceCount = 0;
    i = 0;
    safetyCount = 0;
    initialCount = solidRef->getPolygonsList().size();
    maxIterations = 50 * (initialCount + 1);
    while ( i < solidRef->getPolygonsList().size() &&
            safetyCount < maxIterations ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* faceRef;
        int loopSize;

        safetyCount++;
        faceRef = solidRef->getPolygonsList().get(i);
        if ( PolyhedralBoundedSolidGeometricValidator
                ::validateFaceIsPlanar(faceRef) ) {
            i++;
            continue;
        }
        loopSize = faceRef->getBoundariesList().get(0)->getHalfEdgesList().size();
        if ( faceRef->getBoundariesList().size() == 1 && loopSize <= 3 ) {
            // Degenerate or collinear small face.
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidLoop* loop0Ref =
                faceRef->getBoundariesList().get(0);
            // Section 9.5 degenerate: size-1 self-referential face with orphaned
            // mirror cannot be killed via lkef. Prune it directly - the
            // edge is dangling (mirror has no parentLoop) so removing the
            // face and edge is safe and leaves the solid consistent.
            if ( loopSize == 1 &&
                 loop0Ref->getHalfEdgesList().get(0) != NULL &&
                 loop0Ref->getHalfEdgesList().get(0)->next() ==
                     loop0Ref->getHalfEdgesList().get(0) ) {
                /// BORROW: result of `CircularArrayList::get`; valid in this function; never
                /// deleted here.
                _PolyhedralBoundedSolidHalfEdge* h0Ref =
                    loop0Ref->getHalfEdgesList().get(0);
                if ( h0Ref->mirrorHalfEdge() == NULL ||
                     h0Ref->mirrorHalfEdge()->getParentLoop() == NULL ) {
                    solidRef->getPolygonsList().remove(i);
                    if ( h0Ref->getParentEdge() != NULL ) {
                        int edgeIdx;
                        for ( edgeIdx = 0;
                              edgeIdx < solidRef->getEdgesList().size();
                              edgeIdx++ ) {
                            if ( solidRef->getEdgesList().get(edgeIdx) ==
                                 h0Ref->getParentEdge() ) {
                                solidRef->getEdgesList().remove(edgeIdx);
                                solidRef->retireEdge(h0Ref->getParentEdge());
                                break;
                            }
                        }
                    }
                    solidRef->retireHalfEdge(h0Ref);
                    solidRef->retireLoop(loop0Ref);
                    solidRef->retireFace(faceRef);
                    continue; // don't increment i: next face slides to i
                }
            }
            // Try to absorb into adjacent face via lkef. When lkef
            // succeeds, the absorbed vertices may make the adjacent face
            // non-planar; restart the scan from index 0 so it is re-checked.
            BOOLEAN killed = FALSE;
            int k;
            for ( k = 0; k < loop0Ref->getHalfEdgesList().size(); k++ ) {
                /// BORROW: result of `CircularArrayList::get`; valid in this function; never
                /// deleted here.
                _PolyhedralBoundedSolidHalfEdge* hRef =
                    loop0Ref->getHalfEdgesList().get(k);
                if ( hRef != NULL &&
                     hRef->mirrorHalfEdge() != NULL &&
                     hRef->mirrorHalfEdge()->getParentLoop() != NULL &&
                     hRef->mirrorHalfEdge()->getParentLoop()->getParentFace() != faceRef ) {
                    PolyhedralBoundedSolidEulerOperators::lkef(
                        solidRef, hRef->mirrorHalfEdge(), hRef);
                    killed = TRUE;
                    break;
                }
            }
            if ( killed ) {
                i = 0; // restart to re-check faces that absorbed the triangle
            }
            else {
                i++;
            }
            continue;
        }
        lastTriangulatedFaceCount +=
            _PolyhedralBoundedSolidFaceTriangulator::triangulate(solidRef,
                faceRef);
        i++;
    }
}

/** Adds to `reached` every face connected to `seedRef` through edges. */
void Finisher::flood(_PolyhedralBoundedSolidFace* seedRef, FaceSet& reached,
    FaceList* componentRef)
{
    FaceList pending;
    int i;

    if ( seedRef == NULL || reached.containsKey(seedRef) ) {
        return;
    }
    reached.put(seedRef, TRUE);
    pending.add(seedRef);
    while ( !pending.isEmpty() ) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* faceRef =
            pending.get(pending.size() - 1);
        pending.remove((long)(pending.size() - 1));
        if ( componentRef != NULL ) {
            componentRef->add(faceRef);
        }
        for ( i = 0; i < faceRef->getBoundariesList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(i);
            /// BORROW: result of `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in
            /// this function; never deleted here.
            _PolyhedralBoundedSolidHalfEdge* startRef =
                loopRef->getBoundaryStartHalfEdge();
            /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this
            /// function; never deleted here.
            _PolyhedralBoundedSolidHalfEdge* heRef = startRef;
            int guard = loopRef->getHalfEdgesList().size();
            if ( startRef == NULL ) {
                continue;
            }
            do {
                /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::mirrorHalfEdge`; valid in
                /// this function; never deleted here.
                _PolyhedralBoundedSolidHalfEdge* mateRef =
                    heRef->mirrorHalfEdge();
                if ( mateRef != NULL && mateRef->getParentLoop() != NULL &&
                     mateRef->getParentLoop()->getParentFace() != NULL &&
                     !reached.containsKey(mateRef->getParentLoop()->getParentFace()) ) {
                    reached.put(mateRef->getParentLoop()->getParentFace(), TRUE);
                    pending.add(mateRef->getParentLoop()->getParentFace());
                }
                heRef = heRef->next();
                guard--;
            } while ( heRef != NULL && heRef != startRef && guard >= 0 );
        }
    }
}

//= Shells that the curve does not cut =====================================

/**
One face of every shell of `solidRef` that no cut reaches and that the
result takes. The whole shell is on the same side of `otherRef`: the one of
any of its points that is not a plain contact.
@param cutFaces faces that lead to every part of `solidRef` that has been
       cut
@param otherRef the other solid, as it was before the operation edited it
*/
Finisher::FaceList Finisher::shellsToKeep(int which,
    PolyhedralBoundedSolid* solidRef,
    FaceList& cutFaces,
    PolyhedralBoundedSolid* otherRef, int op)
{
    FaceList seeds;
    FaceSet reached;
    FacePlanes otherFaces(otherRef);
    int i;

    for ( i = 0; i < cutFaces.size(); i++ ) {
        flood(cutFaces.get(i), reached, NULL);
    }
    for ( i = 0; i < solidRef->getPolygonsList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* faceRef = solidRef->getPolygonsList().get(i);
        if ( reached.containsKey(faceRef) ) {
            continue;
        }
        FaceList shell;
        flood(faceRef, reached, &shell);
        BOOLEAN inside = shellCountsAsInside(which, shell, otherRef,
            otherFaces.list(), op);
        if ( _PolyhedralBoundedSolidSetNeighborhoodClassifier::isKept(
                 which, inside, op) ) {
            seeds.add(faceRef);
            tracePipelineSummary(String("finish keeps a whole shell of ") +
                str(shell.size()) + " faces, counted as " +
                (inside ? "inside" : "outside") + " the other solid");
        }
    }
    return seeds;
}

/**
A point away from the other surface decides. Only a shell that is all
over the other surface is decided by the faces that they share.
*/
BOOLEAN Finisher::shellCountsAsInside(int which,
    FaceList& shell,
    PolyhedralBoundedSolid* otherRef, const FaceGeometries& otherFaces, int op)
{
    double tolerance = _PolyhedralBoundedSolidSetIntersector::reach(1.0);
    int sharedOrientation = 0;
    int i;

    for ( i = 0; i < shell.size(); i++ ) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* faceRef = shell.get(i);
        Vector3Dd witness;
        if ( !_PolyhedralBoundedSolidSetNonIntersectingClassifier
                 ::faceInteriorWitness(faceRef, witness) ) {
            continue;
        }
        int status = _PolyhedralBoundedSolidSetNonIntersectingClassifier
            ::classifyPointAgainstSolid(otherRef, otherFaces, witness,
                tolerance);
        if ( status != Geometry::LIMIT ) {
            return status == Geometry::INSIDE;
        }
        if ( sharedOrientation == 0 ) {
            sharedOrientation = orientationOfSharedSurface(faceRef, witness,
                otherRef, otherFaces);
        }
    }
    if ( sharedOrientation == 0 ) {
        String message = String("Boolean operation cannot tell on which ") +
            "side of the other solid a shell of " + str(shell.size()) +
            " faces lies";
        throw SolidOperationFailedException(message);
    }
    return _PolyhedralBoundedSolidSetNeighborhoodClassifier
        ::sharedSurfaceCountsAsInside(which, sharedOrientation > 0, op);
}

/**
1 or -1 when `point`, inside `faceRef`, is on a parallel face of `otherRef`
with the same or the opposite normal; 0 when it is on none.
*/
int Finisher::orientationOfSharedSurface(_PolyhedralBoundedSolidFace* faceRef,
    const Vector3Dd& point, PolyhedralBoundedSolid* otherRef, const FaceGeometries& otherFaces)
{
    Vector3Dd normal = faceRef->containingPlaneNormal();
    double tolerance = _PolyhedralBoundedSolidSetIntersector::reach(1.0);
    int i;

    for ( i = 0; i < otherFaces.size(); i++ ) {
        /// BORROW: result of `PolyhedralBoundedSolidFaceGeometry::getPlane`; valid in this
        /// function; never deleted here.
        InfinitePlane* planeRef = otherFaces.get(i)->getPlane();
        if ( planeRef != NULL &&
             fabs(planeRef->pointDistance(point)) <= tolerance &&
             PolyhedralBoundedSolidNumericPolicy::unitVectorsParallel(
                 normal, planeRef->getNormal(), numericContext) &&
             otherRef->getPolygonsList().get(i)->testPointInside(point,
                 tolerance, planeRef) != Geometry::OUTSIDE ) {
            return normal.dotProduct(planeRef->getNormal()) > 0.0 ? 1 : -1;
        }
    }
    return 0;
}

//= Answer integration =====================================================

void Finisher::finishWithoutCurve(PolyhedralBoundedSolid* solidARef,
    PolyhedralBoundedSolid* solidBRef, PolyhedralBoundedSolid* outResRef, int op)
{
    _SetOperationContext ctx(1.0);

    finish(solidARef, solidBRef, solidARef, solidBRef, outResRef, op, ctx);
}

void Finisher::finish(PolyhedralBoundedSolid* inSolidARef,
    PolyhedralBoundedSolid* inSolidBRef, PolyhedralBoundedSolid* originalARef,
    PolyhedralBoundedSolid* originalBRef, PolyhedralBoundedSolid* outResRef, int op,
    _SetOperationContext& ctx)
{
    FaceList keptA;
    FaceList keptB;
    FaceList cutA;
    FaceList cutB;
    int curves = ctx.getSonfa().size();
    int i;

    tracePipelineSummary(String("finish start op=") + str(op) +
        " curves=" + str(curves));
    for ( i = 0; i < curves; i++ ) {
        keptA.add(openNullFace(_SetOperationCurveRay::A, inSolidARef,
            ctx.getSonfa().get(i), ctx, op, cutA));
        keptB.add(openNullFace(_SetOperationCurveRay::B, inSolidBRef,
            ctx.getSonfb().get(i), ctx, op, cutB));
    }

    // Shells that the curve does not reach are not connected to any
    // null face. Both lists are made before a solid is taken apart.
    FaceList wholeShellsOfA = shellsToKeep(
        _SetOperationCurveRay::A, inSolidARef, cutA, originalBRef, op);
    FaceList wholeShellsOfB = shellsToKeep(
        _SetOperationCurveRay::B, inSolidBRef, cutB, originalARef, op);

    if ( op == SUBTRACT ) {
        inSolidBRef->revert();
    }
    for ( i = 0; i < curves; i++ ) {
        movefac(keptA.get(i), outResRef);
        movefac(keptB.get(i), outResRef);
    }
    for ( i = 0; i < wholeShellsOfA.size(); i++ ) {
        movefac(wholeShellsOfA.get(i), outResRef);
    }
    for ( i = 0; i < wholeShellsOfB.size(); i++ ) {
        movefac(wholeShellsOfB.get(i), outResRef);
    }
    cleanup(outResRef);

    for ( i = 0; i < curves; i++ ) {
        glue(outResRef, keptA.get(i), keptB.get(i));
    }
    cleanup(outResRef);
    triangulateNonPlanarFaces(outResRef);
    PolyhedralBoundedSolidTopologyEditing::compactIds(outResRef);
    tracePipelineSummary(
        String("finish end outRes faces=") +
        str(outResRef->getPolygonsList().size()) +
        " edges=" + str(outResRef->getEdgesList().size()) +
        " vertices=" + str(outResRef->getVerticesList().size()));
}

/**
Gives each copy of the curve in a null face a face of its own, which
separates the parts of the solid on the two sides of the curve.
@return the face of the part that the result takes
*/
_PolyhedralBoundedSolidFace* Finisher::openNullFace(int which,
    PolyhedralBoundedSolid* solidRef, _PolyhedralBoundedSolidFace* nullFaceRef,
    _SetOperationContext& ctx, int op,
    FaceList& cutFaces)
{
    if ( nullFaceRef->getBoundariesList().size() != 2 ) {
        String message = String("Boolean operation: a null face has ") +
            str(nullFaceRef->getBoundariesList().size()) + " loops instead of 2";
        throw SolidOperationFailedException(message);
    }
    /// ARENA: new face of the solid's `polygonsList`; deleted with the solid.
    _PolyhedralBoundedSolidFace* otherRef =
        PolyhedralBoundedSolidEulerOperators::lmfkrh(solidRef,
            nullFaceRef->getBoundariesList().get(1), solidRef->getMaxFaceId() + 1);
    BOOLEAN inside = *ctx.getInsideByVertex().get(nullFaceRef->getBoundariesList().get(0)
        ->getBoundaryStartHalfEdge()->getStartingVertex());

    cutFaces.add(nullFaceRef);
    cutFaces.add(otherRef);
    return _PolyhedralBoundedSolidSetNeighborhoodClassifier::isKept(which,
        inside, op) ? nullFaceRef : otherRef;
}

/**
Glues the two copies of the curve ([MANT1988] Programs 12.9 and 15.15).
The curve can pass more than once through a point, so the loops are
matched by a segment and not by a vertex.
*/
void Finisher::glue(PolyhedralBoundedSolid* solidRef,
    _PolyhedralBoundedSolidFace* faceARef, _PolyhedralBoundedSolidFace* faceBRef)
{
    /// BORROW: `h1nextRef`, result of `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`;
    /// valid in this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* h1Ref =
        faceARef->getBoundariesList().get(0)->getBoundaryStartHalfEdge();
    /// BORROW: result of `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* startRef =
        faceBRef->getBoundariesList().get(0)->getBoundaryStartHalfEdge();
    /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* h2Ref = startRef;
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* h1nextRef;

    while ( !isSegmentOf(h1Ref, h2Ref->previous()) ) {
        h2Ref = h2Ref->next();
        if ( h2Ref == startRef ) {
            String message = "Boolean operation: the two copies of the intersection "
                "curve do not match";
            throw SolidOperationFailedException(message);
        }
    }
    if ( faceARef->getBoundariesList().get(0)->getHalfEdgesList().size() !=
         faceBRef->getBoundariesList().get(0)->getHalfEdgesList().size() ) {
        String message = "Boolean operation: the two copies of the intersection "
            "curve have different lengths";
        throw SolidOperationFailedException(message);
    }
    PolyhedralBoundedSolidEulerOperators::lkfmrh(solidRef, faceARef, faceBRef);
    PolyhedralBoundedSolidEulerOperators::lmekr(solidRef, h1Ref, h2Ref);
    PolyhedralBoundedSolidEulerOperators::lkev(solidRef, h1Ref->previous(),
        h2Ref->previous());
    while ( h1Ref->next() != h2Ref ) {
        h1nextRef = h1Ref->next();
        PolyhedralBoundedSolidEulerOperators::lmef(solidRef, h1Ref->next(),
            h1Ref->previous(), solidRef->getMaxFaceId() + 1);
        PolyhedralBoundedSolidEulerOperators::lkev(solidRef, h1Ref->next(),
            h1Ref->next()->mirrorHalfEdge());
        PolyhedralBoundedSolidEulerOperators::lkef(solidRef,
            h1Ref->mirrorHalfEdge(), h1Ref);
        h1Ref = h1nextRef;
    }
    PolyhedralBoundedSolidEulerOperators::lkef(solidRef, h1Ref->mirrorHalfEdge(),
        h1Ref);
}

/** True when `backRef` goes over the same segment as `heRef`, backwards. */
BOOLEAN Finisher::isSegmentOf(_PolyhedralBoundedSolidHalfEdge* heRef,
    _PolyhedralBoundedSolidHalfEdge* backRef)
{
    double tolerance = numericContext.bigEpsilon();

    return heRef->vertexPositionMatch(backRef->next(), tolerance) &&
        heRef->next()->vertexPositionMatch(backRef, tolerance);
}

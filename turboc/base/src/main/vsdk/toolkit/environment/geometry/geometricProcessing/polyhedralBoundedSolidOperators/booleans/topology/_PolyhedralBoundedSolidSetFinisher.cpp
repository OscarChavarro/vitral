//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#include <math.h>

#include "java/lang/String.h"
#include "vsdk/toolkit/common/Cpp98Support.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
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
    PolyhedralBoundedSolid* solid;
    BOOLEAN isMade;
    ArrayList<PolyhedralBoundedSolidFaceGeometry*> planes;

    FacePlanes(const FacePlanes& other);
    FacePlanes& operator=(const FacePlanes& other);

public:
    explicit FacePlanes(PolyhedralBoundedSolid* solid)
        : solid(solid), isMade(FALSE) {}

    ~FacePlanes()
    {
        PolyhedralBoundedSolidFaceGeometry::dispose(planes);
    }

    const ArrayList<PolyhedralBoundedSolidFaceGeometry*>& list()
    {
        if ( !isMade ) {
            PolyhedralBoundedSolidFaceGeometry::of(solid, planes);
            isMade = TRUE;
        }
        return planes;
    }
};

int Finisher::getLastTriangulatedFaceCount()
{
    return lastTriangulatedFaceCount;
}

void Finisher::triangulateNonPlanarFaces(PolyhedralBoundedSolid* solid)
{
    int i;
    int safetyCount;
    int maxIterations;
    int initialCount;

    lastTriangulatedFaceCount = 0;
    i = 0;
    safetyCount = 0;
    initialCount = solid->getPolygonsList().size();
    maxIterations = 50 * (initialCount + 1);
    while ( i < solid->getPolygonsList().size() &&
            safetyCount < maxIterations ) {
        _PolyhedralBoundedSolidFace* face;
        int loopSize;

        safetyCount++;
        face = solid->getPolygonsList().get(i);
        if ( PolyhedralBoundedSolidGeometricValidator
                ::validateFaceIsPlanar(face) ) {
            i++;
            continue;
        }
        loopSize = face->getBoundariesList().get(0)->getHalfEdgesList().size();
        if ( face->getBoundariesList().size() == 1 && loopSize <= 3 ) {
            // Degenerate or collinear small face.
            _PolyhedralBoundedSolidLoop* loop0 =
                face->getBoundariesList().get(0);
            // Section 9.5 degenerate: size-1 self-referential face with orphaned
            // mirror cannot be killed via lkef. Prune it directly - the
            // edge is dangling (mirror has no parentLoop) so removing the
            // face and edge is safe and leaves the solid consistent.
            if ( loopSize == 1 &&
                 loop0->getHalfEdgesList().get(0) != NULL &&
                 loop0->getHalfEdgesList().get(0)->next() ==
                     loop0->getHalfEdgesList().get(0) ) {
                _PolyhedralBoundedSolidHalfEdge* h0 =
                    loop0->getHalfEdgesList().get(0);
                if ( h0->mirrorHalfEdge() == NULL ||
                     h0->mirrorHalfEdge()->getParentLoop() == NULL ) {
                    solid->getPolygonsList().remove(i);
                    if ( h0->getParentEdge() != NULL ) {
                        int edgeIdx;
                        for ( edgeIdx = 0;
                              edgeIdx < solid->getEdgesList().size();
                              edgeIdx++ ) {
                            if ( solid->getEdgesList().get(edgeIdx) ==
                                 h0->getParentEdge() ) {
                                solid->getEdgesList().remove(edgeIdx);
                                break;
                            }
                        }
                    }
                    continue; // don't increment i: next face slides to i
                }
            }
            // Try to absorb into adjacent face via lkef. When lkef
            // succeeds, the absorbed vertices may make the adjacent face
            // non-planar; restart the scan from index 0 so it is re-checked.
            BOOLEAN killed = FALSE;
            int k;
            for ( k = 0; k < loop0->getHalfEdgesList().size(); k++ ) {
                _PolyhedralBoundedSolidHalfEdge* h =
                    loop0->getHalfEdgesList().get(k);
                if ( h != NULL &&
                     h->mirrorHalfEdge() != NULL &&
                     h->mirrorHalfEdge()->getParentLoop() != NULL &&
                     h->mirrorHalfEdge()->getParentLoop()->getParentFace() != face ) {
                    PolyhedralBoundedSolidEulerOperators::lkef(
                        solid, h->mirrorHalfEdge(), h);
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
            _PolyhedralBoundedSolidFaceTriangulator::triangulate(solid,
                face);
        i++;
    }
}

/** Adds to `reached` every face connected to `seed` through edges. */
void Finisher::flood(_PolyhedralBoundedSolidFace* seed, FaceSet& reached,
    FaceList* component)
{
    FaceList pending;
    int i;

    if ( seed == NULL || reached.containsKey(seed) ) {
        return;
    }
    reached.put(seed, TRUE);
    pending.add(seed);
    while ( !pending.isEmpty() ) {
        _PolyhedralBoundedSolidFace* face =
            pending.get(pending.size() - 1);
        pending.remove((long)(pending.size() - 1));
        if ( component != NULL ) {
            component->add(face);
        }
        for ( i = 0; i < face->getBoundariesList().size(); i++ ) {
            _PolyhedralBoundedSolidLoop* loop = face->getBoundariesList().get(i);
            _PolyhedralBoundedSolidHalfEdge* start =
                loop->getBoundaryStartHalfEdge();
            _PolyhedralBoundedSolidHalfEdge* he = start;
            int guard = loop->getHalfEdgesList().size();
            if ( start == NULL ) {
                continue;
            }
            do {
                _PolyhedralBoundedSolidHalfEdge* mate =
                    he->mirrorHalfEdge();
                if ( mate != NULL && mate->getParentLoop() != NULL &&
                     mate->getParentLoop()->getParentFace() != NULL &&
                     !reached.containsKey(mate->getParentLoop()->getParentFace()) ) {
                    reached.put(mate->getParentLoop()->getParentFace(), TRUE);
                    pending.add(mate->getParentLoop()->getParentFace());
                }
                he = he->next();
                guard--;
            } while ( he != NULL && he != start && guard >= 0 );
        }
    }
}

//= Shells that the curve does not cut =====================================

/**
One face of every shell of `solid` that no cut reaches and that the
result takes. The whole shell is on the same side of `other`: the one of
any of its points that is not a plain contact.
@param cutFaces faces that lead to every part of `solid` that has been
       cut
@param other the other solid, as it was before the operation edited it
*/
Finisher::FaceList Finisher::shellsToKeep(int which,
    PolyhedralBoundedSolid* solid,
    FaceList& cutFaces,
    PolyhedralBoundedSolid* other, int op)
{
    FaceList seeds;
    FaceSet reached;
    FacePlanes otherFaces(other);
    int i;

    for ( i = 0; i < cutFaces.size(); i++ ) {
        flood(cutFaces.get(i), reached, NULL);
    }
    for ( i = 0; i < solid->getPolygonsList().size(); i++ ) {
        _PolyhedralBoundedSolidFace* face = solid->getPolygonsList().get(i);
        if ( reached.containsKey(face) ) {
            continue;
        }
        FaceList shell;
        flood(face, reached, &shell);
        BOOLEAN inside = shellCountsAsInside(which, shell, other,
            otherFaces.list(), op);
        if ( _PolyhedralBoundedSolidSetNeighborhoodClassifier::isKept(
                 which, inside, op) ) {
            seeds.add(face);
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
    PolyhedralBoundedSolid* other, const FaceGeometries& otherFaces, int op)
{
    double tolerance = _PolyhedralBoundedSolidSetIntersector::reach(1.0);
    int sharedOrientation = 0;
    int i;

    for ( i = 0; i < shell.size(); i++ ) {
        _PolyhedralBoundedSolidFace* face = shell.get(i);
        Vector3Dd witness;
        if ( !_PolyhedralBoundedSolidSetNonIntersectingClassifier
                 ::faceInteriorWitness(face, witness) ) {
            continue;
        }
        int status = _PolyhedralBoundedSolidSetNonIntersectingClassifier
            ::classifyPointAgainstSolid(other, otherFaces, witness,
                tolerance);
        if ( status != Geometry::LIMIT ) {
            return status == Geometry::INSIDE;
        }
        if ( sharedOrientation == 0 ) {
            sharedOrientation = orientationOfSharedSurface(face, witness,
                other, otherFaces);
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
1 or -1 when `point`, inside `face`, is on a parallel face of `other`
with the same or the opposite normal; 0 when it is on none.
*/
int Finisher::orientationOfSharedSurface(_PolyhedralBoundedSolidFace* face,
    const Vector3Dd& point, PolyhedralBoundedSolid* other, const FaceGeometries& otherFaces)
{
    Vector3Dd normal = face->containingPlaneNormal();
    double tolerance = _PolyhedralBoundedSolidSetIntersector::reach(1.0);
    int i;

    for ( i = 0; i < otherFaces.size(); i++ ) {
        InfinitePlane* plane = otherFaces.get(i)->getPlane();
        if ( plane != NULL &&
             fabs(plane->pointDistance(point)) <= tolerance &&
             PolyhedralBoundedSolidNumericPolicy::unitVectorsParallel(
                 normal, plane->getNormal(), numericContext) &&
             other->getPolygonsList().get(i)->testPointInside(point,
                 tolerance, plane) != Geometry::OUTSIDE ) {
            return normal.dotProduct(plane->getNormal()) > 0.0 ? 1 : -1;
        }
    }
    return 0;
}

//= Answer integration =====================================================

void Finisher::finishWithoutCurve(PolyhedralBoundedSolid* solidA,
    PolyhedralBoundedSolid* solidB, PolyhedralBoundedSolid* outRes, int op)
{
    _SetOperationContext ctx(1.0);

    finish(solidA, solidB, solidA, solidB, outRes, op, ctx);
}

void Finisher::finish(PolyhedralBoundedSolid* inSolidA,
    PolyhedralBoundedSolid* inSolidB, PolyhedralBoundedSolid* originalA,
    PolyhedralBoundedSolid* originalB, PolyhedralBoundedSolid* outRes, int op,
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
        keptA.add(openNullFace(_SetOperationCurveRay::A, inSolidA,
            ctx.getSonfa().get(i), ctx, op, cutA));
        keptB.add(openNullFace(_SetOperationCurveRay::B, inSolidB,
            ctx.getSonfb().get(i), ctx, op, cutB));
    }

    // Shells that the curve does not reach are not connected to any
    // null face. Both lists are made before a solid is taken apart.
    FaceList wholeShellsOfA = shellsToKeep(
        _SetOperationCurveRay::A, inSolidA, cutA, originalB, op);
    FaceList wholeShellsOfB = shellsToKeep(
        _SetOperationCurveRay::B, inSolidB, cutB, originalA, op);

    if ( op == SUBTRACT ) {
        inSolidB->revert();
    }
    for ( i = 0; i < curves; i++ ) {
        movefac(keptA.get(i), outRes);
        movefac(keptB.get(i), outRes);
    }
    for ( i = 0; i < wholeShellsOfA.size(); i++ ) {
        movefac(wholeShellsOfA.get(i), outRes);
    }
    for ( i = 0; i < wholeShellsOfB.size(); i++ ) {
        movefac(wholeShellsOfB.get(i), outRes);
    }
    cleanup(outRes);

    for ( i = 0; i < curves; i++ ) {
        glue(outRes, keptA.get(i), keptB.get(i));
    }
    cleanup(outRes);
    triangulateNonPlanarFaces(outRes);
    PolyhedralBoundedSolidTopologyEditing::compactIds(outRes);
    tracePipelineSummary(
        String("finish end outRes faces=") +
        str(outRes->getPolygonsList().size()) +
        " edges=" + str(outRes->getEdgesList().size()) +
        " vertices=" + str(outRes->getVerticesList().size()));
}

/**
Gives each copy of the curve in a null face a face of its own, which
separates the parts of the solid on the two sides of the curve.
@return the face of the part that the result takes
*/
_PolyhedralBoundedSolidFace* Finisher::openNullFace(int which,
    PolyhedralBoundedSolid* solid, _PolyhedralBoundedSolidFace* nullFace,
    _SetOperationContext& ctx, int op,
    FaceList& cutFaces)
{
    if ( nullFace->getBoundariesList().size() != 2 ) {
        String message = String("Boolean operation: a null face has ") +
            str(nullFace->getBoundariesList().size()) + " loops instead of 2";
        throw SolidOperationFailedException(message);
    }
    _PolyhedralBoundedSolidFace* other =
        PolyhedralBoundedSolidEulerOperators::lmfkrh(solid,
            nullFace->getBoundariesList().get(1), solid->getMaxFaceId() + 1);
    BOOLEAN inside = *ctx.getInsideByVertex().get(nullFace->getBoundariesList().get(0)
        ->getBoundaryStartHalfEdge()->getStartingVertex());

    cutFaces.add(nullFace);
    cutFaces.add(other);
    return _PolyhedralBoundedSolidSetNeighborhoodClassifier::isKept(which,
        inside, op) ? nullFace : other;
}

/**
Glues the two copies of the curve ([MANT1988] Programs 12.9 and 15.15).
The curve can pass more than once through a point, so the loops are
matched by a segment and not by a vertex.
*/
void Finisher::glue(PolyhedralBoundedSolid* solid,
    _PolyhedralBoundedSolidFace* faceA, _PolyhedralBoundedSolidFace* faceB)
{
    _PolyhedralBoundedSolidHalfEdge* h1 =
        faceA->getBoundariesList().get(0)->getBoundaryStartHalfEdge();
    _PolyhedralBoundedSolidHalfEdge* start =
        faceB->getBoundariesList().get(0)->getBoundaryStartHalfEdge();
    _PolyhedralBoundedSolidHalfEdge* h2 = start;
    _PolyhedralBoundedSolidHalfEdge* h1next;

    while ( !isSegmentOf(h1, h2->previous()) ) {
        h2 = h2->next();
        if ( h2 == start ) {
            String message = "Boolean operation: the two copies of the intersection "
                "curve do not match";
            throw SolidOperationFailedException(message);
        }
    }
    if ( faceA->getBoundariesList().get(0)->getHalfEdgesList().size() !=
         faceB->getBoundariesList().get(0)->getHalfEdgesList().size() ) {
        String message = "Boolean operation: the two copies of the intersection "
            "curve have different lengths";
        throw SolidOperationFailedException(message);
    }
    PolyhedralBoundedSolidEulerOperators::lkfmrh(solid, faceA, faceB);
    PolyhedralBoundedSolidEulerOperators::lmekr(solid, h1, h2);
    PolyhedralBoundedSolidEulerOperators::lkev(solid, h1->previous(),
        h2->previous());
    while ( h1->next() != h2 ) {
        h1next = h1->next();
        PolyhedralBoundedSolidEulerOperators::lmef(solid, h1->next(),
            h1->previous(), solid->getMaxFaceId() + 1);
        PolyhedralBoundedSolidEulerOperators::lkev(solid, h1->next(),
            h1->next()->mirrorHalfEdge());
        PolyhedralBoundedSolidEulerOperators::lkef(solid,
            h1->mirrorHalfEdge(), h1);
        h1 = h1next;
    }
    PolyhedralBoundedSolidEulerOperators::lkef(solid, h1->mirrorHalfEdge(),
        h1);
}

/** True when `back` goes over the same segment as `he`, backwards. */
BOOLEAN Finisher::isSegmentOf(_PolyhedralBoundedSolidHalfEdge* he,
    _PolyhedralBoundedSolidHalfEdge* back)
{
    double tolerance = numericContext.bigEpsilon();

    return he->vertexPositionMatch(back->next(), tolerance) &&
        he->next()->vertexPositionMatch(back, tolerance);
}

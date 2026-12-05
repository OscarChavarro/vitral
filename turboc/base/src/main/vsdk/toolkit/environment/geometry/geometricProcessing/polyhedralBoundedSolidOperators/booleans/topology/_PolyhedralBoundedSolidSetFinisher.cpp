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

<<<<<<< Updated upstream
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
=======
int Finisher::sanitizePairedFaces(FaceList& sonfa, FaceList& sonfb,
    const ConnectResult& pairs)
{
    FaceList matchedA;
    FaceList matchedB;
    long i;
    long j;

    ArrayList<BOOLEAN> usedB(Collections<BOOLEAN>::nCopies(sonfb.size(), FALSE));

    for ( i = 0; i < sonfa.size(); i++ ) {
        _PolyhedralBoundedSolidFace* faceA = sonfa.get(i);
        int pairIndexA;
        BOOLEAN validA = hasUsableIntegrationRing(faceA);

        if ( !validA ) {
            if ( isPipelineSummaryTraceEnabled() ) {
                tracePipelineSummary(String("finish sanitize skip A ") +
                    integrationRingSummary(faceA, pairs));
            }
            continue;
        }

        pairIndexA = pairs.pairIndexA(faceA);
        for ( j = 0; j < sonfb.size(); j++ ) {
            _PolyhedralBoundedSolidFace* faceB = sonfb.get(j);
            int pairIndexB;
            BOOLEAN validB;

            if ( usedB.get(j) ) {
                continue;
            }
            validB = hasUsableIntegrationRing(faceB);
            if ( !validB ) {
                if ( isPipelineSummaryTraceEnabled() ) {
                    tracePipelineSummary(String("finish sanitize skip B ") +
                        integrationRingSummary(faceB, pairs));
                }
                continue;
            }
            pairIndexB = pairs.pairIndexB(faceB);
            if ( pairIndexA != -1 && pairIndexA == pairIndexB ) {
                if ( isPipelineSummaryTraceEnabled() ) {
                    tracePipelineSummary(String("finish sanitize match A ") +
                        integrationRingSummary(faceA, pairs) + " B " +
                        integrationRingSummary(faceB, pairs));
                }
                matchedA.add(faceA);
                matchedB.add(faceB);
                usedB.get(j) = TRUE;
                break;
            }
        }
    }
>>>>>>> Stashed changes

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
        loopSize = face->boundariesList.get(0)->halfEdgesList.size();
        if ( face->boundariesList.size() == 1 && loopSize <= 3 ) {
            // Degenerate or collinear small face.
            _PolyhedralBoundedSolidLoop* loop0 =
                face->boundariesList.get(0);
            // Section 9.5 degenerate: size-1 self-referential face with orphaned
            // mirror cannot be killed via lkef. Prune it directly - the
            // edge is dangling (mirror has no parentLoop) so removing the
            // face and edge is safe and leaves the solid consistent.
            if ( loopSize == 1 &&
                 loop0->halfEdgesList.get(0) != NULL &&
                 loop0->halfEdgesList.get(0)->next() ==
                     loop0->halfEdgesList.get(0) ) {
                _PolyhedralBoundedSolidHalfEdge* h0 =
                    loop0->halfEdgesList.get(0);
                if ( h0->mirrorHalfEdge() == NULL ||
                     h0->mirrorHalfEdge()->parentLoop == NULL ) {
                    solid->getPolygonsList().remove(i);
                    if ( h0->parentEdge != NULL ) {
                        int edgeIdx;
                        for ( edgeIdx = 0;
                              edgeIdx < solid->getEdgesList().size();
                              edgeIdx++ ) {
                            if ( solid->getEdgesList().get(edgeIdx) ==
                                 h0->parentEdge ) {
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
            for ( k = 0; k < loop0->halfEdgesList.size(); k++ ) {
                _PolyhedralBoundedSolidHalfEdge* h =
                    loop0->halfEdgesList.get(k);
                if ( h != NULL &&
                     h->mirrorHalfEdge() != NULL &&
                     h->mirrorHalfEdge()->parentLoop != NULL &&
                     h->mirrorHalfEdge()->parentLoop->parentFace != face ) {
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
<<<<<<< Updated upstream
        lastTriangulatedFaceCount +=
            _PolyhedralBoundedSolidFaceTriangulator::triangulate(solid,
                face);
        i++;
=======
        scan = face->boundariesList.get(0)->boundaryStartHalfEdge;
        if ( scan == 0 ) {
            i++;
            continue;
        }
        ToleranceContext context = PolyhedralBoundedSolidNumericPolicy::forFace(face);
        ear = findNonDegenerateEar(scan, loopSize, context);
        if ( ear == 0 ) {
            i++;
            continue;
        }
        next = ear->next();
        prev = ear->previous();
        if ( next == 0 || prev == 0 || next == prev ||
             next->parentLoop != ear->parentLoop ||
             prev->parentLoop != ear->parentLoop ) {
            i++;
            continue;
        }
        newFaceId = (idNamespace != 0) ?
            idNamespace->nextFaceId(solid) :
            solid->getMaxFaceId() + 1;
        if ( PolyhedralBoundedSolidEulerOperators::lmef(solid, next, prev,
                newFaceId) == 0 ) {
            i++;
        }
        else {
            lastTriangulatedFaceCount++;
        }
    }
}

void Finisher::exchange(FaceList& faces, int i, int j)
{
    _PolyhedralBoundedSolidFace* exchanged = faces.get(i);

    faces.get(i) = faces.get(j);
    faces.get(j) = exchanged;
}

/**
Adds to `counts` the answer for one face: element 0 when a point of its
interior is strictly inside `other`, element 1 when strictly outside.
A face without such a point, or with it on the boundary of `other`,
adds nothing.
*/
void Finisher::countSide(_PolyhedralBoundedSolidFace* face,
    PolyhedralBoundedSolid* other, const FaceGeometryList& otherFaces,
    int counts[2])
{
    Vector3Dd witness;

    if ( !_PolyhedralBoundedSolidSetNonIntersectingClassifier
              ::faceInteriorWitness(face, witness) ) {
        return;
    }
    int status = _PolyhedralBoundedSolidSetNonIntersectingClassifier
        ::classifyPointAgainstSolid(other, otherFaces, witness);
    if ( status == Geometry::INSIDE ) {
        counts[0]++;
    }
    else if ( status == Geometry::OUTSIDE ) {
        counts[1]++;
    }
}

/**
`countSide` over the faces across the half-edges of `loop`, each
face once.
*/
void Finisher::sidesAcross(_PolyhedralBoundedSolidLoop* loop,
    PolyhedralBoundedSolid* other, const FaceGeometryList& otherFaces,
    int counts[2])
{
    TreeSet<_PolyhedralBoundedSolidFace*> counted;
    _PolyhedralBoundedSolidHalfEdge* start = loop->boundaryStartHalfEdge;
    _PolyhedralBoundedSolidHalfEdge* he = start;
    long guard = loop->halfEdgesList.size();

    counts[0] = 0;
    counts[1] = 0;
    if ( start == 0 ) {
        return;
    }
    do {
        _PolyhedralBoundedSolidHalfEdge* mate = he->mirrorHalfEdge();
        if ( mate != 0 && mate->parentLoop != 0 &&
             mate->parentLoop->parentFace != loop->parentFace &&
             !counted.contains(mate->parentLoop->parentFace) ) {
            counted.add(mate->parentLoop->parentFace);
            countSide(mate->parentLoop->parentFace, other, otherFaces,
                counts);
        }
        he = he->next();
        guard--;
    } while ( he != 0 && he != start && guard >= 0 );
}

/**
True when the outer loop of `face` runs through the points of its ring
and no others: the face is the null face between the two copies of a
cut, without area of its own.
*/
BOOLEAN Finisher::isBand(_PolyhedralBoundedSolidFace* face)
{
    _PolyhedralBoundedSolidLoop* outer = face->boundariesList.get(0);
    _PolyhedralBoundedSolidLoop* ring = face->boundariesList.get(1);
    ToleranceContext context =
        PolyhedralBoundedSolidNumericPolicy::forFace(face);
    long i;
    long j;

    for ( i = 0; i < outer->halfEdgesList.size(); i++ ) {
        BOOLEAN found = FALSE;
        for ( j = 0; j < ring->halfEdgesList.size() && !found; j++ ) {
            found = PolyhedralBoundedSolidNumericPolicy::pointsCoincident(
                outer->halfEdgesList.get(i)->startingVertex->position,
                ring->halfEdgesList.get(j)->startingVertex->position,
                context);
        }
        if ( !found ) {
            return FALSE;
        }
    }
    return TRUE;
}

/**
`face` is a null face of connect: its ring is one copy of a cut. By
convention the faces across the ring are the part of the solid inside
`other`, and what lies on the side of the outer loop (the faces across
it for a band, the face itself otherwise) is the part outside. True
when both sides say the opposite and neither has a face that says
otherwise.
*/
BOOLEAN Finisher::sidesAreSwapped(_PolyhedralBoundedSolidFace* face,
    PolyhedralBoundedSolid* other, const FaceGeometryList& otherFaces,
    int cut, const char* name)
{
    int inside[2];
    int outside[2];

    sidesAcross(face->boundariesList.get(1), other, otherFaces, inside);
    if ( isBand(face) ) {
        sidesAcross(face->boundariesList.get(0), other, otherFaces,
            outside);
>>>>>>> Stashed changes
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
<<<<<<< Updated upstream
        _PolyhedralBoundedSolidFace* face =
            pending.get(pending.size() - 1);
        pending.remove((long)(pending.size() - 1));
        if ( component != NULL ) {
=======
        _PolyhedralBoundedSolidFace* face = pending.get(pending.size() - 1);
        pending.remove(pending.size() - 1);
        if ( component != 0 ) {
>>>>>>> Stashed changes
            component->add(face);
        }
        for ( i = 0; i < face->boundariesList.size(); i++ ) {
            _PolyhedralBoundedSolidLoop* loop = face->boundariesList.get(i);
            _PolyhedralBoundedSolidHalfEdge* start =
                loop->boundaryStartHalfEdge;
            _PolyhedralBoundedSolidHalfEdge* he = start;
            int guard = loop->halfEdgesList.size();
            if ( start == NULL ) {
                continue;
            }
            do {
                _PolyhedralBoundedSolidHalfEdge* mate =
                    he->mirrorHalfEdge();
                if ( mate != NULL && mate->parentLoop != NULL &&
                     mate->parentLoop->parentFace != NULL &&
                     !reached.containsKey(mate->parentLoop->parentFace) ) {
                    reached.put(mate->parentLoop->parentFace, TRUE);
                    pending.add(mate->parentLoop->parentFace);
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
<<<<<<< Updated upstream
        flood(cutFaces.get(i), reached, NULL);
=======
        flood(cutFaces.get(i), reached, 0);
>>>>>>> Stashed changes
    }
    for ( i = 0; i < solid->getPolygonsList().size(); i++ ) {
        _PolyhedralBoundedSolidFace* face = solid->getPolygonsList().get(i);
        if ( reached.containsKey(face) ) {
            continue;
        }
        FaceList shell;
        flood(face, reached, &shell);
<<<<<<< Updated upstream
        BOOLEAN inside = shellCountsAsInside(which, shell, other,
            otherFaces.list(), op);
        if ( _PolyhedralBoundedSolidSetNeighborhoodClassifier::isKept(
                 which, inside, op) ) {
=======
        if ( !haveOtherFaces ) {
            ToleranceContext context =
                PolyhedralBoundedSolidNumericPolicy::forSolids(solid, other);
            setNumericContext(&context);
            PolyhedralBoundedSolidFaceGeometry::of(other, otherFaces);
            haveOtherFaces = TRUE;
        }
        int side = Geometry::LIMIT;
        for ( j = 0; j < shell.size() && side == Geometry::LIMIT; j++ ) {
            _PolyhedralBoundedSolidFace* member = shell.get(j);
            for ( k = 0; k < member->boundariesList.size() &&
                  side == Geometry::LIMIT; k++ ) {
                _PolyhedralBoundedSolidHalfEdge* he = member
                    ->boundariesList.get(k)->boundaryStartHalfEdge;
                if ( he == 0 || he->startingVertex == 0 ) {
                    continue;
                }
                side = _PolyhedralBoundedSolidSetNonIntersectingClassifier
                    ::classifyPointAgainstSolid(other, otherFaces,
                        he->startingVertex->position);
            }
        }
        if ( (keepInside && side == Geometry::INSIDE) ||
             (!keepInside && side == Geometry::OUTSIDE) ) {
>>>>>>> Stashed changes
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
<<<<<<< Updated upstream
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
=======
    tracePipelineSummary(("finish start op=" + str(op) +
        " sonfa=" + str((int)sonfa.size()) +
        " sonfb=" + str((int)sonfb.size())).c_str());

    int oldsize = sanitizePairedFaces(sonfa, sonfb, pairs);
    inda = (op == INTERSECTION) ? (int)sonfa.size() : 0;
    indb = (op == UNION) ? 0 : (int)sonfb.size();

    // [MANT1988] Program 15.15 takes sonf[i] for the part of the solid
    // outside the other one and the face lmfkrh makes from its ring
    // for the part inside. That rests on the orientation every null
    // edge got on its way here. The parts themselves say which is
    // which: a point of the faces on each side of the cut is inside
    // the other solid or outside it. When they say the opposite of the
    // convention for a whole cut, the two faces are exchanged
    // (plan-stage11 Phase F).
    ArrayList<BOOLEAN> swappedA(Collections<BOOLEAN>::nCopies(oldsize, FALSE));
    ArrayList<BOOLEAN> swappedB(Collections<BOOLEAN>::nCopies(oldsize, FALSE));
    if ( oldsize > 0 ) {
        // Nothing edits the two solids while the sides are read, so
        // their face planes and boxes are computed once.
        ToleranceContext context =
            PolyhedralBoundedSolidNumericPolicy::forSolids(inSolidA, inSolidB);
        setNumericContext(&context);
        FaceGeometryList facesOfA;
        FaceGeometryList facesOfB;
        PolyhedralBoundedSolidFaceGeometry::of(inSolidA, facesOfA);
        PolyhedralBoundedSolidFaceGeometry::of(inSolidB, facesOfB);
        for ( i = 0; i < oldsize; i++ ) {
            swappedA.get(i) = sidesAreSwapped(sonfa.get(i), inSolidB,
                facesOfB, i, "A");
            swappedB.get(i) = sidesAreSwapped(sonfb.get(i), inSolidA,
                facesOfA, i, "B");
>>>>>>> Stashed changes
        }
    }
    return 0;
}

<<<<<<< Updated upstream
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
    int curves = ctx.sonfa.size();
    int i;

    tracePipelineSummary(String("finish start op=") + str(op) +
        " curves=" + str(curves));
    for ( i = 0; i < curves; i++ ) {
        keptA.add(openNullFace(_SetOperationCurveRay::A, inSolidA,
            ctx.sonfa.get(i), ctx, op, cutA));
        keptB.add(openNullFace(_SetOperationCurveRay::B, inSolidB,
            ctx.sonfb.get(i), ctx, op, cutB));
=======
    for ( i = 0; i < oldsize; i++ ) {
        f = PolyhedralBoundedSolidEulerOperators::lmfkrh(inSolidA,
            sonfa.get(i)->boundariesList.get(1), inSolidA->getMaxFaceId()+1);
        sonfa.add(f);

        f = PolyhedralBoundedSolidEulerOperators::lmfkrh(inSolidB,
            sonfb.get(i)->boundariesList.get(1), inSolidB->getMaxFaceId()+1);
        sonfb.add(f);
    }

    for ( i = 0; i < oldsize; i++ ) {
        if ( swappedA.get(i) ) {
            exchange(sonfa, i, i + oldsize);
        }
        if ( swappedB.get(i) ) {
            exchange(sonfb, i, i + oldsize);
        }
>>>>>>> Stashed changes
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
<<<<<<< Updated upstream
    for ( i = 0; i < curves; i++ ) {
        movefac(keptA.get(i), outRes);
        movefac(keptB.get(i), outRes);
    }
    for ( i = 0; i < wholeShellsOfA.size(); i++ ) {
        movefac(wholeShellsOfA.get(i), outRes);
    }
    for ( i = 0; i < wholeShellsOfB.size(); i++ ) {
=======

    for ( i = 0; i < oldsize; i++ ) {
        movefac(sonfa.get(i+inda), outRes);
        movefac(sonfb.get(i+indb), outRes);
    }
    for ( i = 0; i < (int)wholeShellsOfA.size(); i++ ) {
        movefac(wholeShellsOfA.get(i), outRes);
    }
    for ( i = 0; i < (int)wholeShellsOfB.size(); i++ ) {
>>>>>>> Stashed changes
        movefac(wholeShellsOfB.get(i), outRes);
    }
    cleanup(outRes);

<<<<<<< Updated upstream
    for ( i = 0; i < curves; i++ ) {
        glue(outRes, keptA.get(i), keptB.get(i));
=======
    for ( i = 0; i < oldsize; i++ ) {
        PolyhedralBoundedSolidEulerOperators::lkfmrh(outRes, sonfa.get(i+inda),
            sonfb.get(i+indb));
        PolyhedralBoundedSolidTopologyEditing::loopGlue(outRes, sonfa.get(i+inda));
>>>>>>> Stashed changes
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
    if ( nullFace->boundariesList.size() != 2 ) {
        String message = String("Boolean operation: a null face has ") +
            str(nullFace->boundariesList.size()) + " loops instead of 2";
        throw SolidOperationFailedException(message);
    }
    _PolyhedralBoundedSolidFace* other =
        PolyhedralBoundedSolidEulerOperators::lmfkrh(solid,
            nullFace->boundariesList.get(1), solid->getMaxFaceId() + 1);
    BOOLEAN inside = *ctx.insideByVertex.get(nullFace->boundariesList.get(0)
        ->boundaryStartHalfEdge->startingVertex);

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
        faceA->boundariesList.get(0)->boundaryStartHalfEdge;
    _PolyhedralBoundedSolidHalfEdge* start =
        faceB->boundariesList.get(0)->boundaryStartHalfEdge;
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
    if ( faceA->boundariesList.get(0)->halfEdgesList.size() !=
         faceB->boundariesList.get(0)->halfEdgesList.size() ) {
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

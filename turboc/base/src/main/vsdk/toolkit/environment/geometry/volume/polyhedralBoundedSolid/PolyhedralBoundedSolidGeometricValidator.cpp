#include <math.h>
#include <stdio.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidGeometricValidator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidFaceGeometry.h"
#include "java/util/ArrayDeque.h"
#include "java/util/TreeMap.txx"
#include "java/lang/Double.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/common/Cpp98Support.h"
#include "java/lang/Math.h"


typedef PolyhedralBoundedSolidNumericPolicy::ToleranceContext ToleranceContext;

static const double INVERTED_FACE_THRESHOLD = 0.5;

static void append(String* msg, const String& text)
{
    if ( msg != 0 ) {
        *msg += text.c_str();
    }
}

static String str(int value)
{
    return Cpp98Support::toString(value);
}

static int dominantCoordinateForPlane(const InfinitePlane* plane)
{
    Vector3Dd n = plane->getNormal();
    if ( fabs(n.x()) >= fabs(n.y()) && fabs(n.x()) >= fabs(n.z()) ) {
        return 1;
    }
    if ( fabs(n.y()) >= fabs(n.x()) && fabs(n.y()) >= fabs(n.z()) ) {
        return 2;
    }
    return 3;
}

static int dominantCoordinateForFace(_PolyhedralBoundedSolidFace* face)
{
    InfinitePlane* plane = face->getContainingPlane();
    int dominantCoordinate = dominantCoordinateForPlane(plane);
    delete plane;
    return dominantCoordinate;
}

static Vector2Dd projectPointTo2D(const Vector3Dd& in, int dominantCoordinate)
{
    if ( dominantCoordinate == 1 ) {
        return Vector2Dd(in.y(), in.z());
    }
    if ( dominantCoordinate == 2 ) {
        return Vector2Dd(in.x(), in.z());
    }
    return Vector2Dd(in.x(), in.y());
}

static double orientation2D(const Vector2Dd& a, const Vector2Dd& b, const Vector2Dd& c)
{
    return (b.x()-a.x())*(c.y()-a.y()) - (b.y()-a.y())*(c.x()-a.x());
}

static double length2D(const Vector2Dd& a, const Vector2Dd& b)
{
    double dx = b.x() - a.x();
    double dy = b.y() - a.y();

    return Math::sqrt(dx * dx + dy * dy);
}

/**
True when `p` is within the tolerance of the segment. The distance to
the line is compared, so the answer does not depend on the length of the
segment.
*/
static BOOLEAN pointOnSegment2D(const Vector2Dd& p, const Vector2Dd& a, const Vector2Dd& b,
                      double linearTolerance)
{
    if ( fabs(orientation2D(a, b, p)) >
         linearTolerance * length2D(a, b) ) {
        return FALSE;
    }
    double minX = Math::min(a.x(), b.x()) - linearTolerance;
    double maxX = Math::max(a.x(), b.x()) + linearTolerance;
    double minY = Math::min(a.y(), b.y()) - linearTolerance;
    double maxY = Math::max(a.y(), b.y()) + linearTolerance;
    return p.x() >= minX && p.x() <= maxX && p.y() >= minY && p.y() <= maxY;
}

/** True when the line from `a` to `b` separates `p` from `q` clearly. */
static BOOLEAN pointsOnBothSides2D(const Vector2Dd& p, const Vector2Dd& q,
                         const Vector2Dd& a, const Vector2Dd& b,
                         double linearTolerance)
{
    double tolerance = linearTolerance * length2D(a, b);
    double sideOfP = orientation2D(a, b, p);
    double sideOfQ = orientation2D(a, b, q);

    return (sideOfP > tolerance && sideOfQ < -tolerance) ||
           (sideOfP < -tolerance && sideOfQ > tolerance);
}

static BOOLEAN segmentsIntersect2D(const Vector2Dd& a1, const Vector2Dd& a2,
                         const Vector2Dd& b1, const Vector2Dd& b2,
                         const ToleranceContext& numericContext)
{
    double linearTolerance =
        PolyhedralBoundedSolidNumericPolicy::linearTolerance2D(numericContext);

    if ( pointsOnBothSides2D(b1, b2, a1, a2, linearTolerance) &&
         pointsOnBothSides2D(a1, a2, b1, b2, linearTolerance) ) {
        return TRUE;
    }

    return pointOnSegment2D(b1, a1, a2, linearTolerance) ||
           pointOnSegment2D(b2, a1, a2, linearTolerance) ||
           pointOnSegment2D(a1, b1, b2, linearTolerance) ||
           pointOnSegment2D(a2, b1, b2, linearTolerance);
}

/**
Two edges of one face that meet at a vertex of the solid. A boundary can
pass more than once through a vertex: two corners of a face that touch
there, with the surface of the solid going above one side and below the
other. The edges must have nothing else in common.
*/
static BOOLEAN edgesMeetOnlyAtSharedVertex(_PolyhedralBoundedSolidHalfEdge* heA,
                                 _PolyhedralBoundedSolidHalfEdge* heB,
                                 int dominantCoordinate,
                                 const ToleranceContext& numericContext)
{
    _PolyhedralBoundedSolidVertex* a1 = heA->getStartingVertex();
    _PolyhedralBoundedSolidVertex* a2 = heA->next()->getStartingVertex();
    _PolyhedralBoundedSolidVertex* b1 = heB->getStartingVertex();
    _PolyhedralBoundedSolidVertex* b2 = heB->next()->getStartingVertex();
    _PolyhedralBoundedSolidVertex* shared;

    if ( a1 == b1 || a1 == b2 ) {
        shared = a1;
    }
    else if ( a2 == b1 || a2 == b2 ) {
        shared = a2;
    }
    else {
        return FALSE;
    }
    Vector2Dd p = projectPointTo2D(shared->getPosition(), dominantCoordinate);
    Vector2Dd a = projectPointTo2D(
        (shared == a1 ? a2 : a1)->getPosition(), dominantCoordinate);
    Vector2Dd b = projectPointTo2D(
        (shared == b1 ? b2 : b1)->getPosition(), dominantCoordinate);
    double linearTolerance =
        PolyhedralBoundedSolidNumericPolicy::linearTolerance2D(numericContext);

    return !pointOnSegment2D(a, p, b, linearTolerance) &&
           !pointOnSegment2D(b, p, a, linearTolerance);
}

/**
Tolerances to look for elements that touch or cross each other: a tenth
of the usual ones. The set operations can leave details as small as the
usual ones, which must not be taken for contacts.
*/
static ToleranceContext contactContext(const ToleranceContext& numericContext)
{
    return PolyhedralBoundedSolidNumericPolicy::fromScale(
        0.1 * numericContext.modelScale());
}

static BOOLEAN loopHasSelfIntersection(_PolyhedralBoundedSolidFace* face,
                             _PolyhedralBoundedSolidLoop* loop,
                             const ToleranceContext& numericContext,
                             String* msg)
{
    long int n = loop->getHalfEdgesList().size();
    if ( n < 3 ) {
        append(msg, "  - Face [" + str(face->getId()) +
            "] has a loop with fewer than 3 edges.\n");
        return TRUE;
    }

    int dominantCoordinate = dominantCoordinateForFace(face);
    long int i;
    long int j;
    for ( i = 0; i < n; i++ ) {
        _PolyhedralBoundedSolidHalfEdge* heA = loop->getHalfEdgesList().get(i);
        _PolyhedralBoundedSolidHalfEdge* heANext = heA->next();
        if ( heANext == 0 ) {
            append(msg, "  - Face [" + str(face->getId()) +
                "] has a non-closed loop during strict validation.\n");
            return TRUE;
        }
        Vector2Dd a1 = projectPointTo2D(heA->getStartingVertex()->getPosition(), dominantCoordinate);
        Vector2Dd a2 = projectPointTo2D(heANext->getStartingVertex()->getPosition(), dominantCoordinate);

        for ( j = i+1; j < n; j++ ) {
            if ( j == (i+1)%n || i == (j+1)%n ) {
                continue;
            }
            _PolyhedralBoundedSolidHalfEdge* heB = loop->getHalfEdgesList().get(j);
            _PolyhedralBoundedSolidHalfEdge* heBNext = heB->next();
            if ( heBNext == 0 ) {
                append(msg, "  - Face [" + str(face->getId()) +
                    "] has a non-closed loop during strict validation.\n");
                return TRUE;
            }
            Vector2Dd b1 = projectPointTo2D(heB->getStartingVertex()->getPosition(), dominantCoordinate);
            Vector2Dd b2 = projectPointTo2D(heBNext->getStartingVertex()->getPosition(), dominantCoordinate);

            if ( segmentsIntersect2D(a1, a2, b1, b2, numericContext) &&
                 !edgesMeetOnlyAtSharedVertex(heA, heB,
                     dominantCoordinate, numericContext) ) {
                append(msg, "  - Face [" + str(face->getId()) +
                    "] has a self-intersecting loop.\n");
                return TRUE;
            }
        }
    }
    return FALSE;
}

static BOOLEAN loopsIntersect(_PolyhedralBoundedSolidFace* face,
                    _PolyhedralBoundedSolidLoop* loopA,
                    _PolyhedralBoundedSolidLoop* loopB,
                    const ToleranceContext& numericContext,
                    String* msg)
{
    int dominantCoordinate = dominantCoordinateForFace(face);
    long int i;
    long int j;
    for ( i = 0; i < loopA->getHalfEdgesList().size(); i++ ) {
        _PolyhedralBoundedSolidHalfEdge* heA = loopA->getHalfEdgesList().get(i);
        _PolyhedralBoundedSolidHalfEdge* heANext = heA->next();
        if ( heANext == 0 ) {
            append(msg, "  - Face [" + str(face->getId()) +
                "] has a non-closed loop during strict validation.\n");
            return TRUE;
        }
        Vector2Dd a1 = projectPointTo2D(heA->getStartingVertex()->getPosition(), dominantCoordinate);
        Vector2Dd a2 = projectPointTo2D(heANext->getStartingVertex()->getPosition(), dominantCoordinate);

        for ( j = 0; j < loopB->getHalfEdgesList().size(); j++ ) {
            _PolyhedralBoundedSolidHalfEdge* heB = loopB->getHalfEdgesList().get(j);
            _PolyhedralBoundedSolidHalfEdge* heBNext = heB->next();
            if ( heBNext == 0 ) {
                append(msg, "  - Face [" + str(face->getId()) +
                    "] has a non-closed loop during strict validation.\n");
                return TRUE;
            }
            Vector2Dd b1 = projectPointTo2D(heB->getStartingVertex()->getPosition(), dominantCoordinate);
            Vector2Dd b2 = projectPointTo2D(heBNext->getStartingVertex()->getPosition(), dominantCoordinate);
            if ( segmentsIntersect2D(a1, a2, b1, b2, numericContext) &&
                 !edgesMeetOnlyAtSharedVertex(heA, heB,
                     dominantCoordinate, numericContext) ) {
                append(msg, "  - Face [" + str(face->getId()) +
                    "] has intersecting loops.\n");
                return TRUE;
            }
        }
    }
    return FALSE;
}

static BOOLEAN faceAgreesWithNeighbours(_PolyhedralBoundedSolidFace* face, String* msg)
{
    InfinitePlane* planeF;
    Vector3Dd nF;
    long int i;
    long int j;
    int neighbourCount;
    int anomalousCount;
    double worstDot;

    if ( face == 0 || face->getBoundariesList().size() == 0 ) {
        return TRUE;
    }
    planeF = face->getContainingPlane();
    if ( planeF == 0 ) {
        return TRUE;
    }
    nF = planeF->getNormal();
    delete planeF;
    neighbourCount = 0;
    anomalousCount = 0;
    worstDot = 1.0;
    for ( i = 0; i < face->getBoundariesList().size(); i++ ) {
        _PolyhedralBoundedSolidLoop* loop = face->getBoundariesList().get(i);
        if ( loop == 0 ) {
            continue;
        }
        for ( j = 0; j < loop->getHalfEdgesList().size(); j++ ) {
            _PolyhedralBoundedSolidHalfEdge* he = loop->getHalfEdgesList().get(j);
            if ( he == 0 || he->mirrorHalfEdge() == 0 ||
                 he->mirrorHalfEdge()->getParentLoop() == 0 ) {
                continue;
            }
            _PolyhedralBoundedSolidFace* neighbour =
                he->mirrorHalfEdge()->getParentLoop()->getParentFace();
            if ( neighbour == 0 || neighbour == face ) {
                continue;
            }
            InfinitePlane* planeN = neighbour->getContainingPlane();
            if ( planeN == 0 ) {
                continue;
            }
            Vector3Dd nN = planeN->getNormal();
            delete planeN;
            neighbourCount++;
            double dot = nF.dotProduct(nN);
            if ( dot < worstDot ) {
                worstDot = dot;
            }
            if ( dot < -INVERTED_FACE_THRESHOLD ) {
                anomalousCount++;
            }
        }
    }
    // Flag only when EVERY neighbour disagrees strongly (consistent
    // inversion sign).  A single sharp dihedral is not enough.
    if ( neighbourCount >= 2 && anomalousCount == neighbourCount ) {
        char worst[64];
        snprintf(worst, sizeof(worst), "%.3f", worstDot);
        append(msg, "  - Face [" + str(face->getId()) + "] is opposed to all " +
            str(neighbourCount) + " neighbours (worst cos=" + worst + ")\n");
        return FALSE;
    }
    return TRUE;
}

/** True when all the vertices of the face are within the tolerance. */
static BOOLEAN faceIsOnPlane(_PolyhedralBoundedSolidFace* face, InfinitePlane* plane,
                   const ToleranceContext& numericContext)
{
    int i;
    int j;

    for ( i = 0; i < face->getBoundariesList().size(); i++ ) {
        _PolyhedralBoundedSolidLoop* loop = face->getBoundariesList().get(i);
        for ( j = 0; j < loop->getHalfEdgesList().size(); j++ ) {
            if ( fabs(plane->pointDistance(
                     loop->getHalfEdgesList().get(j)->getStartingVertex()->getPosition())) >
                 numericContext.bigEpsilon() ) {
                return FALSE;
            }
        }
    }
    return TRUE;
}

/**
True when all the vertices of one of the faces are within the tolerance
of the plane of the other. An angle would not do: two big faces can make
a small one and be far apart away from their common edge.
*/
static BOOLEAN facesAreCoplanar(_PolyhedralBoundedSolidFace* faceA,
                      _PolyhedralBoundedSolidFace* faceB,
                      InfinitePlane* planeA, InfinitePlane* planeB,
                      const ToleranceContext& numericContext)
{
    return planeA != 0 && planeB != 0 &&
        (faceIsOnPlane(faceA, planeB, numericContext) ||
         faceIsOnPlane(faceB, planeA, numericContext));
}

static BOOLEAN segmentSharesEndpoint(_PolyhedralBoundedSolidHalfEdge* a,
                           _PolyhedralBoundedSolidHalfEdge* b)
{
    _PolyhedralBoundedSolidHalfEdge* an = a->next();
    _PolyhedralBoundedSolidHalfEdge* bn = b->next();
    if ( an == 0 || bn == 0 ) {
        return FALSE;
    }
    _PolyhedralBoundedSolidVertex* a0 = a->getStartingVertex();
    _PolyhedralBoundedSolidVertex* a1 = an->getStartingVertex();
    _PolyhedralBoundedSolidVertex* b0 = b->getStartingVertex();
    _PolyhedralBoundedSolidVertex* b1 = bn->getStartingVertex();
    return a0 == b0 || a0 == b1 || a1 == b0 || a1 == b1;
}

static BOOLEAN vertexStrictlyInsideFace(_PolyhedralBoundedSolidVertex* v,
                              _PolyhedralBoundedSolidFace* face,
                              const PolyhedralBoundedSolidFaceGeometry* faceGeometry,
                              const ToleranceContext& numericContext)
{
    InfinitePlane* plane = faceGeometry->getPlane();
    if ( plane->doContainmentTest(v->getPosition(),
        numericContext.bigEpsilon()) != Geometry::LIMIT ) {
        return FALSE;
    }
    if ( faceGeometry->projectionExcludes(v->getPosition(),
             numericContext.bigEpsilon()) ) {
        return FALSE;
    }
    return face->testPointInside(v->getPosition(), numericContext.bigEpsilon(),
        plane) == Geometry::INSIDE;
}

static BOOLEAN edgePiercesFaceInterior(_PolyhedralBoundedSolidHalfEdge* he,
                             _PolyhedralBoundedSolidFace* face,
                             const PolyhedralBoundedSolidFaceGeometry* faceGeometry,
                             const ToleranceContext& numericContext)
{
    _PolyhedralBoundedSolidHalfEdge* next = he->next();
    InfinitePlane* plane = faceGeometry->getPlane();
    if ( next == 0 || plane == 0 ) {
        return FALSE;
    }

    Vector3Dd p0 = he->getStartingVertex()->getPosition();
    Vector3Dd p1 = next->getStartingVertex()->getPosition();
    double d0 = plane->pointDistance(p0);
    double d1 = plane->pointDistance(p1);

    if ( fabs(d0) <= numericContext.bigEpsilon() &&
         fabs(d1) <= numericContext.bigEpsilon() ) {
        return FALSE;
    }
    if ( d0*d1 > 0 ) {
        return FALSE;
    }

    double denom = d0 - d1;
    if ( PolyhedralBoundedSolidNumericPolicy::isZero(denom, numericContext) ) {
        return FALSE;
    }
    double t = d0 / denom;
    if ( !PolyhedralBoundedSolidNumericPolicy
        ::unitIntervalContainsStrictly(t, numericContext) ) {
        return FALSE;
    }

    Vector3Dd p = p0.add(p1.subtract(p0).multiply(t));
    if ( faceGeometry->projectionExcludes(p, numericContext.bigEpsilon()) ) {
        return FALSE;
    }
    return face->testPointInside(p, numericContext.bigEpsilon(), plane) ==
        Geometry::INSIDE;
}

static void appendImproperIntersection(String* msg,
    _PolyhedralBoundedSolidFace* faceA, _PolyhedralBoundedSolidFace* faceB)
{
    append(msg, "  - Faces [" + str(faceA->getId()) + "] and [" + str(faceB->getId()) +
        "] intersect improperly.\n");
}

static BOOLEAN facesHaveImproperIntersection(_PolyhedralBoundedSolidFace* faceA,
                                   _PolyhedralBoundedSolidFace* faceB,
                                   const PolyhedralBoundedSolidFaceGeometry* geometryA,
                                   const PolyhedralBoundedSolidFaceGeometry* geometryB,
                                   const ToleranceContext& numericContext,
                                   String* msg)
{
    long int i;
    long int j;
    long int k;
    _PolyhedralBoundedSolidHalfEdge* he;

    for ( i = 0; i < faceA->getBoundariesList().size(); i++ ) {
        _PolyhedralBoundedSolidLoop* loop = faceA->getBoundariesList().get(i);
        for ( j = 0; j < loop->getHalfEdgesList().size(); j++ ) {
            he = loop->getHalfEdgesList().get(j);
            if ( geometryB->getPlane() != 0 &&
                 vertexStrictlyInsideFace(he->getStartingVertex(), faceB,
                                          geometryB, numericContext) ) {
                appendImproperIntersection(msg, faceA, faceB);
                return TRUE;
            }
            if ( edgePiercesFaceInterior(he, faceB, geometryB,
                                         numericContext) ) {
                appendImproperIntersection(msg, faceA, faceB);
                return TRUE;
            }
        }
    }

    for ( i = 0; i < faceB->getBoundariesList().size(); i++ ) {
        _PolyhedralBoundedSolidLoop* loop = faceB->getBoundariesList().get(i);
        for ( j = 0; j < loop->getHalfEdgesList().size(); j++ ) {
            he = loop->getHalfEdgesList().get(j);
            if ( geometryA->getPlane() != 0 &&
                 vertexStrictlyInsideFace(he->getStartingVertex(), faceA,
                                          geometryA, numericContext) ) {
                appendImproperIntersection(msg, faceA, faceB);
                return TRUE;
            }
            if ( edgePiercesFaceInterior(he, faceA, geometryA,
                                         numericContext) ) {
                appendImproperIntersection(msg, faceA, faceB);
                return TRUE;
            }
        }
    }

    if ( facesAreCoplanar(faceA, faceB, geometryA->getPlane(),
             geometryB->getPlane(), numericContext) ) {
        int dominantCoordinate = dominantCoordinateForFace(faceA);
        for ( i = 0; i < faceA->getBoundariesList().size(); i++ ) {
            _PolyhedralBoundedSolidLoop* loopA = faceA->getBoundariesList().get(i);
            for ( j = 0; j < loopA->getHalfEdgesList().size(); j++ ) {
                _PolyhedralBoundedSolidHalfEdge* heA = loopA->getHalfEdgesList().get(j);
                _PolyhedralBoundedSolidHalfEdge* heANext = heA->next();
                if ( heANext == 0 ) {
                    continue;
                }
                Vector2Dd a1 = projectPointTo2D(heA->getStartingVertex()->getPosition(), dominantCoordinate);
                Vector2Dd a2 = projectPointTo2D(heANext->getStartingVertex()->getPosition(), dominantCoordinate);

                for ( k = 0; k < faceB->getBoundariesList().size(); k++ ) {
                    _PolyhedralBoundedSolidLoop* loopB = faceB->getBoundariesList().get(k);
                    for ( long int m = 0; m < loopB->getHalfEdgesList().size(); m++ ) {
                        _PolyhedralBoundedSolidHalfEdge* heB = loopB->getHalfEdgesList().get(m);
                        _PolyhedralBoundedSolidHalfEdge* heBNext = heB->next();
                        if ( heBNext == 0 ) {
                            continue;
                        }
                        if ( heA->getParentEdge() == heB->getParentEdge() ) {
                            continue;
                        }
                        Vector2Dd b1 = projectPointTo2D(heB->getStartingVertex()->getPosition(), dominantCoordinate);
                        Vector2Dd b2 = projectPointTo2D(heBNext->getStartingVertex()->getPosition(), dominantCoordinate);
                        if ( segmentsIntersect2D(a1, a2, b1, b2, numericContext) &&
                             !segmentSharesEndpoint(heA, heB) ) {
                            appendImproperIntersection(msg, faceA, faceB);
                            return TRUE;
                        }
                    }
                }
            }
        }
    }

    return FALSE;
}


BOOLEAN PolyhedralBoundedSolidGeometricValidator::validateFacePointsAreCoplanar(
    ArrayList<Vector3Dd>& points)
{
    return validateFacePointsAreCoplanar(points,
        PolyhedralBoundedSolidNumericPolicy::forPoints(points));
}

/**
Implements the coplanarity precondition needed before applying the face
equation ideas of [MANT1988].13.1 to a polyhedral face from
[MANT1988].10.2.1. As in Java, the reference plane is the one defined by the
last valid point triple found.
*/
BOOLEAN PolyhedralBoundedSolidGeometricValidator::validateFacePointsAreCoplanar(
    ArrayList<Vector3Dd>& points,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext)
{
    if ( points.size() < 3 ) {
        return FALSE;
    }

    Vector3Dd p0;
    Vector3Dd p1;
    Vector3Dd p2;
    p0 = points.get(0);
    BOOLEAN foundSeparatedPair = FALSE;

    long int i;
    for ( i = 1; i < points.size(); i++ ) {
        p1 = points.get(i);
        if ( PolyhedralBoundedSolidNumericPolicy::pointsSeparated(
                 p0, p1, numericContext) ) {
            foundSeparatedPair = TRUE;
            break;
        }
    }
    if ( !foundSeparatedPair ) {
        return FALSE;
    }

    Vector3Dd a;
    Vector3Dd b;
    Vector3Dd n;
    double aDotB;
    InfinitePlane* facePlane = 0;
    long int j;
    long int k;

    // The plane is the one of the last pair (i, j), in ascending
    // order, whose first admissible third point k is not collinear
    // with it. The pairs are visited from the last one backwards and
    // the search stops at the first that gives a plane: the same
    // plane as visiting every pair and keeping the last one, which
    // took a time cubic in the number of points (performance.md).
    for ( i = points.size() - 1; i >= 0 && facePlane == 0; i-- ) {
        for ( j = points.size() - 1; j >= 0 && facePlane == 0; j-- ) {
            for ( k = 0; k < points.size(); k++ ) {
                if ( i == j || i == k || j == k ) {
                    continue;
                }
                p0 = points.get(i);
                p1 = points.get(j);
                p2 = points.get(k);
                if ( PolyhedralBoundedSolidNumericPolicy::pointsSeparated(
                         p0, p2, numericContext) &&
                     PolyhedralBoundedSolidNumericPolicy::pointsSeparated(
                         p1, p2, numericContext) ) {
                    a = p2.subtract(p0);
                    b = p1.subtract(p0);
                    a = a.normalized();
                    b = b.normalized();
                    aDotB = fabs(a.dotProduct(b));
                    if ( aDotB < 1.0 - numericContext.unitVectorTolerance() ) {
                        n = a.crossProduct(b);
                        n = n.normalized();
                        delete facePlane;
                        facePlane = new InfinitePlane(n, p0);
                    }
                    break;
                }
            }
        }
    }

    if ( facePlane == 0 ) {
        return FALSE;
    }

    BOOLEAN coplanar = TRUE;
    for ( i = 1; i < points.size(); i++ ) {
        p0 = points.get(i);
        if ( facePlane->doContainmentTest(p0, numericContext.epsilon()) !=
             Geometry::LIMIT ) {
            coplanar = FALSE;
            break;
        }
    }

    delete facePlane;
    return coplanar;
}

BOOLEAN PolyhedralBoundedSolidGeometricValidator::extractPointsFromFace(
    _PolyhedralBoundedSolidFace* face,
    ArrayList<Vector3Dd>& outPoints)
{
    long int j;

    for ( j = 0; j < face->getBoundariesList().size(); j++ ) {
        _PolyhedralBoundedSolidLoop* loop;
        _PolyhedralBoundedSolidHalfEdge* he;
        _PolyhedralBoundedSolidHalfEdge* heStart;

        loop = face->getBoundariesList().get(j);
        he = loop->getBoundaryStartHalfEdge();
        if ( he == 0 ) {
            return FALSE;
        }
        heStart = he;
        do {
            he = he->next();
            if ( he == 0 ) {
                return FALSE;
            }
            outPoints.add(he->getStartingVertex()->getPosition());
        } while ( he != heStart );
    }
    return TRUE;
}

BOOLEAN PolyhedralBoundedSolidGeometricValidator::validateFaceIsPlanar(
    _PolyhedralBoundedSolidFace* face)
{
    return validateFaceIsPlanar(face,
        PolyhedralBoundedSolidNumericPolicy::forFace(face));
}

BOOLEAN PolyhedralBoundedSolidGeometricValidator::validateFaceIsPlanar(
    _PolyhedralBoundedSolidFace* face,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext)
{
    ArrayList<Vector3Dd> points;
    return extractPointsFromFace(face, points) &&
        validateFacePointsAreCoplanar(points, numericContext);
}

BOOLEAN PolyhedralBoundedSolidGeometricValidator::validateAllFacesPlanarityAndPlanes(
    PolyhedralBoundedSolid* solid, String* msg)
{
    return validateAllFacesPlanarityAndPlanes(solid,
        PolyhedralBoundedSolidNumericPolicy::forSolid(solid), msg);
}

/**
Applies the face-planarity and face-equation checks corresponding to
[MANT1988].10.2.1 and [MANT1988].13.1 to every face of the solid.
*/
BOOLEAN PolyhedralBoundedSolidGeometricValidator::validateAllFacesPlanarityAndPlanes(
    PolyhedralBoundedSolid* solid,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext,
    String* msg)
{
    return validateAllFacesPlanarityAndPlanes(solid, numericContext, FALSE, msg);
}

/**
As the overload without the flag; with it, a face without area (below
collapsedFaceAreaThreshold) needs no plane.
*/
BOOLEAN PolyhedralBoundedSolidGeometricValidator::validateAllFacesPlanarityAndPlanes(
    PolyhedralBoundedSolid* solid,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext,
    BOOLEAN acceptingFacesWithoutArea,
    String* msg)
{
    long int i;
    BOOLEAN test = TRUE;
    double areaThreshold = collapsedFaceAreaThreshold(numericContext);
    for ( i = 0; i < solid->getPolygonsList().size(); i++ ) {
        _PolyhedralBoundedSolidFace* face = solid->getPolygonsList().get(i);
        if ( acceptingFacesWithoutArea && faceArea(face) < areaThreshold ) {
            continue;
        }
        if ( validateFaceIsPlanar(face, numericContext) ) {
            InfinitePlane* plane = face->getContainingPlane();
            if ( plane == 0 ) {
                append(msg, "  - Face [" + str(face->getId()) +
                    "] was not able to compute containing plane\n");
                test = FALSE;
            }
            delete plane;
        }
        else {
            append(msg, "  - Face [" + str(face->getId()) + "] is not coplanar\n");
            test = FALSE;
        }
    }
    return test;
}

BOOLEAN PolyhedralBoundedSolidGeometricValidator::validateConsistentFaceOrientations(
    PolyhedralBoundedSolid* solid, String* msg)
{
    return validateConsistentFaceOrientations(solid,
        PolyhedralBoundedSolidNumericPolicy::forSolid(solid), msg);
}

/**
Heuristic check for the consistent face-orientation invariant required by
the 2-manifold boundary model of [MANT1988].10.2.1: each face plane normal is
compared against the normals of its neighbours through shared edges, and a
face is flagged only when it is strongly opposed to all of them.
*/
BOOLEAN PolyhedralBoundedSolidGeometricValidator::validateConsistentFaceOrientations(
    PolyhedralBoundedSolid* solid,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext,
    String* msg)
{
    long int i;
    BOOLEAN test;

    (void)numericContext;
    if ( solid == 0 || solid->getPolygonsList().size() == 0 ) {
        return TRUE;
    }
    test = TRUE;
    for ( i = 0; i < solid->getPolygonsList().size(); i++ ) {
        _PolyhedralBoundedSolidFace* face = solid->getPolygonsList().get(i);
        if ( !faceAgreesWithNeighbours(face, msg) ) {
            test = FALSE;
        }
    }
    return test;
}

BOOLEAN PolyhedralBoundedSolidGeometricValidator::validateLoopsStrict(
    PolyhedralBoundedSolid* solid, String* msg)
{
    return validateLoopsStrict(solid,
        PolyhedralBoundedSolidNumericPolicy::forSolid(solid), msg);
}

/**
Enforces strict geometric loop consistency for the planar polygons assumed
by [MANT1988].10.2.1 and manipulated by the geometric tools of chapter
[MANT1988].13.
*/
BOOLEAN PolyhedralBoundedSolidGeometricValidator::validateLoopsStrict(
    PolyhedralBoundedSolid* solid,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext,
    String* msg)
{
    ToleranceContext contact = contactContext(numericContext);
    long int i;
    long int j;
    long int k;
    for ( i = 0; i < solid->getPolygonsList().size(); i++ ) {
        _PolyhedralBoundedSolidFace* face = solid->getPolygonsList().get(i);
        InfinitePlane* plane = face->getContainingPlane();
        if ( plane == 0 ) {
            append(msg, "  - Face [" + str(face->getId()) +
                "] has no containing plane for strict checks.\n");
            return FALSE;
        }
        delete plane;

        for ( j = 0; j < face->getBoundariesList().size(); j++ ) {
            _PolyhedralBoundedSolidLoop* loop = face->getBoundariesList().get(j);
            if ( loopHasSelfIntersection(face, loop, contact, msg) ) {
                return FALSE;
            }
        }
        for ( j = 0; j < face->getBoundariesList().size(); j++ ) {
            for ( k = j+1; k < face->getBoundariesList().size(); k++ ) {
                if ( loopsIntersect(face, face->getBoundariesList().get(j),
                                    face->getBoundariesList().get(k),
                                    contact, msg) ) {
                    return FALSE;
                }
            }
        }
    }
    return TRUE;
}

BOOLEAN PolyhedralBoundedSolidGeometricValidator::validateFaceIntersectionsStrict(
    PolyhedralBoundedSolid* solid, String* msg)
{
    return validateFaceIntersectionsStrict(solid,
        PolyhedralBoundedSolidNumericPolicy::forSolid(solid), msg);
}

/**
Applies strict face/face intersection checks to preserve the validity
condition from [MANT1988].15.2, criterion 3, using predicates from chapter
[MANT1988].13.
*/
BOOLEAN PolyhedralBoundedSolidGeometricValidator::validateFaceIntersectionsStrict(
    PolyhedralBoundedSolid* solid,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext,
    String* msg)
{
    ToleranceContext contact = contactContext(numericContext);
    int i;
    int j;
    int n = solid->getPolygonsList().size();
    BOOLEAN ok = TRUE;
    ArrayList<_PolyhedralBoundedSolidFace*> faces;
    ArrayList<PolyhedralBoundedSolidFaceGeometry*> geometry;
    ArrayList<double> margin;

    // Stage G (Fable5.2Analysis.md): planes are computed once per pass
    // instead of once per face pair and per point, and face pairs whose
    // grown boxes are apart are skipped. Every improper intersection has
    // a witness point that lies in both grown boxes: a vertex of one face
    // inside the other, the point where an edge pierces a face, or a
    // crossing of two coplanar edges.
    PolyhedralBoundedSolidFaceGeometry::of(solid, geometry);
    for ( i = 0; i < n; i++ ) {
        faces.add(solid->getPolygonsList().get(i));
        margin.add(geometry.get(i)->containmentMargin(
            contact.bigEpsilon()));
    }
    for ( i = 0; i < n && ok; i++ ) {
        for ( j = i+1; j < n; j++ ) {
            if ( geometry.get(i)->boxSeparatedFrom(geometry.get(j),
                     margin.get(i) + margin.get(j)) ) {
                continue;
            }
            if ( facesHaveImproperIntersection(faces.get(i), faces.get(j),
                     geometry.get(i), geometry.get(j), contact, msg) ) {
                ok = FALSE;
                break;
            }
        }
    }
    PolyhedralBoundedSolidFaceGeometry::dispose(geometry);
    return ok;
}

/**
Area below which a face is collapsed: VSDK.EPSILON scaled by the square
of the model scale, so that it equals EPSILON for models of unit size and
is invariant under a uniform change of units.
*/
double PolyhedralBoundedSolidGeometricValidator::collapsedFaceAreaThreshold(
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext)
{
    return VSDK::EPSILON * numericContext.modelScale() *
        numericContext.modelScale();
}

/**
Area of a face: half the length of the Newell vector summed over all its
loops, so inner loops (holes, oriented the other way) are subtracted.
*/
double PolyhedralBoundedSolidGeometricValidator::faceArea(
    _PolyhedralBoundedSolidFace* face)
{
    double nx = 0.0;
    double ny = 0.0;
    double nz = 0.0;
    long int i;

    for ( i = 0; i < face->getBoundariesList().size(); i++ ) {
        _PolyhedralBoundedSolidLoop* loop = face->getBoundariesList().get(i);
        _PolyhedralBoundedSolidHalfEdge* start;
        _PolyhedralBoundedSolidHalfEdge* he;
        if ( loop == 0 || loop->getBoundaryStartHalfEdge() == 0 ) {
            continue;
        }
        start = loop->getBoundaryStartHalfEdge();
        he = start;
        do {
            _PolyhedralBoundedSolidHalfEdge* next = he->next();
            if ( next == 0 ) {
                break;
            }
            Vector3Dd p = he->getStartingVertex()->getPosition();
            Vector3Dd q = next->getStartingVertex()->getPosition();
            nx += (p.y() - q.y()) * (p.z() + q.z());
            ny += (p.z() - q.z()) * (p.x() + q.x());
            nz += (p.x() - q.x()) * (p.y() + q.y());
            he = next;
        } while ( he != start );
    }
    return 0.5 * sqrt(nx * nx + ny * ny + nz * nz);
}

/**
Rejects collapsed laminae. A lamina is a shell made of exactly two faces
(which then share all their edges, back to back); it has zero volume and
is a valid result. It is collapsed when its area is below
collapsedFaceAreaThreshold. Small faces of shells that enclose volume
(slivers of a tessellation) are not judged by this rule.
*/
BOOLEAN PolyhedralBoundedSolidGeometricValidator::validateNoCollapsedLaminae(
    PolyhedralBoundedSolid* solid,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext,
    String* msg)
{
    double threshold = collapsedFaceAreaThreshold(numericContext);
    // C++ port note: an identity TreeMap stands for Java's IdentityHashMap
    TreeMap<_PolyhedralBoundedSolidFace*, int> shellOf;
    ArrayList<ArrayList<_PolyhedralBoundedSolidFace*>*> shells;
    BOOLEAN ok = TRUE;
    long int i;
    long int j;
    long int k;

    for ( i = 0; i < solid->getPolygonsList().size(); i++ ) {
        _PolyhedralBoundedSolidFace* seed = solid->getPolygonsList().get(i);
        if ( shellOf.containsKey(seed) ) {
            continue;
        }
        ArrayList<_PolyhedralBoundedSolidFace*>* shell =
            new ArrayList<_PolyhedralBoundedSolidFace*>();
        ArrayDeque<_PolyhedralBoundedSolidFace*> pending;
        shellOf.put(seed, (int)shells.size());
        pending.addLast(seed);
        while ( !pending.isEmpty() ) {
            _PolyhedralBoundedSolidFace* face = pending.pollFirst();
            shell->add(face);
            for ( j = 0; j < face->getBoundariesList().size(); j++ ) {
                _PolyhedralBoundedSolidLoop* loop =
                    face->getBoundariesList().get(j);
                for ( k = 0; k < loop->getHalfEdgesList().size(); k++ ) {
                    _PolyhedralBoundedSolidHalfEdge* he =
                        loop->getHalfEdgesList().get(k);
                    _PolyhedralBoundedSolidHalfEdge* mate = 0;
                    if ( he->getParentEdge() != 0 ) {
                        mate = he->mirrorHalfEdge();
                    }
                    if ( mate == 0 || mate->getParentLoop() == 0 ) {
                        continue;
                    }
                    _PolyhedralBoundedSolidFace* other =
                        mate->getParentLoop()->getParentFace();
                    if ( other != 0 && !shellOf.containsKey(other) ) {
                        shellOf.put(other, (int)shells.size());
                        pending.addLast(other);
                    }
                }
            }
        }
        shells.add(shell);
    }

    for ( i = 0; i < shells.size(); i++ ) {
        ArrayList<_PolyhedralBoundedSolidFace*>* shell = shells.get(i);
        if ( shell->size() != 2 ) {
            continue;
        }
        double area = faceArea(shell->get(0));
        if ( area < threshold ) {
            append(msg, "  - Lamina of faces [" + str(shell->get(0)->getId()) +
                "] and [" + str(shell->get(1)->getId()) + "] is collapsed: area " +
                Double::toString(area) + " < " + Double::toString(threshold) +
                ".\n");
            ok = FALSE;
        }
    }
    for ( i = 0; i < shells.size(); i++ ) {
        delete shells.get(i);
    }
    return ok;
}

BOOLEAN PolyhedralBoundedSolidGeometricValidator::validateNoCoincidentVertices(
    PolyhedralBoundedSolid* solid,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& context,
    String* msg)
{
    long int i;
    long int j;
    BOOLEAN ok;
    _PolyhedralBoundedSolidVertex* vi;
    _PolyhedralBoundedSolidVertex* vj;

    ok = TRUE;
    for ( i = 0; i < solid->getVerticesList().size(); i++ ) {
        vi = solid->getVerticesList().get(i);
        if ( vi == 0 ) {
            continue;
        }
        for ( j = i + 1; j < solid->getVerticesList().size(); j++ ) {
            vj = solid->getVerticesList().get(j);
            if ( vj == 0 ) {
                continue;
            }
            if ( PolyhedralBoundedSolidNumericPolicy::pointsCoincident(
                     vi->getPosition(), vj->getPosition(), context) ) {
                String* position = vi->getPosition().toString();
                append(msg, "  coincident vertices: v" + str(vi->getId()) +
                    " and v" + str(vj->getId()) + " at " + position->c_str() + "\n");
                delete position;
                ok = FALSE;
            }
        }
    }
    return ok;
}

BOOLEAN PolyhedralBoundedSolidGeometricValidator::validateUniqueFaceAndVertexIds(
    PolyhedralBoundedSolid* solid, String* msg)
{
    BOOLEAN ok;
    long int i;
    long int j;
    _PolyhedralBoundedSolidFace* fi;
    _PolyhedralBoundedSolidFace* fj;
    _PolyhedralBoundedSolidVertex* vi;
    _PolyhedralBoundedSolidVertex* vj;

    ok = TRUE;

    for ( i = 0; i < solid->getPolygonsList().size(); i++ ) {
        fi = solid->getPolygonsList().get(i);
        if ( fi == 0 ) {
            continue;
        }
        if ( fi->getId() > solid->getMaxFaceId() ) {
            append(msg, "  face id " + str(fi->getId()) + " exceeds maxFaceId=" +
                str(solid->getMaxFaceId()) + "\n");
            ok = FALSE;
        }
        for ( j = i + 1; j < solid->getPolygonsList().size(); j++ ) {
            fj = solid->getPolygonsList().get(j);
            if ( fj != 0 && fi->getId() == fj->getId() ) {
                append(msg, "  duplicate face id=" + str(fi->getId()) + "\n");
                ok = FALSE;
            }
        }
    }

    for ( i = 0; i < solid->getVerticesList().size(); i++ ) {
        vi = solid->getVerticesList().get(i);
        if ( vi == 0 ) {
            continue;
        }
        if ( vi->getId() > solid->getMaxVertexId() ) {
            append(msg, "  vertex id " + str(vi->getId()) + " exceeds maxVertexId=" +
                str(solid->getMaxVertexId()) + "\n");
            ok = FALSE;
        }
        for ( j = i + 1; j < solid->getVerticesList().size(); j++ ) {
            vj = solid->getVerticesList().get(j);
            if ( vj != 0 && vi->getId() == vj->getId() ) {
                append(msg, "  duplicate vertex id=" + str(vi->getId()) + "\n");
                ok = FALSE;
            }
        }
    }

    return ok;
}

#include "java/lang/Math.h"
#include "java/lang/String.h"
#include <cmath>
#include <cstdio>

#include "java/lang/Double.h"
#include "java/util/ArrayDeque.h"
#include "java/util/ArrayList.txx"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidFaceGeometry.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidGeometricValidator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

namespace {

typedef PolyhedralBoundedSolidNumericPolicy::ToleranceContext ToleranceContext;

const double INVERTED_FACE_THRESHOLD = 0.5;

/// BORROW: `msgRef`: valid during the call; never deleted here.
void append(java::String* msgRef, const java::String& text)
{
    if ( msgRef != 0 ) {
        *msgRef += text.c_str();
    }
}

java::String str(int value)
{
    return java::String::valueOf(value);
}

/// BORROW: `planeRef`: valid during the call; never deleted here.
int dominantCoordinateForPlane(const InfinitePlane* planeRef)
{
    Vector3Dd n = planeRef->getNormal();
    if ( std::fabs(n.x()) >= std::fabs(n.y()) && std::fabs(n.x()) >= std::fabs(n.z()) ) {
        return 1;
    }
    if ( std::fabs(n.y()) >= std::fabs(n.x()) && std::fabs(n.y()) >= std::fabs(n.z()) ) {
        return 2;
    }
    return 3;
}

/// BORROW: `faceRef`: valid during the call; never deleted here.
int dominantCoordinateForFace(_PolyhedralBoundedSolidFace* faceRef)
{
    /// OWN: deleted in this function.
    InfinitePlane* plane = faceRef->getContainingPlane();
    int dominantCoordinate = dominantCoordinateForPlane(plane);
    delete plane;
    return dominantCoordinate;
}

Vector2Dd projectPointTo2D(const Vector3Dd& in, int dominantCoordinate)
{
    if ( dominantCoordinate == 1 ) {
        return Vector2Dd(in.y(), in.z());
    }
    if ( dominantCoordinate == 2 ) {
        return Vector2Dd(in.x(), in.z());
    }
    return Vector2Dd(in.x(), in.y());
}

double orientation2D(const Vector2Dd& a, const Vector2Dd& b, const Vector2Dd& c)
{
    return (b.x()-a.x())*(c.y()-a.y()) - (b.y()-a.y())*(c.x()-a.x());
}

double length2D(const Vector2Dd& a, const Vector2Dd& b)
{
    double dx = b.x() - a.x();
    double dy = b.y() - a.y();

    return java::Math::sqrt(dx * dx + dy * dy);
}

/**
True when `p` is within the tolerance of the segment. The distance to
the line is compared, so the answer does not depend on the length of the
segment.
*/
bool pointOnSegment2D(const Vector2Dd& p, const Vector2Dd& a, const Vector2Dd& b,
                      double linearTolerance)
{
    if ( std::fabs(orientation2D(a, b, p)) >
         linearTolerance * length2D(a, b) ) {
        return false;
    }
    double minX = java::Math::min(a.x(), b.x()) - linearTolerance;
    double maxX = java::Math::max(a.x(), b.x()) + linearTolerance;
    double minY = java::Math::min(a.y(), b.y()) - linearTolerance;
    double maxY = java::Math::max(a.y(), b.y()) + linearTolerance;
    return p.x() >= minX && p.x() <= maxX && p.y() >= minY && p.y() <= maxY;
}

/** True when the line from `a` to `b` separates `p` from `q` clearly. */
bool pointsOnBothSides2D(const Vector2Dd& p, const Vector2Dd& q,
                         const Vector2Dd& a, const Vector2Dd& b,
                         double linearTolerance)
{
    double tolerance = linearTolerance * length2D(a, b);
    double sideOfP = orientation2D(a, b, p);
    double sideOfQ = orientation2D(a, b, q);

    return (sideOfP > tolerance && sideOfQ < -tolerance) ||
           (sideOfP < -tolerance && sideOfQ > tolerance);
}

bool segmentsIntersect2D(const Vector2Dd& a1, const Vector2Dd& a2,
                         const Vector2Dd& b1, const Vector2Dd& b2,
                         const ToleranceContext& numericContext)
{
    double linearTolerance =
        PolyhedralBoundedSolidNumericPolicy::linearTolerance2D(numericContext);

    if ( pointsOnBothSides2D(b1, b2, a1, a2, linearTolerance) &&
         pointsOnBothSides2D(a1, a2, b1, b2, linearTolerance) ) {
        return true;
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
/// BORROW: `heARef`, `heBRef`: valid during the call; never deleted here.
bool edgesMeetOnlyAtSharedVertex(_PolyhedralBoundedSolidHalfEdge* heARef,
                                 _PolyhedralBoundedSolidHalfEdge* heBRef,
                                 int dominantCoordinate,
                                 const ToleranceContext& numericContext)
{
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getStartingVertex`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidVertex* a1Ref = heARef->getStartingVertex();
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getStartingVertex`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidVertex* a2Ref = heARef->next()->getStartingVertex();
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getStartingVertex`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidVertex* b1Ref = heBRef->getStartingVertex();
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getStartingVertex`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidVertex* b2Ref = heBRef->next()->getStartingVertex();
    /// BORROW: `a1Ref`, `a2Ref`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidVertex* sharedRef;

    if ( a1Ref == b1Ref || a1Ref == b2Ref ) {
        sharedRef = a1Ref;
    }
    else if ( a2Ref == b1Ref || a2Ref == b2Ref ) {
        sharedRef = a2Ref;
    }
    else {
        return false;
    }
    Vector2Dd p = projectPointTo2D(sharedRef->getPosition(), dominantCoordinate);
    Vector2Dd a = projectPointTo2D(
        (sharedRef == a1Ref ? a2Ref : a1Ref)->getPosition(), dominantCoordinate);
    Vector2Dd b = projectPointTo2D(
        (sharedRef == b1Ref ? b2Ref : b1Ref)->getPosition(), dominantCoordinate);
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
ToleranceContext contactContext(const ToleranceContext& numericContext)
{
    return PolyhedralBoundedSolidNumericPolicy::fromScale(
        0.1 * numericContext.modelScale());
}

/// BORROW: `faceRef`, `loopRef`, `msgRef`: valid during the call; never deleted here.
bool loopHasSelfIntersection(_PolyhedralBoundedSolidFace* faceRef,
                             _PolyhedralBoundedSolidLoop* loopRef,
                             const ToleranceContext& numericContext,
                             java::String* msgRef)
{
    long int n = loopRef->getHalfEdgesList().size();
    if ( n < 3 ) {
        append(msgRef, "  - Face [" + str(faceRef->getId()) +
            "] has a loop with fewer than 3 edges.\n");
        return true;
    }

    int dominantCoordinate = dominantCoordinateForFace(faceRef);
    long int i;
    long int j;
    for ( i = 0; i < n; i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* heARef = loopRef->getHalfEdgesList().get(i);
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function; never
        /// deleted here.
        _PolyhedralBoundedSolidHalfEdge* heANextRef = heARef->next();
        if ( heANextRef == 0 ) {
            append(msgRef, "  - Face [" + str(faceRef->getId()) +
                "] has a non-closed loop during strict validation.\n");
            return true;
        }
        Vector2Dd a1 = projectPointTo2D(heARef->getStartingVertex()->getPosition(), dominantCoordinate);
        Vector2Dd a2 = projectPointTo2D(heANextRef->getStartingVertex()->getPosition(), dominantCoordinate);

        for ( j = i+1; j < n; j++ ) {
            if ( j == (i+1)%n || i == (j+1)%n ) {
                continue;
            }
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidHalfEdge* heBRef = loopRef->getHalfEdgesList().get(j);
            /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function;
            /// never deleted here.
            _PolyhedralBoundedSolidHalfEdge* heBNextRef = heBRef->next();
            if ( heBNextRef == 0 ) {
                append(msgRef, "  - Face [" + str(faceRef->getId()) +
                    "] has a non-closed loop during strict validation.\n");
                return true;
            }
            Vector2Dd b1 = projectPointTo2D(heBRef->getStartingVertex()->getPosition(), dominantCoordinate);
            Vector2Dd b2 = projectPointTo2D(heBNextRef->getStartingVertex()->getPosition(), dominantCoordinate);

            if ( segmentsIntersect2D(a1, a2, b1, b2, numericContext) &&
                 !edgesMeetOnlyAtSharedVertex(heARef, heBRef,
                     dominantCoordinate, numericContext) ) {
                append(msgRef, "  - Face [" + str(faceRef->getId()) +
                    "] has a self-intersecting loop.\n");
                return true;
            }
        }
    }
    return false;
}

/// BORROW: `faceRef`, `loopARef`, `loopBRef`, `msgRef`: valid during the call; never deleted here.
bool loopsIntersect(_PolyhedralBoundedSolidFace* faceRef,
                    _PolyhedralBoundedSolidLoop* loopARef,
                    _PolyhedralBoundedSolidLoop* loopBRef,
                    const ToleranceContext& numericContext,
                    java::String* msgRef)
{
    int dominantCoordinate = dominantCoordinateForFace(faceRef);
    long int i;
    long int j;
    for ( i = 0; i < loopARef->getHalfEdgesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* heARef = loopARef->getHalfEdgesList().get(i);
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function; never
        /// deleted here.
        _PolyhedralBoundedSolidHalfEdge* heANextRef = heARef->next();
        if ( heANextRef == 0 ) {
            append(msgRef, "  - Face [" + str(faceRef->getId()) +
                "] has a non-closed loop during strict validation.\n");
            return true;
        }
        Vector2Dd a1 = projectPointTo2D(heARef->getStartingVertex()->getPosition(), dominantCoordinate);
        Vector2Dd a2 = projectPointTo2D(heANextRef->getStartingVertex()->getPosition(), dominantCoordinate);

        for ( j = 0; j < loopBRef->getHalfEdgesList().size(); j++ ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidHalfEdge* heBRef = loopBRef->getHalfEdgesList().get(j);
            /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function;
            /// never deleted here.
            _PolyhedralBoundedSolidHalfEdge* heBNextRef = heBRef->next();
            if ( heBNextRef == 0 ) {
                append(msgRef, "  - Face [" + str(faceRef->getId()) +
                    "] has a non-closed loop during strict validation.\n");
                return true;
            }
            Vector2Dd b1 = projectPointTo2D(heBRef->getStartingVertex()->getPosition(), dominantCoordinate);
            Vector2Dd b2 = projectPointTo2D(heBNextRef->getStartingVertex()->getPosition(), dominantCoordinate);
            if ( segmentsIntersect2D(a1, a2, b1, b2, numericContext) &&
                 !edgesMeetOnlyAtSharedVertex(heARef, heBRef,
                     dominantCoordinate, numericContext) ) {
                append(msgRef, "  - Face [" + str(faceRef->getId()) +
                    "] has intersecting loops.\n");
                return true;
            }
        }
    }
    return false;
}

/// BORROW: `faceRef`, `msgRef`: valid during the call; never deleted here.
bool faceAgreesWithNeighbours(_PolyhedralBoundedSolidFace* faceRef, java::String* msgRef)
{
    /// OWN: deleted in this function.
    InfinitePlane* planeF;
    Vector3Dd nF;
    long int i;
    long int j;
    int neighbourCount;
    int anomalousCount;
    double worstDot;

    if ( faceRef == 0 || faceRef->getBoundariesList().size() == 0 ) {
        return true;
    }
    planeF = faceRef->getContainingPlane();
    if ( planeF == 0 ) {
        return true;
    }
    nF = planeF->getNormal();
    delete planeF;
    neighbourCount = 0;
    anomalousCount = 0;
    worstDot = 1.0;
    for ( i = 0; i < faceRef->getBoundariesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(i);
        if ( loopRef == 0 ) {
            continue;
        }
        for ( j = 0; j < loopRef->getHalfEdgesList().size(); j++ ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidHalfEdge* heRef = loopRef->getHalfEdgesList().get(j);
            if ( heRef == 0 || heRef->mirrorHalfEdge() == 0 ||
                 heRef->mirrorHalfEdge()->getParentLoop() == 0 ) {
                continue;
            }
            /// BORROW: result of `_PolyhedralBoundedSolidLoop::getParentFace`; valid in this
            /// function; never deleted here.
            _PolyhedralBoundedSolidFace* neighbourRef =
                heRef->mirrorHalfEdge()->getParentLoop()->getParentFace();
            if ( neighbourRef == 0 || neighbourRef == faceRef ) {
                continue;
            }
            /// OWN: deleted in this function.
            InfinitePlane* planeN = neighbourRef->getContainingPlane();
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
        append(msgRef, "  - Face [" + str(faceRef->getId()) + "] is opposed to all " +
            str(neighbourCount) + " neighbours (worst cos=" + worst + ")\n");
        return false;
    }
    return true;
}

/** True when all the vertices of the face are within the tolerance. */
/// BORROW: `faceRef`, `planeRef`: valid during the call; never deleted here.
bool faceIsOnPlane(_PolyhedralBoundedSolidFace* faceRef, InfinitePlane* planeRef,
                   const ToleranceContext& numericContext)
{
    int i;
    int j;

    for ( i = 0; i < faceRef->getBoundariesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(i);
        for ( j = 0; j < loopRef->getHalfEdgesList().size(); j++ ) {
            if ( std::fabs(planeRef->pointDistance(
                     loopRef->getHalfEdgesList().get(j)->getStartingVertex()->getPosition())) >
                 numericContext.bigEpsilon() ) {
                return false;
            }
        }
    }
    return true;
}

/**
True when all the vertices of one of the faces are within the tolerance
of the plane of the other. An angle would not do: two big faces can make
a small one and be far apart away from their common edge.
*/
/// BORROW: `faceARef`, `faceBRef`, `planeARef`, `planeBRef`: valid during the call; never deleted
/// here.
bool facesAreCoplanar(_PolyhedralBoundedSolidFace* faceARef,
                      _PolyhedralBoundedSolidFace* faceBRef,
                      InfinitePlane* planeARef, InfinitePlane* planeBRef,
                      const ToleranceContext& numericContext)
{
    return planeARef != 0 && planeBRef != 0 &&
        (faceIsOnPlane(faceARef, planeBRef, numericContext) ||
         faceIsOnPlane(faceBRef, planeARef, numericContext));
}

/// BORROW: `aRef`, `bRef`: valid during the call; never deleted here.
bool segmentSharesEndpoint(_PolyhedralBoundedSolidHalfEdge* aRef,
                           _PolyhedralBoundedSolidHalfEdge* bRef)
{
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* anRef = aRef->next();
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* bnRef = bRef->next();
    if ( anRef == 0 || bnRef == 0 ) {
        return false;
    }
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getStartingVertex`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidVertex* a0Ref = aRef->getStartingVertex();
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getStartingVertex`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidVertex* a1Ref = anRef->getStartingVertex();
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getStartingVertex`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidVertex* b0Ref = bRef->getStartingVertex();
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getStartingVertex`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidVertex* b1Ref = bnRef->getStartingVertex();
    return a0Ref == b0Ref || a0Ref == b1Ref || a1Ref == b0Ref || a1Ref == b1Ref;
}

/// BORROW: `vRef`, `faceRef`, `faceGeometryRef`: valid during the call; never deleted here.
bool vertexStrictlyInsideFace(_PolyhedralBoundedSolidVertex* vRef,
                              _PolyhedralBoundedSolidFace* faceRef,
                              PolyhedralBoundedSolidFaceGeometry* faceGeometryRef,
                              const ToleranceContext& numericContext)
{
    /// BORROW: result of `PolyhedralBoundedSolidFaceGeometry::getPlane`; valid in this function;
    /// never deleted here.
    InfinitePlane* planeRef = faceGeometryRef->getPlane();
    if ( planeRef->doContainmentTest(vRef->getPosition(),
        numericContext.bigEpsilon()) != Geometry::LIMIT ) {
        return false;
    }
    if ( faceGeometryRef->projectionExcludes(vRef->getPosition(),
             numericContext.bigEpsilon()) ) {
        return false;
    }
    return faceRef->testPointInside(vRef->getPosition(), numericContext.bigEpsilon(),
        planeRef) == Geometry::INSIDE;
}

/// BORROW: `heRef`, `faceRef`, `faceGeometryRef`: valid during the call; never deleted here.
bool edgePiercesFaceInterior(_PolyhedralBoundedSolidHalfEdge* heRef,
                             _PolyhedralBoundedSolidFace* faceRef,
                             PolyhedralBoundedSolidFaceGeometry* faceGeometryRef,
                             const ToleranceContext& numericContext)
{
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* nextRef = heRef->next();
    /// BORROW: result of `PolyhedralBoundedSolidFaceGeometry::getPlane`; valid in this function;
    /// never deleted here.
    InfinitePlane* planeRef = faceGeometryRef->getPlane();
    if ( nextRef == 0 || planeRef == 0 ) {
        return false;
    }

    Vector3Dd p0 = heRef->getStartingVertex()->getPosition();
    Vector3Dd p1 = nextRef->getStartingVertex()->getPosition();
    double d0 = planeRef->pointDistance(p0);
    double d1 = planeRef->pointDistance(p1);

    if ( std::fabs(d0) <= numericContext.bigEpsilon() &&
         std::fabs(d1) <= numericContext.bigEpsilon() ) {
        return false;
    }
    if ( d0*d1 > 0 ) {
        return false;
    }

    double denom = d0 - d1;
    if ( PolyhedralBoundedSolidNumericPolicy::isZero(denom, numericContext) ) {
        return false;
    }
    double t = d0 / denom;
    if ( !PolyhedralBoundedSolidNumericPolicy
        ::unitIntervalContainsStrictly(t, numericContext) ) {
        return false;
    }

    Vector3Dd p = p0.add(p1.subtract(p0).multiply(t));
    if ( faceGeometryRef->projectionExcludes(p, numericContext.bigEpsilon()) ) {
        return false;
    }
    return faceRef->testPointInside(p, numericContext.bigEpsilon(), planeRef) ==
        Geometry::INSIDE;
}

/// BORROW: `msgRef`, `faceARef`, `faceBRef`: valid during the call; never deleted here.
void appendImproperIntersection(java::String* msgRef,
    _PolyhedralBoundedSolidFace* faceARef, _PolyhedralBoundedSolidFace* faceBRef)
{
    append(msgRef, "  - Faces [" + str(faceARef->getId()) + "] and [" + str(faceBRef->getId()) +
        "] intersect improperly.\n");
}

/// BORROW: `faceARef`, `faceBRef`, `geometryARef`, `geometryBRef`, `msgRef`: valid during the call;
/// never deleted here.
bool facesHaveImproperIntersection(_PolyhedralBoundedSolidFace* faceARef,
                                   _PolyhedralBoundedSolidFace* faceBRef,
                                   PolyhedralBoundedSolidFaceGeometry* geometryARef,
                                   PolyhedralBoundedSolidFaceGeometry* geometryBRef,
                                   const ToleranceContext& numericContext,
                                   java::String* msgRef)
{
    long int i;
    long int j;
    long int k;
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* heRef;

    for ( i = 0; i < faceARef->getBoundariesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* loopRef = faceARef->getBoundariesList().get(i);
        for ( j = 0; j < loopRef->getHalfEdgesList().size(); j++ ) {
            heRef = loopRef->getHalfEdgesList().get(j);
            if ( geometryBRef->getPlane() != 0 &&
                 vertexStrictlyInsideFace(heRef->getStartingVertex(), faceBRef,
                                          geometryBRef, numericContext) ) {
                appendImproperIntersection(msgRef, faceARef, faceBRef);
                return true;
            }
            if ( edgePiercesFaceInterior(heRef, faceBRef, geometryBRef,
                                         numericContext) ) {
                appendImproperIntersection(msgRef, faceARef, faceBRef);
                return true;
            }
        }
    }

    for ( i = 0; i < faceBRef->getBoundariesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* loopRef = faceBRef->getBoundariesList().get(i);
        for ( j = 0; j < loopRef->getHalfEdgesList().size(); j++ ) {
            heRef = loopRef->getHalfEdgesList().get(j);
            if ( geometryARef->getPlane() != 0 &&
                 vertexStrictlyInsideFace(heRef->getStartingVertex(), faceARef,
                                          geometryARef, numericContext) ) {
                appendImproperIntersection(msgRef, faceARef, faceBRef);
                return true;
            }
            if ( edgePiercesFaceInterior(heRef, faceARef, geometryARef,
                                         numericContext) ) {
                appendImproperIntersection(msgRef, faceARef, faceBRef);
                return true;
            }
        }
    }

    if ( facesAreCoplanar(faceARef, faceBRef, geometryARef->getPlane(),
             geometryBRef->getPlane(), numericContext) ) {
        int dominantCoordinate = dominantCoordinateForFace(faceARef);
        for ( i = 0; i < faceARef->getBoundariesList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidLoop* loopARef = faceARef->getBoundariesList().get(i);
            for ( j = 0; j < loopARef->getHalfEdgesList().size(); j++ ) {
                /// BORROW: result of `CircularArrayList::get`; valid in this function; never
                /// deleted here.
                _PolyhedralBoundedSolidHalfEdge* heARef = loopARef->getHalfEdgesList().get(j);
                /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this
                /// function; never deleted here.
                _PolyhedralBoundedSolidHalfEdge* heANextRef = heARef->next();
                if ( heANextRef == 0 ) {
                    continue;
                }
                Vector2Dd a1 = projectPointTo2D(heARef->getStartingVertex()->getPosition(), dominantCoordinate);
                Vector2Dd a2 = projectPointTo2D(heANextRef->getStartingVertex()->getPosition(), dominantCoordinate);

                for ( k = 0; k < faceBRef->getBoundariesList().size(); k++ ) {
                    /// BORROW: result of `CircularArrayList::get`; valid in this function; never
                    /// deleted here.
                    _PolyhedralBoundedSolidLoop* loopBRef = faceBRef->getBoundariesList().get(k);
                    for ( long int m = 0; m < loopBRef->getHalfEdgesList().size(); m++ ) {
                        /// BORROW: result of `CircularArrayList::get`; valid in this function;
                        /// never deleted here.
                        _PolyhedralBoundedSolidHalfEdge* heBRef = loopBRef->getHalfEdgesList().get(m);
                        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this
                        /// function; never deleted here.
                        _PolyhedralBoundedSolidHalfEdge* heBNextRef = heBRef->next();
                        if ( heBNextRef == 0 ) {
                            continue;
                        }
                        if ( heARef->getParentEdge() == heBRef->getParentEdge() ) {
                            continue;
                        }
                        Vector2Dd b1 = projectPointTo2D(heBRef->getStartingVertex()->getPosition(), dominantCoordinate);
                        Vector2Dd b2 = projectPointTo2D(heBNextRef->getStartingVertex()->getPosition(), dominantCoordinate);
                        if ( segmentsIntersect2D(a1, a2, b1, b2, numericContext) &&
                             !segmentSharesEndpoint(heARef, heBRef) ) {
                            appendImproperIntersection(msgRef, faceARef, faceBRef);
                            return true;
                        }
                    }
                }
            }
        }
    }

    return false;
}

} // namespace

bool PolyhedralBoundedSolidGeometricValidator::validateFacePointsAreCoplanar(
    java::ArrayList<Vector3Dd>& points)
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
bool PolyhedralBoundedSolidGeometricValidator::validateFacePointsAreCoplanar(
    java::ArrayList<Vector3Dd>& points,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext)
{
    if ( points.size() < 3 ) {
        return false;
    }

    Vector3Dd p0;
    Vector3Dd p1;
    Vector3Dd p2;
    p0 = points.get(0);
    bool foundSeparatedPair = false;

    long int i;
    for ( i = 1; i < points.size(); i++ ) {
        p1 = points.get(i);
        if ( PolyhedralBoundedSolidNumericPolicy::pointsSeparated(
                 p0, p1, numericContext) ) {
            foundSeparatedPair = true;
            break;
        }
    }
    if ( !foundSeparatedPair ) {
        return false;
    }

    Vector3Dd a;
    Vector3Dd b;
    Vector3Dd n;
    double aDotB;
    /// OWN: deleted in this function.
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
                    aDotB = std::fabs(a.dotProduct(b));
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
        return false;
    }

    bool coplanar = true;
    for ( i = 1; i < points.size(); i++ ) {
        p0 = points.get(i);
        if ( facePlane->doContainmentTest(p0, numericContext.epsilon()) !=
             Geometry::LIMIT ) {
            coplanar = false;
            break;
        }
    }

    delete facePlane;
    return coplanar;
}

bool PolyhedralBoundedSolidGeometricValidator::extractPointsFromFace(
    _PolyhedralBoundedSolidFace* faceRef,
    java::ArrayList<Vector3Dd>& outPoints)
{
    long int j;

    for ( j = 0; j < faceRef->getBoundariesList().size(); j++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* loopRef;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`, result of
        /// `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this function; never
        /// deleted here.
        _PolyhedralBoundedSolidHalfEdge* heRef;
        /// BORROW: `heRef`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* heStartRef;

        loopRef = faceRef->getBoundariesList().get(j);
        heRef = loopRef->getBoundaryStartHalfEdge();
        if ( heRef == 0 ) {
            return false;
        }
        heStartRef = heRef;
        do {
            heRef = heRef->next();
            if ( heRef == 0 ) {
                return false;
            }
            outPoints.add(heRef->getStartingVertex()->getPosition());
        } while ( heRef != heStartRef );
    }
    return true;
}

bool PolyhedralBoundedSolidGeometricValidator::validateFaceIsPlanar(
    _PolyhedralBoundedSolidFace* faceRef)
{
    return validateFaceIsPlanar(faceRef,
        PolyhedralBoundedSolidNumericPolicy::forFace(faceRef));
}

bool PolyhedralBoundedSolidGeometricValidator::validateFaceIsPlanar(
    _PolyhedralBoundedSolidFace* faceRef,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext)
{
    java::ArrayList<Vector3Dd> points;
    return extractPointsFromFace(faceRef, points) &&
        validateFacePointsAreCoplanar(points, numericContext);
}

bool PolyhedralBoundedSolidGeometricValidator::validateAllFacesPlanarityAndPlanes(
    PolyhedralBoundedSolid* solidRef, java::String* msgRef)
{
    return validateAllFacesPlanarityAndPlanes(solidRef,
        PolyhedralBoundedSolidNumericPolicy::forSolid(solidRef), msgRef);
}

/**
Applies the face-planarity and face-equation checks corresponding to
[MANT1988].10.2.1 and [MANT1988].13.1 to every face of the solid.
*/
bool PolyhedralBoundedSolidGeometricValidator::validateAllFacesPlanarityAndPlanes(
    PolyhedralBoundedSolid* solidRef,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext,
    java::String* msgRef)
{
    return validateAllFacesPlanarityAndPlanes(solidRef, numericContext, false, msgRef);
}

/**
As the overload without the flag; with it, a face without area (below
collapsedFaceAreaThreshold) needs no plane.
*/
bool PolyhedralBoundedSolidGeometricValidator::validateAllFacesPlanarityAndPlanes(
    PolyhedralBoundedSolid* solidRef,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext,
    bool acceptingFacesWithoutArea,
    java::String* msgRef)
{
    long int i;
    bool test = true;
    double areaThreshold = collapsedFaceAreaThreshold(numericContext);
    for ( i = 0; i < solidRef->getPolygonsList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* faceRef = solidRef->getPolygonsList().get(i);
        if ( acceptingFacesWithoutArea && faceArea(faceRef) < areaThreshold ) {
            continue;
        }
        if ( validateFaceIsPlanar(faceRef, numericContext) ) {
            /// OWN: deleted in this function.
            InfinitePlane* plane = faceRef->getContainingPlane();
            if ( plane == 0 ) {
                append(msgRef, "  - Face [" + str(faceRef->getId()) +
                    "] was not able to compute containing plane\n");
                test = false;
            }
            delete plane;
        }
        else {
            append(msgRef, "  - Face [" + str(faceRef->getId()) + "] is not coplanar\n");
            test = false;
        }
    }
    return test;
}

bool PolyhedralBoundedSolidGeometricValidator::validateConsistentFaceOrientations(
    PolyhedralBoundedSolid* solidRef, java::String* msgRef)
{
    return validateConsistentFaceOrientations(solidRef,
        PolyhedralBoundedSolidNumericPolicy::forSolid(solidRef), msgRef);
}

/**
Heuristic check for the consistent face-orientation invariant required by
the 2-manifold boundary model of [MANT1988].10.2.1: each face plane normal is
compared against the normals of its neighbours through shared edges, and a
face is flagged only when it is strongly opposed to all of them.
*/
bool PolyhedralBoundedSolidGeometricValidator::validateConsistentFaceOrientations(
    PolyhedralBoundedSolid* solidRef,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext,
    java::String* msgRef)
{
    long int i;
    bool test;

    (void)numericContext;
    if ( solidRef == 0 || solidRef->getPolygonsList().size() == 0 ) {
        return true;
    }
    test = true;
    for ( i = 0; i < solidRef->getPolygonsList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* faceRef = solidRef->getPolygonsList().get(i);
        if ( !faceAgreesWithNeighbours(faceRef, msgRef) ) {
            test = false;
        }
    }
    return test;
}

bool PolyhedralBoundedSolidGeometricValidator::validateLoopsStrict(
    PolyhedralBoundedSolid* solidRef, java::String* msgRef)
{
    return validateLoopsStrict(solidRef,
        PolyhedralBoundedSolidNumericPolicy::forSolid(solidRef), msgRef);
}

/**
Enforces strict geometric loop consistency for the planar polygons assumed
by [MANT1988].10.2.1 and manipulated by the geometric tools of chapter
[MANT1988].13.
*/
bool PolyhedralBoundedSolidGeometricValidator::validateLoopsStrict(
    PolyhedralBoundedSolid* solidRef,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext,
    java::String* msgRef)
{
    ToleranceContext contact = contactContext(numericContext);
    long int i;
    long int j;
    long int k;
    for ( i = 0; i < solidRef->getPolygonsList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* faceRef = solidRef->getPolygonsList().get(i);
        /// OWN: deleted in this function.
        InfinitePlane* plane = faceRef->getContainingPlane();
        if ( plane == 0 ) {
            append(msgRef, "  - Face [" + str(faceRef->getId()) +
                "] has no containing plane for strict checks.\n");
            return false;
        }
        delete plane;

        for ( j = 0; j < faceRef->getBoundariesList().size(); j++ ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(j);
            if ( loopHasSelfIntersection(faceRef, loopRef, contact, msgRef) ) {
                return false;
            }
        }
        for ( j = 0; j < faceRef->getBoundariesList().size(); j++ ) {
            for ( k = j+1; k < faceRef->getBoundariesList().size(); k++ ) {
                if ( loopsIntersect(faceRef, faceRef->getBoundariesList().get(j),
                                    faceRef->getBoundariesList().get(k),
                                    contact, msgRef) ) {
                    return false;
                }
            }
        }
    }
    return true;
}

bool PolyhedralBoundedSolidGeometricValidator::validateFaceIntersectionsStrict(
    PolyhedralBoundedSolid* solidRef, java::String* msgRef)
{
    return validateFaceIntersectionsStrict(solidRef,
        PolyhedralBoundedSolidNumericPolicy::forSolid(solidRef), msgRef);
}

/**
Applies strict face/face intersection checks to preserve the validity
condition from [MANT1988].15.2, criterion 3, using predicates from chapter
[MANT1988].13.
*/
bool PolyhedralBoundedSolidGeometricValidator::validateFaceIntersectionsStrict(
    PolyhedralBoundedSolid* solidRef,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext,
    java::String* msgRef)
{
    ToleranceContext contact = contactContext(numericContext);
    int i;
    int j;
    int n = solidRef->getPolygonsList().size();
    java::ArrayList<_PolyhedralBoundedSolidFace*> faces;
    java::ArrayList<PolyhedralBoundedSolidFaceGeometry*> geometry;
    java::ArrayList<double> margin;

    // Stage G (Fable5.2Analysis.md): planes are computed once per pass
    // instead of once per face pair and per point, and face pairs whose
    // grown boxes are apart are skipped. Every improper intersection has
    // a witness point that lies in both grown boxes: a vertex of one face
    // inside the other, the point where an edge pierces a face, or a
    // crossing of two coplanar edges.
    geometry = PolyhedralBoundedSolidFaceGeometry::of(solidRef);
    for ( i = 0; i < n; i++ ) {
        faces.add(solidRef->getPolygonsList().get(i));
        margin.add(geometry.get(i)->containmentMargin(
            contact.bigEpsilon()));
    }
    for ( i = 0; i < n; i++ ) {
        for ( j = i+1; j < n; j++ ) {
            if ( geometry.get(i)->boxSeparatedFrom(geometry.get(j),
                     margin.get(i) + margin.get(j)) ) {
                continue;
            }
            if ( facesHaveImproperIntersection(faces.get(i), faces.get(j),
                     geometry.get(i), geometry.get(j), contact, msgRef) ) {
                PolyhedralBoundedSolidFaceGeometry::release(geometry);
                return false;
            }
        }
    }
    PolyhedralBoundedSolidFaceGeometry::release(geometry);
    return true;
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
    _PolyhedralBoundedSolidFace* faceRef)
{
    double nx = 0.0;
    double ny = 0.0;
    double nz = 0.0;
    int i;

    for ( i = 0; i < faceRef->getBoundariesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(i);
        /// BORROW: result of `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this
        /// function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* startRef;
        /// BORROW: `startRef`, `nextRef`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* heRef;
        if ( loopRef == 0 || loopRef->getBoundaryStartHalfEdge() == 0 ) {
            continue;
        }
        startRef = loopRef->getBoundaryStartHalfEdge();
        heRef = startRef;
        do {
            /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function;
            /// never deleted here.
            _PolyhedralBoundedSolidHalfEdge* nextRef = heRef->next();
            if ( nextRef == 0 ) {
                break;
            }
            Vector3Dd p = heRef->getStartingVertex()->getPosition();
            Vector3Dd q = nextRef->getStartingVertex()->getPosition();
            nx += (p.y() - q.y()) * (p.z() + q.z());
            ny += (p.z() - q.z()) * (p.x() + q.x());
            nz += (p.x() - q.x()) * (p.y() + q.y());
            heRef = nextRef;
        } while ( heRef != startRef );
    }
    return 0.5 * java::Math::sqrt(nx * nx + ny * ny + nz * nz);
}

/**
Rejects collapsed laminae. A lamina is a shell made of exactly two faces
(which then share all their edges, back to back); it has zero volume and
is a valid result. It is collapsed when its area is below
collapsedFaceAreaThreshold. Small faces of shells that enclose volume
(slivers of a tessellation) are not judged by this rule.
*/
bool PolyhedralBoundedSolidGeometricValidator::validateNoCollapsedLaminae(
    PolyhedralBoundedSolid* solidRef,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext,
    java::String* msgRef)
{
    double threshold = collapsedFaceAreaThreshold(numericContext);
    java::HashMap<_PolyhedralBoundedSolidFace*, int> shellOf;
    java::ArrayList<java::ArrayList<_PolyhedralBoundedSolidFace*> > shells;
    bool ok = true;
    int i;

    for ( i = 0; i < solidRef->getPolygonsList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* seedRef = solidRef->getPolygonsList().get(i);
        if ( shellOf.containsKey(seedRef) ) {
            continue;
        }
        java::ArrayList<_PolyhedralBoundedSolidFace*> shell;
        java::ArrayDeque<_PolyhedralBoundedSolidFace*> pending;
        shellOf.put(seedRef, (int)shells.size());
        pending.addLast(seedRef);
        while ( !pending.isEmpty() ) {
            /// BORROW: result of `ArrayDeque::pollFirst`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidFace* faceRef = pending.pollFirst();
            shell.add(faceRef);
            for ( int j = 0; j < faceRef->getBoundariesList().size(); j++ ) {
                /// BORROW: result of `CircularArrayList::get`; valid in this function; never
                /// deleted here.
                _PolyhedralBoundedSolidLoop* loopRef =
                    faceRef->getBoundariesList().get(j);
                for ( int k = 0; k < loopRef->getHalfEdgesList().size(); k++ ) {
                    /// BORROW: result of `CircularArrayList::get`; valid in this function; never
                    /// deleted here.
                    _PolyhedralBoundedSolidHalfEdge* heRef =
                        loopRef->getHalfEdgesList().get(k);
                    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::mirrorHalfEdge`; valid
                    /// in this function; never deleted here.
                    _PolyhedralBoundedSolidHalfEdge* mateRef =
                        heRef->getParentEdge() == 0 ? 0 :
                        heRef->mirrorHalfEdge();
                    if ( mateRef == 0 || mateRef->getParentLoop() == 0 ) {
                        continue;
                    }
                    /// BORROW: result of `_PolyhedralBoundedSolidLoop::getParentFace`; valid in
                    /// this function; never deleted here.
                    _PolyhedralBoundedSolidFace* otherRef =
                        mateRef->getParentLoop()->getParentFace();
                    if ( otherRef != 0 && !shellOf.containsKey(otherRef) ) {
                        shellOf.put(otherRef, (int)shells.size());
                        pending.addLast(otherRef);
                    }
                }
            }
        }
        shells.add(shell);
    }

    for ( i = 0; i < shells.size(); i++ ) {
        java::ArrayList<_PolyhedralBoundedSolidFace*>& shell =
            shells.get(i);
        if ( shell.size() != 2 ) {
            continue;
        }
        double area = faceArea(shell.get(0));
        if ( area < threshold ) {
            append(msgRef, java::String("  - Lamina of faces [") +
                str(shell.get(0)->getId()) + "] and [" + str(shell.get(1)->getId()) +
                "] is collapsed: area " + java::Double::toString(area) +
                " < " + java::Double::toString(threshold) + ".\n");
            ok = false;
        }
    }
    return ok;
}

bool PolyhedralBoundedSolidGeometricValidator::validateNoCoincidentVertices(
    PolyhedralBoundedSolid* solidRef,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& context,
    java::String* msgRef)
{
    long int i;
    long int j;
    bool ok;
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidVertex* viRef;
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidVertex* vjRef;

    ok = true;
    for ( i = 0; i < solidRef->getVerticesList().size(); i++ ) {
        viRef = solidRef->getVerticesList().get(i);
        if ( viRef == 0 ) {
            continue;
        }
        for ( j = i + 1; j < solidRef->getVerticesList().size(); j++ ) {
            vjRef = solidRef->getVerticesList().get(j);
            if ( vjRef == 0 ) {
                continue;
            }
            if ( PolyhedralBoundedSolidNumericPolicy::pointsCoincident(
                     viRef->getPosition(), vjRef->getPosition(), context) ) {
                /// OWN: deleted in this function.
                java::String* position = viRef->getPosition().toString();
                append(msgRef, "  coincident vertices: v" + str(viRef->getId()) +
                    " and v" + str(vjRef->getId()) + " at " + position->c_str() + "\n");
                delete position;
                ok = false;
            }
        }
    }
    return ok;
}

bool PolyhedralBoundedSolidGeometricValidator::validateUniqueFaceAndVertexIds(
    PolyhedralBoundedSolid* solidRef, java::String* msgRef)
{
    bool ok;
    long int i;
    long int j;
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidFace* fiRef;
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidFace* fjRef;
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidVertex* viRef;
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidVertex* vjRef;

    ok = true;

    for ( i = 0; i < solidRef->getPolygonsList().size(); i++ ) {
        fiRef = solidRef->getPolygonsList().get(i);
        if ( fiRef == 0 ) {
            continue;
        }
        if ( fiRef->getId() > solidRef->getMaxFaceId() ) {
            append(msgRef, "  face id " + str(fiRef->getId()) + " exceeds maxFaceId=" +
                str(solidRef->getMaxFaceId()) + "\n");
            ok = false;
        }
        for ( j = i + 1; j < solidRef->getPolygonsList().size(); j++ ) {
            fjRef = solidRef->getPolygonsList().get(j);
            if ( fjRef != 0 && fiRef->getId() == fjRef->getId() ) {
                append(msgRef, "  duplicate face id=" + str(fiRef->getId()) + "\n");
                ok = false;
            }
        }
    }

    for ( i = 0; i < solidRef->getVerticesList().size(); i++ ) {
        viRef = solidRef->getVerticesList().get(i);
        if ( viRef == 0 ) {
            continue;
        }
        if ( viRef->getId() > solidRef->getMaxVertexId() ) {
            append(msgRef, "  vertex id " + str(viRef->getId()) + " exceeds maxVertexId=" +
                str(solidRef->getMaxVertexId()) + "\n");
            ok = false;
        }
        for ( j = i + 1; j < solidRef->getVerticesList().size(); j++ ) {
            vjRef = solidRef->getVerticesList().get(j);
            if ( vjRef != 0 && viRef->getId() == vjRef->getId() ) {
                append(msgRef, "  duplicate vertex id=" + str(viRef->getId()) + "\n");
                ok = false;
            }
        }
    }

    return ok;
}

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/stl/_StlSolidValidator.h"

#include <cmath>

#include "java/lang/Double.h"
#include "java/lang/IllegalStateException.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidGeometricValidator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

typedef PolyhedralBoundedSolidNumericPolicy::ToleranceContext ToleranceContext;

static java::String d2s(double value)
{
    return java::Double::toString(value);
}

static java::String i2s(int value)
{
    return java::String::valueOf(value);
}

void _StlSolidValidator::validate(PolyhedralBoundedSolid* solidRef)
{
    ToleranceContext numericContext =
        PolyhedralBoundedSolidNumericPolicy::forSolid(solidRef);

    validateNoDegenerateEdges(solidRef, numericContext);

    java::String msg;
    if ( !PolyhedralBoundedSolidGeometricValidator
        ::validateAllFacesPlanarityAndPlanes(solidRef, numericContext, &msg) ) {
        throw java::IllegalStateException(
            java::String("STL export rejected: non-planar face geometry detected:\n")
            + msg);
    }

    msg = "";
    if ( !PolyhedralBoundedSolidGeometricValidator
        ::validateLoopsStrict(solidRef, numericContext, &msg) ) {
        throw java::IllegalStateException(
            java::String("STL export rejected: invalid face loop geometry detected:\n")
            + msg);
    }

    msg = "";
    if ( !PolyhedralBoundedSolidGeometricValidator
        ::validateNoCoincidentVertices(solidRef, numericContext, &msg) ) {
        throw java::IllegalStateException(
            java::String("STL export rejected: degenerate vertices detected:\n") + msg);
    }

    validateFacesHaveTriangulableLoops(solidRef, numericContext);

    if ( !PolyhedralBoundedSolidValidationEngine::validateIntermediate(solidRef, false) ) {
        throw java::IllegalStateException(
            "STL export rejected: solid failed validateIntermediate; "
            "export requires a manifold planar intermediate solid");
    }
}

void _StlSolidValidator::validateNoDegenerateEdges(
    PolyhedralBoundedSolid* solidRef,
    const ToleranceContext& numericContext)
{
    int i;
    for ( i = 0; i < (int)solidRef->getEdgesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidEdge* edgeRef = solidRef->getEdgesList().get(i);
        if ( edgeRef == nullptr || edgeRef->getRightHalf() == nullptr ||
             edgeRef->getLeftHalf() == nullptr ) {
            continue;
        }
        /// BORROW: result of `_PolyhedralBoundedSolidEdge::getRightHalf`; valid in this function;
        /// never deleted here.
        _PolyhedralBoundedSolidHalfEdge* rightHeRef = edgeRef->getRightHalf();
        /// BORROW: result of `_PolyhedralBoundedSolidEdge::getLeftHalf`; valid in this function;
        /// never deleted here.
        _PolyhedralBoundedSolidHalfEdge* leftHeRef = edgeRef->getLeftHalf();
        double length = Vector3Dd::distance(
            rightHeRef->getStartingVertex()->getPosition(), leftHeRef->getStartingVertex()->getPosition());
        if ( length <= numericContext.bigEpsilon() ) {
            throw java::IllegalStateException(
                java::String("STL export rejected: edge ") + i2s(edgeRef->getId()) +
                " is degenerate between vertices " +
                i2s(rightHeRef->getStartingVertex()->getId()) + " and " +
                i2s(leftHeRef->getStartingVertex()->getId()) + " (length " + d2s(length) + ")");
        }
    }
}

void _StlSolidValidator::validateFacesHaveTriangulableLoops(
    PolyhedralBoundedSolid* solidRef,
    const ToleranceContext& numericContext)
{
    int i;
    for ( i = 0; i < (int)solidRef->getPolygonsList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* faceRef = solidRef->getPolygonsList().get(i);
        validateFaceLoops(faceRef, numericContext);
    }
}

void _StlSolidValidator::validateFaceLoops(
    _PolyhedralBoundedSolidFace* faceRef,
    const ToleranceContext& /*numericContext*/)
{
    if ( !faceRef->hasContainingPlane() ) {
        throw java::IllegalStateException(
            java::String("STL export rejected: face ") + i2s(faceRef->getId()) +
            " has no containing plane");
    }
    int i;
    for ( i = 0; i < (int)faceRef->getBoundariesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(i);
        if ( loopRef == nullptr || loopRef->getBoundaryStartHalfEdge() == nullptr ) {
            throw java::IllegalStateException(
                java::String("STL export rejected: face ") + i2s(faceRef->getId()) +
                " loop " + i2s(i) + " has no traversable boundary");
        }
        java::ArrayList<Vector3Dd> points = collectLoopPoints(faceRef, loopRef, i);
        if ( points.size() < 3 ) {
            throw java::IllegalStateException(
                java::String("STL export rejected: face ") + i2s(faceRef->getId()) +
                " loop " + i2s(i) + " has fewer than 3 vertices");
        }
        double areaTolerance = PolyhedralBoundedSolidNumericPolicy
            ::areaTolerance2D(PolyhedralBoundedSolidNumericPolicy::forFace(faceRef));
        double projectedArea = projectedLoopAreaMagnitude(points, faceRef);
        if ( projectedArea <= areaTolerance ) {
            throw java::IllegalStateException(
                java::String("STL export rejected: face ") + i2s(faceRef->getId()) +
                " loop " + i2s(i) + " has near-zero area" +
                buildLoopDiagnostics(faceRef, loopRef, i, projectedArea,
                    areaTolerance));
        }
    }
}

java::ArrayList<Vector3Dd> _StlSolidValidator::collectLoopPoints(
    _PolyhedralBoundedSolidFace* faceRef,
    _PolyhedralBoundedSolidLoop* loopRef,
    int loopIndex)
{
    java::ArrayList<Vector3Dd> points;
    /// BORROW: result of `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* startRef = loopRef->getBoundaryStartHalfEdge();
    /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* currentRef = startRef;
    do {
        if ( currentRef == nullptr || currentRef->getStartingVertex() == nullptr ) {
            throw java::IllegalStateException(
                java::String("STL export rejected: face ") + i2s(faceRef->getId()) +
                " loop " + i2s(loopIndex) + " is not traversable");
        }
        points.add(currentRef->getStartingVertex()->getPosition());
        currentRef = currentRef->next();
        if ( currentRef == nullptr ) {
            throw java::IllegalStateException(
                java::String("STL export rejected: face ") + i2s(faceRef->getId()) +
                " loop " + i2s(loopIndex) + " is not closed");
        }
    } while ( currentRef != startRef );
    return points;
}

double _StlSolidValidator::projectedLoopAreaMagnitude(
    const java::ArrayList<Vector3Dd>& points,
    _PolyhedralBoundedSolidFace* faceRef)
{
    Vector3Dd anchor = points.get(0);
    Vector3Dd normal = faceRef->containingPlaneNormal().normalized();
    Vector3Dd axis = chooseReferenceAxis(normal);
    Vector3Dd u = axis.crossProduct(normal).normalized();
    Vector3Dd v = normal.crossProduct(u).normalized();

    double areaTwice = 0.0;
    int i;
    int n = (int)points.size();
    for ( i = 0; i < n; i++ ) {
        Vector3Dd current = points.get(i).subtract(anchor);
        Vector3Dd next = points.get((i + 1) % n).subtract(anchor);
        double x0 = current.dotProduct(u);
        double y0 = current.dotProduct(v);
        double x1 = next.dotProduct(u);
        double y1 = next.dotProduct(v);
        areaTwice += x0 * y1 - x1 * y0;
    }
    return std::fabs(areaTwice * 0.5);
}

Vector3Dd _StlSolidValidator::chooseReferenceAxis(const Vector3Dd& normal)
{
    double ax = std::fabs(normal.x());
    double ay = std::fabs(normal.y());
    double az = std::fabs(normal.z());
    if ( ax <= ay && ax <= az ) {
        return Vector3Dd(1.0, 0.0, 0.0);
    }
    if ( ay <= az ) {
        return Vector3Dd(0.0, 1.0, 0.0);
    }
    return Vector3Dd(0.0, 0.0, 1.0);
}

java::String _StlSolidValidator::buildLoopDiagnostics(
    _PolyhedralBoundedSolidFace* faceRef,
    _PolyhedralBoundedSolidLoop* loopRef,
    int loopIndex,
    double projectedArea,
    double areaTolerance)
{
    java::String msg;
    msg += java::String("\n  projectedArea=") + d2s(projectedArea);
    msg += java::String(" areaTolerance=") + d2s(areaTolerance);
    msg += java::String(" faceScale=") +
        d2s(PolyhedralBoundedSolidNumericPolicy::forFace(faceRef).modelScale());
    msg += java::String(" solidScale=") +
        d2s(PolyhedralBoundedSolidNumericPolicy::forSolid(faceRef->getParentSolid())
            .modelScale());
    if ( faceRef->hasContainingPlane() ) {
        Vector3Dd normal = faceRef->containingPlaneNormal();
        msg += java::String(" normal=(") + d2s(normal.x()) + ", " +
            d2s(normal.y()) + ", " + d2s(normal.z()) + ")";
    }
    msg += java::String("\n  loop ") + i2s(loopIndex) + " vertices:";

    /// BORROW: result of `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* startRef = loopRef->getBoundaryStartHalfEdge();
    /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* currentRef = startRef;
    do {
        msg += java::String("\n    v") + i2s(currentRef->getStartingVertex()->getId()) + "=(" +
            d2s(currentRef->getStartingVertex()->getPosition().x()) + ", " +
            d2s(currentRef->getStartingVertex()->getPosition().y()) + ", " +
            d2s(currentRef->getStartingVertex()->getPosition().z()) + ")";
        currentRef = currentRef->next();
    } while ( currentRef != nullptr && currentRef != startRef );
    return msg;
}

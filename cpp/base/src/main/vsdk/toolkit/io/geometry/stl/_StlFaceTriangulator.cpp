#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/stl/_StlFaceTriangulator.h"

#include <cmath>

#include "java/lang/IllegalStateException.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

typedef PolyhedralBoundedSolidNumericPolicy::ToleranceContext ToleranceContext;

static java::String i2s(int value)
{
    return java::String::valueOf(value);
}

java::ArrayList<_StlFacetEmitter::Facet> _StlFaceTriangulator::triangulateSolid(
    PolyhedralBoundedSolid* solidRef)
{
    java::ArrayList<_StlFacetEmitter::Facet> facets;
    int i;
    for ( i = 0; i < (int)solidRef->getPolygonsList().size(); i++ ) {
        facets.addAll(triangulateFace(solidRef->getPolygonsList().get(i)));
    }
    return facets;
}

java::ArrayList<_StlFacetEmitter::Facet> _StlFaceTriangulator::triangulateFace(
    _PolyhedralBoundedSolidFace* faceRef)
{
    ToleranceContext numericContext =
        PolyhedralBoundedSolidNumericPolicy::forFace(faceRef);
    /// OWN: new plane of `getContainingPlane`; deleted in this function, once it is copied.
    InfinitePlane* plane = faceRef->getContainingPlane();
    if ( plane == nullptr ) {
        throw java::IllegalStateException(
            java::String("STL export rejected: face ") + i2s(faceRef->getId()) +
            " has no containing plane");
    }

    // By value: the exceptions below do not lose it
    InfinitePlane containingPlane(*plane);
    delete plane;

    FaceBasis basis = buildBasis(faceRef, &containingPlane);
    java::ArrayList<ProjectedVertex> flattenedVertices;
    java::ArrayList<Vector3Dd> originalVertices;
    Polygon2D polygon;
    buildProjectedPolygon(faceRef, basis, numericContext,
        flattenedVertices, originalVertices, polygon);

    java::ArrayList<MonotoneDecompositionTriangulator::Triangle> triangles;
    MonotoneDecompositionTriangulator triangulator;
    int triangleCount = 0;
    triangulator.triangulate(polygon, triangles, triangleCount);
    if ( triangleCount <= 0 || triangles.isEmpty() ) {
        throw java::IllegalStateException(
            java::String("STL export rejected: face ") + i2s(faceRef->getId()) +
            " triangulation produced no triangles");
    }

    java::ArrayList<_StlFacetEmitter::Facet> facets;
    int i;
    for ( i = 0; i < (int)triangles.size(); i++ ) {
        facets.add(buildFacet(faceRef, triangles.get(i), originalVertices,
            basis.normal, numericContext, i));
    }
    return facets;
}

_StlFaceTriangulator::FaceBasis _StlFaceTriangulator::buildBasis(
    _PolyhedralBoundedSolidFace* faceRef,
    InfinitePlane* planeRef)
{
    Vector3Dd normal = planeRef->getNormal().normalized();
    Vector3Dd origin = chooseFaceAnchor(faceRef);
    Vector3Dd referenceAxis = chooseReferenceAxis(normal);
    Vector3Dd u = referenceAxis.crossProduct(normal).normalized();
    Vector3Dd v = normal.crossProduct(u).normalized();
    return FaceBasis(origin, u, v, normal);
}

void _StlFaceTriangulator::buildProjectedPolygon(
    _PolyhedralBoundedSolidFace* faceRef,
    const FaceBasis& basis,
    const ToleranceContext& numericContext,
    java::ArrayList<ProjectedVertex>& flattenedVertices,
    java::ArrayList<Vector3Dd>& originalVertices,
    Polygon2D& polygon)
{
    // Java: `polygon.loops.clear()` (C++ port: the contour the constructor
    // created is deleted)
    long int k;
    for ( k = 0; k < polygon.getLoops().size(); k++ ) {
        delete polygon.getLoops().get(k);
    }
    polygon.getLoops().clear();

    int i;
    for ( i = 0; i < (int)faceRef->getBoundariesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(i);
        if ( loopRef == nullptr || loopRef->getBoundaryStartHalfEdge() == nullptr ) {
            throw java::IllegalStateException(
                java::String("STL export rejected: face ") + i2s(faceRef->getId()) +
                " loop " + i2s(i) + " has no traversable half-edge");
        }

        java::ArrayList<ProjectedVertex> loopVertices =
            collectLoopVertices(faceRef, i, loopRef, basis);
        if ( loopVertices.size() < 3 ) {
            throw java::IllegalStateException(
                java::String("STL export rejected: face ") + i2s(faceRef->getId()) +
                " loop " + i2s(i) + " has fewer than 3 vertices");
        }

        double area = signedArea(loopVertices);
        if ( std::fabs(area) <=
             PolyhedralBoundedSolidNumericPolicy::areaTolerance2D(
                 numericContext) ) {
            throw java::IllegalStateException(
                java::String("STL export rejected: face ") + i2s(faceRef->getId()) +
                " loop " + i2s(i) + " has near-zero projected area");
        }

        polygon.nextLoop();
        int j;
        for ( j = 0; j < (int)loopVertices.size(); j++ ) {
            const ProjectedVertex& vertex = loopVertices.get(j);
            polygon.addVertex(vertex.x, vertex.y);
            flattenedVertices.add(vertex);
            originalVertices.add(vertex.original);
        }
    }

    if ( !polygon.getLoops().isEmpty() && polygon.getLoops().get(0)->getVertices().isEmpty() ) {
        polygon.eraseLastLoop();
    }
}

java::ArrayList<_StlFaceTriangulator::ProjectedVertex>
_StlFaceTriangulator::collectLoopVertices(
    _PolyhedralBoundedSolidFace* faceRef,
    int loopIndex,
    _PolyhedralBoundedSolidLoop* loopRef,
    const FaceBasis& basis)
{
    java::ArrayList<ProjectedVertex> vertices;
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
        Vector3Dd point = currentRef->getStartingVertex()->getPosition();
        Vector3Dd delta = point.subtract(basis.origin);
        vertices.add(ProjectedVertex(point,
            delta.dotProduct(basis.u), delta.dotProduct(basis.v)));
        currentRef = currentRef->next();
        if ( currentRef == nullptr ) {
            throw java::IllegalStateException(
                java::String("STL export rejected: face ") + i2s(faceRef->getId()) +
                " loop " + i2s(loopIndex) + " is not closed");
        }
    } while ( currentRef != startRef );
    return vertices;
}

_StlFacetEmitter::Facet _StlFaceTriangulator::buildFacet(
    _PolyhedralBoundedSolidFace* faceRef,
    const MonotoneDecompositionTriangulator::Triangle& triangle,
    const java::ArrayList<Vector3Dd>& originalVertices,
    const Vector3Dd& faceNormal,
    const ToleranceContext& numericContext,
    int triangleIndex)
{
    validateTriangleIndices(faceRef, triangle, (int)originalVertices.size());

    Vector3Dd a = originalVertices.get(triangle.get(0));
    Vector3Dd b = originalVertices.get(triangle.get(1));
    Vector3Dd c = originalVertices.get(triangle.get(2));

    if ( !PolyhedralBoundedSolidNumericPolicy::pointsSeparated(a, b, numericContext) ||
         !PolyhedralBoundedSolidNumericPolicy::pointsSeparated(b, c, numericContext) ||
         !PolyhedralBoundedSolidNumericPolicy::pointsSeparated(a, c, numericContext) ) {
        throw java::IllegalStateException(
            java::String("STL export rejected: face ") + i2s(faceRef->getId()) +
            " triangulation produced " +
            "a repeated-vertex triangle at index " + i2s(triangleIndex));
    }

    Vector3Dd normal = b.subtract(a).crossProduct(c.subtract(a));
    double normalLength = normal.length();
    if ( normalLength <=
         PolyhedralBoundedSolidNumericPolicy::areaTolerance2D(
             numericContext) ) {
        throw java::IllegalStateException(
            java::String("STL export rejected: face ") + i2s(faceRef->getId()) +
            " triangulation produced " +
            "a zero-area triangle at index " + i2s(triangleIndex));
    }
    normal = normal.multiply(1.0 / normalLength);

    if ( normal.dotProduct(faceNormal) < 0.0 ) {
        Vector3Dd temp = b;
        b = c;
        c = temp;
        normal = b.subtract(a).crossProduct(c.subtract(a)).normalized();
        if ( normal.dotProduct(faceNormal) < 0.0 ) {
            normal = faceNormal;
        }
    }

    return _StlFacetEmitter::Facet(normal, a, b, c);
}

void _StlFaceTriangulator::validateTriangleIndices(
    _PolyhedralBoundedSolidFace* faceRef,
    const MonotoneDecompositionTriangulator::Triangle& triangle,
    int vertexCount)
{
    int p0 = triangle.get(0);
    int p1 = triangle.get(1);
    int p2 = triangle.get(2);
    if ( p0 < 0 || p0 >= vertexCount ||
         p1 < 0 || p1 >= vertexCount ||
         p2 < 0 || p2 >= vertexCount ) {
        throw java::IllegalStateException(
            java::String("STL export rejected: face ") + i2s(faceRef->getId()) +
            " triangulation returned an out-of-range index");
    }
}

double _StlFaceTriangulator::signedArea(
    const java::ArrayList<ProjectedVertex>& vertices)
{
    double areaTwice = 0.0;
    int i;
    int n = (int)vertices.size();
    for ( i = 0; i < n; i++ ) {
        const ProjectedVertex& current = vertices.get(i);
        const ProjectedVertex& next = vertices.get((i + 1) % n);
        areaTwice += current.x * next.y - next.x * current.y;
    }
    return areaTwice * 0.5;
}

Vector3Dd _StlFaceTriangulator::chooseFaceAnchor(_PolyhedralBoundedSolidFace* faceRef)
{
    int i;
    for ( i = 0; i < (int)faceRef->getBoundariesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(i);
        if ( loopRef != nullptr && loopRef->getBoundaryStartHalfEdge() != nullptr &&
             loopRef->getBoundaryStartHalfEdge()->getStartingVertex() != nullptr ) {
            return loopRef->getBoundaryStartHalfEdge()->getStartingVertex()->getPosition();
        }
    }
    throw java::IllegalStateException(
        java::String("STL export rejected: face ") + i2s(faceRef->getId()) +
        " has no anchor vertex");
}

Vector3Dd _StlFaceTriangulator::chooseReferenceAxis(const Vector3Dd& normal)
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

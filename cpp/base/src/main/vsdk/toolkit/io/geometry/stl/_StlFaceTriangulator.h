#ifndef __STL_FACE_TRIANGULATOR__
#define __STL_FACE_TRIANGULATOR__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/MonotoneDecompositionTriangulator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.h"
#include "vsdk/toolkit/io/geometry/stl/_StlFacetEmitter.h"

class InfinitePlane;
class Polygon2D;
class PolyhedralBoundedSolid;
class _PolyhedralBoundedSolidFace;
class _PolyhedralBoundedSolidLoop;

/**
Triangulates the faces of a solid into STL facets. Internal collaborator
of `StlWriter`.

C++ port note: the triangles of `MonotoneDecompositionTriangulator` are
lists of three indices (Java: `point0`, `point1`, `point2`).
*/
class _StlFaceTriangulator {
public:
    /// BORROW: `solidRef`: valid during the call; never deleted here.
    static java::ArrayList<_StlFacetEmitter::Facet> triangulateSolid(
        PolyhedralBoundedSolid* solidRef);

private:
    class ProjectedVertex {
    public:
        Vector3Dd original;
        double x;
        double y;

        // Only used by ArrayList
        ProjectedVertex() : x(0), y(0) {}
        ProjectedVertex(const Vector3Dd& original, double x, double y)
            : original(original), x(x), y(y)
        {
        }
    };

    class FaceBasis {
    public:
        Vector3Dd origin;
        Vector3Dd u;
        Vector3Dd v;
        Vector3Dd normal;

        FaceBasis(const Vector3Dd& origin, const Vector3Dd& u,
                  const Vector3Dd& v, const Vector3Dd& normal)
            : origin(origin), u(u), v(v), normal(normal)
        {
        }
    };

    _StlFaceTriangulator() {}

    /// BORROW: `faceRef`: valid during the call; never deleted here.
    static java::ArrayList<_StlFacetEmitter::Facet> triangulateFace(
        _PolyhedralBoundedSolidFace* faceRef);
    /// BORROW: `faceRef`, `planeRef`: valid during the call; never deleted here.
    static FaceBasis buildBasis(_PolyhedralBoundedSolidFace* faceRef,
                                InfinitePlane* planeRef);
    /// BORROW: `faceRef`: valid during the call; never deleted here.
    static void buildProjectedPolygon(
        _PolyhedralBoundedSolidFace* faceRef,
        const FaceBasis& basis,
        const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext,
        java::ArrayList<ProjectedVertex>& flattenedVertices,
        java::ArrayList<Vector3Dd>& originalVertices,
        Polygon2D& polygon);
    /// BORROW: `faceRef`, `loopRef`: valid during the call; never deleted here.
    static java::ArrayList<ProjectedVertex> collectLoopVertices(
        _PolyhedralBoundedSolidFace* faceRef,
        int loopIndex,
        _PolyhedralBoundedSolidLoop* loopRef,
        const FaceBasis& basis);
    /// BORROW: `faceRef`: valid during the call; never deleted here.
    static _StlFacetEmitter::Facet buildFacet(
        _PolyhedralBoundedSolidFace* faceRef,
        const MonotoneDecompositionTriangulator::Triangle& triangle,
        const java::ArrayList<Vector3Dd>& originalVertices,
        const Vector3Dd& faceNormal,
        const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext,
        int triangleIndex);
    /// BORROW: `faceRef`: valid during the call; never deleted here.
    static void validateTriangleIndices(
        _PolyhedralBoundedSolidFace* faceRef,
        const MonotoneDecompositionTriangulator::Triangle& triangle,
        int vertexCount);
    static double signedArea(const java::ArrayList<ProjectedVertex>& vertices);
    /// BORROW: `faceRef`: valid during the call; never deleted here.
    static Vector3Dd chooseFaceAnchor(_PolyhedralBoundedSolidFace* faceRef);
    static Vector3Dd chooseReferenceAxis(const Vector3Dd& normal);
};

#endif

#ifndef ___PBS_FC_TRNGLTR__
#define ___PBS_FC_TRNGLTR__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.h"

class PolyhedralBoundedSolid;
class _PolyhedralBoundedSolidFace;
class _PolyhedralBoundedSolidHalfEdge;
class _PolyhedralBoundedSolidLoop;

/**
Divides one face of a solid in triangles with Euler operators, without new
vertices. It is for faces whose vertices are not on one plane: everything
is decided on their projection along the mean normal of the face. The rings
are joined to the outer loop with an edge first, and then the ears are cut
off one by one.

C++ counterpart of Java's `_PolyhedralBoundedSolidFaceTriangulator`.
*/
class _PolyhedralBoundedSolidFaceTriangulator {
public:
    /**
    Divides the face.
    @return the number of faces added; the face may keep more than three
    vertices when its boundary crosses itself in the projection
    */
    /// BORROW: `solidRef`: solid of the caller, read or edited in place; never deleted here.
    /// ARENA: `faceRef`: face of the solid's `polygonsList`; deleted with the solid.
    static int triangulate(PolyhedralBoundedSolid* solidRef,
        _PolyhedralBoundedSolidFace* faceRef);

private:
    /// BORROW: solid of the caller, edited in place; must outlive this object; never deleted here.
    PolyhedralBoundedSolid* solidRef;
    /// ARENA: face of the solid's `polygonsList`; deleted with the solid.
    _PolyhedralBoundedSolidFace* faceRef;
    PolyhedralBoundedSolidNumericPolicy::ToleranceContext numericContext;
    Vector3Dd normal;

    /// BORROW: `solidRef`: solid of the caller, read or edited in place; never deleted here.
    /// ARENA: `faceRef`: face of the solid's `polygonsList`; deleted with the solid.
    _PolyhedralBoundedSolidFaceTriangulator(PolyhedralBoundedSolid* solidRef,
        _PolyhedralBoundedSolidFace* faceRef, const Vector3Dd& normal);

    /// BORROW: `loopRef`, `outRef`: valid during the call; never deleted here.
    static BOOLEAN meanNormal(_PolyhedralBoundedSolidLoop* loopRef, Vector3Dd* outRef);
    /// BORROW: `heRef`: valid during the call; never deleted here.
    static const Vector3Dd& position(_PolyhedralBoundedSolidHalfEdge* heRef);
    double turn(const Vector3Dd& a, const Vector3Dd& b,
        const Vector3Dd& c) const;
    BOOLEAN joinRings();
    /// BORROW: `heRef`: valid during the call; never deleted here.
    BOOLEAN pointsInside(_PolyhedralBoundedSolidHalfEdge* heRef,
        const Vector3Dd& target) const;
    /// BORROW: `outerRef`, `innerRef`: valid during the call; never deleted here.
    BOOLEAN isFree(_PolyhedralBoundedSolidHalfEdge* outerRef,
        _PolyhedralBoundedSolidHalfEdge* innerRef) const;
    /// BORROW: `heRef`, `outerRef`, `innerRef`: valid during the call; never deleted here.
    static BOOLEAN isEnd(_PolyhedralBoundedSolidHalfEdge* heRef,
        _PolyhedralBoundedSolidHalfEdge* outerRef,
        _PolyhedralBoundedSolidHalfEdge* innerRef);
    int cutEars();
    /// ARENA: `startRef`: half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    _PolyhedralBoundedSolidHalfEdge* findEar(
        _PolyhedralBoundedSolidHalfEdge* startRef) const;
    /// BORROW: `heRef`: valid during the call; never deleted here.
    double sineOfEar(_PolyhedralBoundedSolidHalfEdge* heRef) const;
    /// BORROW: `earRef`: valid during the call; never deleted here.
    BOOLEAN isEmpty(_PolyhedralBoundedSolidHalfEdge* earRef) const;
    /// BORROW: `aRef`, `bRef`, `pRef`: valid during the call; never deleted here.
    BOOLEAN isLeftOrOn(_PolyhedralBoundedSolidHalfEdge* aRef,
        _PolyhedralBoundedSolidHalfEdge* bRef,
        _PolyhedralBoundedSolidHalfEdge* pRef) const;
};

#endif

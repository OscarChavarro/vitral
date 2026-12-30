//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#ifndef ___POLYHEDRAL_BOUNDED_SOLID_SET_INTERSECTOR__
#define ___POLYHEDRAL_BOUNDED_SOLID_SET_INTERSECTOR__

#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/_PolyhedralBoundedSolidOperator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetOperatorVertexFace.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetOperatorVertexVertex.h"

class PolyhedralBoundedSolid;
class PolyhedralBoundedSolidFaceGeometry;
class _PolyhedralBoundedSolidEdge;
class _PolyhedralBoundedSolidFace;
class _PolyhedralBoundedSolidVertex;

/**
Big phase 0 of the set operations: finds the points where the boundaries of
the two solids touch and makes each one a vertex, so that only vertex/vertex
and vertex/face contacts are left ([MANT1988] Sec. 15.3, Program 15.2).

The book tests every edge with every face and finds the contacts with the
boundary of the face on the way. Inside the tolerance such tests can
disagree: a vertex can be on an edge, and next to it the edge of that vertex
can cross a face of that edge. Here the contacts are found from the smallest
element to the largest one, and what has a contact already is not tested
again: vertices with vertices, vertices with edges, edges with edges,
vertices with faces and edges with faces. Both solids are given the same
position at a contact.

C++ counterpart of Java's `_PolyhedralBoundedSolidSetIntersector`.
*/
class _PolyhedralBoundedSolidSetIntersector
    : public _PolyhedralBoundedSolidOperator {
public:
    typedef java::ArrayList<_PolyhedralBoundedSolidSetOperatorVertexVertex>
        VertexVertexList;
    typedef java::ArrayList<_PolyhedralBoundedSolidSetOperatorVertexFace>
        VertexFaceList;

    static const int A = 0;
    static const int B = 1;

    /** Lists of contacts, as in program [MANT1988].15.1. */
    class GenerationResult {
    private:
        VertexVertexList sonvvList;
        VertexFaceList sonvaList;
        VertexFaceList sonvbList;

    public:
        VertexVertexList& sonvv() { return sonvvList; }
        VertexFaceList& sonva() { return sonvaList; }
        VertexFaceList& sonvb() { return sonvbList; }
    };

    /**
    Distance under which two elements touch.
    @param factor part of the usual one
    */
    static double reach(double factor);

    /// BORROW: `inSolidARef`, `inSolidBRef`: operand solid of the caller, edited in place; never
    /// deleted here.
    static GenerationResult setOpGenerate(PolyhedralBoundedSolid* inSolidARef,
        PolyhedralBoundedSolid* inSolidBRef, double reachFactor);

private:
    /// BORROW: operand solid of the caller, edited in place; never deleted here.
    PolyhedralBoundedSolid* solidsRef[2];
    double reachDistance;
    GenerationResult result;

    /** Vertex or face of the other solid that each vertex touches. */
    /// ARENA: vertices of an operand solid; deleted with that solid.
    java::HashMap<_PolyhedralBoundedSolidVertex*,
        _PolyhedralBoundedSolidVertex*> vertexContacts;
    /// ARENA: faces of an operand solid; deleted with that solid.
    java::HashMap<_PolyhedralBoundedSolidVertex*,
        _PolyhedralBoundedSolidFace*> faceContacts;

    /** Elements of each solid that are in the box of the other one. */
    /// ARENA: vertices of an operand solid; deleted with that solid.
    java::ArrayList<_PolyhedralBoundedSolidVertex*> vertices[2];
    /// ARENA: edges of an operand solid; deleted with that solid.
    java::ArrayList<_PolyhedralBoundedSolidEdge*> edges[2];

    // C++ port note: Java's `get` of the maps above, null when missing
    /// ARENA: `vRef`: vertex of the solid's `verticesList`; deleted with the solid.
    /// ARENA (return): vertex of the solid's `verticesList`; deleted with the solid.
    _PolyhedralBoundedSolidVertex* vertexContactOf(
        _PolyhedralBoundedSolidVertex* vRef);
    /// ARENA: `vRef`: vertex of the solid's `verticesList`; deleted with the solid.
    /// ARENA (return): face of the solid's `polygonsList`; deleted with the solid.
    _PolyhedralBoundedSolidFace* faceContactOf(
        _PolyhedralBoundedSolidVertex* vRef);

    /// BORROW: `aRef`, `bRef`: operand solid of the caller, edited in place; never deleted here.
    _PolyhedralBoundedSolidSetIntersector(PolyhedralBoundedSolid* aRef,
        PolyhedralBoundedSolid* bRef, double reach);
    void selectElements();
    /// BORROW: `solidRef`, `cornersRef`: valid during the call; never deleted here.
    static void box(PolyhedralBoundedSolid* solidRef, Vector3Dd cornersRef[2]);
    /// BORROW: `eRef`: valid during the call; never deleted here.
    /// ARENA (return): vertex of the solid's `verticesList`; deleted with the solid.
    static _PolyhedralBoundedSolidVertex* start(
        _PolyhedralBoundedSolidEdge* eRef);
    /// BORROW: `eRef`: valid during the call; never deleted here.
    /// ARENA (return): vertex of the solid's `verticesList`; deleted with the solid.
    static _PolyhedralBoundedSolidVertex* end(_PolyhedralBoundedSolidEdge* eRef);
    bool boxesTouch(const Vector3Dd& a, const Vector3Dd& b, const Vector3Dd& c,
        const Vector3Dd& d);
    bool intervalsTouch(double a, double b, double c, double d);
    /// BORROW: `vRef`: valid during the call; never deleted here.
    bool isFree(_PolyhedralBoundedSolidVertex* vRef);
    /// ARENA: `vRef`: vertex of the solid's `verticesList`; deleted with the solid.
    /// BORROW: `faceRef`: valid during the call; never deleted here.
    bool touches(_PolyhedralBoundedSolidVertex* vRef,
        _PolyhedralBoundedSolidFace* faceRef);
    /// ARENA: `vRef`, `otherRef`: vertex of the solid's `verticesList`; deleted with the solid.
    void join(int solid, _PolyhedralBoundedSolidVertex* vRef,
        _PolyhedralBoundedSolidVertex* otherRef);
    /// ARENA: `vRef`: vertex of the solid's `verticesList`; deleted with the solid.
    /// ARENA: `faceRef`: face of the solid's `polygonsList`; deleted with the solid.
    void join(int solid, _PolyhedralBoundedSolidVertex* vRef,
        _PolyhedralBoundedSolidFace* faceRef);
    /// BORROW: `eRef`: valid during the call; never deleted here.
    /// ARENA (return): vertex of the solid's `verticesList`; deleted with the solid.
    _PolyhedralBoundedSolidVertex* divide(int solid,
        _PolyhedralBoundedSolidEdge* eRef, const Vector3Dd& position);
    void joinVerticesWithVertices();
    void joinVerticesWithEdges(int solid);
    void joinVerticesWithFaces(int solid);
    /// BORROW: `faceRef`, `geometryRef`: valid during the call; never deleted here.
    bool isInside(_PolyhedralBoundedSolidFace* faceRef,
        PolyhedralBoundedSolidFaceGeometry* geometryRef, const Vector3Dd& point);
    void joinEdgesWithEdges();
    /// BORROW: `aRef`, `bRef`: valid during the call; never deleted here.
    void joinEdges(_PolyhedralBoundedSolidEdge* aRef,
        _PolyhedralBoundedSolidEdge* bRef);
    /// BORROW: `aRef`, `bRef`: valid during the call; never deleted here.
    bool shareContact(_PolyhedralBoundedSolidEdge* aRef,
        _PolyhedralBoundedSolidEdge* bRef);
    void joinEdgesWithFaces(int solid);
    /// BORROW: `eRef`, `geometryRef`: valid during the call; never deleted here.
    /// ARENA: `faceRef`: face of the solid's `polygonsList`; deleted with the solid.
    void joinEdgeWithFace(int solid, _PolyhedralBoundedSolidEdge* eRef,
        _PolyhedralBoundedSolidFace* faceRef,
        PolyhedralBoundedSolidFaceGeometry* geometryRef);
};

#endif

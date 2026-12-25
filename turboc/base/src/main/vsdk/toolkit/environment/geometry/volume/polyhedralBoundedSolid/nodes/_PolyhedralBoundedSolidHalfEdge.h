#ifndef __PLYHDRL_BNDD_SLD_HLF_EDG__
#define __PLYHDRL_BNDD_SLD_HLF_EDG__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/common/dataStructures/ArrayLinkable.h"

#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
class _PolyhedralBoundedSolidLoop;
class _PolyhedralBoundedSolidEdge;
class _PolyhedralBoundedSolidVertex;

class _PolyhedralBoundedSolidHalfEdge : public ArrayLinkable {
private:
    _PolyhedralBoundedSolidLoop* parentLoop;
    _PolyhedralBoundedSolidEdge* parentEdge;
    _PolyhedralBoundedSolidVertex* startingVertex;
    int id;

public:
    _PolyhedralBoundedSolidHalfEdge(_PolyhedralBoundedSolidVertex* v, _PolyhedralBoundedSolidLoop* parentLoop);

    _PolyhedralBoundedSolidHalfEdge* previous();
    _PolyhedralBoundedSolidHalfEdge* next();
    _PolyhedralBoundedSolidHalfEdge* mirrorHalfEdge();
    BOOLEAN vertexPositionMatch(_PolyhedralBoundedSolidHalfEdge* other, double tolerance);

    /**
    @return a description of the node, as Java `toString`
    */
    String toString();

    _PolyhedralBoundedSolidLoop *getParentLoop() const { return parentLoop; }
    void setParentLoop(_PolyhedralBoundedSolidLoop *value) { parentLoop = value; }
    _PolyhedralBoundedSolidEdge *getParentEdge() const { return parentEdge; }
    void setParentEdge(_PolyhedralBoundedSolidEdge *value) { parentEdge = value; }
    _PolyhedralBoundedSolidVertex *getStartingVertex() const { return startingVertex; }
    void setStartingVertex(_PolyhedralBoundedSolidVertex *value) { startingVertex = value; }
    int getId() const { return id; }
    void setId(int value) { id = value; }
};

#endif

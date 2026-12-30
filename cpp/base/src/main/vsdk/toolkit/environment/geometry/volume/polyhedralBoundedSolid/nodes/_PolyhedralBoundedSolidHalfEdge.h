#ifndef __POLYHEDRAL_BOUNDED_SOLID_HALF_EDGE__
#define __POLYHEDRAL_BOUNDED_SOLID_HALF_EDGE__

#include "java/lang/String.h"

#include "vsdk/toolkit/common/dataStructures/ArrayLinkable.h"

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
class _PolyhedralBoundedSolidLoop;
class _PolyhedralBoundedSolidEdge;
class _PolyhedralBoundedSolidVertex;

class _PolyhedralBoundedSolidHalfEdge : public ArrayLinkable {
private:
    /// Place of this half-edge in `parentLoopRef->halfEdgesList`. It plays the
    /// role of the intrusive `nxt`/`prv` links of [MANT1988] Program 10.1:
    /// `next()` and `previous()` are O(1) through it. The list keeps it up
    /// to date (see `ArrayLinkable`).
    /// BORROW: address of the list that holds this node; only compared, never read or deleted.
    const void* listOwnerRef;
    int listIndex;

public:
    /// BORROW (return): list that last recorded this element, or null; only to compare it; never
    /// deleted by the caller.
    virtual const void* getListOwner() const override { return listOwnerRef; }
    virtual int getListIndex() const override { return listIndex; }
    /// BORROW: `ownerRef`: list that holds this element, or null; only compared, never deleted
    /// here.
    virtual void setListSlot(const void* ownerRef, int index) override
    {
        listOwnerRef = ownerRef;
        listIndex = index;
    }

private:
    /// ARENA: loop of the `boundariesList` of its face; deleted with the solid.
    _PolyhedralBoundedSolidLoop* parentLoopRef;
    /// ARENA: edge of the solid's `edgesList`; deleted with the solid.
    _PolyhedralBoundedSolidEdge* parentEdgeRef;
    /// ARENA: vertex of the solid's `verticesList`; deleted with the solid.
    _PolyhedralBoundedSolidVertex* startingVertexRef;
    int id;

public:

    /// ARENA: `vRef`: vertex of the solid's `verticesList`; deleted with the solid.
    /// ARENA: `parentLoopRef`: loop of the `boundariesList` of its face; deleted with the solid.
    _PolyhedralBoundedSolidHalfEdge(_PolyhedralBoundedSolidVertex* vRef, _PolyhedralBoundedSolidLoop* parentLoopRef);

    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    _PolyhedralBoundedSolidHalfEdge* previous();
    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    _PolyhedralBoundedSolidHalfEdge* next();
    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    _PolyhedralBoundedSolidHalfEdge* mirrorHalfEdge();
    /// BORROW: `otherRef`: valid during the call; never deleted here.
    bool vertexPositionMatch(_PolyhedralBoundedSolidHalfEdge* otherRef, double tolerance);

    /**
    @return a description of the node, as Java `toString`
    */
    java::String toString();

    /// ARENA (return): loop of the `boundariesList` of its face; deleted with the solid.
    _PolyhedralBoundedSolidLoop *getParentLoop() const { return parentLoopRef; }
    /// ARENA: `valueRef`: loop of the `boundariesList` of its face; deleted with the solid.
    void setParentLoop(_PolyhedralBoundedSolidLoop *valueRef) { parentLoopRef = valueRef; }
    /// ARENA (return): edge of the solid's `edgesList`; deleted with the solid.
    _PolyhedralBoundedSolidEdge *getParentEdge() const { return parentEdgeRef; }
    /// ARENA: `valueRef`: edge of the solid's `edgesList`; deleted with the solid.
    void setParentEdge(_PolyhedralBoundedSolidEdge *valueRef) { parentEdgeRef = valueRef; }
    /// ARENA (return): vertex of the solid's `verticesList`; deleted with the solid.
    _PolyhedralBoundedSolidVertex *getStartingVertex() const { return startingVertexRef; }
    /// ARENA: `valueRef`: vertex of the solid's `verticesList`; deleted with the solid.
    void setStartingVertex(_PolyhedralBoundedSolidVertex *valueRef) { startingVertexRef = valueRef; }
    int getId() const { return id; }
    void setId(int value) { id = value; }
};

#endif

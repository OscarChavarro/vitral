#ifndef __POLYHEDRAL_BOUNDED_SOLID_LOOP__
#define __POLYHEDRAL_BOUNDED_SOLID_LOOP__

#include "java/lang/String.h"

#include "vsdk/toolkit/common/dataStructures/ArrayLinkable.h"
#include "vsdk/toolkit/common/dataStructures/CircularArrayList.h"

class _PolyhedralBoundedSolidFace;
class _PolyhedralBoundedSolidHalfEdge;

class _PolyhedralBoundedSolidLoop : public ArrayLinkable {
private:
    /// Place of this element in the list that holds it, kept up to date by
    /// the list (see `ArrayLinkable`).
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
    /// ARENA: face of the solid's `polygonsList`; deleted with the solid.
    _PolyhedralBoundedSolidFace* parentFaceRef;
    /// ARENA: half-edge of `halfEdgesList`; deleted with this loop.
    _PolyhedralBoundedSolidHalfEdge* boundaryStartHalfEdgeRef;
    /// OWN: elements deleted in the destructor of the loop.
    CircularArrayList<_PolyhedralBoundedSolidHalfEdge*> halfEdgesList;

public:

    /// ARENA: `parentRef`: face of the solid's `polygonsList`; deleted with the solid.
    explicit _PolyhedralBoundedSolidLoop(_PolyhedralBoundedSolidFace* parentRef);
    _PolyhedralBoundedSolidLoop(const _PolyhedralBoundedSolidLoop &) = delete;
    _PolyhedralBoundedSolidLoop &operator=(const _PolyhedralBoundedSolidLoop &) = delete;
    ~_PolyhedralBoundedSolidLoop();

    /// ARENA: `heRef`: half-edge of `halfEdgesList`; only taken out: the caller retires it in the
    /// solid or puts it in a loop.
    void unlistHalfEdge(_PolyhedralBoundedSolidHalfEdge* heRef);
    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    _PolyhedralBoundedSolidHalfEdge* halfEdgeVertices(int a, int b);
    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    _PolyhedralBoundedSolidHalfEdge* firstHalfEdgeAtVertex(int a);
    void revert();

    /**
    @return a description of the node, as Java `toString`
    */
    java::String toString() const;

    /// ARENA (return): face of the solid's `polygonsList`; deleted with the solid.
    _PolyhedralBoundedSolidFace *getParentFace() const { return parentFaceRef; }
    /// ARENA: `valueRef`: face of the solid's `polygonsList`; deleted with the solid.
    void setParentFace(_PolyhedralBoundedSolidFace *valueRef) { parentFaceRef = valueRef; }
    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    _PolyhedralBoundedSolidHalfEdge *getBoundaryStartHalfEdge() const { return boundaryStartHalfEdgeRef; }
    /// ARENA: `valueRef`: half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    void setBoundaryStartHalfEdge(_PolyhedralBoundedSolidHalfEdge *valueRef) { boundaryStartHalfEdgeRef = valueRef; }
    const CircularArrayList<_PolyhedralBoundedSolidHalfEdge *> &getHalfEdgesList() const { return halfEdgesList; }
    CircularArrayList<_PolyhedralBoundedSolidHalfEdge *> &getHalfEdgesList() { return halfEdgesList; }
};

#endif

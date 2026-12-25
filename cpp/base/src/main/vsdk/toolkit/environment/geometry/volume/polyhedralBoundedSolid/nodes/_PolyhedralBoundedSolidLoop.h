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
    const void* listOwner;
    int listIndex;

public:
    virtual const void* getListOwner() const override { return listOwner; }
    virtual int getListIndex() const override { return listIndex; }
    virtual void setListSlot(const void* owner, int index) override
    {
        listOwner = owner;
        listIndex = index;
    }

private:
    _PolyhedralBoundedSolidFace* parentFace;
    _PolyhedralBoundedSolidHalfEdge* boundaryStartHalfEdge;
    CircularArrayList<_PolyhedralBoundedSolidHalfEdge*> halfEdgesList;

public:

    explicit _PolyhedralBoundedSolidLoop(_PolyhedralBoundedSolidFace* parent);
    ~_PolyhedralBoundedSolidLoop();

    void unlistHalfEdge(_PolyhedralBoundedSolidHalfEdge* he);
    _PolyhedralBoundedSolidHalfEdge* halfEdgeVertices(int a, int b);
    _PolyhedralBoundedSolidHalfEdge* firstHalfEdgeAtVertex(int a);
    void revert();

    /**
    @return a description of the node, as Java `toString`
    */
    java::String toString() const;

    _PolyhedralBoundedSolidFace *getParentFace() const { return parentFace; }
    void setParentFace(_PolyhedralBoundedSolidFace *value) { parentFace = value; }
    _PolyhedralBoundedSolidHalfEdge *getBoundaryStartHalfEdge() const { return boundaryStartHalfEdge; }
    void setBoundaryStartHalfEdge(_PolyhedralBoundedSolidHalfEdge *value) { boundaryStartHalfEdge = value; }
    const CircularArrayList<_PolyhedralBoundedSolidHalfEdge *> &getHalfEdgesList() const { return halfEdgesList; }
    CircularArrayList<_PolyhedralBoundedSolidHalfEdge *> &getHalfEdgesList() { return halfEdgesList; }
};

#endif

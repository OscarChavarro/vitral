#ifndef __POLYHEDRAL_BOUNDED_SOLID_EDGE__
#define __POLYHEDRAL_BOUNDED_SOLID_EDGE__

#include "java/lang/String.h"

#include "vsdk/toolkit/common/dataStructures/ArrayLinkable.h"

#include "vsdk/toolkit/common/color/ColorRgb.h"
class _PolyhedralBoundedSolidHalfEdge;

class _PolyhedralBoundedSolidEdge : public ArrayLinkable {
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
    /// ARENA: half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    _PolyhedralBoundedSolidHalfEdge* rightHalfRef;
    /// ARENA: half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    _PolyhedralBoundedSolidHalfEdge* leftHalfRef;
    int id;
    ColorRgb debugColor;

public:

    _PolyhedralBoundedSolidEdge();
    int getEndingVertexId() const;
    int getStartingVertexId() const;

    /**
    @return a description of the node, as Java `toString`
    */
    java::String toString() const;

    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    _PolyhedralBoundedSolidHalfEdge *getRightHalf() const { return rightHalfRef; }
    /// ARENA: `valueRef`: half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    void setRightHalf(_PolyhedralBoundedSolidHalfEdge *valueRef) { rightHalfRef = valueRef; }
    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    _PolyhedralBoundedSolidHalfEdge *getLeftHalf() const { return leftHalfRef; }
    /// ARENA: `valueRef`: half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    void setLeftHalf(_PolyhedralBoundedSolidHalfEdge *valueRef) { leftHalfRef = valueRef; }
    int getId() const { return id; }
    void setId(int value) { id = value; }
    const ColorRgb &getDebugColor() const { return debugColor; }
    void setDebugColor(const ColorRgb &value) { debugColor = value; }
};

#endif

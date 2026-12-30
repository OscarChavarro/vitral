#ifndef __POLYHEDRAL_BOUNDED_SOLID_VERTEX__
#define __POLYHEDRAL_BOUNDED_SOLID_VERTEX__

#include "java/lang/String.h"

#include "vsdk/toolkit/common/dataStructures/ArrayLinkable.h"

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
class _PolyhedralBoundedSolidHalfEdge;

class _PolyhedralBoundedSolidVertex : public ArrayLinkable {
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
    int id;
    Vector3Dd position;
    /// ARENA: half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    _PolyhedralBoundedSolidHalfEdge* emanatingHalfEdgeRef;
    ColorRgb debugColor;

public:

    _PolyhedralBoundedSolidVertex(const Vector3Dd& position, int id)
        : listOwnerRef(nullptr), listIndex(-1), id(id), position(position), emanatingHalfEdgeRef(0), debugColor(1, 0, 0) {}

    /**
    @return a description of the node, as Java `toString`
    */
    java::String toString() const;

    int getId() const { return id; }
    void setId(int value) { id = value; }
    const Vector3Dd &getPosition() const { return position; }
    void setPosition(const Vector3Dd &value) { position = value; }
    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    _PolyhedralBoundedSolidHalfEdge *getEmanatingHalfEdge() const { return emanatingHalfEdgeRef; }
    /// ARENA: `valueRef`: half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    void setEmanatingHalfEdge(_PolyhedralBoundedSolidHalfEdge *valueRef) { emanatingHalfEdgeRef = valueRef; }
    const ColorRgb &getDebugColor() const { return debugColor; }
    void setDebugColor(const ColorRgb &value) { debugColor = value; }
};

#endif

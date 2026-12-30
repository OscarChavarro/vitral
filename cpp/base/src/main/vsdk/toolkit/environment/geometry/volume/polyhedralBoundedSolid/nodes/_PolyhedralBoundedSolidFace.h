#ifndef __POLYHEDRAL_BOUNDED_SOLID_FACE__
#define __POLYHEDRAL_BOUNDED_SOLID_FACE__

#include "java/lang/String.h"

#include "vsdk/toolkit/common/dataStructures/ArrayLinkable.h"
#include "vsdk/toolkit/common/dataStructures/CircularArrayList.h"

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
class PolyhedralBoundedSolid;
class InfinitePlane;
class _PolyhedralBoundedSolidLoop;
class _PolyhedralBoundedSolidHalfEdge;
class _PolyhedralBoundedSolidVertex;

class _PolyhedralBoundedSolidFace : public ArrayLinkable {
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

public:
    class PointInsideResult {
    private:
        int status_;

    public:
        explicit PointInsideResult(int status)
            : status_(status)
        {
        }

        int status() const { return status_; }
    };

private:
    int id;
    /// BORROW: solid that owns this face; updated when the face moves to another solid; never
    /// deleted here.
    PolyhedralBoundedSolid* parentSolidRef;
    /// OWN: elements deleted in the destructor of the face.
    CircularArrayList<_PolyhedralBoundedSolidLoop*> boundariesList;

public:

    /// BORROW: `parentRef`: solid that owns this face; updated when the face moves to another
    /// solid; never deleted here.
    _PolyhedralBoundedSolidFace(PolyhedralBoundedSolid* parentRef, int id);
    _PolyhedralBoundedSolidFace(const _PolyhedralBoundedSolidFace&) = delete;
    _PolyhedralBoundedSolidFace& operator=(const _PolyhedralBoundedSolidFace&) = delete;
    ~_PolyhedralBoundedSolidFace();

    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    _PolyhedralBoundedSolidHalfEdge* findHalfEdge(int vn1, int vn2);
    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    _PolyhedralBoundedSolidHalfEdge* findHalfEdge(int vn1);
    /// OWN (return): new object; the caller deletes it.
    InfinitePlane* getContainingPlane();
    // C++ port: Java's getContainingPlane().getNormal() and
    // getContainingPlane() == null, without leaking the plane the call returns
    Vector3Dd containingPlaneNormal();
    bool hasContainingPlane();
    int testPointInside(const Vector3Dd& point, double tolerance);
    /// BORROW: `planeRef`: valid during the call; never deleted here.
    int testPointInside(
        const Vector3Dd& point,
        double tolerance,
        InfinitePlane* planeRef);
    PointInsideResult testPointInsideDetailed(
        const Vector3Dd& point,
        double tolerance);
    /// BORROW: `planeRef`: valid during the call; never deleted here.
    PointInsideResult testPointInsideDetailed(
        const Vector3Dd& point,
        double tolerance,
        InfinitePlane* planeRef);
    void revert();

    /**
    @return a description of the node, as Java `toString`
    */
    java::String toString() const;

private:
    /// BORROW: `loopRef`: valid during the call; never deleted here.
    static double boundaryLoopAreaMagnitude(_PolyhedralBoundedSolidLoop* loopRef);
    /// ARENA (return): loop of the `boundariesList` of its face; deleted with the solid.
    static _PolyhedralBoundedSolidLoop* selectLoopForPlaneCalculation(
        CircularArrayList<_PolyhedralBoundedSolidLoop*>& boundariesList);
    /// OWN (return): new object; the caller deletes it.
    static InfinitePlane* calculatePlaneByNewell(
        CircularArrayList<_PolyhedralBoundedSolidLoop*>& boundariesList,
        double tolerance);
    /// OWN (return): new object; the caller deletes it.
    InfinitePlane* calculatePlaneByCorner(double tolerance);
    Vector3Dd dropCoordinate(const Vector3Dd& in, int coord) const;

public:
    int getId() const { return id; }
    void setId(int value) { id = value; }
    /// BORROW (return): solid that owns this face; updated when the face moves to another solid;
    /// never deleted here.
    PolyhedralBoundedSolid *getParentSolid() const { return parentSolidRef; }
    /// BORROW: `valueRef`: solid that owns this face; updated when the face moves to another solid;
    /// never deleted here.
    void setParentSolid(PolyhedralBoundedSolid *valueRef) { parentSolidRef = valueRef; }
    const CircularArrayList<_PolyhedralBoundedSolidLoop *> &getBoundariesList() const { return boundariesList; }
    CircularArrayList<_PolyhedralBoundedSolidLoop *> &getBoundariesList() { return boundariesList; }
};

#endif

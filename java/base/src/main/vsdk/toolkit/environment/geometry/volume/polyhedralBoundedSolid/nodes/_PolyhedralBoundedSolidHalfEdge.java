//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

package vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes;
import java.io.Serial;

import vsdk.toolkit.common.FundamentalEntity;
import vsdk.toolkit.common.dataStructures.ArrayLinkable;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;

/**
As noted in [MANT1988].10.2.1, a `_PolyhedralBoundedSolidHalfEdge` describes
one line segment inside a `_PolyhedralBoundedSolidLoop`. It has only a
reference to a vertex in a `PolyhedralBoundedSolid`.

Note that in the sake of simplify and eficiency current programming 
implementation this class exhibit public access attributes. It is important
to note that those attributes will only be accessed directly from related 
classes in the same package
(vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes) and
from methods in the `PolyhedralBoundedSolid` class, and that they should
not be used from outer classes.
*/
public class _PolyhedralBoundedSolidHalfEdge extends FundamentalEntity
    implements ArrayLinkable {
    @Serial private static final long serialVersionUID = 20061118L;

    /// Defined as presented in [MANT1988].10.2.1
    /// ARENA: loop of the `boundariesList` of its face; released with the solid.
    private _PolyhedralBoundedSolidLoop parentLoopRef;

    /// Defined as presented in [MANT1988].10.2.2. Note that as commented in
    /// [MANT1988].10.2.2, this reference can be `null` in the special case
    /// of empty loops.
    /// ARENA: edge of the solid's `edgesList`; released with the solid.
    private _PolyhedralBoundedSolidEdge parentEdgeRef;

    /// Defined as presented in [MANT1988].10.2.1
    /// ARENA: vertex of the solid's `verticesList`; released with the solid.
    private _PolyhedralBoundedSolidVertex startingVertexRef;

    //
    private int id;
    private static int currentId = 1;

    /// Place of this half-edge in `parentLoopRef.halfEdgesList`. It plays the
    /// role of the intrusive `nxt`/`prv` links of [MANT1988] Program 10.1:
    /// `next()` and `previous()` are O(1) through it. The list keeps it up
    /// to date (see `ArrayLinkable`).
    /// BORROW: list that holds this node; only compared, never read.
    private Object listOwnerRef;
    private int listIndex = -1;

    /// BORROW (return): list that last recorded this element, or null; only to compare it.
    @Override
    public Object getListOwner()
    {
        return listOwnerRef;
    }

    @Override
    public int getListIndex()
    {
        return listIndex;
    }

    /// BORROW: `ownerRef`: list that holds this element, or null; only compared.
    @Override
    public void setListSlot(Object ownerRef, int index)
    {
        listOwnerRef = ownerRef;
        listIndex = index;
    }

    //=================================================================
    /// ARENA: `vRef`: vertex of the solid's `verticesList`; released with the solid.
    /// ARENA: `parentLoopRef`: loop of the `boundariesList` of its face; released with the solid.
    /// BORROW: `parentSolidRef`: valid during the call.
    public _PolyhedralBoundedSolidHalfEdge(_PolyhedralBoundedSolidVertex vRef,
        _PolyhedralBoundedSolidLoop parentLoopRef,
        PolyhedralBoundedSolid parentSolidRef)
    {
        startingVertexRef = vRef;
        this.parentLoopRef = parentLoopRef;
        parentEdgeRef = null;

        id = currentId;
        currentId++;
    }

    /**
    Locates the previous half edge in current list
    @return requested half edge
    */
    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; released with the solid.
    public _PolyhedralBoundedSolidHalfEdge previous()
    {
        return parentLoopRef.getHalfEdgesList().previousOf(this);
    }

    /**
    Locates the next half edge in current list
    @return requested halfedge
    */
    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; released with the solid.
    public _PolyhedralBoundedSolidHalfEdge next()
    {
        return parentLoopRef.getHalfEdgesList().nextOf(this);
    }

    /**
    Given current half edge, this method returns complementary half edge
    with respect to parent edge. Note that this code corresponds to macro
    `mate(he)`, defined in program [MANT1988] 10.2, and annotated in
    sections [MANT1988].10.3. and [MANT1988].10.4.2.
    @return complementary halfedge
    */
    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; released with the solid.
    public _PolyhedralBoundedSolidHalfEdge
    mirrorHalfEdge()
    {
        if ( parentEdgeRef == null ) return null;

        if ( this == parentEdgeRef.getRightHalf() ) {
            return parentEdgeRef.getLeftHalf();
        }
        return parentEdgeRef.getRightHalf();
    }

    /**
    Given `this` and `otherRef` halfedges, returns true if their starting vertexes
    position are nearly equal (with respect to a the given `tolerance`).
    This method follows the suggested funcionality of procedure "match" from
    program [MANT1988].12.9. and presented in section [MANT1988].12.4.2.
    @param otherRef
    @param tolerance
    @return true if given halfedges are very close (under tolerance), false
    if they are far away
    */
    /// BORROW: `otherRef`: valid during the call.
    public boolean
    vertexPositionMatch(_PolyhedralBoundedSolidHalfEdge otherRef, double tolerance)
    {
        return Vector3Dd.distance(
            this.startingVertexRef.getPosition(),
            otherRef.startingVertexRef.getPosition()
        ) <= tolerance;
    }

    @Override
    public String toString()
    {
        String msg;
        msg = "HalfEdge id " + id + ". ";

        msg = msg + "From vertex [" + startingVertexRef.getId() + "] ";
        msg = msg + "to vertex [" + next().startingVertexRef.getId() + "]. ";

        msg += "Parent face [" + parentLoopRef.getParentFace().getId() + "]. ";
        if ( parentEdgeRef == null ) {
            msg = msg + "<without parent edge>. ";
          }
          else {
            msg = msg + "Parent edge " + parentEdgeRef.getId() + " ";
            if ( this == parentEdgeRef.getLeftHalf() ) {
                msg = msg + "(left)";
              }
              else if ( this == parentEdgeRef.getRightHalf() ) {
                msg = msg + "(right)";
              }
              else {
                msg = msg + "(INCONSISTENT!)";
            }
            msg = msg + ". ";
        }
        msg = msg + "Next halfedge: " + next().id + ".";
        return msg;
    }

    /// ARENA (return): loop of the `boundariesList` of its face; released with the solid.
    public _PolyhedralBoundedSolidLoop getParentLoop()
    {
        return parentLoopRef;
    }

    /// ARENA: `valueRef`: loop of the `boundariesList` of its face; released with the solid.
    public void setParentLoop(_PolyhedralBoundedSolidLoop valueRef)
    {
        parentLoopRef = valueRef;
    }

    /// ARENA (return): edge of the solid's `edgesList`; released with the solid.
    public _PolyhedralBoundedSolidEdge getParentEdge()
    {
        return parentEdgeRef;
    }

    /// ARENA: `valueRef`: edge of the solid's `edgesList`; released with the solid.
    public void setParentEdge(_PolyhedralBoundedSolidEdge valueRef)
    {
        parentEdgeRef = valueRef;
    }

    /// ARENA (return): vertex of the solid's `verticesList`; released with the solid.
    public _PolyhedralBoundedSolidVertex getStartingVertex()
    {
        return startingVertexRef;
    }

    /// ARENA: `valueRef`: vertex of the solid's `verticesList`; released with the solid.
    public void setStartingVertex(_PolyhedralBoundedSolidVertex valueRef)
    {
        startingVertexRef = valueRef;
    }

    public int getId()
    {
        return id;
    }

    public void setId(int value)
    {
        id = value;
    }
}

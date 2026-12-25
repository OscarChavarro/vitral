//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

package vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes;
import java.io.Serial;

import vsdk.toolkit.common.FundamentalEntity;
import vsdk.toolkit.common.dataStructures.ArrayLinkable;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;

/**
As noted in [MANT1988].10.2.2, a `_PolyhedralBoundedSolidEdge` makes a
face-to-face relationship representing the identification of the line
segments between faces.

Note that in the sake of simplify and efficiency current programming 
implementation this class exhibit public access attributes. It is important
to note that those attributes will only be accessed directly from related 
classes in the same package
(vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes) and
from methods in the `PolyhedralBoundedSolid` class, and that they should
not be used from outer classes.
*/
public class _PolyhedralBoundedSolidEdge extends FundamentalEntity
    implements ArrayLinkable {
    @Serial private static final long serialVersionUID = 20061118L;

    /// Place of this element in the list that holds it, kept up to date by
    /// the list (see `ArrayLinkable`).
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

    /// Reference to `right` half edge, as defined in [MANT1988].10.2.2.
    /// Note that half edge in this side is considered positively oriented.
    /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
    private _PolyhedralBoundedSolidHalfEdge rightHalfRef;

    /// Reference to `right` half edge, as defined in [MANT1988].10.2.2.
    /// Note that half edge in this side is considered negatively oriented.
    /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
    private _PolyhedralBoundedSolidHalfEdge leftHalfRef;

    //
    private int id;
    private ColorRgb debugColor;
    private static int currentId = 1;

    //=================================================================
    /// BORROW: `parentSolidRef`: valid during the call.
    public _PolyhedralBoundedSolidEdge(PolyhedralBoundedSolid parentSolidRef)
    {
        init(parentSolidRef);
    }

    /// BORROW: `parentSolidRef`: valid during the call.
    private void init(PolyhedralBoundedSolid parentSolidRef)
    {
        parentSolidRef.getEdgesList().add(this);
        rightHalfRef = null;
        leftHalfRef = null;

        id = currentId;
        currentId++;

        debugColor = new ColorRgb(1, 1, 1);
    }

    public int getEndingVertexId()
    {
        if ( leftHalfRef == null ) {
            return -1;
        }
        return leftHalfRef.getStartingVertex().getId();
    }

    public int getStartingVertexId()
    {
        if ( rightHalfRef == null ) {
            return -1;
        }
        return rightHalfRef.getStartingVertex().getId();
    }

    @Override
    public String toString()
    {
        String msg;
        msg = "Edge id " + id + ". Half1: ";
        if ( leftHalfRef == null ) {
            msg = msg + "null. ";
        }
        else {
            msg = msg + "vertex " + leftHalfRef.getStartingVertex().getId();
        }

        msg = msg + " / Half2: ";

        if ( rightHalfRef == null ) {
            msg = msg + "null. ";
        }
        else {
            msg = msg + "vertex " + rightHalfRef.getStartingVertex().getId();
        }

        return msg;
    }

    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; released with the solid.
    public _PolyhedralBoundedSolidHalfEdge getRightHalf()
    {
        return rightHalfRef;
    }

    /// ARENA: `valueRef`: half-edge of the `halfEdgesList` of its loop; released with the solid.
    public void setRightHalf(_PolyhedralBoundedSolidHalfEdge valueRef)
    {
        rightHalfRef = valueRef;
    }

    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; released with the solid.
    public _PolyhedralBoundedSolidHalfEdge getLeftHalf()
    {
        return leftHalfRef;
    }

    /// ARENA: `valueRef`: half-edge of the `halfEdgesList` of its loop; released with the solid.
    public void setLeftHalf(_PolyhedralBoundedSolidHalfEdge valueRef)
    {
        leftHalfRef = valueRef;
    }

    public int getId()
    {
        return id;
    }

    public void setId(int value)
    {
        id = value;
    }

    public ColorRgb getDebugColor()
    {
        return debugColor;
    }

    public void setDebugColor(ColorRgb value)
    {
        debugColor = value;
    }
}

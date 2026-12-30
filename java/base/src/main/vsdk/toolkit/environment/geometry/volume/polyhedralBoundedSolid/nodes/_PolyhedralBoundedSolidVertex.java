//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

package vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes;

import java.io.Serial;

import vsdk.toolkit.common.FundamentalEntity;
import vsdk.toolkit.common.dataStructures.ArrayLinkable;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;

/**
As noted in [MANT1988].10.2.2, a `_PolyhedralBoundedSolidVertex` contains
a vertex position for the geometric information of the boundary model,
and a reference to one of the half-edges emanating from it.
*/
public class _PolyhedralBoundedSolidVertex extends FundamentalEntity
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

    /// Defined as presented in [MANT1988].10.2.1
    private int id;

    /// Defined as presented in [MANT1988].10.2.1
    private Vector3Dd position;

    /// Defined as presented in [MANT1988].10.2.2
    /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
    private _PolyhedralBoundedSolidHalfEdge emanatingHalfEdgeRef;

    private ColorRgb debugColor;

    //=================================================================
    /// BORROW: `parentSolidRef`: valid during the call.
    public _PolyhedralBoundedSolidVertex(PolyhedralBoundedSolid parentSolidRef,
                                         Vector3Dd position, int id)
    {
        init(parentSolidRef, position, id);
    }

    /// BORROW: `parentSolidRef`: valid during the call.
    private void
    init(PolyhedralBoundedSolid parentSolidRef, Vector3Dd position, int id)
    {
        this.id = id;
        emanatingHalfEdgeRef = null;
        this.position = new Vector3Dd(position);
        parentSolidRef.getVerticesList().add(this);
        debugColor = new ColorRgb(1, 0, 0);
    }

    @Override
    public String toString()
    {
        String msg;
        msg = "vertex id " + id + ". Position " + position + ". ";
        if ( emanatingHalfEdgeRef == null ) {
            msg = msg + "No associated half-edge.";
        }
        else {
            msg = msg + "H.E. " + emanatingHalfEdgeRef.getId();
        }
        return msg;
    }

    public int getId()
    {
        return id;
    }

    public void setId(int value)
    {
        id = value;
    }

    public Vector3Dd getPosition()
    {
        return position;
    }

    public void setPosition(Vector3Dd value)
    {
        position = value;
    }

    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; released with the solid.
    public _PolyhedralBoundedSolidHalfEdge getEmanatingHalfEdge()
    {
        return emanatingHalfEdgeRef;
    }

    /// ARENA: `valueRef`: half-edge of the `halfEdgesList` of its loop; released with the solid.
    public void setEmanatingHalfEdge(_PolyhedralBoundedSolidHalfEdge valueRef)
    {
        emanatingHalfEdgeRef = valueRef;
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

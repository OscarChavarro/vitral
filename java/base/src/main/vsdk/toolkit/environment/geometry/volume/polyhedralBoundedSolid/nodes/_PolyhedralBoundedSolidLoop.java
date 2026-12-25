//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

package vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes;
import java.io.Serial;

import vsdk.toolkit.common.dataStructures.CircularArrayList;
import vsdk.toolkit.common.FundamentalEntity;
import vsdk.toolkit.common.dataStructures.ArrayLinkable;

/**
As noted in [MANT1988].10.2.1, a `_PolyhedralBoundedSolidLoop` describes
one connected boundary inside a `_PolyhedralBoundedSolidFace`.

Note that in the sake of simplify and eficiency current programming 
implementation of this class exhibit public access attributes. It is important
to note that those attributes will only be accessed directly from related 
classes in the same package
(vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes) and
from methods in the `PolyhedralBoundedSolid` class, and that they should
not be used from outer classes.
*/
public class _PolyhedralBoundedSolidLoop extends FundamentalEntity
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
    /// ARENA: face of the solid's `polygonsList`; released with the solid.
    private _PolyhedralBoundedSolidFace parentFaceRef;

    /// As noted in [MANT1988].10.2.3, consider that there is a special
    /// case for empty loops. Note that this case doesn't affect this
    /// reference.
    /// ARENA: half-edge of `halfEdgesList`; released with this loop.
    private _PolyhedralBoundedSolidHalfEdge boundaryStartHalfEdgeRef;

    /// OWN: the elements belong to this object; released with it of the loop.
    private CircularArrayList<_PolyhedralBoundedSolidHalfEdge> halfEdgesList;

    //=================================================================
    /// ARENA: `parentRef`: face of the solid's `polygonsList`; released with the solid.
    public _PolyhedralBoundedSolidLoop(_PolyhedralBoundedSolidFace parentRef)
    {
        init(parentRef);
    }

    /// ARENA: `parentRef`: face of the solid's `polygonsList`; released with the solid.
    private void init(_PolyhedralBoundedSolidFace parentRef)
    {
        parentFaceRef = parentRef;
        parentFaceRef.getBoundariesList().add(this);
        halfEdgesList =
            new CircularArrayList<_PolyhedralBoundedSolidHalfEdge>();
    }

    /// ARENA: `heRef`: half-edge of `halfEdgesList`; only taken out: the caller retires it in the
    /// solid or puts it in a loop.
    public void unlistHalfEdge(_PolyhedralBoundedSolidHalfEdge heRef)
    {
        if ( halfEdgesList.locateWindowAtElem(heRef) ) {
            halfEdgesList.removeElemAtWindow();
        }
        if ( halfEdgesList.size() > 0  ) {
            boundaryStartHalfEdgeRef = halfEdgesList.get(0);
        }
        else {
            boundaryStartHalfEdgeRef = null;
        }
    }

    /** 
    Locates a half edge that goes from vertex with id `a` to vertex with
    id `b`.  Returns null if no such half edge exists in this loop.
    @param a
    @param b
    @return requested halfedge
    */
    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; released with the solid.
    public _PolyhedralBoundedSolidHalfEdge halfEdgeVertices(int a, int b)
    {
        /// BORROW: `boundaryStartHalfEdgeRef`, result of `_PolyhedralBoundedSolidHalfEdge.next`;
        /// valid in this method.
        _PolyhedralBoundedSolidHalfEdge heRef;
        /// BORROW: `heRef`; valid in this method.
        _PolyhedralBoundedSolidHalfEdge oldheRef;
        heRef = boundaryStartHalfEdgeRef;
        do {
            oldheRef = heRef;
            heRef = heRef.next();
            if ( heRef == null ) {
                // Loop is not closed!
                break;
            }

            if ( oldheRef.getStartingVertex().getId() == a && heRef.getStartingVertex().getId() == b) {
                return oldheRef;
            }

        } while( heRef != boundaryStartHalfEdgeRef );
        return null;
    }

    /** Locates a half edge that goes from vertex with id `a` to vertex with
    id `b`.  Returns null if no such half edge exists in this loop. */
    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; released with the solid.
    public _PolyhedralBoundedSolidHalfEdge firstHalfEdgeAtVertex(int a)
    {
        /// BORROW: `boundaryStartHalfEdgeRef`, result of `_PolyhedralBoundedSolidHalfEdge.next`;
        /// valid in this method.
        _PolyhedralBoundedSolidHalfEdge heRef;
        /// BORROW: `heRef`; valid in this method.
        _PolyhedralBoundedSolidHalfEdge oldheRef;
        heRef = boundaryStartHalfEdgeRef;
        do {
            oldheRef = heRef;
            heRef = heRef.next();
            if ( heRef == null ) {
                // Loop is not closed!
                break;
            }

            if ( oldheRef.getStartingVertex().getId() == a ) {
                return oldheRef;
            }

        } while( heRef != boundaryStartHalfEdgeRef );
        return null;
    }

    public void revert()
    {
        if ( halfEdgesList.size() <= 0 ) {
            return;
        }

        //-----------------------------------------------------------------
        /// BORROW: result of `CircularArrayList.get`; valid in this method.
        _PolyhedralBoundedSolidHalfEdge heRef;
        _PolyhedralBoundedSolidEdge edges[];
        /// ARENA: edge of the solid's `edgesList`; released with the solid.
        _PolyhedralBoundedSolidEdge elastRef;
        boolean sides[];
        boolean slast;
        int i;

        edges = new _PolyhedralBoundedSolidEdge[halfEdgesList.size()];
        sides = new boolean[halfEdgesList.size()];

        for ( i = 0; i < halfEdgesList.size(); i++ ) {
            heRef = halfEdgesList.get(i);
            // Degenerate loops can be left behind transiently after lkemr
            // during boolean finishing. They are not traversable via an edge.
            if ( heRef.getParentEdge() == null ) {
                return;
            }
            edges[i] = heRef.getParentEdge();
            sides[i] = false;
            if ( heRef.getParentEdge().getRightHalf() == heRef ) {
                sides[i] = true;
            }
        }

        for ( i = 1; i < halfEdgesList.size(); i++ ) {
            halfEdgesList.get(i).setParentEdge(edges[i-1]);
            if ( sides[i-1] ) {
                edges[i-1].setRightHalf(halfEdgesList.get(i));
            }
            else {
                edges[i-1].setLeftHalf(halfEdgesList.get(i));
            }
        }
        halfEdgesList.get(0).setParentEdge(edges[i-1]);
        if ( sides[i-1] ) {
            edges[i-1].setRightHalf(halfEdgesList.get(0));
        }
        else {
            edges[i-1].setLeftHalf(halfEdgesList.get(0));
        }

        //-----------------------------------------------------------------
        halfEdgesList.reverse();
    }

    @Override
    public String toString()
    {
        String msg;

        msg = "Loop, parent face " + parentFaceRef.getId();

        return msg;
    }

    /// ARENA (return): face of the solid's `polygonsList`; released with the solid.
    public _PolyhedralBoundedSolidFace getParentFace()
    {
        return parentFaceRef;
    }

    /// ARENA: `valueRef`: face of the solid's `polygonsList`; released with the solid.
    public void setParentFace(_PolyhedralBoundedSolidFace valueRef)
    {
        parentFaceRef = valueRef;
    }

    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; released with the solid.
    public _PolyhedralBoundedSolidHalfEdge getBoundaryStartHalfEdge()
    {
        return boundaryStartHalfEdgeRef;
    }

    /// ARENA: `valueRef`: half-edge of the `halfEdgesList` of its loop; released with the solid.
    public void setBoundaryStartHalfEdge(_PolyhedralBoundedSolidHalfEdge valueRef)
    {
        boundaryStartHalfEdgeRef = valueRef;
    }

    public CircularArrayList<_PolyhedralBoundedSolidHalfEdge> getHalfEdgesList()
    {
        return halfEdgesList;
    }
}

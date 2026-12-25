//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

import { CircularArrayList } from "../../../../../common/dataStructures/CircularArrayList.js";
import { FundamentalEntity } from "../../../../../common/FundamentalEntity.js";
import type { ArrayLinkable } from "../../../../../common/dataStructures/ArrayLinkable.js";
import type { _PolyhedralBoundedSolidEdge } from "./_PolyhedralBoundedSolidEdge.js";
import type { _PolyhedralBoundedSolidFace } from "./_PolyhedralBoundedSolidFace.js";
import type { _PolyhedralBoundedSolidHalfEdge } from "./_PolyhedralBoundedSolidHalfEdge.js";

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
export class _PolyhedralBoundedSolidLoop extends FundamentalEntity implements ArrayLinkable {
    /// Place of this element in the list that holds it, kept up to date by
    /// the list (see `ArrayLinkable`).
    /// BORROW: the list that holds this node; only compared
    private listOwnerRef: object | null = null;
    private listIndex = -1;

    /// BORROW (return): list that last recorded this element, or null; only to compare it
    public getListOwner(): object | null {
        return this.listOwnerRef;
    }

    public getListIndex(): number {
        return this.listIndex;
    }

    /// BORROW: `ownerRef`: list that holds this element, or null; only compared
    public setListSlot(ownerRef: object | null, index: number): void {
        this.listOwnerRef = ownerRef;
        this.listIndex = index;
    }

    /// Defined as presented in [MANT1988].10.2.1
    /// ARENA: face of the solid's `polygonsList`; released with the solid
    private parentFaceRef!: _PolyhedralBoundedSolidFace;

    /// As noted in [MANT1988].10.2.3, consider that there is a special
    /// case for empty loops. Note that this case doesn't affect this
    /// reference.
    /// ARENA: half-edge of `halfEdgesList`; released with this loop
    private boundaryStartHalfEdgeRef: _PolyhedralBoundedSolidHalfEdge | null = null;

    /// OWN: elements released with the loop
    private halfEdgesList!: CircularArrayList<_PolyhedralBoundedSolidHalfEdge>;

    //=================================================================
    /// ARENA: `parentRef`: face of the solid's `polygonsList`; released with the solid
    public constructor(parentRef: _PolyhedralBoundedSolidFace) {
        super();
        this.init(parentRef);
    }

    /// ARENA: `parentRef`: kept in attribute `parentFaceRef`
    private init(parentRef: _PolyhedralBoundedSolidFace): void {
        this.parentFaceRef = parentRef;
        this.parentFaceRef.getBoundariesList().add(this);
        this.halfEdgesList = new CircularArrayList<_PolyhedralBoundedSolidHalfEdge>();
    }

    /// ARENA: `heRef`: half-edge of `halfEdgesList`; only taken out: the caller retires it in the solid or puts it in a
    /// loop
    public unlistHalfEdge(heRef: _PolyhedralBoundedSolidHalfEdge): void {
        if (this.halfEdgesList.locateWindowAtElem(heRef)) {
            this.halfEdgesList.removeElemAtWindow();
        }
        if (this.halfEdgesList.size() > 0) {
            this.boundaryStartHalfEdgeRef = this.halfEdgesList.get(0);
        } else {
            this.boundaryStartHalfEdgeRef = null;
        }
    }

    /**
    Locates a half edge that goes from vertex with id `a` to vertex with
    id `b`.  Returns null if no such half edge exists in this loop.
    @param a
    @param b
    @return requested halfedge
    */
    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; released with the solid
    public halfEdgeVertices(a: number, b: number): _PolyhedralBoundedSolidHalfEdge | null {
        /// BORROW: attribute `boundaryStartHalfEdgeRef`, result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in
        /// this function
        let heRef: _PolyhedralBoundedSolidHalfEdge | null;
        /// BORROW: `heRef`; valid in this function
        let oldheRef: _PolyhedralBoundedSolidHalfEdge;
        heRef = this.boundaryStartHalfEdgeRef;
        do {
            oldheRef = heRef!;
            heRef = heRef!.next();
            if (heRef === null) {
                // Loop is not closed!
                break;
            }

            if (oldheRef.getStartingVertex().getId() === a && heRef.getStartingVertex().getId() === b) {
                return oldheRef;
            }
        } while (heRef !== this.boundaryStartHalfEdgeRef);
        return null;
    }

    /** Locates a half edge that goes from vertex with id `a` to vertex with
    id `b`.  Returns null if no such half edge exists in this loop. */
    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; released with the solid
    public firstHalfEdgeAtVertex(a: number): _PolyhedralBoundedSolidHalfEdge | null {
        /// BORROW: attribute `boundaryStartHalfEdgeRef`, result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in
        /// this function
        let heRef: _PolyhedralBoundedSolidHalfEdge | null;
        /// BORROW: `heRef`; valid in this function
        let oldheRef: _PolyhedralBoundedSolidHalfEdge;
        heRef = this.boundaryStartHalfEdgeRef;
        do {
            oldheRef = heRef!;
            heRef = heRef!.next();
            if (heRef === null) {
                // Loop is not closed!
                break;
            }

            if (oldheRef.getStartingVertex().getId() === a) {
                return oldheRef;
            }
        } while (heRef !== this.boundaryStartHalfEdgeRef);
        return null;
    }

    public revert(): void {
        if (this.halfEdgesList.size() <= 0) {
            return;
        }

        //-----------------------------------------------------------------
        /// BORROW: result of `CircularArrayList.get`; valid in this function
        let heRef: _PolyhedralBoundedSolidHalfEdge;
        const edges: (_PolyhedralBoundedSolidEdge | null)[] = new Array(this.halfEdgesList.size()).fill(null);
        const sides: boolean[] = new Array(this.halfEdgesList.size()).fill(false);
        let i: number;

        for (i = 0; i < this.halfEdgesList.size(); i++) {
            heRef = this.halfEdgesList.get(i)!;
            // Degenerate loops can be left behind transiently after lkemr
            // during boolean finishing. They are not traversable via an edge.
            if (heRef.getParentEdge() === null) {
                return;
            }
            edges[i] = heRef.getParentEdge()!;
            sides[i] = false;
            if (heRef.getParentEdge()!.getRightHalf() === heRef) {
                sides[i] = true;
            }
        }

        for (i = 1; i < this.halfEdgesList.size(); i++) {
            this.halfEdgesList.get(i)!.setParentEdge(edges[i - 1]!);
            if (sides[i - 1]) {
                edges[i - 1]!.setRightHalf(this.halfEdgesList.get(i));
            } else {
                edges[i - 1]!.setLeftHalf(this.halfEdgesList.get(i));
            }
        }
        this.halfEdgesList.get(0)!.setParentEdge(edges[i - 1]!);
        if (sides[i - 1]) {
            edges[i - 1]!.setRightHalf(this.halfEdgesList.get(0));
        } else {
            edges[i - 1]!.setLeftHalf(this.halfEdgesList.get(0));
        }

        //-----------------------------------------------------------------
        this.halfEdgesList.reverse();
    }

    public override toString(): string {
        let msg: string;

        msg = "Loop, parent face " + this.parentFaceRef.getId();

        return msg;
    }

    /// ARENA (return): face of the solid's `polygonsList`; released with the solid
    public getParentFace(): _PolyhedralBoundedSolidFace {
        return this.parentFaceRef;
    }

    /// ARENA: `valueRef`: face of the solid's `polygonsList`; released with the solid
    public setParentFace(valueRef: _PolyhedralBoundedSolidFace): void {
        this.parentFaceRef = valueRef;
    }

    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; released with the solid
    public getBoundaryStartHalfEdge(): _PolyhedralBoundedSolidHalfEdge | null {
        return this.boundaryStartHalfEdgeRef;
    }

    /// ARENA: `valueRef`: half-edge of the `halfEdgesList` of its loop; released with the solid
    public setBoundaryStartHalfEdge(valueRef: _PolyhedralBoundedSolidHalfEdge | null): void {
        this.boundaryStartHalfEdgeRef = valueRef;
    }

    public getHalfEdgesList(): CircularArrayList<_PolyhedralBoundedSolidHalfEdge> {
        return this.halfEdgesList;
    }
}

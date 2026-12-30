//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

import { FundamentalEntity } from "../../../../../common/FundamentalEntity.js";
import type { ArrayLinkable } from "../../../../../common/dataStructures/ArrayLinkable.js";
import { Vector3Dd } from "../../../../../mathCore/linealAlgebra/Vector3Dd.js";
import { ColorRgb } from "../../../../../common/color/ColorRgb.js";
import type { PolyhedralBoundedSolid } from "../PolyhedralBoundedSolid.js";
import type { _PolyhedralBoundedSolidHalfEdge } from "./_PolyhedralBoundedSolidHalfEdge.js";

/**
As noted in [MANT1988].10.2.2, a `_PolyhedralBoundedSolidVertex` contains
a vertex position for the geometric information of the boundary model,
and a reference to one of the half-edges emanating from it.
*/
export class _PolyhedralBoundedSolidVertex extends FundamentalEntity implements ArrayLinkable {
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
    private id!: number;

    /// Defined as presented in [MANT1988].10.2.1
    private position!: Vector3Dd;

    /// Defined as presented in [MANT1988].10.2.2
    /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid
    private emanatingHalfEdgeRef!: _PolyhedralBoundedSolidHalfEdge | null;

    private debugColor!: ColorRgb;

    //=================================================================
    /// BORROW: `parentSolidRef`: valid during the call
    public constructor(parentSolidRef: PolyhedralBoundedSolid, position: Vector3Dd, id: number) {
        super();
        this.init(parentSolidRef, position, id);
    }

    /// BORROW: `parentSolidRef`: valid during the call
    private init(parentSolidRef: PolyhedralBoundedSolid, position: Vector3Dd, id: number): void {
        this.id = id;
        this.emanatingHalfEdgeRef = null;
        this.position = new Vector3Dd(position);
        parentSolidRef.getVerticesList().add(this);
        this.debugColor = new ColorRgb(1, 0, 0);
    }

    public override toString(): string {
        let msg: string;
        msg = "vertex id " + this.id + ". Position " + this.position + ". ";
        if (this.emanatingHalfEdgeRef === null) {
            msg = msg + "No associated half-edge.";
        } else {
            msg = msg + "H.E. " + this.emanatingHalfEdgeRef.getId();
        }
        return msg;
    }

    public getId(): number {
        return this.id;
    }

    public setId(value: number): void {
        this.id = value;
    }

    public getPosition(): Vector3Dd {
        return this.position;
    }

    public setPosition(value: Vector3Dd): void {
        this.position = value;
    }

    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; released with the solid
    public getEmanatingHalfEdge(): _PolyhedralBoundedSolidHalfEdge | null {
        return this.emanatingHalfEdgeRef;
    }

    /// ARENA: `valueRef`: half-edge of the `halfEdgesList` of its loop; released with the solid
    public setEmanatingHalfEdge(valueRef: _PolyhedralBoundedSolidHalfEdge | null): void {
        this.emanatingHalfEdgeRef = valueRef;
    }

    public getDebugColor(): ColorRgb {
        return this.debugColor;
    }

    public setDebugColor(value: ColorRgb): void {
        this.debugColor = value;
    }
}

//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

import { FundamentalEntity } from "../../../../../common/FundamentalEntity.js";
import type { ArrayLinkable } from "../../../../../common/dataStructures/ArrayLinkable.js";
import { ColorRgb } from "../../../../../common/color/ColorRgb.js";
import type { PolyhedralBoundedSolid } from "../PolyhedralBoundedSolid.js";
import type { _PolyhedralBoundedSolidHalfEdge } from "./_PolyhedralBoundedSolidHalfEdge.js";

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
export class _PolyhedralBoundedSolidEdge extends FundamentalEntity implements ArrayLinkable {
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

    /// Reference to `right` half edge, as defined in [MANT1988].10.2.2.
    /// Note that half edge in this side is considered positively oriented.
    /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid
    private rightHalfRef!: _PolyhedralBoundedSolidHalfEdge | null;

    /// Reference to `right` half edge, as defined in [MANT1988].10.2.2.
    /// Note that half edge in this side is considered negatively oriented.
    /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid
    private leftHalfRef!: _PolyhedralBoundedSolidHalfEdge | null;

    //
    private id!: number;
    private debugColor!: ColorRgb;
    private static currentId = 1;

    //=================================================================
    /// BORROW: `parentSolidRef`: valid during the call
    public constructor(parentSolidRef: PolyhedralBoundedSolid) {
        super();
        this.init(parentSolidRef);
    }

    /// BORROW: `parentSolidRef`: valid during the call
    private init(parentSolidRef: PolyhedralBoundedSolid): void {
        parentSolidRef.getEdgesList().add(this);
        this.rightHalfRef = null;
        this.leftHalfRef = null;

        this.id = _PolyhedralBoundedSolidEdge.currentId;
        _PolyhedralBoundedSolidEdge.currentId++;

        this.debugColor = new ColorRgb(1, 1, 1);
    }

    public getEndingVertexId(): number {
        if (this.leftHalfRef === null) {
            return -1;
        }
        return this.leftHalfRef.getStartingVertex().getId();
    }

    public getStartingVertexId(): number {
        if (this.rightHalfRef === null) {
            return -1;
        }
        return this.rightHalfRef.getStartingVertex().getId();
    }

    public override toString(): string {
        let msg: string;
        msg = "Edge id " + this.id + ". Half1: ";
        if (this.leftHalfRef === null) {
            msg = msg + "null. ";
        } else {
            msg = msg + "vertex " + this.leftHalfRef.getStartingVertex().getId();
        }

        msg = msg + " / Half2: ";

        if (this.rightHalfRef === null) {
            msg = msg + "null. ";
        } else {
            msg = msg + "vertex " + this.rightHalfRef.getStartingVertex().getId();
        }

        return msg;
    }

    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; released with the solid
    public getRightHalf(): _PolyhedralBoundedSolidHalfEdge | null {
        return this.rightHalfRef;
    }

    /// ARENA: `valueRef`: half-edge of the `halfEdgesList` of its loop; released with the solid
    public setRightHalf(valueRef: _PolyhedralBoundedSolidHalfEdge | null): void {
        this.rightHalfRef = valueRef;
    }

    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; released with the solid
    public getLeftHalf(): _PolyhedralBoundedSolidHalfEdge | null {
        return this.leftHalfRef;
    }

    /// ARENA: `valueRef`: half-edge of the `halfEdgesList` of its loop; released with the solid
    public setLeftHalf(valueRef: _PolyhedralBoundedSolidHalfEdge | null): void {
        this.leftHalfRef = valueRef;
    }

    public getId(): number {
        return this.id;
    }

    public setId(value: number): void {
        this.id = value;
    }

    public getDebugColor(): ColorRgb {
        return this.debugColor;
    }

    public setDebugColor(value: ColorRgb): void {
        this.debugColor = value;
    }
}

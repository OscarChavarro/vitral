//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

import { FundamentalEntity } from "../../../../../common/FundamentalEntity.js";
import type { ArrayLinkable } from "../../../../../common/dataStructures/ArrayLinkable.js";
import { Vector3Dd } from "../../../../../mathCore/linealAlgebra/Vector3Dd.js";
import type { PolyhedralBoundedSolid } from "../PolyhedralBoundedSolid.js";
import type { _PolyhedralBoundedSolidEdge } from "./_PolyhedralBoundedSolidEdge.js";
import type { _PolyhedralBoundedSolidLoop } from "./_PolyhedralBoundedSolidLoop.js";
import type { _PolyhedralBoundedSolidVertex } from "./_PolyhedralBoundedSolidVertex.js";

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
export class _PolyhedralBoundedSolidHalfEdge extends FundamentalEntity implements ArrayLinkable {
    /// Defined as presented in [MANT1988].10.2.1
    /// ARENA: loop of the `boundariesList` of its face; released with the solid
    private parentLoopRef: _PolyhedralBoundedSolidLoop;

    /// Defined as presented in [MANT1988].10.2.2. Note that as commented in
    /// [MANT1988].10.2.2, this reference can be `null` in the special case
    /// of empty loops.
    /// ARENA: edge of the solid's `edgesList`; released with the solid
    private parentEdgeRef: _PolyhedralBoundedSolidEdge | null;

    /// Defined as presented in [MANT1988].10.2.1
    /// ARENA: vertex of the solid's `verticesList`; released with the solid
    private startingVertexRef: _PolyhedralBoundedSolidVertex;

    //
    private id: number;
    private static currentId = 1;

    /// Place of this half-edge in `parentLoop.halfEdgesList`. It plays the
    /// role of the intrusive `nxt`/`prv` links of [MANT1988] Program 10.1:
    /// `next()` and `previous()` are O(1) through it. The list keeps it up
    /// to date (see `ArrayLinkable`).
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

    //=================================================================
    /// ARENA: `vRef`: vertex of the solid's `verticesList`; released with the solid
    /// ARENA: `parentLoopRef`: loop of the `boundariesList` of its face; released with the solid
    /// BORROW: `_parentSolidRef`: valid during the call
    public constructor(
        vRef: _PolyhedralBoundedSolidVertex,
        parentLoopRef: _PolyhedralBoundedSolidLoop,
        _parentSolidRef: PolyhedralBoundedSolid,
    ) {
        super();
        this.startingVertexRef = vRef;
        this.parentLoopRef = parentLoopRef;
        this.parentEdgeRef = null;

        this.id = _PolyhedralBoundedSolidHalfEdge.currentId;
        _PolyhedralBoundedSolidHalfEdge.currentId++;
    }

    /**
    Locates the previous half edge in current list
    @return requested half edge
    */
    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; released with the solid
    public previous(): _PolyhedralBoundedSolidHalfEdge | null {
        return this.parentLoopRef.getHalfEdgesList().previousOf(this);
    }

    /**
    Locates the next half edge in current list
    @return requested halfedge
    */
    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; released with the solid
    public next(): _PolyhedralBoundedSolidHalfEdge | null {
        return this.parentLoopRef.getHalfEdgesList().nextOf(this);
    }

    /**
    Given current half edge, this method returns complementary half edge
    with respect to parent edge. Note that this code corresponds to macro
    `mate(he)`, defined in program [MANT1988] 10.2, and annotated in
    sections [MANT1988].10.3. and [MANT1988].10.4.2.
    @return complementary halfedge
    */
    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; released with the solid
    public mirrorHalfEdge(): _PolyhedralBoundedSolidHalfEdge | null {
        if (this.parentEdgeRef === null) return null;

        if (this === this.parentEdgeRef.getRightHalf()) {
            return this.parentEdgeRef.getLeftHalf();
        }
        return this.parentEdgeRef.getRightHalf();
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
    /// BORROW: `otherRef`: valid during the call
    public vertexPositionMatch(otherRef: _PolyhedralBoundedSolidHalfEdge, tolerance: number): boolean {
        return (
            Vector3Dd.distance(this.startingVertexRef.getPosition(), otherRef.startingVertexRef.getPosition()) <=
            tolerance
        );
    }

    public override toString(): string {
        let msg: string;
        msg = "HalfEdge id " + this.id + ". ";

        msg = msg + "From vertex [" + this.startingVertexRef.getId() + "] ";
        msg = msg + "to vertex [" + this.next()!.startingVertexRef.getId() + "]. ";

        msg += "Parent face [" + this.parentLoopRef.getParentFace().getId() + "]. ";
        if (this.parentEdgeRef === null) {
            msg = msg + "<without parent edge>. ";
        } else {
            msg = msg + "Parent edge " + this.parentEdgeRef.getId() + " ";
            if (this === this.parentEdgeRef.getLeftHalf()) {
                msg = msg + "(left)";
            } else if (this === this.parentEdgeRef.getRightHalf()) {
                msg = msg + "(right)";
            } else {
                msg = msg + "(INCONSISTENT!)";
            }
            msg = msg + ". ";
        }
        msg = msg + "Next halfedge: " + this.next()!.id + ".";
        return msg;
    }

    /// ARENA (return): loop of the `boundariesList` of its face; released with the solid
    public getParentLoop(): _PolyhedralBoundedSolidLoop {
        return this.parentLoopRef;
    }

    /// ARENA: `valueRef`: loop of the `boundariesList` of its face; released with the solid
    public setParentLoop(valueRef: _PolyhedralBoundedSolidLoop): void {
        this.parentLoopRef = valueRef;
    }

    /// ARENA (return): edge of the solid's `edgesList`; released with the solid
    public getParentEdge(): _PolyhedralBoundedSolidEdge | null {
        return this.parentEdgeRef;
    }

    /// ARENA: `valueRef`: edge of the solid's `edgesList`; released with the solid
    public setParentEdge(valueRef: _PolyhedralBoundedSolidEdge | null): void {
        this.parentEdgeRef = valueRef;
    }

    /// ARENA (return): vertex of the solid's `verticesList`; released with the solid
    public getStartingVertex(): _PolyhedralBoundedSolidVertex {
        return this.startingVertexRef;
    }

    /// ARENA: `valueRef`: vertex of the solid's `verticesList`; released with the solid
    public setStartingVertex(valueRef: _PolyhedralBoundedSolidVertex): void {
        this.startingVertexRef = valueRef;
    }

    public getId(): number {
        return this.id;
    }

    public setId(value: number): void {
        this.id = value;
    }
}

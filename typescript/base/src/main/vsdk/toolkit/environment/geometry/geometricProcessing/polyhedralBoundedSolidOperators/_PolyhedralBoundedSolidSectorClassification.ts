//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

import type { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import type { _PolyhedralBoundedSolidHalfEdge } from "../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.js";
import { _PolyhedralBoundedSolidOperator } from "./_PolyhedralBoundedSolidOperator.js";

/**
One entry of the neighbourhood of a vertex classified against a plane, as
in section [MANT1988].14.5 and program [MANT1988].14.3: the splitter and the
vertex/face classifier of the set operations ([MANT1988].15.6.1, problem
[MANT1988].15.4) use the same entries and differ only in their
reclassification rules. Built by {@link _PolyhedralBoundedSolidVertexNeighborhood}.
*/
export class _PolyhedralBoundedSolidSectorClassification extends _PolyhedralBoundedSolidOperator {
    public static readonly ABOVE = 1;
    public static readonly BELOW = -1;
    public static readonly ON = 0;

    public static readonly COPLANAR_FACE = 10;
    public static readonly INPLANE_EDGE = 20;
    public static readonly CROSSING_EDGE = 30;
    public static readonly UNDEFINED = 40;

    /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid
    private sectorRef!: _PolyhedralBoundedSolidHalfEdge;
    private classification = 0;

    // Following attributes are not taken from [MANT1988], and all operations
    // on them are fine tunning options aditional to original algorithm.
    private wide = false;
    private position!: Vector3Dd;
    private situation = _PolyhedralBoundedSolidSectorClassification.UNDEFINED;

    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; released with the solid
    public getSector(): _PolyhedralBoundedSolidHalfEdge {
        return this.sectorRef;
    }

    /// ARENA: `valueRef`: half-edge of the `halfEdgesList` of its loop; released with the solid
    public setSector(valueRef: _PolyhedralBoundedSolidHalfEdge): void {
        this.sectorRef = valueRef;
    }

    public getClassification(): number {
        return this.classification;
    }

    public setClassification(value: number): void {
        this.classification = value;
    }

    public isWide(): boolean {
        return this.wide;
    }

    public setWide(value: boolean): void {
        this.wide = value;
    }

    public getPosition(): Vector3Dd {
        return this.position;
    }

    public setPosition(value: Vector3Dd): void {
        this.position = value;
    }

    public getSituation(): number {
        return this.situation;
    }

    public setSituation(value: number): void {
        this.situation = value;
    }
}

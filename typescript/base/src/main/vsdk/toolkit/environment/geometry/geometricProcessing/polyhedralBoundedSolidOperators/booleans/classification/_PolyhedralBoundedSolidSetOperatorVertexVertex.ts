import { _PolyhedralBoundedSolidOperator } from "../../_PolyhedralBoundedSolidOperator.js";
import type { _PolyhedralBoundedSolidVertex } from "../../../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.js";
export class _PolyhedralBoundedSolidSetOperatorVertexVertex extends _PolyhedralBoundedSolidOperator {
    /// ARENA: vertex of the solid's `verticesList`; released with the solid
    private vaRef: _PolyhedralBoundedSolidVertex | null = null;
    /// ARENA: vertex of the solid's `verticesList`; released with the solid
    private vbRef: _PolyhedralBoundedSolidVertex | null = null;
    public override toString(): string {
        return `(${this.vaRef}) / (${this.vbRef}}`;
    }

    /// ARENA (return): vertex of the solid's `verticesList`; released with the solid
    public getVa(): _PolyhedralBoundedSolidVertex | null {
        return this.vaRef;
    }

    /// ARENA: `valueRef`: vertex of the solid's `verticesList`; released with the solid
    public setVa(valueRef: _PolyhedralBoundedSolidVertex | null): void {
        this.vaRef = valueRef;
    }

    /// ARENA (return): vertex of the solid's `verticesList`; released with the solid
    public getVb(): _PolyhedralBoundedSolidVertex | null {
        return this.vbRef;
    }

    /// ARENA: `valueRef`: vertex of the solid's `verticesList`; released with the solid
    public setVb(valueRef: _PolyhedralBoundedSolidVertex | null): void {
        this.vbRef = valueRef;
    }
}

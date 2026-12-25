import { _PolyhedralBoundedSolidOperator } from "../../_PolyhedralBoundedSolidOperator.js";
import type { _PolyhedralBoundedSolidVertex } from "../../../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.js";
export class _PolyhedralBoundedSolidSetOperatorVertexVertex extends _PolyhedralBoundedSolidOperator {
    private va: _PolyhedralBoundedSolidVertex | null = null;
    private vb: _PolyhedralBoundedSolidVertex | null = null;
    public override toString(): string {
        return `(${this.va}) / (${this.vb}}`;
    }

    public getVa(): _PolyhedralBoundedSolidVertex | null {
        return this.va;
    }

    public setVa(value: _PolyhedralBoundedSolidVertex | null): void {
        this.va = value;
    }

    public getVb(): _PolyhedralBoundedSolidVertex | null {
        return this.vb;
    }

    public setVb(value: _PolyhedralBoundedSolidVertex | null): void {
        this.vb = value;
    }
}

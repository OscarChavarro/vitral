import { _PolyhedralBoundedSolidOperator } from "../../_PolyhedralBoundedSolidOperator.js";
import type { _PolyhedralBoundedSolidFace } from "../../../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.js";
import type { _PolyhedralBoundedSolidVertex } from "../../../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.js";
export class _PolyhedralBoundedSolidSetOperatorVertexFace extends _PolyhedralBoundedSolidOperator {
    private v: _PolyhedralBoundedSolidVertex | null = null;
    private f: _PolyhedralBoundedSolidFace | null = null;
    public override toString(): string {
        return `{${this.v} / ${this.f}}`;
    }

    public getV(): _PolyhedralBoundedSolidVertex | null {
        return this.v;
    }

    public setV(value: _PolyhedralBoundedSolidVertex | null): void {
        this.v = value;
    }

    public getF(): _PolyhedralBoundedSolidFace | null {
        return this.f;
    }

    public setF(value: _PolyhedralBoundedSolidFace | null): void {
        this.f = value;
    }
}

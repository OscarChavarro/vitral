import { _PolyhedralBoundedSolidOperator } from "../../_PolyhedralBoundedSolidOperator.js";
import type { _PolyhedralBoundedSolidFace } from "../../../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.js";
import type { _PolyhedralBoundedSolidVertex } from "../../../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.js";
export class _PolyhedralBoundedSolidSetOperatorVertexFace extends _PolyhedralBoundedSolidOperator {
    /// ARENA: vertex of the solid's `verticesList`; released with the solid
    private vRef: _PolyhedralBoundedSolidVertex | null = null;
    /// ARENA: face of the solid's `polygonsList`; released with the solid
    private fRef: _PolyhedralBoundedSolidFace | null = null;
    public override toString(): string {
        return `{${this.vRef} / ${this.fRef}}`;
    }

    /// ARENA (return): vertex of the solid's `verticesList`; released with the solid
    public getV(): _PolyhedralBoundedSolidVertex | null {
        return this.vRef;
    }

    /// ARENA: `valueRef`: vertex of the solid's `verticesList`; released with the solid
    public setV(valueRef: _PolyhedralBoundedSolidVertex | null): void {
        this.vRef = valueRef;
    }

    /// ARENA (return): face of the solid's `polygonsList`; released with the solid
    public getF(): _PolyhedralBoundedSolidFace | null {
        return this.fRef;
    }

    /// ARENA: `valueRef`: face of the solid's `polygonsList`; released with the solid
    public setF(valueRef: _PolyhedralBoundedSolidFace | null): void {
        this.fRef = valueRef;
    }
}

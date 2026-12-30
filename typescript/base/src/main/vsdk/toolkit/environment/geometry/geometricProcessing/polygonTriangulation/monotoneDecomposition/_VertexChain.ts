import { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";
export class _VertexChain {
    private point = new Vector2Dd();
    private adjacentVertexIndices = new Int32Array(4);
    private chainNodeIndicesByAdjacency = new Int32Array(4);
    private adjacencySlotCount = 0;

    public getPoint(): Vector2Dd {
        return this.point;
    }

    /// BORROW (return): attribute `adjacentVertexIndices`
    public getAdjacentVertexIndices(): Int32Array<ArrayBuffer> {
        return this.adjacentVertexIndices;
    }

    /// BORROW (return): attribute `chainNodeIndicesByAdjacency`
    public getChainNodeIndicesByAdjacency(): Int32Array<ArrayBuffer> {
        return this.chainNodeIndicesByAdjacency;
    }

    public getAdjacencySlotCount(): number {
        return this.adjacencySlotCount;
    }

    public setAdjacencySlotCount(value: number): void {
        this.adjacencySlotCount = value;
    }
}

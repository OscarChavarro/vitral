package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.monotoneDecomposition;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;

final class _VertexChain {
    private Vector2Dd point = new Vector2Dd();
    private int[] adjacentVertexIndices = new int[4];
    private int[] chainNodeIndicesByAdjacency = new int[4];
    private int adjacencySlotCount;

    public Vector2Dd getPoint() {
        return point;
    }

    /// BORROW (return): attribute `adjacentVertexIndices`.
    public int[] getAdjacentVertexIndices() {
        return adjacentVertexIndices;
    }

    /// BORROW (return): attribute `chainNodeIndicesByAdjacency`.
    public int[] getChainNodeIndicesByAdjacency() {
        return chainNodeIndicesByAdjacency;
    }

    public int getAdjacencySlotCount() {
        return adjacencySlotCount;
    }

    public void setAdjacencySlotCount(int value) {
        adjacencySlotCount = value;
    }
}

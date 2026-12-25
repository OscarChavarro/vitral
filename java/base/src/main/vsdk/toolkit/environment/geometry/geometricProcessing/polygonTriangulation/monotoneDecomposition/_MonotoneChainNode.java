package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.monotoneDecomposition;

final class _MonotoneChainNode {
    private int vertexIndex;
    private int nextNodeIndex;
    private int previousNodeIndex;
    private boolean marked;

    public int getVertexIndex() {
        return vertexIndex;
    }

    public void setVertexIndex(int value) {
        vertexIndex = value;
    }

    public int getNextNodeIndex() {
        return nextNodeIndex;
    }

    public void setNextNodeIndex(int value) {
        nextNodeIndex = value;
    }

    public int getPreviousNodeIndex() {
        return previousNodeIndex;
    }

    public void setPreviousNodeIndex(int value) {
        previousNodeIndex = value;
    }

    public boolean isMarked() {
        return marked;
    }

    public void setMarked(boolean value) {
        marked = value;
    }
}

package vsdk.toolkit.environment.geometry.boundingVolumeHierarchy;

/** Pending node of the top-down build */
class _BinnedSahBuildTask {
    private int node;
    private int first;
    private int count;
    private int depth;

    public int getNode() {
        return node;
    }

    public void setNode(int value) {
        node = value;
    }

    public int getFirst() {
        return first;
    }

    public void setFirst(int value) {
        first = value;
    }

    public int getCount() {
        return count;
    }

    public void setCount(int value) {
        count = value;
    }

    public int getDepth() {
        return depth;
    }

    public void setDepth(int value) {
        depth = value;
    }
}

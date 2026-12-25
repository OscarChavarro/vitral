package vsdk.toolkit.common.dataStructures;

public final class KDTreeNode<T> {
    /// ARENA: node of the same `KDTree`; released with the tree.
    private KDTreeNode<T> losonRef;
    /// ARENA: node of the same `KDTree`; released with the tree.
    private KDTreeNode<T> hisonRef;
    private int rawFlags;
    /// BORROW: copy made by `KDTree.addPoint`, or the object of the caller when the tree does not
    /// copy its data; must outlive the tree.
    private T dataRef;

    /// BORROW: `dataRef`: kept in attribute `dataRef` (see its owner).
    public KDTreeNode(T dataRef, int flags) {
        this.dataRef = dataRef;
        this.rawFlags = flags & 0xfff0;
    }
    public int discriminator() { return rawFlags & 0xf; }
    public void setDiscriminator(int axis) { rawFlags = (rawFlags & 0xfff0) | axis; }

    /// ARENA (return): node of the same `KDTree`, or null; released with the tree.
    public KDTreeNode<T> getLoson() { return losonRef; }
    /// ARENA: `valueRef`: node of the same `KDTree`, or null; released with the tree.
    public void setLoson(KDTreeNode<T> valueRef) { losonRef = valueRef; }
    /// ARENA (return): node of the same `KDTree`, or null; released with the tree.
    public KDTreeNode<T> getHison() { return hisonRef; }
    /// ARENA: `valueRef`: node of the same `KDTree`, or null; released with the tree.
    public void setHison(KDTreeNode<T> valueRef) { hisonRef = valueRef; }
    public int getFlags() { return rawFlags & 0xfff0; }
    public int getRawFlags() { return rawFlags; }
    public void setRawFlags(int value) { rawFlags = value; }
    /// BORROW (return): data of the tree, or of the caller when `copyData` is false.
    public T getData() { return dataRef; }
}

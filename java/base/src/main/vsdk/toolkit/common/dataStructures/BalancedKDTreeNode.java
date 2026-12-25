package vsdk.toolkit.common.dataStructures;

public final class BalancedKDTreeNode<T> {
    /// BORROW: copy made by `KDTree.addPoint`, or the object of the caller when the tree does not
    /// copy its data; must outlive the tree.
    private final T dataRef;
    private int flags;

    /// BORROW: `dataRef`: kept in attribute `dataRef` (see its owner).
    public BalancedKDTreeNode(T dataRef, int flags) {
        this.dataRef = dataRef;
        this.flags = flags;
    }
    public int discriminator() { return flags & 0xf; }
    public int flags() { return flags & 0xfff0; }
    public void setDiscriminator(int axis) { flags = (flags & 0xfff0) | axis; }

    /// BORROW (return): data of the tree, or of the caller when `copyData` is false.
    public T getData() { return dataRef; }
}

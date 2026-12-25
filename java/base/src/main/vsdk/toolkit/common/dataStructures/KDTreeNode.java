package vsdk.toolkit.common.dataStructures;

public final class KDTreeNode<T> {
    private KDTreeNode<T> loson;
    private KDTreeNode<T> hison;
    private int rawFlags;
    private T data;

    public KDTreeNode(T data, int flags) {
        this.data = data;
        this.rawFlags = flags & 0xfff0;
    }
    public int discriminator() { return rawFlags & 0xf; }
    public void setDiscriminator(int axis) { rawFlags = (rawFlags & 0xfff0) | axis; }

    public KDTreeNode<T> getLoson() { return loson; }
    public void setLoson(KDTreeNode<T> value) { loson = value; }
    public KDTreeNode<T> getHison() { return hison; }
    public void setHison(KDTreeNode<T> value) { hison = value; }
    public int getFlags() { return rawFlags & 0xfff0; }
    public int getRawFlags() { return rawFlags; }
    public void setRawFlags(int value) { rawFlags = value; }
    public T getData() { return data; }
}

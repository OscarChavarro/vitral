#ifndef K_D_TREE_NODE__
#define K_D_TREE_NODE__

template<typename T>
class KDTreeNode {
  private:
    KDTreeNode<T> *loson;
    KDTreeNode<T> *hison;
    int rawFlags;
    T *data;

  public:

    void findMinMaxDepth(int depth, int *minDepth, int *maxDepth) const;
    int discriminator() const { return rawFlags & 0xF; }
    void setDiscriminator(int discriminator) { rawFlags = (rawFlags & 0xFFF0) | discriminator; }
    int getFlags() const { return rawFlags & 0xFFF0; }
    int getRawFlags() const { return rawFlags; }
    void setRawFlags(int value) { rawFlags = value; }

    KDTreeNode<T> *getLoson() const { return loson; }
    void setLoson(KDTreeNode<T> *value) { loson = value; }
    KDTreeNode<T> *getHison() const { return hison; }
    void setHison(KDTreeNode<T> *value) { hison = value; }
    T *getData() const { return data; }
    void setData(T *value) { data = value; }
};

#endif

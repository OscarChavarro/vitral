#ifndef BALANCED_K_D_TREE_NODE__
#define BALANCED_K_D_TREE_NODE__

#include "vsdk/toolkit/common/dataStructures/KDTreeNode.h"

template<typename T>
class BalancedKDTreeNode {
  private:
    T *data;
    int flags;

  public:

    void copy(const KDTreeNode<T> &node) { data = node.getData(); flags = node.getFlags(); }
    int discriminator() const { return flags & 0xF; }
    void setDiscriminator(int discriminator) { flags = (flags & 0xFFF0) | discriminator; }

    T *getData() const { return data; }
    void setData(T *value) { data = value; }
    int getFlags() const { return flags; }
    void setFlags(int value) { flags = value; }
};

#endif

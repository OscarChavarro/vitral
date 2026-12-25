#ifndef __MONOTONE_CHAIN_NODE__
#define __MONOTONE_CHAIN_NODE__

#include "vsdk/toolkit/common/VSDK.h"

class _MonotoneChainNode {
  private:
    int vertexIndex;
    int nextNodeIndex;
    int previousNodeIndex;
    BOOLEAN marked;

  public:
    _MonotoneChainNode() : vertexIndex(0), nextNodeIndex(0),
        previousNodeIndex(0), marked(FALSE) {}

    int getVertexIndex() const { return vertexIndex; }
    void setVertexIndex(int value) { vertexIndex = value; }
    int getNextNodeIndex() const { return nextNodeIndex; }
    void setNextNodeIndex(int value) { nextNodeIndex = value; }
    int getPreviousNodeIndex() const { return previousNodeIndex; }
    void setPreviousNodeIndex(int value) { previousNodeIndex = value; }
    BOOLEAN isMarked() const { return marked; }
    void setMarked(BOOLEAN value) { marked = value; }
};

#endif

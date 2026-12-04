#ifndef __MONOTONE_CHAIN_NODE__
#define __MONOTONE_CHAIN_NODE__

#include "vsdk/toolkit/common/VSDK.h"

class _MonotoneChainNode {
  public:
    int vertexIndex;
    int nextNodeIndex;
    int previousNodeIndex;
    BOOLEAN isMarked;

    _MonotoneChainNode() : vertexIndex(0), nextNodeIndex(0),
        previousNodeIndex(0), isMarked(FALSE) {}
};

#endif

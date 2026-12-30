#ifndef __VERTEX_CHAIN__
#define __VERTEX_CHAIN__

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
class _VertexChain {
  public:
    enum { SLOT_COUNT = 4 };

  private:
    Vector2Dd point;
    int adjacentVertexIndices[SLOT_COUNT];
    int chainNodeIndicesByAdjacency[SLOT_COUNT];
    int adjacencySlotCount;

  public:

    _VertexChain() : point(), adjacencySlotCount(0)
    {
        for (int i = 0; i < SLOT_COUNT; i++) {
            adjacentVertexIndices[i] = 0;
            chainNodeIndicesByAdjacency[i] = 0;
        }
    }

    const Vector2Dd &getPoint() const { return point; }
    Vector2Dd &getPoint() { return point; }
    void setPoint(const Vector2Dd &value) { point = value; }
    /// BORROW (return): array `adjacentVertexIndices`; never deleted by the caller.
    const int *getAdjacentVertexIndices() const { return adjacentVertexIndices; }
    /// BORROW (return): array `adjacentVertexIndices`; never deleted by the caller.
    int *getAdjacentVertexIndices() { return adjacentVertexIndices; }
    /// BORROW (return): array `chainNodeIndicesByAdjacency`; never deleted by the caller.
    const int *getChainNodeIndicesByAdjacency() const { return chainNodeIndicesByAdjacency; }
    /// BORROW (return): array `chainNodeIndicesByAdjacency`; never deleted by the caller.
    int *getChainNodeIndicesByAdjacency() { return chainNodeIndicesByAdjacency; }
    int getAdjacencySlotCount() const { return adjacencySlotCount; }
    void setAdjacencySlotCount(int value) { adjacencySlotCount = value; }
};

#endif

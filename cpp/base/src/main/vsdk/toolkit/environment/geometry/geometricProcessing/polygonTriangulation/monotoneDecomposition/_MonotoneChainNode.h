#ifndef __MONOTONE_CHAIN_NODE__
#define __MONOTONE_CHAIN_NODE__

class _MonotoneChainNode {
  private:
    int vertexIndex;
    int nextNodeIndex;
    int previousNodeIndex;
    bool marked;

  public:
    _MonotoneChainNode() : vertexIndex(0), nextNodeIndex(0),
        previousNodeIndex(0), marked(false) {}

    int getVertexIndex() const { return vertexIndex; }
    void setVertexIndex(int value) { vertexIndex = value; }
    int getNextNodeIndex() const { return nextNodeIndex; }
    void setNextNodeIndex(int value) { nextNodeIndex = value; }
    int getPreviousNodeIndex() const { return previousNodeIndex; }
    void setPreviousNodeIndex(int value) { previousNodeIndex = value; }
    bool isMarked() const { return marked; }
    void setMarked(bool value) { marked = value; }
};

#endif

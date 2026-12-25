#ifndef __INDEXED_VERTEX__
#define __INDEXED_VERTEX__

/**
Vertex of a contour, with its position in the input polygon (all the contours
concatenated, from 0).
*/
class _IndexedVertex {
  private:
    double x;
    double y;
    int originalIndex;

  public:

    // Only used by ArrayList
    _IndexedVertex() : x(0.0), y(0.0), originalIndex(0) {}
    _IndexedVertex(double inX, double inY, int inOriginalIndex)
        : x(inX), y(inY), originalIndex(inOriginalIndex) {}

    double getX() const { return x; }
    double getY() const { return y; }
    int getOriginalIndex() const { return originalIndex; }
};

#endif

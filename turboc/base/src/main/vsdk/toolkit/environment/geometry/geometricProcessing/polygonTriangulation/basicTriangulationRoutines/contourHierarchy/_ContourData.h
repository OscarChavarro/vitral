#ifndef __CONTOUR_DATA__
#define __CONTOUR_DATA__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/contourHierarchy/_IndexedVertex.h"

class _ContourData {
  private:
    ArrayList<_IndexedVertex> vertices;
    ArrayList<int> childContours;
    double signedArea;
    int parentContour;
    int depth;

  public:
    _ContourData() : vertices(), childContours(), signedArea(0.0),
        parentContour(-1), depth(-1) {}

    const ArrayList<_IndexedVertex> &getVertices() const { return vertices; }
    ArrayList<_IndexedVertex> &getVertices() { return vertices; }
    const ArrayList<int> &getChildContours() const { return childContours; }
    ArrayList<int> &getChildContours() { return childContours; }
    double getSignedArea() const { return signedArea; }
    void setSignedArea(double value) { signedArea = value; }
    int getParentContour() const { return parentContour; }
    void setParentContour(int value) { parentContour = value; }
    int getDepth() const { return depth; }
    void setDepth(int value) { depth = value; }
};

#endif

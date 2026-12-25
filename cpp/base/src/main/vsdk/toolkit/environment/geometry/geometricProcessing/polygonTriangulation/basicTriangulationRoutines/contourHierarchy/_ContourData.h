#ifndef __CONTOUR_DATA__
#define __CONTOUR_DATA__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/contourHierarchy/_IndexedVertex.h"

class _ContourData {
  private:
    java::ArrayList<_IndexedVertex> vertices;
    java::ArrayList<int> childContours;
    double signedArea;
    int parentContour;
    int depth;

  public:

    _ContourData() : vertices(), childContours(), signedArea(0.0),
        parentContour(-1), depth(-1) {}

    const java::ArrayList<_IndexedVertex> &getVertices() const { return vertices; }
    java::ArrayList<_IndexedVertex> &getVertices() { return vertices; }
    const java::ArrayList<int> &getChildContours() const { return childContours; }
    java::ArrayList<int> &getChildContours() { return childContours; }
    double getSignedArea() const { return signedArea; }
    void setSignedArea(double value) { signedArea = value; }
    int getParentContour() const { return parentContour; }
    void setParentContour(int value) { parentContour = value; }
    int getDepth() const { return depth; }
    void setDepth(int value) { depth = value; }
};

#endif

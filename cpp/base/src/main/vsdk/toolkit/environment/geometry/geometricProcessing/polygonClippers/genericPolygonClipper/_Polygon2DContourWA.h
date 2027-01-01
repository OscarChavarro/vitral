#ifndef __POLYGON_2_D_CONTOUR_WA__
#define __POLYGON_2_D_CONTOUR_WA__

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/genericPolygonClipper/_CircularDoubleLinkedList.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/genericPolygonClipper/_VertexNode2D.h"
class _Polygon2DContourWA {
private:
    _CircularDoubleLinkedList<_VertexNode2D> vertices;
    bool clipped;
    bool hole;

public:
    _Polygon2DContourWA() : clipped(false), hole(false) {}
    void addVertex(double x, double y, double r, double g, double b) { vertices.add(_VertexNode2D(x, y, r, g, b)); }
    void addVertex(double x, double y) { vertices.add(_VertexNode2D(x, y)); }
    void removeVertex(int ind) { vertices.remove(ind); }

    const _CircularDoubleLinkedList<_VertexNode2D> &getVertices() const { return vertices; }
    bool isClipped() const { return clipped; }
    void setClipped(bool value) { clipped = value; }
    bool isHole() const { return hole; }
    void setHole(bool value) { hole = value; }
};

#endif

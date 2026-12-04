#ifndef __POLYGON_MEASURER__
#define __POLYGON_MEASURER__

#include "vsdk/toolkit/common/VSDK.h"

class Polygon2D;

class BoundingBox2D {
public:
    double minX;
    double minY;
    double maxX;
    double maxY;

    BoundingBox2D(double x0, double y0, double x1, double y1)
        : minX(x0), minY(y0), maxX(x1), maxY(y1) {}

    double width() const { return maxX - minX; }
    double height() const { return maxY - minY; }
};

// Properties of a polygon whose interior is defined by the even-odd rule. They do
// not depend on any triangulation, so they are used to verify them.
class PolygonMeasurer {
public:
    static BoundingBox2D boundingBox(const Polygon2D& polygon);
    static double area(const Polygon2D& polygon);
    static BOOLEAN contains(const Polygon2D& polygon, double x, double y);
};

#endif

#ifndef __POLYGON_2_D_CONTOUR__
#define __POLYGON_2_D_CONTOUR__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/element/Vertex2D.h"
class _Polygon2DContour
{
private:
    java::ArrayList<Vertex2D> vertices;
    // If this contour is a hole, exteriorContour is the contour that contains it.
private:
    /// ARENA: contour of `Polygon2D::loops`, null for an outer one; deleted with the polygon.
    _Polygon2DContour* exteriorContourRef;
private:
    bool fleetingFlag; //Caution, not a long term flag.

public:

    _Polygon2DContour();

    void addVertex(double x, double y, double r, double g, double b);
    void addVertex(double x, double y);
    void pushVertex(double x, double y);

    /// OWN (return): new object; the caller deletes it.
    double* getMinMax() const;
    double calcMinMaxArea(bool modifyState);

    /// ARENA (return): contour of `Polygon2D::loops`, null for an outer one; deleted with the
    /// polygon.
    _Polygon2DContour* getExteriorContour();
    /// ARENA: `exteriorContourRef`: contour of `Polygon2D::loops`, null for an outer one; deleted
    /// with the polygon.
    void setExteriorContour(_Polygon2DContour* exteriorContourRef);

    /// BORROW: `objRef`: valid during the call; never deleted here.
    int compareTo(_Polygon2DContour* objRef);

    const java::ArrayList<Vertex2D> &getVertices() const { return vertices; }
    java::ArrayList<Vertex2D> &getVertices() { return vertices; }
    bool isFleetingFlag() const { return fleetingFlag; }
    void setFleetingFlag(bool value) { fleetingFlag = value; }
};

#endif

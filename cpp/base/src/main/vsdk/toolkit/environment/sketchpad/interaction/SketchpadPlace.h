#ifndef __SKETCHPAD_PLACE__
#define __SKETCHPAD_PLACE__

#include "java/util/ArrayList.h"
#include "java/util/ArrayList.txx"

/**
A place of the page where a point is wanted: the coordinates, and what is
there. With a point, that point is used; with lines or arcs, the new point is
kept on them by constraints.
*/
class SketchpadPlace {
  private:
    double x;
    double y;
    int pointId;
    java::ArrayList<int> crossed;

  public:
    SketchpadPlace() : x(0.0), y(0.0), pointId(0) {}
    SketchpadPlace(double inX, double inY) : x(inX), y(inY), pointId(0) {}
    /** Over a point that exists */
    explicit SketchpadPlace(int inPointId) : x(0.0), y(0.0), pointId(inPointId) {}

    double getX() const { return x; }
    double getY() const { return y; }
    void setPosition(double inX, double inY) { x = inX; y = inY; }
    /** @return the point that is there, or 0 */
    int getPointId() const { return pointId; }
    void setPointId(int value) { pointId = value; }
    /** @return the lines and arcs that are there */
    const java::ArrayList<int> &getCrossed() const { return crossed; }
    java::ArrayList<int> &getCrossed() { return crossed; }
};

#endif

#ifndef __POLYGON_READER__
#define __POLYGON_READER__

#include <cstdio>

#include "java/lang/String.h"

class Polygon2D;
class TriangulationConstraints;

class PolygonReader {
  private:
    static void readContours(FILE* input, const java::String& fileName, Polygon2D& polygon);
    static void readConstraints(FILE* input, const java::String& fileName,
        TriangulationConstraints& constraints);
    static void failReading(FILE* input, const java::String& fileName, const char* reason);

  public:
    /**
    Adds the contours of the file to the polygon, which must be new, and its
    constraints, if it has any, to the constraints, which must be empty. After
    the contours, an optional section `segments N` has N lines `x0 y0 x1 y1`,
    and an optional section `points M` has M lines `x y`, in that order.
    Throws a VSDKFatalException if the file can not be read.
    */
    static void read(const java::String& fileName, Polygon2D& polygon,
        TriangulationConstraints& constraints);
};

#endif

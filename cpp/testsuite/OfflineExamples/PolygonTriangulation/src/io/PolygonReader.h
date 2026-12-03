#ifndef __POLYGON_READER__
#define __POLYGON_READER__

#include <cstdio>

#include "java/lang/String.h"

class Polygon2D;

class PolygonReader {
  private:
    static void readContours(FILE* input, const java::String& fileName, Polygon2D& polygon);
    static void failReading(FILE* input, const java::String& fileName, const char* reason);

  public:
    /**
    Adds the contours of the file to the polygon, which must be new. Throws a
    VSDKFatalException if the file can not be read.
    */
    static void read(const java::String& fileName, Polygon2D& polygon);
};

#endif

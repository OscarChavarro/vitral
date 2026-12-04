#ifndef __POLYGON_TEST_FILES__
#define __POLYGON_TEST_FILES__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"

class Polygon2D;

// Example polygons of the repository, in `etc/polygons`.
class PolygonTestFiles {
public:
    // Names without extension. The examples are numbered from 1, without gaps.
    static ArrayList<String> names();

    // Names of the examples that the monotone decomposition and the ear clipping
    // do not support.
    static ArrayList<String> monotoneExclusions();

    // Adds the contours of the example to the polygon, which must be new. Returns false
    // if the file can not be read.
    static BOOLEAN read(const String& name, Polygon2D& polygon);
};

#endif

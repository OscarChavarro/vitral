#ifndef __POLYGON_TEST_FILES__
#define __POLYGON_TEST_FILES__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"

class Polygon2D;
class TriangulationConstraints;

// Example polygons of the repository, in `etc/polygons`.
class PolygonTestFiles {
public:
    // Names without extension. The examples are numbered from 1, without gaps.
    static ArrayList<String> names();

    // Names of the examples that the monotone decomposition and the ear clipping
    // do not support.
    static ArrayList<String> monotoneExclusions();

    // Names of the examples whose constraints the method does not support.
    static ArrayList<String> constraintExclusions(const String& method);

    // Adds the contours of the example to the polygon, which must be new. Returns false
    // if the file can not be read.
    static BOOLEAN read(const String& name, Polygon2D& polygon);

    // The same, and adds the constraints of the example, if it has any, to the
    // constraints, which must be empty.
    static BOOLEAN read(const String& name, Polygon2D& polygon,
        TriangulationConstraints& constraints);
};

#endif

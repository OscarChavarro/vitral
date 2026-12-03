#ifndef __TRIANGULATOR_FACTORY__
#define __TRIANGULATOR_FACTORY__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"

class PolygonTriangulator;

/**
Triangulation methods that the user can choose, by name.
*/
class TriangulatorFactory {
  public:
    static const char* const DEFAULT_NAME;

    static java::ArrayList<java::String> names();

    /**
    The edge length and the triangle count are only used by the methods that
    choose the size of the triangles. The length can be zero: see
    RefinedTriangulator. The caller owns the result, which is null if there is no
    method with that name.
    */
    static PolygonTriangulator* create(const java::String& name, double edgeLength, int triangleCount);
};

#endif

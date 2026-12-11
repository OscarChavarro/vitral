#ifndef __TRIANGULATOR_FACTORY__
#define __TRIANGULATOR_FACTORY__

#include "vsdk/toolkit/common/VSDK.h"

#include "java/lang/String.h"
#include "vsdk/toolkit/common/commandLineOptions/ChoiceOption.h"

class PolygonTriangulator;

/**
Triangulation methods that the user can choose, by name.
*/
class TriangulatorFactory {
  private:
    static const CommandLineChoice METHODS[];
    enum { METHOD_COUNT = 7 };
    enum { DEFAULT_METHOD = 6 };

  public:
    /**
    The methods, as the choices of the option `--algorithm`
    */
    static const CommandLineChoice* getMethods();
    static int getMethodCount();
    /// The value of `optimized`
    static int getDefaultMethod();

    /**
    The edge length and the triangle count are only used by the methods that
    choose the size of the triangles. The length can be zero: see
    RefinedTriangulator. The caller owns the result, which is null if there is no
    method with that name.
    */
    static PolygonTriangulator* create(const String& name, double edgeLength, int triangleCount);
};

#endif

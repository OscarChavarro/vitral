#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/conforming/ConformingTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunay/DelaunayTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/earClipping/EarClippingTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/gabriel/GabrielTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/MonotoneDecompositionTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/centroidalVoronoi/OptimizedTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/RefinedTriangulator.h"
#include "options/TriangulatorFactory.h"

const char* const TriangulatorFactory::DEFAULT_NAME = "optimized";

ArrayList<String>
TriangulatorFactory::names()
{
    ArrayList<String> algorithmNames;
    algorithmNames.add(String("monotone"));
    algorithmNames.add(String("earclipping"));
    algorithmNames.add(String("delaunay"));
    algorithmNames.add(String("conforming"));
    algorithmNames.add(String("gabriel"));
    algorithmNames.add(String("refined"));
    algorithmNames.add(String("optimized"));
    return algorithmNames;
}

PolygonTriangulator*
TriangulatorFactory::create(const String& name, double edgeLength, int triangleCount)
{
    if (name.equals("monotone")) {
        return new MonotoneDecompositionTriangulator();
    }
    if (name.equals("earclipping")) {
        return new EarClippingTriangulator();
    }
    if (name.equals("delaunay")) {
        return new DelaunayTriangulator();
    }
    if (name.equals("conforming")) {
        return new ConformingTriangulator();
    }
    if (name.equals("gabriel")) {
        return new GabrielTriangulator();
    }
    if (name.equals("refined")) {
        return new RefinedTriangulator(edgeLength, triangleCount);
    }
    if (name.equals("optimized")) {
        return new OptimizedTriangulator(edgeLength, triangleCount);
    }
    return NULL;
}

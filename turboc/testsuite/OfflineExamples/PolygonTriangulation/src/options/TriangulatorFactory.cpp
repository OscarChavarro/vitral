#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/conforming/ConformingTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunay/DelaunayTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/earClipping/EarClippingTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/gabriel/GabrielTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/MonotoneDecompositionTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/centroidalVoronoi/OptimizedTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/RefinedTriangulator.h"
#include "options/TriangulatorFactory.h"

const CommandLineChoice TriangulatorFactory::METHODS[] = {
    CommandLineChoice("monotone", 0, "Seidel's monotone decomposition"),
    CommandLineChoice("earclipping", 1, "Bridges to the holes, and then ear clipping"),
    CommandLineChoice("delaunay", 2, "Constrained Delaunay triangulation"),
    CommandLineChoice("conforming", 3, "Splits boundary edges until all triangles are Delaunay"),
    CommandLineChoice("gabriel", 4, "Splits boundary edges until their diametral circles are empty"),
    CommandLineChoice("refined", 5, "Splits boundary edges evenly, then Delaunay refinement"),
    CommandLineChoice("optimized", 6, "refined followed by Lloyd smoothing")
};

const CommandLineChoice*
TriangulatorFactory::getMethods()
{
    return METHODS;
}

int
TriangulatorFactory::getMethodCount()
{
    return METHOD_COUNT;
}

int
TriangulatorFactory::getDefaultMethod()
{
    return DEFAULT_METHOD;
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

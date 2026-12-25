#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"

#include "support/GeometryDifference.h"
#include "vsdk/toolkit/environment/geometry/surface/FunctionalExplicitSurface.h"

TEST(VulkanFunctionalExplicitSurfaceTest, TessellatedFunctions)
{
    FunctionalExplicitSurface *waves =
        new FunctionalExplicitSurface("0.4*sin(3*x)*cos(2*y)");
    waves->setBounds(-1.5, -1.0, -1.0, 1.5, 1.2, 1.0);
    waves->setTesselationHint(30, 25);
    GeometryDifference::check("Explicit function", waves, GeometryDifference::SURFACE);

    FunctionalExplicitSurface *saddle = new FunctionalExplicitSurface("2*x*y");
    saddle->setBounds(-1.0, -1.0, -0.6, 1.0, 1.0, 0.7);
    GeometryDifference::check("Explicit function cut by its bounds", saddle, GeometryDifference::SURFACE);
}

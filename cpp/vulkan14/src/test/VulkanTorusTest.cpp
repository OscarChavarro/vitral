#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"

#include "support/GeometryDifference.h"
#include "vsdk/toolkit/environment/geometry/volume/Torus.h"

TEST(VulkanTorusTest, RingTorus)
{
    GeometryDifference::check("Torus", new Torus(1.2, 0.5), GeometryDifference::SURFACE);
    GeometryDifference::check("Thin torus", new Torus(1.5, 0.05), GeometryDifference::SURFACE);
    GeometryDifference::check("Small torus", new Torus(0.36, 0.13), GeometryDifference::SURFACE);
}

TEST(VulkanTorusTest, TorusWithoutHole)
{
    GeometryDifference::check("Horn torus", new Torus(0.8, 0.8), GeometryDifference::SURFACE);
    GeometryDifference::check("Spindle torus", new Torus(0.6, 1.1), GeometryDifference::SURFACE);
}

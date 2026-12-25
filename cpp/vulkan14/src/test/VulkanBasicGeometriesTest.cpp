#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"

#include "support/GeometryDifference.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBody.h"

TEST(VulkanBasicGeometriesTest, Sphere)
{
    GeometryDifference::check("Sphere", new Sphere(1.2), 0);
}

TEST(VulkanBasicGeometriesTest, Box)
{
    GeometryDifference::check("Box", new Box(1.0, 2.0, 1.5), 0);
    GeometryDifference::check(
        "Box off center", new Box(Vector3Dd(0.2, -1.0, 0.1), Vector3Dd(1.0, 0.5, 2.0)), 0);
}

TEST(VulkanBasicGeometriesTest, Planes)
{
    GeometryDifference::check("InfinitePlane",
        new InfinitePlane(Vector3Dd(0.2, 0.3, 0.9), Vector3Dd(0.1, 0.2, 0.3)),
        GeometryDifference::SURFACE);
    GeometryDifference::check("PlanarHalfSpace", new PlanarHalfSpace(0.2, 0.3, 1.9, -0.4), 0);
}

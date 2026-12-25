#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"

#include "support/GeometryDifference.h"
#include "support/SolidInCsg.h"
#include "vsdk/toolkit/environment/geometry/volume/QuadricSurface.h"

static QuadricSurface *
createQuadric(double xx, double yy, double zz, double xy, double xz, double yz, double x,
    double y, double z, double constant)
{
    return new QuadricSurface(
        Vector3Dd(xx, yy, zz), Vector3Dd(xy, xz, yz), Vector3Dd(x, y, z), constant);
}

TEST(VulkanQuadricSurfaceTest, Ellipsoids)
{
    GeometryDifference::check("Ellipsoid", createQuadric(1, 2.25, 4, 0, 0, 0, 0, 0, -4, 0), 0);
    GeometryDifference::check(
        "Rotated ellipsoid", createQuadric(2, 2, 4, 2, 0.5, -0.7, 0, 0.4, -4, 0), 0);
    GeometryDifference::check(
        "Ellipsoid far from its origin", createQuadric(1, 1, 1, 0, 0, 0, -40, 10, -20, 524), 0);
}

TEST(VulkanQuadricSurfaceTest, UnboundedQuadrics)
{
    GeometryDifference::check("Cylinder", createQuadric(0, 1, 1, 0, 0, 0, 0, 0, -1.6, 0.4), 0);
    GeometryDifference::check("Hyperboloid of one sheet",
        createQuadric(1, 1, -0.6, 0, 0, 0, 0, 0, 0, -0.36), 0);
    GeometryDifference::check("Hyperboloid of two sheets",
        createQuadric(1, 1, -0.6, 0, 0, 0, 0, 0, 0, 0.36), 0);
    GeometryDifference::check("Double cone", createQuadric(1, 1, -0.6, 0, 0, 0, 0, 0, 0, 0), 0);
    GeometryDifference::check("Paraboloid", createQuadric(1, 1, 0, 0, 0, 0, 0, 0, -1, 0), 0);
    GeometryDifference::check("Saddle", createQuadric(1, -1, 0, 0, 0, 0, 0, 0, -1, 0), 0);
    GeometryDifference::check("Outside of a sphere",
        createQuadric(-1, -1, -1, 0, 0, 0, 0, 0, 0, 1), 0);
    GeometryDifference::check("Plane", createQuadric(0, 0, 0, 0, 0, 0, 0.2, 0.3, 0.9, -0.3), 0);
}

TEST(VulkanQuadricSurfaceTest, InsideCsg)
{
    SolidInCsg::check("CSG with an ellipsoid", createQuadric(1, 2.25, 4, 0, 0, 0, 0, 0, -4, 0));
    SolidInCsg::check(
        "CSG with a quadric cylinder", createQuadric(0, 1, 1, 0, 0, 0, 0, 0, -1.6, 0.4));
    SolidInCsg::check(
        "CSG with a hyperboloid", createQuadric(1, 1, -0.6, 0, 0, 0, 0, 0, 0, -0.16));
}

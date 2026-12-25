#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"

#include "support/GeometryDifference.h"
#include "support/SolidInCsg.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/volume/Arrow.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/volume/Tube.h"

TEST(VulkanAxialSolidsTest, ClosedCones)
{
    GeometryDifference::check("Cylinder", new Cone(0.8, 0.8, 1.7), 0);
    GeometryDifference::check("Cone", new Cone(0.9, 0.0, 1.5), 0);
    GeometryDifference::check("Inverted cone", new Cone(0.0, 0.7, 1.2), 0);
    GeometryDifference::check("Truncated cone", new Cone(1.1, 0.4, 0.9), 0);
    GeometryDifference::check("Flat cone", new Cone(2.0, 0.3, 0.1), 0);
    GeometryDifference::check("Thin cylinder", new Cone(0.02, 0.02, 3.0), 0);
}

TEST(VulkanAxialSolidsTest, OpenCones)
{
    // Side, bottom and top: every set of parts but the closed one
    for (int parts = 1; parts < 7; parts++) {
        const bool side = (parts & 1) != 0;
        const bool bottom = (parts & 2) != 0;
        const bool top = (parts & 4) != 0;
        GeometryDifference::check("Open truncated cone",
            new Cone(1.1, 0.6, 1.3, side, bottom, top), GeometryDifference::SURFACE);
    }
    GeometryDifference::check("Open cylinder", new Cone(0.7, 0.7, 1.3, true, false, false),
        GeometryDifference::SURFACE);
    GeometryDifference::check("Cone without base", new Cone(0.9, 0.0, 1.3, true, false, false),
        GeometryDifference::SURFACE);
    GeometryDifference::check("Cone without the disk of its apex",
        new Cone(0.9, 0.0, 1.3, true, true, false), 0);
}

TEST(VulkanAxialSolidsTest, Tubes)
{
    GeometryDifference::check("Tube", new Tube(0.5, 0.9, 1.4), 0);
    GeometryDifference::check("Thin tube", new Tube(0.88, 0.9, 1.4), 0);
    GeometryDifference::check("Tube without hole", new Tube(0.0, 0.9, 0.6), 0);
    GeometryDifference::check("Washer", new Tube(0.4, 1.2, 0.0), 0);
}

TEST(VulkanAxialSolidsTest, Arrows)
{
    GeometryDifference::check("Arrow", new Arrow(1.0, 0.6, 0.2, 0.5), GeometryDifference::SURFACE);
    GeometryDifference::check("Arrow with a narrow head", new Arrow(0.6, 1.0, 0.6, 0.3),
        GeometryDifference::SURFACE);
}

TEST(VulkanAxialSolidsTest, InsideCsg)
{
    SolidInCsg::check("CSG with a truncated cone",
        new Cone(1.0, 0.5, 1.4));
    SolidInCsg::check("CSG with a cylinder", new Cone(0.7, 0.7, 1.4));
    SolidInCsg::check("CSG with a tube", new Tube(0.5, 0.9, 1.2));
}

#include <cmath>
#include <gtest/gtest.h>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"

#include "support/GeometryDifference.h"
#include "support/SolidInCsg.h"
#include "vsdk/toolkit/environment/geometry/volume/Prism.h"

static Prism *
createStar(int points, double outerRadius, double innerRadius, double x, double y, double height)
{
    java::ArrayList<Vector2Dd> base;
    for (int i = 0; i < 2 * points; i++) {
        const double angle = java::Math::PI * i / points;
        const double radius = i % 2 == 0 ? outerRadius : innerRadius;
        base.add(Vector2Dd(x + radius * std::cos(angle), y + radius * std::sin(angle)));
    }
    return new Prism(base, height);
}

/** Rectangles with sides along the axes: a comb with `teeth` teeth */
static Prism *
createComb(int teeth, double height)
{
    java::ArrayList<Vector2Dd> base;
    const double step = 2.0 / (2 * teeth - 1);
    base.add(Vector2Dd(-1.0, -0.6));
    base.add(Vector2Dd(1.0, -0.6));
    for (int i = 0; i < teeth; i++) {
        const double right = 1.0 - 2 * i * step;
        base.add(Vector2Dd(right, 0.7));
        base.add(Vector2Dd(right - step, 0.7));
        if (i < teeth - 1) {
            base.add(Vector2Dd(right - step, -0.3));
            base.add(Vector2Dd(right - 2 * step, -0.3));
        }
    }
    return new Prism(base, height);
}

TEST(VulkanPrismTest, ConvexBases)
{
    GeometryDifference::check("Triangular prism", new Prism(3, 1.1, 0.8), 0);
    GeometryDifference::check("Square prism", new Prism(4, 1.0, 1.4), 0);
    GeometryDifference::check("Prism of 100 sides", new Prism(100, 1.0, 1.0), 0);
}

TEST(VulkanPrismTest, ConcaveBases)
{
    GeometryDifference::check("Star", createStar(5, 1.0, 0.42, 0.0, 0.0, 0.6), 0);
    GeometryDifference::check("Star off center", createStar(7, 1.0, 0.3, 5.0, -3.0, 0.6), 0);
    GeometryDifference::check("Comb", createComb(6, 0.9), 0);
}

TEST(VulkanPrismTest, InsideCsg)
{
    SolidInCsg::check("CSG with a square prism", new Prism(4, 1.0, 1.4));
    SolidInCsg::check("CSG with a star", createStar(5, 1.1, 0.5, 0.0, 0.0, 1.2));
    SolidInCsg::check("CSG with a comb", createComb(4, 1.2));
}

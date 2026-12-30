#include <cmath>
#include <memory>
#include <gtest/gtest.h>
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/volume/Torus.h"

/*
Exercises the intersection of rays with a torus (whose axis is the Z axis),
specially the rejection of roots of the intersection equation that do not
belong to the surface.
C++ counterpart of Java's `TorusTest`.
*/
static const double EPS = 1.0e-6;

TEST(TorusTest, given_rayAlongTheAxisOfATube_when_intersected_then_hitsTheNearestSurface)
{
    // 1. Arrange
    Torus torus(1.0, 0.25);
    Ray ray(Vector3Dd(1, 0, 5), Vector3Dd(0, 0, -1));

    // Action
    std::unique_ptr<Ray> hit(torus.doIntersectionFirstHit(ray));

    // Assert
    ASSERT_NE(nullptr, hit);
    EXPECT_NEAR(4.75, hit->getT(), EPS);
}

TEST(TorusTest, given_rayThroughTheHole_when_intersected_then_missesTheTorus)
{
    // 1. Arrange
    Torus torus(1.0, 0.25);
    Ray ray(Vector3Dd(0, 0, 5), Vector3Dd(0, 0, -1));

    // Action
    std::unique_ptr<Ray> hit(torus.doIntersectionFirstHit(ray));

    // Assert
    EXPECT_EQ(nullptr, hit);
}

TEST(TorusTest, given_veryDistantOrigin_when_intersected_then_hitsTheOuterEquator)
{
    // 1. Arrange
    Torus torus(1.0, 0.25);
    Ray ray(Vector3Dd(1000, 0, 0), Vector3Dd(-1, 0, 0));

    // Action
    std::unique_ptr<Ray> hit(torus.doIntersectionFirstHit(ray));

    // Assert
    ASSERT_NE(nullptr, hit);
    EXPECT_NEAR(998.75, hit->getT(), 1.0e-4);
}

TEST(TorusTest, given_rayPassingNearTheTorusButNotTouchingIt_when_intersected_then_missesIt)
{
    // 1. Arrange
    // Ray found by a rotate gizmo, for which the quartic solver
    // gives a real root (t = 11.26) whose point is far from the torus
    Torus torus(1.0132456102380434, 0.07599342076785325);
    Ray ray(Vector3Dd(-1.9999999999999996, -3.0, 2.5000000000000004),
        Vector3Dd(0.3958157631719224, 0.7164180056829774, -0.5745216469010146));

    // Action
    std::unique_ptr<Ray> hit(torus.doIntersectionFirstHit(ray));

    // Assert
    EXPECT_EQ(nullptr, hit);
}

TEST(TorusTest, given_rayTouchingTheTube_when_intersected_then_hitPointIsOnTheSurface)
{
    // 1. Arrange
    Torus torus(2.0, 0.5);
    Vector3Dd direction = Vector3Dd(0.3, 0.2, -1).normalized();
    Vector3Dd target(0, 2.0, 0.5);
    Ray ray(target.subtract(direction.multiply(7)), direction);

    // Action
    std::unique_ptr<Ray> hit(torus.doIntersectionFirstHit(ray));

    // Assert
    ASSERT_NE(nullptr, hit);
    Vector3Dd point = ray.getOrigin().add(direction.multiply(hit->getT()));
    double distanceToCircle =
        std::hypot(std::hypot(point.x(), point.y()) - 2.0, point.z());
    EXPECT_NEAR(0.5, distanceToCircle, EPS);
    EXPECT_LE(hit->getT(), 7.0 + EPS);
}

// C++ only: Java's `Torus` gives neither texture coordinates nor a tangent
TEST(TorusTest, given_aHit_when_theTextureCoordinatesAreAsked_then_areTheTwoAngles)
{
    // 1. Arrange
    // Hits on the outer side and over the ring
    Torus torus(2, 0.5);
    RayHit outer(RayHit::DETAIL_ALL, false);
    RayHit over(RayHit::DETAIL_ALL, false);

    // Action
    const bool isOuterHit = torus.doIntersectionFirstHit(Ray(Vector3Dd(5, 0, 0), Vector3Dd(-1, 0, 0)), &outer);
    const bool isOverHit = torus.doIntersectionFirstHit(Ray(Vector3Dd(0, 2, 5), Vector3Dd(0, 0, -1)), &over);

    // Assert
    ASSERT_TRUE(isOuterHit && isOverHit);
    EXPECT_NEAR(0.5, outer.getU(), 1e-6);
    EXPECT_NEAR(0.5, outer.getV(), 1e-6);
    EXPECT_NEAR(0, outer.getTangent().subtract(Vector3Dd(0, 1, 0)).length(), 1e-6);
    EXPECT_NEAR(0.75, over.getU(), 1e-6);
    EXPECT_NEAR(0.75, over.getV(), 1e-6);
    EXPECT_NEAR(0, over.getTangent().subtract(Vector3Dd(-1, 0, 0)).length(), 1e-6);
}

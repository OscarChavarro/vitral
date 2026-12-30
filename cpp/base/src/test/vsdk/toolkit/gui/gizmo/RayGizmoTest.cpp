#include <gtest/gtest.h>

#include <cmath>

#include "java/lang/RuntimeException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/element/Intersection.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/volume/Arrow.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/gui/gizmo/InputGizmo.h"
#include "vsdk/toolkit/gui/gizmo/RayGizmo.h"

/**
Exercises the state of a `RayGizmo`: the ray given by its source, the
reflections computed with the intersection callback, and the scene that
represents them.

C++ counterpart of Java's `RayGizmoTest`.
*/

namespace {

const double EPS = 1.0e-9;

/**
Intersection with a corridor between the planes z = 0 and z = 2, which ends
at x = 4.
*/
Intersection* hitCorridor(const Ray& ray)
{
    Vector3Dd o = ray.getOrigin();
    Vector3Dd d = ray.getDirection();

    if ( std::fabs(d.z()) < EPS ) {
        return nullptr;
    }
    double t = d.z() < 0 ? -o.z() / d.z() : (2 - o.z()) / d.z();
    Vector3Dd p = o.add(d.multiply(t));

    if ( p.x() > 4 ) {
        return nullptr;
    }
    return new Intersection(t, p, Vector3Dd(0, 0, d.z() < 0 ? 1 : -1));
}

/// An intersection whose normal is not known
Intersection* hitWithoutNormal(const Ray& ray)
{
    return new Intersection(1, ray.getOrigin(), Vector3Dd(0, 0, 0));
}

/// Number of rays of the gizmo after giving it one that bounces in the corridor
int countRays(RayGizmo& gizmo)
{
    gizmo.setRay(Ray(Vector3Dd(0, 0, 1), Vector3Dd(1, 0, -1)), 0.0);
    return (int)gizmo.acquireSnapshot()->getRays().size();
}

double colorDistance(const SimpleBody* body, const ColorRgb& color)
{
    return body->getMaterial()->getDiffuse().distance(color);
}

} // namespace

TEST(RayGizmoTest, given_aNewGizmo_when_reading_then_pointsUpFromTheOrigin)
{
    // Action
    RayGizmo gizmo(nullptr, 3);

    // Assert
    EXPECT_NEAR(gizmo.getPosition().length(), 0.0, EPS);
    EXPECT_NEAR(gizmo.getDirection().distance(Vector3Dd(0, 0, 1)), 0.0, EPS);
    EXPECT_NEAR(gizmo.getRotationAngleInRadians(), 0.0, EPS);
    EXPECT_EQ(gizmo.getMaxNumOfReflections(), 3);
    EXPECT_TRUE(gizmo.isVisible());
    EXPECT_EQ(gizmo.acquireSnapshot(), nullptr);
    EXPECT_EQ(gizmo.getCurrentSnapshot(), nullptr);
    EXPECT_EQ(gizmo.getBody()->getGeometry(), gizmo.getArrow());
}

TEST(RayGizmoTest, given_aRay_when_set_then_isAppliedWhenTheSnapshotIsAcquired)
{
    // 1. Arrange
    RayGizmo gizmo(nullptr, 0);

    gizmo.setVisible(false);

    // Action
    gizmo.setRay(Ray(Vector3Dd(1, 2, 3), Vector3Dd(0, 1, 0)), 0.75);
    Vector3Dd positionBefore = gizmo.getPosition();
    bool hadSnapshot = gizmo.acquireSnapshot() != nullptr;

    // Assert
    EXPECT_TRUE(gizmo.isVisible());
    EXPECT_NEAR(positionBefore.length(), 0.0, EPS);
    EXPECT_TRUE(hadSnapshot);
    EXPECT_NE(gizmo.getCurrentSnapshot(), nullptr);
    EXPECT_NEAR(gizmo.getPosition().distance(Vector3Dd(1, 2, 3)), 0.0, EPS);
    EXPECT_NEAR(gizmo.getDirection().distance(Vector3Dd(0, 1, 0)), 0.0, EPS);
    EXPECT_NEAR(gizmo.getRotationAngleInRadians(), 0.75, EPS);
    // x, y, z, yaw and pitch
    EXPECT_NEAR(gizmo.getInputGizmo()->getValue(2), 3.0, EPS);
    EXPECT_NEAR(gizmo.getInputGizmo()->getValue(3), 90.0, EPS);
    EXPECT_NEAR(gizmo.getInputGizmo()->getValue(4), 0.0, EPS);
    // The snapshot is given once
    EXPECT_EQ(gizmo.acquireSnapshot(), nullptr);
}

TEST(RayGizmoTest, given_severalDirections_when_applied_then_theArrowPointsToThem)
{
    // 1. Arrange
    const Vector3Dd directions[] = {
        Vector3Dd(0, 0, 1), Vector3Dd(0, 0, -1), Vector3Dd(1, 0, 0),
        Vector3Dd(0.6, 0, 0.8), Vector3Dd(-0.48, 0.6, -0.64)
    };

    for ( int i = 0; i < 5; i++ ) {
        RayGizmo gizmo(nullptr, 0);

        // Action
        gizmo.setRay(Ray(Vector3Dd(0, 0, 0), directions[i]), 0.0);
        gizmo.acquireSnapshot();
        Vector3Dd arrow = gizmo.getBody()->getRotation().multiply(Vector3Dd(0, 0, 1));
        Vector3Dd back = gizmo.getBody()->getRotationInverse().multiply(directions[i]);

        // Assert
        EXPECT_NEAR(arrow.distance(directions[i]), 0.0, 1.0e-6) << i;
        EXPECT_NEAR(back.distance(Vector3Dd(0, 0, 1)), 0.0, 1.0e-6) << i;
    }
}

TEST(RayGizmoTest, given_aMaximumOfReflections_when_aRayBounces_then_itStopsThereOrWhenItMisses)
{
    // 1. Arrange
    // (the third ray leaves the corridor)
    RayGizmo gizmo(&hitCorridor, 0);

    // Action
    int withoutReflections = countRays(gizmo);
    gizmo.setMaxNumOfReflections(1);
    int withOne = countRays(gizmo);
    gizmo.setMaxNumOfReflections(10);
    int withMany = countRays(gizmo);
    gizmo.setMaxNumOfReflections(-5);

    // Assert
    EXPECT_EQ(withoutReflections, 1);
    EXPECT_EQ(withOne, 2);
    EXPECT_EQ(withMany, 3);
    EXPECT_EQ(gizmo.getMaxNumOfReflections(), 0);
}

TEST(RayGizmoTest, given_aHitWithoutNormal_when_reflecting_then_thereIsNoReflectedRay)
{
    // 1. Arrange
    RayGizmo gizmo(&hitWithoutNormal, 5);

    // Action
    int rays = countRays(gizmo);

    // Assert
    EXPECT_EQ(rays, 1);
}

TEST(RayGizmoTest, given_aBouncingRay_when_reflected_then_theAngleIsKept)
{
    // 1. Arrange
    RayGizmo gizmo(&hitCorridor, 1);
    double half = std::sqrt(0.5);

    // Action
    countRays(gizmo);
    Ray reflected = gizmo.getCurrentSnapshot()->getRays().get(1);

    // Assert
    // (it hits the floor at (1, 0, 0))
    EXPECT_NEAR(reflected.getOrigin().distance(Vector3Dd(1, 0, 0)), 0.0, 1.0e-3);
    EXPECT_NEAR(reflected.getDirection().normalized().distance(Vector3Dd(half, 0, half)), 0.0, EPS);
}

TEST(RayGizmoTest, given_noSnapshot_when_buildingTheScene_then_onlyTheCurrentRayIsShown)
{
    // 1. Arrange
    RayGizmo gizmo(nullptr, 0);

    // Action
    SimpleScene* scene = gizmo.buildScene();

    // Assert
    EXPECT_EQ(scene->getSimpleBodies().size(), 1);
    EXPECT_NEAR(scene->getSimpleBodies().get(0)->getPosition().length(), 0.0, EPS);
    EXPECT_NEAR(colorDistance(scene->getSimpleBodies().get(0), RayGizmo::DEFAULT_RAY_COLOR), 0.0, EPS);
    delete scene;
}

TEST(RayGizmoTest, given_aRayThatMisses_when_buildingTheScene_then_threeDotsContinueIt)
{
    // 1. Arrange
    RayGizmo gizmo(nullptr, 0);

    gizmo.setSourceRayColor(ColorRgb(0, 1, 0));
    gizmo.setRay(Ray(Vector3Dd(0, 0, 1), Vector3Dd(0, 0, 1)), 0.0);
    gizmo.acquireSnapshot();

    // Action
    SimpleScene* scene = gizmo.buildScene();

    // Assert
    // (without a camera the ray has a length of 8, twice the one of the
    // normals, and the dots are at each quarter of it)
    EXPECT_NEAR(gizmo.getSourceRayColor().g(), 1.0, EPS);
    EXPECT_EQ(scene->getSimpleBodies().size(), 4);
    for ( int i = 1; i <= 3; i++ ) {
        Vector3Dd dot = scene->getSimpleBodies().get(i)->getPosition();
        EXPECT_NEAR(dot.distance(Vector3Dd(0, 0, 1 + 8 + 2 * i)), 0.0, EPS) << i;
        EXPECT_NEAR(colorDistance(scene->getSimpleBodies().get(i), ColorRgb(0, 1, 0)), 0.0, EPS) << i;
    }
    delete scene;
}

TEST(RayGizmoTest, given_aBouncingRay_when_buildingTheScene_then_eachHitHasItsNormalAndTheLastRayItsDots)
{
    // 1. Arrange
    RayGizmo gizmo(&hitCorridor, 10);
    ColorRgb red(1, 0, 0);
    ColorRgb green(0, 1, 0);
    ColorRgb blue(0, 0, 1);
    ColorRgb white(1, 1, 1);
    java::ArrayList<ColorRgb> normalColors;
    java::ArrayList<ColorRgb> reflectedColors;

    normalColors.add(red);
    normalColors.add(green);
    reflectedColors.add(blue);
    reflectedColors.add(white);
    gizmo.setNormalRayColors(normalColors);
    gizmo.setReflectedRayColors(reflectedColors);
    countRays(gizmo);

    // Action
    SimpleScene* scene = gizmo.buildScene();
    java::ArrayList<SimpleBody*> bodies = scene->getSimpleBodies();

    // Assert
    // Source ray and normal, first reflection and normal, second
    // reflection and its three dots
    EXPECT_EQ(bodies.size(), 8);
    EXPECT_NEAR(colorDistance(bodies.get(0), RayGizmo::DEFAULT_RAY_COLOR), 0.0, EPS);
    EXPECT_NEAR(colorDistance(bodies.get(1), red), 0.0, EPS);
    EXPECT_NEAR(bodies.get(1)->getPosition().distance(Vector3Dd(1, 0, 0)), 0.0, 1.0e-6);
    EXPECT_NEAR(colorDistance(bodies.get(2), blue), 0.0, EPS);
    EXPECT_NEAR(colorDistance(bodies.get(3), green), 0.0, EPS);
    EXPECT_NEAR(bodies.get(3)->getPosition().distance(Vector3Dd(3, 0, 2)), 0.0, 1.0e-3);
    for ( int i = 4; i < 8; i++ ) {
        EXPECT_NEAR(colorDistance(bodies.get(i), white), 0.0, EPS) << i;
    }
    delete scene;
}

TEST(RayGizmoTest, given_rayColors_when_set_then_theyAreKept)
{
    // 1. Arrange
    RayGizmo gizmo(nullptr, 0);
    java::ArrayList<ColorRgb> colors;

    colors.add(ColorRgb(0.25, 0.5, 0.75));
    double defaultDistance = gizmo.getNormalRayColors().get(0).distance(RayGizmo::DEFAULT_NORMAL_COLOR);

    // Action
    gizmo.setNormalRayColors(colors);
    gizmo.setReflectedRayColors(colors);
    gizmo.setRefractedRayColors(colors);

    // Assert
    EXPECT_NEAR(defaultDistance, 0.0, EPS);
    EXPECT_NEAR(gizmo.getNormalRayColors().get(0).distance(colors.get(0)), 0.0, EPS);
    EXPECT_NEAR(gizmo.getReflectedRayColors().get(0).distance(colors.get(0)), 0.0, EPS);
    EXPECT_NEAR(gizmo.getRefractedRayColors().get(0).distance(colors.get(0)), 0.0, EPS);
}

TEST(RayGizmoTest, given_recentData_when_updated_then_theGizmoIsStillVisible)
{
    // 1. Arrange
    RayGizmo gizmo(nullptr, 0);

    gizmo.setDisableAfterElapsedSeconds(3600.0);
    gizmo.setRay(Ray(Vector3Dd(0, 0, 0), Vector3Dd(1, 0, 0)), 0.0);

    // Action
    gizmo.update();

    // Assert
    EXPECT_TRUE(gizmo.isVisible());
    EXPECT_NEAR(gizmo.getDisableAfterElapsedSeconds(), 3600.0, 0.0);
    EXPECT_EQ(gizmo.getPreviousDataTime(), gizmo.getLastDataTime());
}

TEST(RayGizmoTest, given_anOrthogonalCamera_when_measuringTheNormals_then_theyAreAFifthOfTheVisibleHeight)
{
    // 1. Arrange
    Camera camera;

    camera.updateViewportResize(400, 400);
    camera.setProjectionMode(Camera::PROJECTION_MODE_ORTHOGONAL);
    camera.setOrthogonalZoom(0.25);

    // Action
    double length = RayGizmo::calculateVisibleNormalLength(&camera, Vector3Dd(3, 4, 5));

    // Assert
    // (the visible height is 2 / zoom)
    EXPECT_NEAR(length, 8.0 * 0.2, EPS);
}

TEST(RayGizmoTest, given_theRollIndicator_when_built_then_isAFinWithAUnitNormalAcrossItsPlane)
{
    // Action
    RayGizmo::RollIndicatorMesh mesh = RayGizmo::buildRollIndicatorMesh();
    const float* p = mesh.getPositions();
    const float* n = mesh.getNormals();
    Vector3Dd tip(p[0], p[1], p[2]);
    Vector3Dd left(p[3], p[4], p[5]);
    Vector3Dd right(p[6], p[7], p[8]);

    // Assert
    // The tip is over the X axis, farther and higher than the symmetric base
    EXPECT_NEAR(tip.y(), 0.0, EPS);
    EXPECT_GT(tip.x(), left.x());
    EXPECT_GT(tip.z(), left.z());
    EXPECT_NEAR(left.y(), -right.y(), EPS);
    for ( int i = 0; i < 3; i++ ) {
        Vector3Dd normal(n[3 * i], n[3 * i + 1], n[3 * i + 2]);
        EXPECT_NEAR(normal.length(), 1.0, 1.0e-6);
        EXPECT_NEAR(normal.dotProduct(left.subtract(tip)), 0.0, 1.0e-6);
        EXPECT_NEAR(normal.dotProduct(right.subtract(tip)), 0.0, 1.0e-6);
    }
}

TEST(RayGizmoTest, given_differentNumbersOfRaysAndIntersections_when_creatingASnapshot_then_isRejected)
{
    // 1. Arrange
    java::ArrayList<Ray> rays;
    java::ArrayList<Intersection*> intersections;

    rays.add(Ray(Vector3Dd(0, 0, 0), Vector3Dd(0, 0, 1)));

    // Action / Assert
    EXPECT_THROW(RayGizmo::RaySnapshot(0.0, rays, intersections), java::RuntimeException);
}

/// C++ only: snapshots are values that own copies of their intersections
TEST(RayGizmoTest, given_aSnapshot_when_copiedOrAssigned_then_itsIntersectionsAreCopies)
{
    // 1. Arrange
    java::ArrayList<Ray> rays;
    java::ArrayList<Intersection*> intersections;
    Intersection hit(2.5, Vector3Dd(1, 2, 3), Vector3Dd(0, 1, 0));

    rays.add(Ray(Vector3Dd(0, 0, 0), Vector3Dd(0, 0, 1)));
    rays.add(Ray(Vector3Dd(1, 2, 3), Vector3Dd(1, 0, 0)));
    intersections.add(&hit);
    intersections.add(nullptr);
    RayGizmo::RaySnapshot original(0.5, rays, intersections);
    RayGizmo::RaySnapshot empty;
    RayGizmo::RaySnapshot assigned;

    // Action
    RayGizmo::RaySnapshot copy(original);
    assigned = original;
    const RayGizmo::RaySnapshot& self = assigned;
    assigned = self;
    original.clear();

    // Assert
    EXPECT_EQ(empty.getRays().size(), 0);
    EXPECT_EQ(original.getRays().size(), 0);
    const RayGizmo::RaySnapshot* const snapshots[] = {&copy, &assigned};
    for ( const RayGizmo::RaySnapshot* s : snapshots ) {
        EXPECT_EQ(s->getRotationAngleInRadians(), 0.5);
        ASSERT_EQ(s->getRays().size(), 2);
        ASSERT_EQ(s->getIntersections().size(), 2);
        ASSERT_NE(s->getIntersections().get(0), nullptr);
        EXPECT_NE(s->getIntersections().get(0), &hit);
        EXPECT_EQ(s->getIntersections().get(0)->getT(), 2.5);
        EXPECT_TRUE(s->getIntersections().get(0)->getPoint().equals(Vector3Dd(1, 2, 3)));
        EXPECT_EQ(s->getIntersections().get(1), nullptr);
    }
}

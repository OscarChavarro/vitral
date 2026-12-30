#include <gtest/gtest.h>
#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "java/util/Random.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"

static const double TOLERANCE = 1e-9;

static Vector3Dd randomPoint(java::Random& random, double extent)
{
    const double x = (2 * random.nextDouble() - 1) * extent;
    const double y = (2 * random.nextDouble() - 1) * extent;
    const double z = (2 * random.nextDouble() - 1) * extent;
    return Vector3Dd(x, y, z);
}

/**
The three rules of a signed distance, against the analytic queries of the body:
its sign, that no ray reaches the surface before the distance, and that it
changes no more than the point does
*/
static void expectSignedDistance(const SimpleBody& body, double extent)
{
    java::Random random(17);
    int hits = 0;
    for ( int i = 0; i < 3000; i++ ) {
        const Vector3Dd p = randomPoint(random, extent);
        const Vector3Dd q = randomPoint(random, extent);
        const double distance = body.signedDistance(p);
        const GeometryContainment side = body.classifyPoint(p, 0);
        if ( side == GeometryContainment::Inside ) {
            EXPECT_LE(distance, TOLERANCE);
        }
        else if ( side == GeometryContainment::Outside ) {
            EXPECT_GE(distance, -TOLERANCE);
        }
        EXPECT_LE(java::Math::abs(distance - body.signedDistance(q)), p.subtract(q).length() + TOLERANCE);

        RayHit hit(RayHit::DETAIL_NONE, false);
        if ( body.doIntersectionFirstHit(Ray(p, q.subtract(p)), &hit) ) {
            hits++;
            EXPECT_LE(java::Math::abs(distance), hit.getHitDistance() + TOLERANCE);
        }
    }
    EXPECT_GT(hits, 100);
}

TEST(SignedDistanceTest, given_sphereAndHalfSpaces_when_measuring_then_distanceIsExact)
{
    // 1. Arrange
    const Sphere sphere(2);
    const PlanarHalfSpace halfSpace(0, 0, 2, -4); // z <= 2, with a normal that is not a unit
    const InfinitePlane plane(0, 0, 2, -4);
    const Vector3Dd point(3, 0, 4);

    // Action
    const double outside = sphere.signedDistance(point);
    const double center = sphere.signedDistance(Vector3Dd());
    const double above = halfSpace.signedDistance(point);
    const double below = halfSpace.signedDistance(Vector3Dd(7, 7, -1));

    // Assert
    EXPECT_EQ(SignedDistanceQuality::Exact, sphere.getSignedDistanceQuality());
    EXPECT_EQ(SignedDistanceQuality::Exact, halfSpace.getSignedDistanceQuality());
    EXPECT_EQ(SignedDistanceQuality::Exact, plane.getSignedDistanceQuality());
    EXPECT_DOUBLE_EQ(3, outside);
    EXPECT_DOUBLE_EQ(-2, center);
    EXPECT_DOUBLE_EQ(2, above);
    EXPECT_DOUBLE_EQ(-3, below);
    EXPECT_DOUBLE_EQ(above, plane.signedDistance(point));
}

TEST(SignedDistanceTest, given_degenerateGeometry_when_asked_then_itHasNoDistance)
{
    // 1. Arrange
    const InfinitePlane plane(0, 0, 0, 1);
    SimpleBody empty;
    SimpleBody flat;
    SimpleBody open;
    flat.setGeometry(new Sphere(1));
    flat.setScale(Vector3Dd(1, 1, 0));
    open.setGeometry(new Cone(1, 1, 1, true, false, false));

    // Assert
    EXPECT_EQ(SignedDistanceQuality::Unsupported, plane.getSignedDistanceQuality());
    EXPECT_EQ(SignedDistanceQuality::Unsupported, empty.getSignedDistanceQuality());
    EXPECT_TRUE(java::Double::isNaN(empty.signedDistance(Vector3Dd())));
    EXPECT_EQ(SignedDistanceQuality::Unsupported, flat.getSignedDistanceQuality());
    EXPECT_TRUE(java::Double::isNaN(flat.signedDistance(Vector3Dd())));
    EXPECT_EQ(SignedDistanceQuality::Unsupported, open.getSignedDistanceQuality());
}

TEST(SignedDistanceTest, given_placedBodies_when_measuring_then_distanceNeverExceedsTheRealOne)
{
    // 1. Arrange
    const Matrix4x4d rotation = Matrix4x4d().eulerAnglesRotation(0.4, -0.7, 1.1);
    SimpleBody moved;
    SimpleBody uniform;
    SimpleBody ellipsoid;
    SimpleBody halfSpace;
    moved.setGeometry(new Sphere(1.5));
    moved.setPosition(Vector3Dd(1, -0.5, 0.25));
    uniform.setGeometry(new Sphere(1));
    uniform.setScale(Vector3Dd(2, 2, 2));
    uniform.setRotation(rotation);
    ellipsoid.setGeometry(new Sphere(1));
    ellipsoid.setPosition(Vector3Dd(0.5, 0.5, 0));
    ellipsoid.setScale(Vector3Dd(0.5, 1, 3));
    ellipsoid.setRotation(rotation);
    halfSpace.setGeometry(new PlanarHalfSpace(1, 2, -1, 0.5));
    halfSpace.setPosition(Vector3Dd(0, 1, 0));
    halfSpace.setScale(Vector3Dd(1, 2, 1));
    halfSpace.setRotation(rotation);

    // Assert
    EXPECT_EQ(SignedDistanceQuality::Exact, moved.getSignedDistanceQuality());
    EXPECT_EQ(SignedDistanceQuality::Exact, uniform.getSignedDistanceQuality());
    EXPECT_NEAR(3, uniform.signedDistance(Vector3Dd(0, 3, 4)), TOLERANCE);
    EXPECT_EQ(SignedDistanceQuality::Bound, ellipsoid.getSignedDistanceQuality());
    EXPECT_EQ(SignedDistanceQuality::Bound, halfSpace.getSignedDistanceQuality());
    expectSignedDistance(moved, 4);
    expectSignedDistance(uniform, 5);
    expectSignedDistance(ellipsoid, 5);
    expectSignedDistance(halfSpace, 5);
}

TEST(SignedDistanceTest, given_affinePlacement_when_measuring_then_distanceNeverExceedsTheRealOne)
{
    // 1. Arrange
    Matrix4x4d shear = Matrix4x4d::identityMatrix().withVal(0, 1, 1.5).withVal(2, 2, 0.5).withVal(0, 3, 0.7);
    Matrix4x4d similar = Matrix4x4d().translation(Vector3Dd(1, 0, 0)).multiply(
        Matrix4x4d().eulerAnglesRotation(0.4, -0.7, 1.1)).multiply(Matrix4x4d().scale(Vector3Dd(2, 2, 2)));
    SimpleBody sheared;
    SimpleBody rigid;
    sheared.setGeometry(new Sphere(1.2));
    rigid.setGeometry(new Sphere(1.2));

    // Action
    const AffinePlacementStatus shearStatus = sheared.setAffinePlacement(shear, shear.inverse());
    const AffinePlacementStatus similarStatus = rigid.setAffinePlacement(similar, similar.inverse());

    // Assert
    ASSERT_EQ(AffinePlacementStatus::Valid, shearStatus);
    ASSERT_EQ(AffinePlacementStatus::Valid, similarStatus);
    EXPECT_EQ(SignedDistanceQuality::Bound, sheared.getSignedDistanceQuality());
    EXPECT_EQ(SignedDistanceQuality::Exact, rigid.getSignedDistanceQuality());
    EXPECT_NEAR(-2.4, rigid.signedDistance(Vector3Dd(1, 0, 0)), TOLERANCE);
    expectSignedDistance(sheared, 4);
    expectSignedDistance(rigid, 5);
}

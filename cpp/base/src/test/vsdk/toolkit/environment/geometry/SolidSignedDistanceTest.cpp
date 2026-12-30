#include <gtest/gtest.h>
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "java/util/Random.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/volume/Arrow.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/volume/HeightFieldSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/Prism.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/geometry/volume/Torus.h"
#include "vsdk/toolkit/environment/geometry/volume/Tube.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBody.h"

static const double TOLERANCE = 1e-7;

static Vector3Dd randomPoint(java::Random& random, double extent)
{
    const double x = (2 * random.nextDouble() - 1) * extent;
    const double y = (2 * random.nextDouble() - 1) * extent;
    const double z = (2 * random.nextDouble() - 1) * extent;
    return Vector3Dd(x, y, z);
}

static SimpleBody* newBody(Geometry* geometry, const Vector3Dd& position)
{
    SimpleBody* body = new SimpleBody();
    body->setGeometry(geometry);
    body->setPosition(position);
    return body;
}

/**
The distance of a body against its rays and itself:
- it is zero where a ray that starts outside hits the body;
- it changes no more than the point does, so it never exceeds the real one;
- when it is exact, following its gradient for that distance ends at the
  surface: there is a point of it that near;
- when it is convex, its value between two points is under their line.
*/
static void expectDistanceOfBody(const SimpleBody& body, const Vector3Dd& center, double extent, bool convex)
{
    const bool exact = body.getSignedDistanceQuality() == SignedDistanceQuality::Exact;
    java::Random random(23);
    int hits = 0;
    int inside = 0;
    int landed = 0;
    ASSERT_NE(SignedDistanceQuality::Unsupported, body.getSignedDistanceQuality());
    EXPECT_EQ(convex, body.isSignedDistanceConvex());
    for ( int i = 0; i < 3000; i++ ) {
        const Vector3Dd p = center.add(randomPoint(random, extent));
        const Vector3Dd q = center.add(randomPoint(random, extent));
        const double atP = body.signedDistance(p);
        const double atQ = body.signedDistance(q);
        inside += atP < 0 ? 1 : 0;
        EXPECT_LE(java::Math::abs(atP - atQ), p.subtract(q).length() + TOLERANCE);
        if ( convex ) {
            EXPECT_LE(body.signedDistance(p.add(q).multiply(0.5)), 0.5 * (atP + atQ) + TOLERANCE);
        }

        RayHit hit(RayHit::DETAIL_NONE, false);
        const Ray ray(p, q.subtract(p));
        if ( atP > 0 && body.doIntersectionFirstHit(ray, &hit) ) {
            hits++;
            EXPECT_NEAR(0, body.signedDistance(p.add(ray.getDirection().multiply(hit.getHitDistance()))), TOLERANCE);
            EXPECT_LE(atP, hit.getHitDistance() + TOLERANCE);
        }

        const double h = 1e-6;
        const Vector3Dd gradient(
            (body.signedDistance(p.add(Vector3Dd(h, 0, 0))) - body.signedDistance(p.subtract(Vector3Dd(h, 0, 0)))) / (2 * h),
            (body.signedDistance(p.add(Vector3Dd(0, h, 0))) - body.signedDistance(p.subtract(Vector3Dd(0, h, 0)))) / (2 * h),
            (body.signedDistance(p.add(Vector3Dd(0, 0, h))) - body.signedDistance(p.subtract(Vector3Dd(0, 0, h)))) / (2 * h));
        landed += java::Math::abs(body.signedDistance(p.subtract(gradient.multiply(atP)))) < 1e-5 ? 1 : 0;
    }
    EXPECT_GT(hits, 100);
    EXPECT_GT(inside, 10);
    if ( exact ) {
        EXPECT_GT(landed, 2990); // All but those with two nearest points
    }
}

static void expectDistance(Geometry* geometry, const Vector3Dd& center, double extent, SignedDistanceQuality quality,
    bool convex)
{
    SimpleBody placed;
    SimpleBody body;
    placed.setGeometryReference(geometry);
    placed.setPosition(Vector3Dd(0.4, 0.1, -0.3));
    placed.setScale(Vector3Dd(0.6, 1.5, 0.9));
    body.setGeometry(geometry);
    EXPECT_EQ(quality, geometry->getSignedDistanceQuality());
    {
        SCOPED_TRACE("alone");
        expectDistanceOfBody(body, center, extent, convex);
    }
    {
        SCOPED_TRACE("placed");
        EXPECT_EQ(SignedDistanceQuality::Bound, placed.getSignedDistanceQuality());
        expectDistanceOfBody(placed, center, extent, convex);
    }
}

TEST(SolidSignedDistanceTest, given_boxesAndTubes_when_measuring_then_distanceIsExact)
{
    expectDistance(new Box(Vector3Dd(-0.4, -0.7, 0.1), Vector3Dd(0.9, 0.5, 1.2)), Vector3Dd(), 2,
        SignedDistanceQuality::Exact, true);
    expectDistance(new Tube(0.5, 0.9, 1.1), Vector3Dd(), 2, SignedDistanceQuality::Exact, false);
    expectDistance(new Tube(0, 0.9, 1.1), Vector3Dd(), 2, SignedDistanceQuality::Exact, true);
}

TEST(SolidSignedDistanceTest, given_closedCones_when_measuring_then_distanceIsExact)
{
    expectDistance(new Cone(0.9, 0.9, 1.1), Vector3Dd(), 2, SignedDistanceQuality::Exact, true);
    expectDistance(new Cone(0.9, 0, 1.4), Vector3Dd(), 2, SignedDistanceQuality::Exact, true);
    expectDistance(new Cone(0, 0.8, 1.4), Vector3Dd(), 2, SignedDistanceQuality::Exact, true);
    expectDistance(new Cone(0.4, 0.9, 1.1), Vector3Dd(), 2, SignedDistanceQuality::Exact, true);
}

TEST(SolidSignedDistanceTest, given_toriAndArrows_when_measuring_then_distanceIsExact)
{
    expectDistance(new Torus(1, 0.4), Vector3Dd(), 2, SignedDistanceQuality::Exact, false);
    expectDistance(new Torus(0.4, 0.7), Vector3Dd(), 2, SignedDistanceQuality::Bound, false);
    expectDistance(new Arrow(0.9, 0.7, 0.3, 0.7), Vector3Dd(), 2, SignedDistanceQuality::Exact, false);
    expectDistance(new Arrow(0.9, 0.7, 0.6, 0.4), Vector3Dd(), 2, SignedDistanceQuality::Exact, false);
}

TEST(SolidSignedDistanceTest, given_prisms_when_measuring_then_distanceIsExact)
{
    // 1. Arrange
    java::ArrayList<Vector2Dd> notched;
    java::ArrayList<Vector2Dd> square;
    square.add(Vector2Dd(-0.8, -0.8));
    square.add(Vector2Dd(0.8, -0.8));
    square.add(Vector2Dd(0.8, 0.8));
    square.add(Vector2Dd(-0.8, 0.8));
    notched.add(Vector2Dd(-0.8, -0.8));
    notched.add(Vector2Dd(0.8, -0.8));
    notched.add(Vector2Dd(0.8, 0.8));
    notched.add(Vector2Dd(0, -0.3));
    notched.add(Vector2Dd(-0.8, 0.8));

    // Assert
    expectDistance(new Prism(square, 1.2), Vector3Dd(), 2, SignedDistanceQuality::Exact, true);
    expectDistance(new Prism(notched, 1.2), Vector3Dd(), 2, SignedDistanceQuality::Exact, false);
}

TEST(SolidSignedDistanceTest, given_heightField_when_measuring_then_itNeedsItsBlocksAndIsABound)
{
    // 1. Arrange
    HeightFieldSolid* field = new HeightFieldSolid(9, 9, Vector3Dd(0, 0, 0), Vector3Dd(8, 3, 8));
    java::Random random(3);
    for ( int z = 0; z < 9; z++ ) {
        for ( int x = 0; x < 9; x++ ) {
            field->setHeight(x, z, 1 + 2 * random.nextDouble());
        }
    }

    // Assert
    EXPECT_EQ(SignedDistanceQuality::Unsupported, field->getSignedDistanceQuality());

    // Action
    field->updateBlocks();

    // Assert
    expectDistance(field, Vector3Dd(4, 2, 4), 6, SignedDistanceQuality::Bound, false);
}

TEST(SolidSignedDistanceTest, given_solidsThatEncloseNothing_when_asked_then_theyHaveNoDistance)
{
    EXPECT_EQ(SignedDistanceQuality::Unsupported, Tube(0.5, 1, 0).getSignedDistanceQuality());
    EXPECT_EQ(SignedDistanceQuality::Unsupported, Cone(1, 0.5, 1, true, true, false).getSignedDistanceQuality());
    EXPECT_EQ(SignedDistanceQuality::Unsupported, Cone(1, 0.5, 1, false, true, true).getSignedDistanceQuality());
    EXPECT_EQ(SignedDistanceQuality::Exact, Cone(1, 0, 1, true, true, false).getSignedDistanceQuality());
}

TEST(SolidSignedDistanceTest, given_csgBodies_when_measuring_then_distanceIsABoundOfTheResult)
{
    const CsgOperation operations[3] = {CsgOperation::UNION, CsgOperation::INTERSECTION, CsgOperation::DIFFERENCE};
    for ( int i = 0; i < 3; i++ ) {
        SCOPED_TRACE(i);
        // 1. Arrange
        CsgBody flat(operations[i], CsgBodyEvaluator::ROTH);
        CsgBody nested(CsgOperation::DIFFERENCE, CsgBodyEvaluator::ROTH);
        flat.addLeaf(0, newBody(new Box(1.6, 1.6, 1.6), Vector3Dd()));
        flat.addLeaf(0, newBody(new Sphere(1), Vector3Dd(0.3, 0.2, 0.1)));
        nested.addLeaf(0, newBody(new Sphere(1.4), Vector3Dd()));
        const long int node = nested.addNode(0, operations[i]);
        nested.addLeaf(node, newBody(new Box(0.9, 0.9, 4), Vector3Dd(0.1, 0.2, 0.3)));
        nested.addLeaf(node, newBody(new Sphere(0.8), Vector3Dd(0.7, 0, 0)));
        nested.setPosition(Vector3Dd(0.1, 0.2, 0.3));
        nested.setScale(Vector3Dd(1.1, 0.8, 1));

        // Assert
        EXPECT_EQ(SignedDistanceQuality::Bound, flat.getSignedDistanceQuality());
        expectDistanceOfBody(flat, Vector3Dd(), 2, operations[i] == CsgOperation::INTERSECTION);
        expectDistanceOfBody(nested, Vector3Dd(), 2, false);
    }
}

TEST(SolidSignedDistanceTest, given_csgWithoutDistances_when_asked_then_itHasNone)
{
    // 1. Arrange
    CsgBody empty(CsgOperation::UNION, CsgBodyEvaluator::ROTH);
    CsgBody open(CsgOperation::UNION, CsgBodyEvaluator::ROTH);
    open.addLeaf(0, newBody(new Sphere(1), Vector3Dd()));
    open.addLeaf(0, newBody(new Cone(1, 1, 1, true, false, false), Vector3Dd()));

    // Assert
    EXPECT_EQ(SignedDistanceQuality::Unsupported, empty.getSignedDistanceQuality());
    EXPECT_EQ(SignedDistanceQuality::Unsupported, open.getSignedDistanceQuality());
}

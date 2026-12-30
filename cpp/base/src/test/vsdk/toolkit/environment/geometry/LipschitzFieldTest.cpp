#include <gtest/gtest.h>
#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "java/util/Random.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/LipschitzField.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/BlobSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.h"
#include "vsdk/toolkit/environment/geometry/volume/PolynomialSurface.h"
#include "vsdk/toolkit/environment/geometry/volume/QuadricSurface.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"

static Vector3Dd randomPoint(java::Random& random, double extent)
{
    return Vector3Dd(extent * (2 * random.nextDouble() - 1), extent * (2 * random.nextDouble() - 1),
        extent * (2 * random.nextDouble() - 1));
}

static Vector3Dd randomPointInBall(java::Random& random, const Vector3Dd& center, double radius)
{
    for ( ;; ) {
        const Vector3Dd offset = randomPoint(random, 1);
        if ( offset.length() <= 1 ) {
            return center.add(offset.multiply(radius));
        }
    }
}

/**
The bounds against samples of random balls, and the distance bound: the field
has one sign in the ball that it gives
*/
static void expectBounds(const Geometry& geometry, double extent)
{
    ASSERT_NE(nullptr, geometry.getLipschitzField());
    const LipschitzField& field = *geometry.getLipschitzField();
    const double rounding = 1 + 1e-9;
    java::Random random(23);
    for ( int i = 0; i < 2000; i++ ) {
        const Vector3Dd center = randomPoint(random, extent);
        const double radius = extent * java::Math::pow(10, -4 * random.nextDouble());
        const double constant = field.lipschitzConstant(center, radius) * rounding + 1e-9;
        const double gradientConstant = field.gradientLipschitzConstant(center, radius) * rounding + 1e-9;
        const double distance = geometry.signedDistance(center);
        const double value = field.fieldAt(center);
        EXPECT_EQ(value < 0, distance < 0);
        EXPECT_TRUE(value == 0 || distance != 0);
        for ( int j = 0; j < 20; j++ ) {
            const Vector3Dd p = randomPointInBall(random, center, radius);
            const Vector3Dd q = randomPointInBall(random, center, radius);
            const double separation = p.subtract(q).length();
            EXPECT_LE(field.fieldGradientAt(p).length(), constant);
            EXPECT_LE(java::Math::abs(field.fieldAt(p) - field.fieldAt(q)), constant * separation + 1e-9);
            EXPECT_LE(field.fieldGradientAt(p).subtract(field.fieldGradientAt(q)).length(),
                gradientConstant * separation + 1e-9);
            const Vector3Dd near = randomPointInBall(random, center, java::Math::abs(distance) * (1 - 1e-9));
            EXPECT_FALSE(value * field.fieldAt(near) < 0);
        }
    }
}

static void addTorusTerms(PolynomialSurface& surface, double majorRadius, double minorRadius)
{
    // (x^2 + y^2 + z^2 + R^2 - r^2)^2 - 4 R^2 (x^2 + y^2)
    const double k = majorRadius * majorRadius - minorRadius * minorRadius;
    const double terms[10][4] = {{1, 4, 0, 0}, {1, 0, 4, 0}, {1, 0, 0, 4}, {2, 2, 2, 0}, {2, 2, 0, 2}, {2, 0, 2, 2},
        {2 * k - 4 * majorRadius * majorRadius, 2, 0, 0}, {2 * k - 4 * majorRadius * majorRadius, 0, 2, 0},
        {2 * k, 0, 0, 2}, {k * k, 0, 0, 0}};
    for ( int i = 0; i < 10; i++ ) {
        surface.getCoefficients()[PolynomialSurface::getTermIndex(4, (int)terms[i][1], (int)terms[i][2],
            (int)terms[i][3])] = terms[i][0];
    }
}

TEST(LipschitzFieldTest, given_exactSolids_when_boundingTheirFields_then_samplesAreInside)
{
    expectBounds(Sphere(1.3), 4);
    expectBounds(PlanarHalfSpace(1, 2, -1, 0.5), 4);
    expectBounds(InfinitePlane(1, 0.5, 2, -1), 4);
}

TEST(LipschitzFieldTest, given_quadrics_when_boundingTheirFields_then_samplesAreInside)
{
    expectBounds(QuadricSurface(Vector3Dd(1, 2.25, 4), Vector3Dd(), Vector3Dd(0, 0, -4), 0), 3);
    expectBounds(QuadricSurface(Vector3Dd(1, 1, -0.6), Vector3Dd(), Vector3Dd(), -0.36), 5);
    expectBounds(QuadricSurface(Vector3Dd(1, -1, 0), Vector3Dd(0.7, -2, 1.5), Vector3Dd(0, 0.3, -1), 0.2), 5);
    expectBounds(QuadricSurface(Vector3Dd(), Vector3Dd(), Vector3Dd(1, 2, 3), -1), 5); // A plane
}

TEST(LipschitzFieldTest, given_polynomials_when_boundingTheirFields_then_samplesAreInside)
{
    PolynomialSurface torus(4, false);
    addTorusTerms(torus, 1.2, 0.4);
    expectBounds(torus, 3);
    for ( int order = PolynomialSurface::MINIMUM_ORDER; order <= PolynomialSurface::MAXIMUM_ORDER; order++ ) {
        PolynomialSurface surface(order, true);
        java::Random random(order);
        for ( int i = 0; i < PolynomialSurface::getTermCount(order); i++ ) {
            surface.getCoefficients()[i] = 2 * random.nextDouble() - 1;
        }
        expectBounds(surface, 1.5);
    }
}

TEST(LipschitzFieldTest, given_blobs_when_boundingTheirFields_then_samplesAreInside)
{
    BlobSolid blob(0.6, false);
    blob.addComponent(BlobComponent(Vector3Dd(-0.5, 0, -0.2), 1.3, 1));
    blob.addComponent(BlobComponent(Vector3Dd(0.5, 0, -0.2), 1.3, 1));
    blob.addComponent(BlobComponent(Vector3Dd(0, 0.4, 0.7), 1.0, 1.5));
    blob.addComponent(BlobComponent(Vector3Dd(0, -0.9, 0), 0.7, -0.6));
    expectBounds(blob, 3);
    expectBounds(BlobSolid(0.5, false), 3); // Empty: no surface at any distance
}

TEST(LipschitzFieldTest, given_quadricOfASphere_when_measuring_then_distanceIsExactOutside)
{
    const QuadricSurface sphere(Vector3Dd(1, 1, 1), Vector3Dd(), Vector3Dd(), -4);
    EXPECT_NEAR(1e-3, sphere.signedDistance(Vector3Dd(2.001, 0, 0)), 1e-6);
    EXPECT_NEAR(-1e-3, sphere.signedDistance(Vector3Dd(0, 1.999, 0)), 1e-6);
    EXPECT_GT(sphere.signedDistance(Vector3Dd(0, 0, 10)), 3);
    EXPECT_LE(sphere.signedDistance(Vector3Dd(0, 0, 10)), 8);
}

TEST(LipschitzFieldTest, given_boundsNearTheSurface_when_measuring_then_theyAreCloseToTheDistance)
{
    PolynomialSurface torus(4, false);
    addTorusTerms(torus, 1.2, 0.4);
    // Outside, inside, and at the outer and inner circles
    const double positions[4][2] = {{1.601, 1e-3}, {1.599, -1e-3}, {0.799, 1e-3}, {0.801, -1e-3}};
    for ( int i = 0; i < 4; i++ ) {
        const double ratio = torus.signedDistance(Vector3Dd(positions[i][0], 0, 0)) / positions[i][1];
        EXPECT_LE(ratio, 1 + 1e-9);
        EXPECT_GT(ratio, 0.75);
    }
}

TEST(LipschitzFieldTest, given_coefficientsThatAreNotFinite_when_asked_then_thereIsNoDistance)
{
    PolynomialSurface surface(3, false);
    surface.getCoefficients()[2] = java::Double::NaN;
    BlobSolid blob(0.5, false);
    blob.addComponent(BlobComponent(Vector3Dd(), 0, 1));
    const QuadricSurface quadric(Vector3Dd(1, java::Double::POSITIVE_INFINITY, 1), Vector3Dd(), Vector3Dd(), -1);
    EXPECT_EQ(SignedDistanceQuality::Unsupported, surface.getSignedDistanceQuality());
    EXPECT_EQ(SignedDistanceQuality::Unsupported, blob.getSignedDistanceQuality());
    EXPECT_EQ(SignedDistanceQuality::Unsupported, quadric.getSignedDistanceQuality());
    EXPECT_TRUE(java::Double::isNaN(surface.signedDistance(Vector3Dd())));
    EXPECT_TRUE(java::Double::isNaN(blob.signedDistance(Vector3Dd())));
    EXPECT_TRUE(java::Double::isNaN(quadric.signedDistance(Vector3Dd())));
    EXPECT_EQ(nullptr, Box(1, 1, 1).getLipschitzField());
}

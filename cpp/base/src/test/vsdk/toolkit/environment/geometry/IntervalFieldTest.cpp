#include <gtest/gtest.h>
#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "java/util/Random.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/IntervalField.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/BlobSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.h"
#include "vsdk/toolkit/environment/geometry/volume/PolynomialSurface.h"
#include "vsdk/toolkit/environment/geometry/volume/QuadricSurface.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"

static const double ROUNDING = 1e-9;

static bool contains(const FloatingInterval& interval, double value)
{
    const double margin = ROUNDING * (1 + java::Math::abs(value)); // Of `value`, which is not rounded to the outside
    return interval.getLower() - margin <= value && value <= interval.getUpper() + margin;
}

/** The enclosures of random boxes against samples of them, and against the values when the box is a point */
static void expectEnclosures(const Geometry& geometry, double extent)
{
    ASSERT_NE(nullptr, geometry.getIntervalField());
    const IntervalField& field = *geometry.getIntervalField();
    java::Random random(31);
    int decided = 0;
    for ( int i = 0; i < 2000; i++ ) {
        double low[3];
        double high[3];
        const double side = i % 10 == 0 ? 0 : extent * java::Math::pow(10, -4 * random.nextDouble());
        for ( int k = 0; k < 3; k++ ) {
            low[k] = extent * (2 * random.nextDouble() - 1);
            high[k] = low[k] + side * random.nextDouble();
        }
        const FloatingInterval x = FloatingInterval::spanning(low[0], high[0]);
        const FloatingInterval y = FloatingInterval::spanning(low[1], high[1]);
        const FloatingInterval z = FloatingInterval::spanning(low[2], high[2]);
        const FloatingInterval values = field.encloseField(x, y, z);
        FloatingInterval gradient[3];
        ASSERT_TRUE(values.isValid());
        ASSERT_TRUE(field.encloseFieldGradient(x, y, z, gradient[0], gradient[1], gradient[2]));
        decided += IntervalField::excludesZero(values) ? 1 : 0;
        for ( int j = 0; j < 20; j++ ) {
            const Vector3Dd p(low[0] + (high[0] - low[0]) * random.nextDouble(),
                low[1] + (high[1] - low[1]) * random.nextDouble(), low[2] + (high[2] - low[2]) * random.nextDouble());
            const Vector3Dd g = field.fieldGradientAt(p);
            EXPECT_TRUE(contains(values, field.fieldAt(p)));
            EXPECT_TRUE(contains(gradient[0], g.x()));
            EXPECT_TRUE(contains(gradient[1], g.y()));
            EXPECT_TRUE(contains(gradient[2], g.z()));
        }
        if ( side == 0 ) {
            EXPECT_LE(values.getUpper() - values.getLower(), ROUNDING * (1 + java::Math::abs(values.getLower())));
        }
    }
    EXPECT_GT(decided, 1000); // They are narrow enough to be useful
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

TEST(IntervalFieldTest, given_exactSolids_when_enclosingTheirFields_then_samplesAreInside)
{
    expectEnclosures(Sphere(1.3), 4);
    expectEnclosures(PlanarHalfSpace(1, 2, -1, 0.5), 4);
    expectEnclosures(InfinitePlane(1, 0.5, 2, -1), 4);
}

TEST(IntervalFieldTest, given_quadrics_when_enclosingTheirFields_then_samplesAreInside)
{
    expectEnclosures(QuadricSurface(Vector3Dd(1, 2.25, 4), Vector3Dd(), Vector3Dd(0, 0, -4), 0), 3);
    expectEnclosures(QuadricSurface(Vector3Dd(1, -1, 0), Vector3Dd(0.7, -2, 1.5), Vector3Dd(0, 0.3, -1), 0.2), 5);
}

TEST(IntervalFieldTest, given_polynomials_when_enclosingTheirFields_then_samplesAreInside)
{
    PolynomialSurface torus(4, false);
    addTorusTerms(torus, 1.2, 0.4);
    expectEnclosures(torus, 3);
    PolynomialSurface septic(7, true);
    java::Random random(7);
    for ( int i = 0; i < PolynomialSurface::getTermCount(7); i++ ) {
        septic.getCoefficients()[i] = 2 * random.nextDouble() - 1;
    }
    expectEnclosures(septic, 1.5);
}

TEST(IntervalFieldTest, given_blob_when_enclosingItsField_then_samplesAreInside)
{
    BlobSolid blob(0.6, false);
    blob.addComponent(BlobComponent(Vector3Dd(-0.5, 0, -0.2), 1.3, 1));
    blob.addComponent(BlobComponent(Vector3Dd(0, 0.4, 0.7), 1.0, 1.5));
    blob.addComponent(BlobComponent(Vector3Dd(0, -0.9, 0), 0.7, -0.6));
    expectEnclosures(blob, 3);
}

TEST(IntervalFieldTest, given_unknownValues_when_asked_then_zeroIsNotExcluded)
{
    const InfinitePlane degenerate(0, 0, 0, 1);
    const FloatingInterval one = FloatingInterval::exact(1);
    EXPECT_FALSE(IntervalField::excludesZero(FloatingInterval()));
    EXPECT_FALSE(IntervalField::excludesZero(FloatingInterval::spanning(-1, 0)));
    EXPECT_FALSE(IntervalField::excludesZero(degenerate.encloseField(one, one, one)));
    EXPECT_TRUE(IntervalField::excludesZero(FloatingInterval::spanning(-2, -1)));
    EXPECT_EQ(nullptr, Box(1, 1, 1).getIntervalField());
}

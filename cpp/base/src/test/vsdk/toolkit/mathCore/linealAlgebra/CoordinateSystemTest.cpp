#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/mathCore/linealAlgebra/CoordinateSystem.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

const double EPSILON = 1.0e-6;

const double TOLERANCE = 1.0e-12;

/// Samples per axis of the midpoint quadratures over the unit square
const int GRID = 200;

/// `rectangularToSphericalCoord` takes a pointer: it lives until the end of the call
static const Vector3Dd *pointer(const Vector3Dd &direction)
{
    return &direction;
}

static CoordinateSystem frame(Vector3Dd z)
{
    CoordinateSystem system = CoordinateSystem();
    system.setFromZAxis(&z, EPSILON);
    return system;
}

TEST(CoordinateSystemTest, given_unitDirection_when_setFromZAxis_then_frameIsOrthonormalAndRightHanded) {
    const Vector3Dd cases[] = {
        Vector3Dd(0.0, 0.0, 1.0),
        Vector3Dd(0.0, 0.0, -1.0),
        Vector3Dd(1.0, 0.0, 0.0),
        Vector3Dd(0.0, -1.0, 0.0),
        Vector3Dd(2.0 / 7.0, 3.0 / 7.0, -6.0 / 7.0)};
    for ( const Vector3Dd &z : cases ) {
        // Action
        const CoordinateSystem system = frame(z);
        const Vector3Dd x = system.getXAxis();
        const Vector3Dd y = system.getYAxis();

        // Assert
        EXPECT_EQ(system.getZAxis(), z);
        EXPECT_NEAR(x.length(), 1.0, TOLERANCE);
        EXPECT_NEAR(y.length(), 1.0, TOLERANCE);
        EXPECT_NEAR(x.dotProduct(z), 0.0, TOLERANCE);
        EXPECT_NEAR(y.dotProduct(z), 0.0, TOLERANCE);
        EXPECT_TRUE(x.crossProduct(y).epsilonEquals(z, 1.0e-12));
    }
}

TEST(CoordinateSystemTest, given_explicitAxes_when_set_then_theyAreUsedAsTheFrame) {
    // 1. Arrange
    CoordinateSystem system = CoordinateSystem();
    system.setXAxis(Vector3Dd(0.0, 1.0, 0.0));
    system.setYAxis(Vector3Dd(0.0, 0.0, 1.0));
    system.setZAxis(Vector3Dd(1.0, 0.0, 0.0));
    double phi[1] = {};
    double theta[1] = {};

    // Action
    system.rectangularToSphericalCoord(pointer(Vector3Dd(0.0, 0.0, 1.0)), phi, theta, EPSILON);

    // Assert
    EXPECT_NEAR(theta[0], M_PI / 2.0, TOLERANCE);
    EXPECT_NEAR(phi[0], M_PI / 2.0, TOLERANCE);
}

TEST(CoordinateSystemTest, given_sphericalCoordinates_when_convertedFromTheirDirection_then_theyAreRecovered) {
    const Vector3Dd cases[] = {
        Vector3Dd(0.0, 0.0, 1.0),
        Vector3Dd(0.0, 0.0, -1.0),
        Vector3Dd(1.0, 0.0, 0.0),
        Vector3Dd(0.0, -1.0, 0.0),
        Vector3Dd(2.0 / 7.0, 3.0 / 7.0, -6.0 / 7.0)};
    for ( const Vector3Dd &z : cases ) {
        // 1. Arrange
        const CoordinateSystem system = frame(z);
        double phi[1] = {};
        double theta[1] = {};

        for ( int i = 1; i < 6; i++ ) {
            for ( int j = 0; j < 8; j++ ) {
                const double expectedTheta = i * M_PI / 6.0;
                const double expectedPhi = (j + 0.5) * M_PI / 4.0;
                const Vector3Dd direction = system.getXAxis()
                    .multiply(std::sin(expectedTheta) * std::cos(expectedPhi))
                    .add(system.getYAxis()
                        .multiply(std::sin(expectedTheta) * std::sin(expectedPhi)))
                    .add(system.getZAxis().multiply(std::cos(expectedTheta)));

                // Action
                system.rectangularToSphericalCoord(&direction, phi, theta, EPSILON);

                // Assert
                EXPECT_NEAR(theta[0], expectedTheta, 1.0e-9);
                EXPECT_NEAR(phi[0], expectedPhi, 1.0e-9);
            }
        }
    }
}

/**
The projections on the axes can leave [-1, 1] by rounding: they are
clamped, so the angles are never NaN.
*/
TEST(CoordinateSystemTest, given_directionSlightlyLongerThanUnit_when_converted_then_anglesAreClamped) {
    for ( const double length : {1.0 + 1.0e-9, -1.0 - 1.0e-9} ) {
        // 1. Arrange
        const CoordinateSystem system = frame(Vector3Dd(0.0, 0.0, 1.0));
        double phi[1] = {};
        double theta[1] = {};

        // Action
        system.rectangularToSphericalCoord(pointer(Vector3Dd(0.0, 0.0, length)), phi, theta, EPSILON);

        // Assert
        EXPECT_NEAR(theta[0], length > 0.0 ? 0.0 : M_PI, TOLERANCE);
        EXPECT_FALSE(std::isnan(phi[0]));
    }
}

TEST(CoordinateSystemTest, given_frameWithLongXAxis_when_converted_then_phiIsClamped) {
    // 1. Arrange
    CoordinateSystem system = frame(Vector3Dd(0.0, 0.0, 1.0));
    system.setXAxis(Vector3Dd(1.0 + 1.0e-9, 0.0, 0.0));
    double phiAhead[1] = {};
    double phiBehind[1] = {};
    double theta[1] = {};

    // Action
    system.rectangularToSphericalCoord(pointer(Vector3Dd(1.0, 0.0, 0.0)), phiAhead, theta, EPSILON);
    system.rectangularToSphericalCoord(pointer(Vector3Dd(-1.0, 0.0, 0.0)), phiBehind, theta, EPSILON);

    // Assert
    EXPECT_NEAR(phiAhead[0], 0.0, TOLERANCE);
    EXPECT_NEAR(phiBehind[0], M_PI, TOLERANCE);
}

/**
For an estimator with density p, the mean of f / p over uniform (xi1, xi2)
is the integral of f. With f = cos(theta)^m over the hemisphere it is
2 * PI / (m + 1).
*/
TEST(CoordinateSystemTest, given_cosineSampling_when_integratingPowersOfTheCosine_then_analyticValuesAreObtained) {
    // 1. Arrange
    const Vector3Dd z = Vector3Dd(2.0 / 7.0, 3.0 / 7.0, -6.0 / 7.0);
    const CoordinateSystem system = frame(z);
    double density[1] = {};
    double cosineIntegral = 0.0;
    double squaredCosineIntegral = 0.0;
    Vector3Dd mean = Vector3Dd();

    // Action
    for ( int i = 0; i < GRID; i++ ) {
        for ( int j = 0; j < GRID; j++ ) {
            const Vector3Dd direction = system.sampleHemisphereCosTheta(
                (i + 0.5) / GRID, (j + 0.5) / GRID, density);
            const double cosine = direction.dotProduct(z);
            cosineIntegral += cosine / density[0];
            squaredCosineIntegral += cosine * cosine / density[0];
            mean = mean.add(direction);
        }
    }
    const double samples = (double)GRID * GRID;

    // Assert
    EXPECT_NEAR(cosineIntegral / samples, M_PI, 1.0e-9);
    EXPECT_NEAR(squaredCosineIntegral / samples, 2.0 * M_PI / 3.0, 1.0e-3);
    // E[cos(theta)] = 2 / 3 and the azimuth is uniform
    EXPECT_TRUE(mean.multiply(1.0 / samples).epsilonEquals(z.multiply(2.0 / 3.0), 1.0e-3));
}

TEST(CoordinateSystemTest, given_cosinePowerSampling_when_integratingThatPower_then_analyticValueIsObtained) {
    for ( const double n : {1.0, 5.0, 20.0} ) {
        // 1. Arrange
        const Vector3Dd z = Vector3Dd(0.0, 1.0, 0.0);
        const CoordinateSystem system = frame(z);
        double density[1] = {};
        double powerIntegral = 0.0;
        double meanCosine = 0.0;

        // Action
        for ( int i = 0; i < GRID; i++ ) {
            for ( int j = 0; j < GRID; j++ ) {
                const Vector3Dd direction = system.sampleHemisphereCosNTheta(
                    n, (i + 0.5) / GRID, (j + 0.5) / GRID, density);
                const double cosine = direction.dotProduct(z);
                powerIntegral += std::pow(cosine, n) / density[0];
                meanCosine += cosine;
            }
        }
        const double samples = (double)GRID * GRID;

        // Assert
        EXPECT_NEAR(powerIntegral / samples, 2.0 * M_PI / (n + 1.0), 1.0e-9);
        EXPECT_NEAR(meanCosine / samples, (n + 1.0) / (n + 2.0), 1.0e-3);
    }
}

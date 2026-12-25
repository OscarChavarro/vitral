#include <cmath>
#include <gtest/gtest.h>
#include "java/util/Random.h"
#include "vsdk/toolkit/media/solidTexture/procedural/ProceduralNoise.h"

/**
C++ port of `java/base/src/test/vsdk/toolkit/media/solidTexture/procedural/ProceduralNoiseTest.java`.

Gradient noise over a lattice of unit cells. Its values are pseudo random, so
the tests use its properties: range, repeatability, continuity, periodicity and
the relations between the functions.
*/
class ProceduralNoiseTest : public ::testing::Test
{
  protected:
    static const int SAMPLES = 500;

    ProceduralNoise noise;

    // In C++ the tables are built by the caller, not by the first evaluation
    void SetUp() override
    {
        noise.initialize();
    }

    static Vector3Dd randomPoint(java::Random &random)
    {
        const double x = 40 * random.nextDouble() - 20;
        const double y = 40 * random.nextDouble() - 20;
        const double z = 40 * random.nextDouble() - 20;
        return Vector3Dd(x, y, z);
    }

    static Vector3Dd differentialAt(const ProceduralNoise &function, double x, double y, double z)
    {
        Vector3Dd result;
        function.differentialNoise(&result, x, y, z);
        return result;
    }
};

TEST_F(ProceduralNoiseTest, given_points_when_noise_then_itVariesInsideTheUnitInterval)
{
    // 1. Arrange
    java::Random random(1LL);
    double minimum = 1;
    double maximum = 0;
    double sum = 0;

    // Action
    for ( int i = 0; i < SAMPLES; i++ ) {
        const Vector3Dd p = randomPoint(random);
        const double value = noise.noise(p.x(), p.y(), p.z());
        minimum = std::fmin(minimum, value);
        maximum = std::fmax(maximum, value);
        sum += value;
    }

    // Assert
    EXPECT_GE(minimum, 0.0);
    EXPECT_LE(minimum, 0.3);
    EXPECT_GE(maximum, 0.7);
    EXPECT_LE(maximum, 1.0);
    EXPECT_NEAR(sum / SAMPLES, 0.5, 0.1);
}

TEST_F(ProceduralNoiseTest, given_twoInstances_when_evaluated_then_theyAreTheSameFunction)
{
    // 1. Arrange
    ProceduralNoise other;
    other.initialize();

    // Action
    const Vector3Dd differential = differentialAt(other, 1.2, -3.4, 5.6);

    // Assert
    EXPECT_EQ(other.noise(1.2, -3.4, 5.6), noise.noise(1.2, -3.4, 5.6));
    EXPECT_TRUE(differential == differentialAt(noise, 1.2, -3.4, 5.6));
}

/// Also through the faces of the cells, where the lattice points change
TEST_F(ProceduralNoiseTest, given_closePoints_when_evaluated_then_valuesAreClose)
{
    // 1. Arrange
    java::Random random(2LL);
    const double step = 1.0e-6;

    for ( int i = 0; i < SAMPLES; i++ ) {
        const Vector3Dd p = randomPoint(random);
        const double x = i % 2 == 0 ? std::rint(p.x()) : p.x();

        // Action
        const double before = noise.noise(x - step, p.y(), p.z());
        const double after = noise.noise(x + step, p.y(), p.z());
        const Vector3Dd difference = differentialAt(noise, x - step, p.y(), p.z())
            .subtract(differentialAt(noise, x + step, p.y(), p.z()));

        // Assert
        ASSERT_NEAR(after, before, 20 * step);
        ASSERT_LT(difference.length(), 40 * step);
    }
}

/// The hash of the lattice uses the 12 low bits of the cell
TEST_F(ProceduralNoiseTest, given_pointsAtThePeriodOfTheLattice_when_noise_then_itIsTheSame)
{
    // 1. Arrange
    const double period = 4096;

    // Action
    const double value = noise.noise(0.25, 0.5, 0.75);
    const double farValue = noise.noise(0.25 + period, 0.5 - period, 0.75 + 2 * period);

    // Assert
    EXPECT_NEAR(farValue, value, 1.0e-9);
}

/// The first component uses the same gradients as the scalar noise
TEST_F(ProceduralNoiseTest, given_points_when_differentialNoise_then_firstComponentIsTheCenteredNoise)
{
    // 1. Arrange
    java::Random random(3LL);

    for ( int i = 0; i < SAMPLES; i++ ) {
        const Vector3Dd p = randomPoint(random);

        // Action
        const Vector3Dd differential = differentialAt(noise, p.x(), p.y(), p.z());
        const double value = noise.noise(p.x(), p.y(), p.z());

        // Assert
        ASSERT_NEAR(std::fmax(0, std::fmin(1, differential.x() + 0.5)), value, 1.0e-12);
    }
}

/// Each octave has twice the frequency and half the amplitude of the previous one
TEST_F(ProceduralNoiseTest, given_octaves_when_turbulence_then_noisesAreAdded)
{
    // 1. Arrange
    const double x = 0.3;
    const double y = -1.7;
    const double z = 2.9;
    const double expected = noise.noise(x, y, z) + noise.noise(2 * x, 2 * y, 2 * z) / 2 +
        noise.noise(4 * x, 4 * y, 4 * z) / 4;
    const Vector3Dd expectedVector = differentialAt(noise, x, y, z)
        .add(differentialAt(noise, 2 * x, 2 * y, 2 * z).multiply(0.5))
        .add(differentialAt(noise, 4 * x, 4 * y, 4 * z).multiply(0.25));
    Vector3Dd differential;
    Vector3Dd withoutOctaves(1, 2, 3);

    // Action
    const double turbulence = noise.turbulence(x, y, z, 3);
    noise.differentialTurbulence(&differential, x, y, z, 3);
    noise.differentialTurbulence(&withoutOctaves, x, y, z, 0);

    // Assert
    EXPECT_NEAR(turbulence, expected, 1.0e-12);
    EXPECT_LT(differential.subtract(expectedVector).length(), 1.0e-12);
    EXPECT_EQ(noise.turbulence(x, y, z, 0), 0.0);
    EXPECT_TRUE(withoutOctaves == Vector3Dd());
}

TEST_F(ProceduralNoiseTest, given_statistics_when_evaluated_then_callsAreCounted)
{
    // 1. Arrange
    SolidTextureStatistics statistics;
    ProceduralNoise counted(&statistics);
    counted.initialize();
    Vector3Dd ignored;

    // Action
    counted.noise(1, 2, 3);
    counted.turbulence(1, 2, 3, 4);
    counted.differentialNoise(&ignored, 1, 2, 3);
    counted.differentialTurbulence(&ignored, 1, 2, 3, 2);

    // Assert
    EXPECT_EQ(statistics.getCallsToNoise(), 5L);
    EXPECT_EQ(statistics.getCallsToDNoise(), 3L);
}

TEST_F(ProceduralNoiseTest, given_initializedNoise_when_hashTable_then_itIsAPermutation)
{
    // 1. Arrange
    ProceduralNoise created;
    const short *before = created.hashTable();
    bool isUsed[4096] = {};

    // Action
    created.initialize();

    // Assert
    EXPECT_EQ(before, nullptr);
    ASSERT_NE(created.hashTable(), nullptr);
    for ( int i = 0; i < 4096; i++ ) {
        const short value = created.hashTable()[i];
        ASSERT_GE(value, 0);
        ASSERT_LT(value, 4096);
        ASSERT_FALSE(isUsed[value]);
        isUsed[value] = true;
    }
    // CRC-16 of the byte 1 with the reflected polynomial 0xA001
    EXPECT_EQ(created.checksumTable().eval(1), 0xC0C1);
}

TEST_F(ProceduralNoiseTest, given_parameter_when_sCurve_then_itIsTheCubicStep)
{
    // 1. Arrange
    const double cases[][2] = {{0.0, 0.0}, {0.25, 0.15625}, {0.5, 0.5}, {0.75, 0.84375}, {1.0, 1.0}};

    for ( const double *row : cases ) {
        // Action / Assert
        EXPECT_EQ(noise.sCurve(row[0]), row[1]);
    }
}

/// A sine of period 1, from a table of 1000 steps
TEST_F(ProceduralNoiseTest, given_value_when_cycloidal_then_itIsThePeriodicSine)
{
    // 1. Arrange
    const double values[] = {0.0, 0.125, 0.25, 0.9, 1.6, 7.75, -0.1, -0.25, -0.8, -3.3};

    for ( const double value : values ) {
        // Action / Assert
        EXPECT_NEAR(noise.cycloidal(value), std::sin(2 * M_PI * value), 2 * M_PI / 1000) << value;
    }
}

TEST_F(ProceduralNoiseTest, given_value_when_triangleWave_then_itIsPeriodicAndEven)
{
    // 1. Arrange
    const double cases[][2] = {
        {0.0, 0.0}, {0.25, 0.5}, {0.5, 1.0}, {0.75, 0.5}, {3.125, 0.25},
        {-0.25, 0.5}, {-0.5, 1.0}, {-1.0, 0.0}, {-2.875, 0.25}};

    for ( const double *row : cases ) {
        // Action / Assert
        EXPECT_NEAR(noise.triangleWave(row[0]), row[1], 1.0e-12) << row[0];
    }
}

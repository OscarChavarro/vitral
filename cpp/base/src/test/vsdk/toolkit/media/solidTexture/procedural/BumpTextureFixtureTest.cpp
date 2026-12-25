#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/media/solidTexture/TextureUtils.h"
#include "vsdk/toolkit/media/solidTexture/procedural/BumpTextureFixture.h"

/**
C++ port of `java/base/src/test/vsdk/toolkit/media/solidTexture/procedural/BumpTextureFixtureTest.java`.
In C++ the normal is always replaced by the result, so the Java case about
normals inside an array has no equivalent.
*/
class BumpTextureFixtureTest : public ::testing::Test
{
  protected:
    /// Error of the table of sines
    static constexpr double SINE_ERROR = 2 * M_PI / 1000;

    const Vector3Dd NORMAL;
    const Vector3Dd POINT;
    TextureUtils utils;
    const ProceduralNoise *noise;
    BumpTextureFixture *bumps;

    BumpTextureFixtureTest() : NORMAL(0, 0.6, 0.8), POINT(1.3, -2.6, 0.7), noise(nullptr), bumps(nullptr)
    {
    }

    void SetUp() override
    {
        utils.initializeNoise(3);
        noise = &utils.getProceduralNoise();
        bumps = new BumpTextureFixture(noise, &utils);
    }

    void TearDown() override
    {
        delete bumps;
    }

    static void expectVector(const Vector3Dd &actual, const Vector3Dd &expected, double tolerance)
    {
        EXPECT_LT(actual.subtract(expected).length(), tolerance);
    }

    /// Direction from the source of the wave to the point
    Vector3Dd directionFromSource(int wave)
    {
        return POINT.subtract(utils.waveSources()[wave]).normalized();
    }

    Vector3Dd ripples(const Vector3Dd &p, double amount, double frequency, double phase, int waves) const
    {
        Vector3Dd normal(NORMAL);
        bumps->ripples(p.x(), p.y(), p.z(), amount, frequency, phase, waves, &normal);
        return normal;
    }

    Vector3Dd waves(const Vector3Dd &p, double amount, double frequency, double phase, int waves) const
    {
        Vector3Dd normal(NORMAL);
        bumps->waves(p.x(), p.y(), p.z(), amount, frequency, phase, waves, &normal);
        return normal;
    }

    typedef void (BumpTextureFixture::*NoiseBump)(double, double, double, double, Vector3Dd *) const;

    Vector3Dd noiseBump(NoiseBump bump, const Vector3Dd &p, double amount, const Vector3Dd &original) const
    {
        Vector3Dd normal(original);
        (bumps->*bump)(p.x(), p.y(), p.z(), amount, &normal);
        return normal;
    }
};

TEST_F(BumpTextureFixtureTest, given_noAmount_when_anyBump_then_normalIsKept)
{
    // 1. Arrange
    const Vector3Dd p(1, 2, 3);

    // Action / Assert
    expectVector(ripples(p, 0, 5, 0.3, 3), NORMAL, 1.0e-12);
    expectVector(waves(p, 0, 5, 0.3, 3), NORMAL, 1.0e-12);
    EXPECT_TRUE(noiseBump(&BumpTextureFixture::bumps, p, 0, NORMAL) == NORMAL);
    EXPECT_TRUE(noiseBump(&BumpTextureFixture::dents, p, 0, NORMAL) == NORMAL);
    EXPECT_TRUE(noiseBump(&BumpTextureFixture::wrinkles, p, 0, NORMAL) == NORMAL);
}

/**
Without frequency all the points have the phase of the wave: a quarter of
period is its maximum, where the normal moves away from each source.
*/
TEST_F(BumpTextureFixtureTest, given_phaseOfTheMaximum_when_ripplesAndWaves_then_normalMovesAwayFromTheSources)
{
    // 1. Arrange
    const double amount = 0.4;
    Vector3Dd ripple(NORMAL);
    Vector3Dd wave(NORMAL);
    for ( int i = 0; i < 3; i++ ) {
        ripple = ripple.add(directionFromSource(i).multiply(amount / 3));
        wave = wave.add(directionFromSource(i).multiply(amount / 3 / utils.waveFrequency()[i]));
    }

    // Action
    const Vector3Dd rippled = ripples(POINT, amount, 0, 0.25, 3);
    const Vector3Dd waved = waves(POINT, amount, 0, 0.25, 3);

    // Assert
    expectVector(rippled, ripple.normalized(), SINE_ERROR);
    expectVector(waved, wave.normalized(), SINE_ERROR);
}

/// With one source, the phase is the distance to it by the frequency
TEST_F(BumpTextureFixtureTest, given_frequency_when_ripplesAndWaves_then_phaseGrowsWithTheDistance)
{
    // 1. Arrange
    const double frequency = 0.35;
    const double distance = POINT.subtract(utils.waveSources()[0]).length();
    const double waveFrequency = utils.waveFrequency()[0];
    const double rippleHeight = 0.2 * std::sin(2 * M_PI * frequency * distance);
    const double waveHeight = 0.2 / waveFrequency *
        std::sin(2 * M_PI * frequency * waveFrequency * distance);

    // Action
    const Vector3Dd rippled = ripples(POINT, 0.2, frequency, 0, 1);
    const Vector3Dd waved = waves(POINT, 0.2, frequency, 0, 1);

    // Assert
    expectVector(rippled, NORMAL.add(directionFromSource(0).multiply(rippleHeight)).normalized(), SINE_ERROR);
    expectVector(waved, NORMAL.add(directionFromSource(0).multiply(waveHeight)).normalized(),
        SINE_ERROR / waveFrequency);
}

TEST_F(BumpTextureFixtureTest, given_pointOnTheSource_when_ripplesAndWaves_then_normalIsKept)
{
    // 1. Arrange
    const Vector3Dd source = utils.waveSources()[0];

    // Action
    const Vector3Dd rippled = ripples(source, 0.5, 1, 0.1, 1);
    const Vector3Dd waved = waves(source, 0.5, 1, 0.1, 1);

    // Assert
    expectVector(rippled, NORMAL, 1.0e-12);
    expectVector(waved, NORMAL, 1.0e-12);
}

/// Dents scale the same vector noise by the cube of the scalar one
TEST_F(BumpTextureFixtureTest, given_point_when_bumpsAndDents_then_vectorNoiseIsAdded)
{
    // 1. Arrange
    Vector3Dd difference;
    noise->differentialNoise(&difference, POINT.x(), POINT.y(), POINT.z());
    const double depth = std::pow(noise->noise(POINT.x(), POINT.y(), POINT.z()), 3);

    // Action
    const Vector3Dd bumped = noiseBump(&BumpTextureFixture::bumps, POINT, 0.9, NORMAL);
    const Vector3Dd dented = noiseBump(&BumpTextureFixture::dents, POINT, 0.9, NORMAL);

    // Assert
    expectVector(bumped, NORMAL.add(difference.multiply(0.9)).normalized(), 1.0e-12);
    expectVector(dented, NORMAL.add(difference.multiply(0.9 * depth)).normalized(), 1.0e-12);
    EXPECT_GE(depth, 1.0e-6);
    EXPECT_LE(depth, 1.0);
}

/**
The added vector is a sum of absolute values, of at most 2 in each
component as the amplitude of the octaves is halved.
*/
TEST_F(BumpTextureFixtureTest, given_amount_when_wrinkles_then_addedVectorIsPositiveAndProportional)
{
    // 1. Arrange
    const Vector3Dd vertical(0, 0, 1);

    for ( const double amount : {0.1, 0.5, 2.0} ) {
        // Action
        const Vector3Dd unitary = noiseBump(&BumpTextureFixture::wrinkles, POINT, 1.0, vertical);
        const Vector3Dd wrinkled = noiseBump(&BumpTextureFixture::wrinkles, POINT, amount, vertical);

        // Assert
        EXPECT_NEAR(wrinkled.length(), 1.0, 1.0e-12);
        EXPECT_GT(wrinkled.x(), 0.0);
        EXPECT_GT(wrinkled.y(), 0.0);
        // Both normals are in the plane of the vertical and the added vector
        EXPECT_NEAR(wrinkled.x() * unitary.y(), wrinkled.y() * unitary.x(), 1.0e-12);
        // (a w) / (1 + a h), where w and h are the added vector for the amount 1
        const double slope = unitary.x() / unitary.z();
        const double scaledSlope = wrinkled.x() / wrinkled.z();
        EXPECT_EQ(scaledSlope > slope, amount > 1.0);
    }
}

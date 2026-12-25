#include <cmath>
#include <gtest/gtest.h>
#include "java/util/Random.h"
#include "vsdk/toolkit/media/palette/RGBAColorPalette.h"
#include "vsdk/toolkit/media/solidTexture/TextureUtils.h"
#include "vsdk/toolkit/media/solidTexture/procedural/ColorTextureFixture.h"

/**
C++ port of `java/base/src/test/vsdk/toolkit/media/solidTexture/procedural/ColorTextureFixtureTest.java`.

With the palette `valueMap` the red component of the color is the value of the
texture function, from 0 to 1.
*/
class ColorTextureFixtureTest : public ::testing::Test
{
  protected:
    static constexpr double EPSILON = 1.0e-9;
    static const int OCTAVES = 4;
    static const int SAMPLES = 200;

    TextureUtils utils;
    ProceduralNoise *noise = nullptr;
    ColorTextureFixture *textures = nullptr;
    RGBAColorPalette valueMap;
    ColorRgba color;

    void SetUp() override
    {
        noise = &utils.getProceduralNoise();
        noise->initialize();
        textures = new ColorTextureFixture(noise, &utils);
        valueMap.addColor(0, 0, 0, 0);
        valueMap.addColor(1, 0, 0, 1);
    }

    void TearDown() override
    {
        delete textures;
    }

    static void expectSameColor(const ColorRgba &actual, const ColorRgba &expected, double tolerance)
    {
        EXPECT_NEAR(actual.getR(), expected.getR(), tolerance);
        EXPECT_NEAR(actual.getG(), expected.getG(), tolerance);
        EXPECT_NEAR(actual.getB(), expected.getB(), tolerance);
        EXPECT_NEAR(actual.getA(), expected.getA(), tolerance);
    }

    void expectColor(double r, double g, double b, double a, double tolerance) const
    {
        expectSameColor(color, ColorRgba(r, g, b, a), tolerance);
    }

    double takeValue()
    {
        const double value = color.getR();
        EXPECT_NEAR(color.getA(), value, EPSILON);
        color = ColorRgba(0, 0, 0, 0);
        return value;
    }
};

TEST_F(ColorTextureFixtureTest, given_point_when_brick_then_mortarSurroundsEachCell)
{
    // 1. Arrange
    const struct { double x, y, z; bool isMortar; } cases[] = {
        {0.5, 0.5, 0.5, false},
        {0.05, 0.5, 0.5, true},
        {0.5, 3.05, 0.5, true},
        {0.5, 0.5, 7.05, true},
        {0.15, 0.95, 0.5, false},
        {-2.05, 0.5, 0.5, true}};
    const ColorRgba mortarColor(0.5, 0.5, 0.5, 0);
    const ColorRgba brickColor(0.8, 0.2, 0.1, 0);

    for ( const auto &c : cases ) {
        SCOPED_TRACE(::testing::Message() << c.x << ", " << c.y << ", " << c.z);
        color = ColorRgba(9, 9, 9, 9);

        // Action
        textures->brick(c.x, c.y, c.z, &color, &mortarColor, &brickColor, 0.1);

        // Assert
        expectSameColor(color, c.isMortar ? mortarColor : brickColor, 0.0);
    }
}

/// The parity of the cell decides; the tolerance keeps a face in one cell
TEST_F(ColorTextureFixtureTest, given_point_when_checker_then_neighborCellsAlternate)
{
    // 1. Arrange
    const struct { double x, y, z; bool isEven; } cases[] = {
        {0.5, 0.5, 0.5, true},
        {1.5, 0.5, 0.5, false},
        {1.5, 1.5, 0.5, true},
        {1.5, 1.5, 1.5, false},
        {-0.5, 0.5, 0.5, false},
        {-0.5, -0.5, 0.5, true},
        {-1.5, 0.5, 0.5, true},
        {0.99999999999, 0.5, 0.5, false},
        {1.0, 0.5, 0.5, false}};
    const ColorRgba oddColor(1, 0, 0, 0.25);
    const ColorRgba evenColor(0, 0, 1, 0.5);

    for ( const auto &c : cases ) {
        SCOPED_TRACE(::testing::Message() << c.x << ", " << c.y << ", " << c.z);
        color = ColorRgba(0, 0, 0, 0);

        // Action
        textures->checker(c.x, c.y, c.z, &color, &oddColor, &evenColor, 1.0e-6);

        // Assert
        expectSameColor(color, c.isEven ? evenColor : oddColor, 0.0);
    }
}

TEST_F(ColorTextureFixtureTest, given_direction_when_gradient_then_valueGrowsAlongIt)
{
    // 1. Arrange
    const double cases[][4] = {
        {1, 0, 0, 0.25}, {0, 1, 0, 0.5}, {0, 0, 1, 0.125}, {1, 1, 0, 0.75}, {0, 0, 0, 0.0}};

    for ( const double *c : cases ) {
        // Action
        textures->gradient(-3.25, 2.5, 1.125, 0, &valueMap, Vector3Dd(c[0], c[1], c[2]), OCTAVES, &color);

        // Assert
        EXPECT_NEAR(takeValue(), c[3], EPSILON);
    }
}

TEST_F(ColorTextureFixtureTest, given_sumGreaterThanOne_when_gradient_then_itStartsAgain)
{
    // Action
    textures->gradient(0.75, 0.5, 0, 0, &valueMap, Vector3Dd(1, 1, 0), OCTAVES, &color);

    // Assert
    EXPECT_NEAR(takeValue(), 0.25, EPSILON);
}

TEST_F(ColorTextureFixtureTest, given_noPalette_when_gradient_then_colorIsNotChanged)
{
    // Action
    textures->gradient(0.75, 0.5, 0, 0.5, nullptr, Vector3Dd(1, 0, 0), OCTAVES, &color);

    // Assert
    expectColor(0, 0, 0, 0, 0.0);
}

TEST_F(ColorTextureFixtureTest, given_point_when_onionAndLeopard_then_valuesAreTheirFunctions)
{
    // Action
    // Distance 7 / 2 to the origin
    textures->onion(1.0, -1.5, 3.0, 0, OCTAVES, &valueMap, &color);
    const double onion = takeValue();
    textures->leopard(M_PI / 2, M_PI / 2, 0, 0, OCTAVES, &valueMap, &color);
    const double leopard = takeValue();
    textures->leopard(0, M_PI, 0, 0, OCTAVES, nullptr, &color);

    // Assert
    EXPECT_NEAR(onion, 0.5, EPSILON);
    EXPECT_NEAR(leopard, 4.0 / 9.0, EPSILON);
    expectColor(0, 0, 0, 0, EPSILON);
}

/// Without palette, these textures are gray levels that are added to the color
TEST_F(ColorTextureFixtureTest, given_noPalette_when_grayTextures_then_valueIsAddedToEachComponent)
{
    // 1. Arrange
    const double spot = noise->noise(0.3, 0.4, 0.5);
    textures->granite(0.3, 0.4, 0.5, &valueMap, &color);
    const double granite = takeValue();
    const double leopard = std::pow(std::sin(0.3) + std::sin(0.4) + std::sin(0.5), 2) / 9;
    const double onion = std::sqrt(0.5);
    const double sum = 0.1 + spot + granite + leopard + onion;
    color = ColorRgba(0.1, 0.1, 0.1, 0.1);

    // Action
    textures->spotted(0.3, 0.4, 0.5, nullptr, &color);
    textures->granite(0.3, 0.4, 0.5, nullptr, &color);
    textures->leopard(0.3, 0.4, 0.5, 0, OCTAVES, nullptr, &color);
    textures->onion(0.3, 0.4, 0.5, 0, OCTAVES, nullptr, &color);

    // Assert
    expectColor(sum, sum, sum, 0.1, EPSILON);
    // Six octaves of at most 1/2, each one with half the amplitude
    EXPECT_GE(granite, 0.0);
    EXPECT_LE(granite, 1.0);
}

TEST_F(ColorTextureFixtureTest, given_palette_when_spottedAndBozo_then_valueIsTheNoise)
{
    // Action
    textures->spotted(0.3, 0.4, 0.5, &valueMap, &color);
    const double spotted = takeValue();
    textures->bozo(0.3, 0.4, 0.5, 0, OCTAVES, &valueMap, &color);
    const double bozo = takeValue();

    // Assert
    EXPECT_NEAR(spotted, noise->noise(0.3, 0.4, 0.5), EPSILON);
    EXPECT_EQ(bozo, spotted);
}

/// The turbulence evaluates the texture at a point moved by the vector turbulence
TEST_F(ColorTextureFixtureTest, given_turbulence_when_textured_then_itIsTheTextureOfTheMovedPoint)
{
    // 1. Arrange
    const double amount = 0.6;
    const Vector3Dd p(1.3, 0.4, 2.5);
    Vector3Dd turbulence;
    noise->differentialTurbulence(&turbulence, p.x(), p.y(), p.z(), OCTAVES);
    const Vector3Dd m = p.add(turbulence.multiply(amount));
    const Vector3Dd direction(1, 1, 1);

    // Action
    textures->bozo(p.x(), p.y(), p.z(), amount, OCTAVES, &valueMap, &color);
    const double bozo = takeValue();
    textures->gradient(p.x(), p.y(), p.z(), amount, &valueMap, direction, OCTAVES, &color);
    const double gradient = takeValue();
    textures->leopard(p.x(), p.y(), p.z(), amount, OCTAVES, &valueMap, &color);
    const double leopard = takeValue();
    textures->onion(p.x(), p.y(), p.z(), amount, OCTAVES, &valueMap, &color);
    const double onion = takeValue();

    // Assert
    textures->bozo(m.x(), m.y(), m.z(), 0, OCTAVES, &valueMap, &color);
    EXPECT_NEAR(bozo, takeValue(), EPSILON);
    textures->gradient(m.x(), m.y(), m.z(), 0, &valueMap, direction, OCTAVES, &color);
    EXPECT_NEAR(gradient, takeValue(), EPSILON);
    textures->leopard(m.x(), m.y(), m.z(), 0, OCTAVES, &valueMap, &color);
    EXPECT_NEAR(leopard, takeValue(), EPSILON);
    textures->onion(m.x(), m.y(), m.z(), 0, OCTAVES, &valueMap, &color);
    EXPECT_NEAR(onion, takeValue(), EPSILON);
    EXPECT_GT(m.subtract(p).length(), 1.0e-3);
}

/// White, green, blue and red for noises under 0.4, 0.6, 0.8 and 1
TEST_F(ColorTextureFixtureTest, given_noPalette_when_bozo_then_colorDependsOnTheNoiseLevel)
{
    // 1. Arrange
    java::Random random(5LL);
    int used[4] = {0, 0, 0, 0};

    for ( int i = 0; i < SAMPLES; i++ ) {
        const double x = 30 * random.nextDouble();
        const double level = noise->noise(x, 0.5, 0.5);
        color = ColorRgba(0, 0, 0, 0);

        // Action
        textures->bozo(x, 0.5, 0.5, 0, OCTAVES, nullptr, &color);

        // Assert
        if ( level < 0.4 ) {
            used[0]++;
            expectColor(1, 1, 1, 0, 0.0);
        }
        else if ( level < 0.6 ) {
            used[1]++;
            expectColor(0, 1, 0, 0, 0.0);
        }
        else if ( level < 0.8 ) {
            used[2]++;
            expectColor(0, 0, 1, 0, 0.0);
        }
        else {
            used[3]++;
            expectColor(1, 0, 0, 0, 0.0);
        }
    }
    for ( const int count : used ) {
        EXPECT_GT(count, 0);
    }
}

/// Veins perpendicular to x, as a triangle wave of period 1
TEST_F(ColorTextureFixtureTest, given_noTurbulence_when_marble_then_valueIsATriangleWaveOfX)
{
    // 1. Arrange
    const double cases[][2] = {{0.0, 0.0}, {0.25, 0.5}, {0.5, 1.0}, {1.75, 0.5}, {-0.125, 0.25}};

    for ( const double *c : cases ) {
        // Action
        textures->marble(c[0], 0.3, 0.7, 0, OCTAVES, &valueMap, &color);

        // Assert
        EXPECT_NEAR(takeValue(), c[1], EPSILON);
    }
}

TEST_F(ColorTextureFixtureTest, given_noPalette_when_marble_then_redIsConstantAndTheRestFollowsTheWave)
{
    // Action
    textures->marble(0.25, 0.3, 0.7, 0, OCTAVES, nullptr, &color);

    // Assert
    expectColor(0.9, 0.4, 0.4, 0, EPSILON);
}

TEST_F(ColorTextureFixtureTest, given_turbulence_when_marble_then_xIsMovedByTheScalarTurbulence)
{
    // 1. Arrange
    const double moved = 0.1 + 0.8 * noise->turbulence(0.1, 0.3, 0.7, OCTAVES);

    // Action
    textures->marble(0.1, 0.3, 0.7, 0.8, OCTAVES, &valueMap, &color);
    const double value = takeValue();
    textures->marble(moved, 0, 0, 0, OCTAVES, &valueMap, &color);

    // Assert
    EXPECT_NEAR(value, takeValue(), EPSILON);
}

/// Rings around the z axis, as a triangle wave of the distance to it
TEST_F(ColorTextureFixtureTest, given_noTurbulence_when_wood_then_ringsSurroundTheAxis)
{
    // 1. Arrange
    const double cases[][6] = {
        {0.15, 0.2, 0.5, 0.666, 0.312, 0.2},
        {0.3, 0.4, 1.0, 0.4, 0.133, 0.066},
        {3.0, 4.0, 0.0, 0.666, 0.312, 0.2},
        {-0.42, 0.56, 0.6, 0.666, 0.312, 0.2}};

    for ( const double *c : cases ) {
        SCOPED_TRACE(::testing::Message() << c[0] << ", " << c[1]);

        // Action
        textures->wood(c[0], c[1], 9.3, 0, OCTAVES, &valueMap, &color);
        const double value = takeValue();

        // Assert
        EXPECT_NEAR(value, c[2], EPSILON);
        if ( std::fabs(c[2] - 0.6) > EPSILON ) {
            textures->wood(c[0], c[1], 9.3, 0, OCTAVES, nullptr, &color);
            expectColor(c[3], c[4], c[5], 0, 0.0);
        }
        color = ColorRgba(0, 0, 0, 0);
    }
}

/**
Without octaves the bands only depend on z, with 1.1 of them per unit:
((1 + sin(2 pi 1.1 z)) / 2) ^ 0.77.
*/
TEST_F(ColorTextureFixtureTest, given_noOctaves_when_agate_then_bandsArePerpendicularToZ)
{
    for ( const double z : {0.0, 0.1, 0.3, 0.45, 0.8, 2.2, -0.3} ) {
        // 1. Arrange
        const double expected = std::pow((1 + std::sin(2 * M_PI * 1.1 * z)) / 2, 0.77);

        // Action
        textures->agate(5.0, -3.0, z, 0, &valueMap, &color);

        // Assert
        EXPECT_NEAR(takeValue(), expected, 0.01) << z;
    }
}

TEST_F(ColorTextureFixtureTest, given_noPalette_when_agate_then_colorDependsOnTheBand)
{
    // 1. Arrange
    int used[3] = {0, 0, 0};

    for ( int i = 0; i < SAMPLES; i++ ) {
        const double z = i / 100.0;
        textures->agate(0, 0, z, 0, &valueMap, &color);
        const double band = takeValue();

        // Action
        textures->agate(0, 0, z, 0, nullptr, &color);

        // Assert
        if ( band < 0.5 ) {
            used[0]++;
            expectColor(1 - band / 10, 1 - band / 5, 1 - band, 0, EPSILON);
        }
        else if ( band < 0.6 ) {
            used[1]++;
            expectColor(0.9, 0.7, 1 - band, 0, EPSILON);
        }
        else {
            used[2]++;
            expectColor(1.6 - band, 1.3 - band, 1 - band, 0, EPSILON);
        }
        color = ColorRgba(0, 0, 0, 0);
    }
    for ( const int count : used ) {
        EXPECT_GT(count, 0);
    }
}

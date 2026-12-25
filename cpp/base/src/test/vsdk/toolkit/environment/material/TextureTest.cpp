#include <gtest/gtest.h>
#include "vsdk/toolkit/environment/material/Texture.h"

TEST(TextureTest, KeepsAConstantLevel) {
    // 1. Arrange
    const unsigned char data[6] = {255, 255, 255, 255, 255, 255};
    const Texture texture(3, 2, 1, data);

    for ( double t = 0.05; t < 1.0; t += 0.1 ) {
        // Action
        const ColorRgb color = texture.evaluateColor(t, 1.0 - t * t);

        // Assert
        EXPECT_NEAR(1.0, color.getR(), 1e-12);
        EXPECT_NEAR(1.0, color.getG(), 1e-12);
        EXPECT_NEAR(1.0, color.getB(), 1e-12);
    }
}

// The fractional part of -1e-18 is rounded to 1, the place of the first texel
TEST(TextureTest, TakesTheFirstTexelAtTinyNegativeCoordinates) {
    // 1. Arrange
    unsigned char data[25];
    int i;
    for ( i = 0; i < 25; i++ ) {
        data[i] = (unsigned char)(200 - 5 * i);
    }

    for ( int size = 1; size <= 5; size++ ) {
        const Texture texture(size, size, 1, data);

        // Action
        const ColorRgb expected = texture.evaluateColor(0, 0);
        const ColorRgb color = texture.evaluateColor(-1e-18, -1e-18);

        // Assert
        EXPECT_GT(expected.getR(), 0.0);
        EXPECT_NEAR(expected.getR(), color.getR(), 1e-12);
    }
}


// Cases of `java/base/src/test/vsdk/toolkit/environment/material/TextureTest.java`

namespace {

void expectColorNear(const ColorRgb &expected, const ColorRgb &actual, double tolerance) {
    EXPECT_NEAR(expected.getR(), actual.getR(), tolerance);
    EXPECT_NEAR(expected.getG(), actual.getG(), tolerance);
    EXPECT_NEAR(expected.getB(), actual.getB(), tolerance);
}

const ColorRgb BLACK(0, 0, 0);

}

TEST(TextureTest, given_noData_when_evaluating_then_theColorIsBlack) {
    // 1. Arrange
    const unsigned char data[6] = {1, 2, 3, 4, 5, 6};
    const Texture empty;
    const Texture withoutData(2, 2, 3, nullptr);
    const Texture withoutPixels(0, 2, 3, data);

    // Action / Assert
    expectColorNear(BLACK, empty.evaluateColor(0.3, 0.7), 0.0);
    expectColorNear(BLACK, withoutData.evaluateColor(0.3, 0.7), 0.0);
    expectColorNear(BLACK, withoutPixels.evaluateColor(0.3, 0.7), 0.0);
    EXPECT_EQ(0, empty.getWidth() + empty.getHeight() + empty.getChannels());
    EXPECT_EQ(nullptr, withoutData.getData());
    EXPECT_EQ(nullptr, withoutPixels.getData());
}

TEST(TextureTest, given_aTexture_when_changingTheGivenData_then_theTextureKeepsItsOwn) {
    // 1. Arrange
    unsigned char data[6] = {1, 2, 3, 4, 5, 6};
    const Texture texture(2, 1, 3, data);

    // Action
    data[0] = 100;

    // Assert
    EXPECT_EQ(2, texture.getWidth());
    EXPECT_EQ(1, texture.getHeight());
    EXPECT_EQ(3, texture.getChannels());
    for ( int i = 0; i < 6; i++ ) {
        EXPECT_EQ(i + 1, texture.getData()[i]);
    }
}

TEST(TextureTest, given_theSameLevelsInOneThreeAndFourChannels_when_evaluating_then_theColorsAreEqual) {
    // 1. Arrange
    const double coordinates[][2] = {{0, 0}, {0.3, 0.2}, {0.6, 0.9}, {0.99, 0.99}};
    // Levels over 127 check that the bytes are unsigned
    const unsigned char gray[4] = {10, 250, 130, 60};
    unsigned char rgb[12] = {};
    unsigned char rgba[16] = {};
    for ( int i = 0; i < 4; i++ ) {
        for ( int c = 0; c < 3; c++ ) {
            rgb[3 * i + c] = gray[i];
            rgba[4 * i + c] = gray[i];
        }
    }

    for ( const double *c : coordinates ) {
        // Action
        const ColorRgb expected = Texture(2, 2, 1, gray).evaluateColor(c[0], c[1]);
        const ColorRgb fromRgb = Texture(2, 2, 3, rgb).evaluateColor(c[0], c[1]);
        const ColorRgb fromRgba = Texture(2, 2, 4, rgba).evaluateColor(c[0], c[1]);

        // Assert
        EXPECT_GT(expected.getR(), 0.0);
        EXPECT_EQ(expected.getR(), expected.getG());
        EXPECT_EQ(expected.getR(), expected.getB());
        expectColorNear(expected, fromRgb, 0.0);
        expectColorNear(expected, fromRgba, 0.0);
    }
}

TEST(TextureTest, given_twoChannels_when_evaluating_then_theColorIsBlack) {
    // 1. Arrange
    const unsigned char data[2] = {100, 100};
    const Texture texture(1, 1, 2, data);

    // Action / Assert
    expectColorNear(BLACK, texture.evaluateColor(0.5, 0.5), 0.0);
}

TEST(TextureTest, given_aTexture_when_evaluatingAtPointsThatDifferInIntegers_then_itRepeats) {
    // 1. Arrange
    const unsigned char data[12] = {9, 80, 70, 60, 50, 40, 30, 20, 10, 100, 90, 11};
    const Texture texture(2, 2, 3, data);
    const ColorRgb expected = texture.evaluateColor(0.25, 0.75);

    // Action / Assert
    expectColorNear(expected, texture.evaluateColor(3.25, 0.75), 1e-9);
    expectColorNear(expected, texture.evaluateColor(-0.75, -5.25), 1e-9);
}

// The first texel is that of the bottom left corner
TEST(TextureTest, given_aTexture_when_evaluatingItsCorners_then_theRowsGoUp) {
    // 1. Arrange
    const unsigned char first[12] = {100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    const unsigned char second[12] = {0, 0, 0, 0, 0, 0, 0, 0, 100, 0, 0, 100};
    const Texture red(2, 2, 3, first);
    const Texture top(2, 2, 3, second);

    // Action
    const ColorRgb corner = red.evaluateColor(0, 0);
    const ColorRgb bottomRow = top.evaluateColor(0.2, 0);
    const ColorRgb topRow = top.evaluateColor(0.2, 0.9);

    // Assert
    EXPECT_GT(corner.getR(), 0.0);
    EXPECT_EQ(0.0, bottomRow.getB());
    EXPECT_GT(topRow.getB(), 0.0);
}

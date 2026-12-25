#include <gtest/gtest.h>

#include <stdint.h>

#include <vector>

#include "vsdk/toolkit/render/dithering/Dithering.h"

/*
C++ counterpart of Java's `DitheringTest`.
*/
namespace {

uint32_t hashOf(const uint8_t* values, unsigned count)
{
    uint32_t hash = 0x811c9dc5U;
    for ( unsigned i = 0; i < count; i++ ) {
        hash = (hash ^ values[i]) * 0x01000193U;
    }
    return hash;
}

const Dithering::Method METHODS[3] = {
    Dithering::Method::Nearest, Dithering::Method::Ordered, Dithering::Method::FloydSteinberg
};

/** A palette of the two extremes: black and white, with 6 bits by channel. */
void initBlackAndWhite(Dithering::Palette& palette)
{
    palette.setCount(2);
    for ( int c = 0; c < 3; c++ ) {
        palette.getRgb()[c] = 0;
        palette.getRgb()[3 + c] = 63;
    }
}

}

TEST(DitheringTest, matchesCppPaletteAndConversions)
{
    // 1. Arrange
    const unsigned width = 47;
    const unsigned height = 19;
    std::vector<uint8_t> rgb(width * height * 3);
    std::vector<uint8_t> indices(width * height);
    for ( unsigned i = 0; i < rgb.size(); i++ ) {
        rgb[i] = (uint8_t)((i * 73 + i / 7 * 19 + 11) % 256);
    }
    const uint32_t expected[3][4] = {
        {0x82e89bfeU, 0x20ce637dU, 0xe6e355b9U, 0x6476640cU},
        {0x91e3e123U, 0x48fded21U, 0x99eab687U, 0xd011121cU},
        {0x4a6012d3U, 0x919e026dU, 0x738c2aecU, 0x4bc57a28U}
    };
    const unsigned counts[3] = {2, 16, 256};

    // Action / Assert
    for ( int t = 0; t < 3; t++ ) {
        Dithering::Palette palette;
        ASSERT_TRUE(Dithering::optimizePalette(rgb.data(), width, height, counts[t], &palette));
        uint32_t hash = 0x811c9dc5U;
        for ( unsigned i = 0; i < counts[t] * 3; i++ ) {
            hash = (hash ^ (uint32_t)palette.getRgb()[i]) * 0x01000193U;
        }
        EXPECT_EQ(expected[t][0], hash);
        for ( int m = 0; m < 3; m++ ) {
            ASSERT_TRUE(Dithering::convert(METHODS[m], rgb.data(), width, height, palette, indices.data()));
            EXPECT_EQ(expected[t][m + 1], hashOf(indices.data(), width * height));
        }
    }

    // Action
    Dithering::orderedRgb565(rgb.data(), width, height);

    // Assert
    EXPECT_EQ(0x4292ca03U, hashOf(rgb.data(), (unsigned)rgb.size()));
}

TEST(DitheringTest, rejectsInvalidInputs)
{
    // 1. Arrange
    Dithering::Palette palette;
    palette.setCount(0);
    const uint8_t rgb[3] = {0, 0, 0};
    uint8_t indices[1];

    // Action
    bool convertSucceeded = Dithering::convert(Dithering::Method::Nearest, rgb, 1, 1, palette, indices);
    bool withoutColors = Dithering::optimizePalette(rgb, 1, 1, 0, &palette);
    bool withTooManyColors = Dithering::optimizePalette(rgb, 1, 1, Dithering::MAX_COLORS + 1, &palette);

    // Assert
    EXPECT_FALSE(convertSucceeded);
    EXPECT_FALSE(withoutColors);
    EXPECT_FALSE(withTooManyColors);
    // Without pixels there is nothing to convert
    Dithering::orderedRgb565(nullptr, 1, 1);
}

TEST(DitheringTest, given_imageOfFewColors_when_paletteOptimized_then_theyAreKeptWithoutErrors)
{
    // 1. Arrange: four colors that survive the reduction to 5 bits
    const uint8_t colors[4][3] = {{0, 0, 0}, {255, 0, 0}, {0, 255, 0}, {255, 255, 255}};
    uint8_t rgb[8 * 8 * 3];
    for ( int i = 0; i < 64; i++ ) {
        for ( int c = 0; c < 3; c++ ) {
            rgb[3 * i + c] = colors[(i + i / 8) % 4][c];
        }
    }
    Dithering::Palette palette;
    uint8_t indices[64];

    // Action
    ASSERT_TRUE(Dithering::optimizePalette(rgb, 8, 8, 8, &palette));

    // Assert
    EXPECT_EQ(8U, palette.getCount());
    const Dithering::Method exact[2] = {Dithering::Method::Nearest, Dithering::Method::FloydSteinberg};
    for ( int m = 0; m < 2; m++ ) {
        ASSERT_TRUE(Dithering::convert(exact[m], rgb, 8, 8, palette, indices));
        for ( int i = 0; i < 64; i++ ) {
            for ( int c = 0; c < 3; c++ ) {
                EXPECT_EQ(rgb[3 * i + c] == 255 ? 63 : 0, palette.getRgb()[3 * indices[i] + c]) << i;
            }
        }
    }
}

TEST(DitheringTest, given_flatGray_when_dithered_then_theMeanIsKeptAndNearestLosesIt)
{
    // 1. Arrange: a quarter of the way from black to white
    std::vector<uint8_t> rgb(32 * 32 * 3, 64);
    Dithering::Palette palette;
    uint8_t indices[32 * 32];
    initBlackAndWhite(palette);
    int whites[3] = {0, 0, 0};

    // Action
    for ( int m = 0; m < 3; m++ ) {
        ASSERT_TRUE(Dithering::convert(METHODS[m], rgb.data(), 32, 32, palette, indices));
        for ( int i = 0; i < 32 * 32; i++ ) {
            whites[m] += indices[i];
        }
    }

    // Assert: 257 = 1024 * 64 / 255 pixels must be white
    EXPECT_EQ(0, whites[0]);
    EXPECT_NEAR(257, whites[1], 16);
    EXPECT_NEAR(257, whites[2], 16);
}

TEST(DitheringTest, given_flatGray_when_convertedToRgb565_then_eachBlockOf8x8KeepsItsMean)
{
    // 1. Arrange
    std::vector<uint8_t> rgb(8 * 8 * 3, 100);
    std::vector<uint8_t> extremes(8 * 8 * 3);
    for ( unsigned i = 0; i < extremes.size(); i++ ) {
        extremes[i] = i % 2 == 0 ? 0 : 255;
    }
    const std::vector<uint8_t> original = extremes;

    // Action
    Dithering::orderedRgb565(rgb.data(), 8, 8);
    Dithering::orderedRgb565(extremes.data(), 8, 8);

    // Assert
    for ( int c = 0; c < 3; c++ ) {
        const int levels = c == 1 ? 63 : 31;
        double sum = 0;
        for ( int i = 0; i < 64; i++ ) {
            const int value = rgb[3 * i + c];
            sum += value;
            // Only the two levels around the value are used
            EXPECT_LE(value > 100 ? value - 100 : 100 - value, 255 / levels + 1);
        }
        EXPECT_NEAR(100.0, sum / 64, 1.0) << c;
    }
    EXPECT_EQ(original, extremes);
}

TEST(DitheringTest, given_orderedMatrix_when_listed_then_hasEachThresholdOnceAndIsPeriodic)
{
    // 1. Arrange
    bool seen[64] = {};

    // Action
    for ( unsigned y = 0; y < 8; y++ ) {
        for ( unsigned x = 0; x < 8; x++ ) {
            const int threshold = Dithering::orderedThreshold(x, y);
            ASSERT_GE(threshold, 0);
            ASSERT_LT(threshold, 64);
            EXPECT_FALSE(seen[threshold]);
            seen[threshold] = true;
            EXPECT_EQ(threshold, Dithering::orderedThreshold(x + 8, y + 16));
        }
    }

    // Assert
    for ( int i = 0; i < 64; i++ ) {
        EXPECT_TRUE(seen[i]) << i;
    }
}

#include <gtest/gtest.h>
#include "vsdk/toolkit/common/Owned.h"
#include "vsdk/toolkit/common/color/ColorEquality.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"

TEST(RGBPixelTest, given_color_when_imported_then_componentsAreClampedAndScaled) {
    struct Case {
        double r;
        double g;
        double b;
        const char * expected;
    };
    const Case cases[] = {
        {0.0, 0.2, 1.0, "<0, 51, 255>"},
        {0.4, 0.6, 0.8, "<102, 153, 204>"},
        {-1.0, 2.0, 0.0, "<0, 255, 0>"},
        {1.5, -0.5, 7.0, "<255, 0, 255>"},
        {0.0, 0.0, -2.0, "<0, 0, 0>"}};
    for ( const Case &testCase : cases ) {
        const double r = testCase.r;
        const double g = testCase.g;
        const double b = testCase.b;
        const char * expected = testCase.expected;
        // 1. Arrange
        RGBPixel pixel;

        // Action
        pixel.importFromColorRgb(ColorRgb(r, g, b));

        // Assert
        EXPECT_EQ(text(pixel), expected);
    }
}

TEST(RGBPixelTest, given_everyByteValue_when_importedFromItsColor_then_itIsKept) {
    // 1. Arrange
    RGBPixel pixel;

    for ( int i = 0; i < 256; i++ ) {
        // Action
        pixel.importFromColorRgb(ColorRgb(i / 255.0, 0, 0));

        // Assert
        EXPECT_EQ(pixel.getR() & 0xFF, i);
    }
}

TEST(RGBPixelTest, given_oneComponent_when_isBlack_then_anyValueCounts) {
    // 1. Arrange
    RGBPixel black;
    RGBPixel red;
    RGBPixel green;
    RGBPixel blue;

    // Action
    red.setR((char)1);
    green.setG((char)-1);
    blue.setB((char)255);

    // Assert
    EXPECT_TRUE(black.isBlack());
    EXPECT_FALSE(red.isBlack());
    EXPECT_FALSE(green.isBlack());
    EXPECT_FALSE(blue.isBlack());
    EXPECT_EQ(green.getG(), (char)255);
    EXPECT_EQ(blue.getB(), (char)255);
}

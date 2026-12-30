#include <gtest/gtest.h>
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/background/SimpleBackground.h"

TEST(SimpleBackgroundTest, given_aNewBackground_when_sampled_then_itIsBlack) {
    // 1. Arrange
    SimpleBackground background;

    // Action
    const ColorRgb color = background.colorInDireccion(Vector3Dd(1, 0, 0));

    // Assert
    EXPECT_EQ(0, color.r());
    EXPECT_EQ(0, color.g());
    EXPECT_EQ(0, color.b());
}

TEST(SimpleBackgroundTest, given_aColor_when_sampled_then_itIsTheSameInEveryDirection) {
    // 1. Arrange
    SimpleBackground background;
    background.setColor(0.25, 0.5, 0.75);
    const Vector3Dd directions[2] = {Vector3Dd(0, 0, 1), Vector3Dd(0, 0, -1)};

    for ( int i = 0; i < 2; i++ ) {
        // Action
        const ColorRgb color = background.colorInDireccion(directions[i]);

        // Assert
        EXPECT_EQ(0.25, color.r());
        EXPECT_EQ(0.5, color.g());
        EXPECT_EQ(0.75, color.b());
    }
}

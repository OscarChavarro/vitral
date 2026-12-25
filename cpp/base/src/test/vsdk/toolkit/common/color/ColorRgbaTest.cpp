#include <vector>
#include <gtest/gtest.h>
#include "vsdk/toolkit/common/ElementExpectations.h"
#include "vsdk/toolkit/common/color/ColorRgba.h"

static std::vector<double> components(ColorRgba c)
{
    return {c.getR(), c.getG(), c.getB(), c.getA()};
}

TEST(ColorRgbaTest, given_noArguments_when_constructed_then_colorIsTransparentBlack) {
    // Action
    const ColorRgba color = ColorRgba();

    // Assert
    expectElements({0.0, 0.0, 0.0, 0.0}, components(color));
}

TEST(ColorRgbaTest, given_color_when_copied_then_laterChangesDoNotReachTheCopies) {
    // 1. Arrange
    ColorRgba original = ColorRgba(0.1, 0.2, 0.3, 0.4);
    ColorRgba assigned = ColorRgba(1.0, 1.0, 1.0, 1.0);

    // Action
    const ColorRgba constructed = ColorRgba(original);
    assigned = original;
    original.setR(0.5);
    original.setG(0.6);
    original.setB(0.7);
    original.setA(0.8);

    // Assert
    expectElements({0.5, 0.6, 0.7, 0.8}, components(original));
    expectElements({0.1, 0.2, 0.3, 0.4}, components(constructed));
    expectElements({0.1, 0.2, 0.3, 0.4}, components(assigned));
}

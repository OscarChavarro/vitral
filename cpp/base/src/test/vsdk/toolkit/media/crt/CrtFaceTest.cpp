#include <gtest/gtest.h>

#include "vsdk/toolkit/media/crt/CrtFace.h"

TEST(CrtFaceTest, given_wideWindow_when_square_then_theFaceIsInTheCenter) {
    const CrtFace face(1000, 600, true);

    EXPECT_EQ(face.getX(), 200);
    EXPECT_EQ(face.getY(), 0);
    EXPECT_EQ(face.getWidth(), 600);
    EXPECT_EQ(face.getHeight(), 600);
}

TEST(CrtFaceTest, given_flatFace_when_mapped_then_cornersAreTheLimitsOfTheCoordinates) {
    const CrtFace face(1000, 600, true);
    double x;
    double y;

    EXPECT_TRUE(face.windowToCalligraphic(200.0, 0.0, x, y));
    EXPECT_DOUBLE_EQ(x, -1.0);
    EXPECT_DOUBLE_EQ(y, 1.0);
    EXPECT_TRUE(face.windowToCalligraphic(500.0, 450.0, x, y));
    EXPECT_DOUBLE_EQ(x, 0.0);
    EXPECT_DOUBLE_EQ(y, -0.5);
    EXPECT_FALSE(face.windowToCalligraphic(100.0, 300.0, x, y));
    EXPECT_LT(x, -1.0);
}

TEST(CrtFaceTest, given_curvedFace_when_mapped_then_itIsTheMapOfTheShader) {
    CrtFace face(800, 600, false);
    face.setCurvature(0.06);
    double x;
    double y;

    // The middle of the right border: r2 = a^2 / (a^2 + 1), with a = 4 / 3
    EXPECT_FALSE(face.windowToCalligraphic(800.0, 300.0, x, y));
    EXPECT_NEAR(x, (1.0 + 0.06 * 0.64) * 1.03, 1.0e-12);
    EXPECT_NEAR(y, 0.0, 1.0e-12);
}

TEST(CrtFaceTest, given_curvedFace_when_mappedThereAndBack_then_theSamePoint) {
    for (int square = 0; square < 2; square++) {
        CrtFace face(1024, 768, square == 1);
        face.setCurvature(0.06);
        for (int i = -10; i <= 10; i++) {
            for (int j = -10; j <= 10; j++) {
                double windowX;
                double windowY;
                double x;
                double y;
                face.calligraphicToWindow(i / 10.0, j / 10.0, windowX, windowY);
                face.windowToCalligraphic(windowX, windowY, x, y);
                EXPECT_NEAR(x, i / 10.0, 1.0e-12);
                EXPECT_NEAR(y, j / 10.0, 1.0e-12);
            }
        }
    }
}

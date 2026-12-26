#include <gtest/gtest.h>

#include "vsdk/toolkit/media/video/YuvImage.h"

TEST(YuvImageTest, colorHasHalfTheSizeRoundedUp)
{
    YuvImage image;
    image.setSize(5, 3);

    EXPECT_EQ(5, image.getPlaneWidth(0));
    EXPECT_EQ(3, image.getPlaneHeight(0));
    EXPECT_EQ(3, image.getPlaneWidth(1));
    EXPECT_EQ(2, image.getPlaneHeight(2));
    EXPECT_EQ(15, image.getPlane(0).size());
    EXPECT_EQ(6, image.getPlane(1).size());
}

TEST(YuvImageTest, rowsAreOneAfterTheOther)
{
    YuvImage image;
    image.setSize(4, 2);
    const unsigned char row[] = {1, 2, 3, 4};
    image.setRow(0, 1, row);
    image.setRow(2, 0, row);

    EXPECT_EQ(0, image.getPlane(0).get(3));
    EXPECT_EQ(1, image.getPlane(0).get(4));
    EXPECT_EQ(4, image.getPlane(0).get(7));
    EXPECT_EQ(2, image.getPlane(2).get(1));
}

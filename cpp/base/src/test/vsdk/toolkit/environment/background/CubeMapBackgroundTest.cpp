#include <gtest/gtest.h>
#include "vsdk/toolkit/environment/background/CubeMapBackground.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"

TEST(CubeMapBackgroundTest, AxisDirectionsChooseTheCorrespondingFaces)
{
    RGBAImageUncompressed images[6];
    const unsigned char colors[][3] = {
        {255, 0, 0}, {0, 255, 0}, {0, 0, 255},
        {255, 255, 0}, {255, 0, 255}, {0, 255, 255}
    };
    for (int i = 0; i < 6; ++i) {
        ASSERT_TRUE(images[i].init(2, 2));
        for (int y = 0; y < 2; ++y)
            for (int x = 0; x < 2; ++x)
                images[i].putPixel(x, y, colors[i][0], colors[i][1], colors[i][2], (char)255);
    }
    CubeMapBackground background(nullptr, &images[0], &images[1], &images[2],
        &images[3], &images[4], &images[5]);
    const Vector3Dd directions[] = {
        Vector3Dd(0, 1, 0), Vector3Dd(1, 0, 0), Vector3Dd(0, -1, 0),
        Vector3Dd(-1, 0, 0), Vector3Dd(0, 0, -1), Vector3Dd(0, 0, 1)
    };
    for (int i = 0; i < 6; ++i) {
        for (double scale : {1.0, 7.0}) {
            ColorRgb color = background.colorInDireccion(directions[i].multiply(scale));
            EXPECT_DOUBLE_EQ(colors[i][0] / 255.0, color.r());
            EXPECT_DOUBLE_EQ(colors[i][1] / 255.0, color.g());
            EXPECT_DOUBLE_EQ(colors[i][2] / 255.0, color.b());
        }
    }
}

TEST(CubeMapBackgroundTest, MissingFaceAndZeroDirectionReturnBlack)
{
    CubeMapBackground background(nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr);
    for (const Vector3Dd& direction : {Vector3Dd(0, 0, 0), Vector3Dd(1, 0, 0)}) {
        ColorRgb color = background.colorInDireccion(direction);
        EXPECT_DOUBLE_EQ(0, color.r());
        EXPECT_DOUBLE_EQ(0, color.g());
        EXPECT_DOUBLE_EQ(0, color.b());
    }
}

/** Six images of 2 x 2 pixels, whose red is 10*side + 1, 2, 3 and 4 from the top left one */
class CubeMapBackgroundImagesTest : public ::testing::Test {
protected:
    RGBAImageUncompressed images[CubeMapBackground::SIDE_COUNT];

    void SetUp() override {
        for (int i = 0; i < CubeMapBackground::SIDE_COUNT; ++i) {
            ASSERT_TRUE(images[i].init(2, 2));
            for (int j = 0; j < 4; ++j) {
                images[i].putPixel(j % 2, j / 2, static_cast<char>(10*i + j + 1), 0, 0, static_cast<char>(255));
            }
        }
    }

    static int redOf(const RGBAImageUncompressed& image, int x, int y) {
        RGBAPixel pixel;
        image.getPixelRgba(x, y, &pixel);
        return pixel.getR();
    }
};

TEST_F(CubeMapBackgroundImagesTest, given_theCornersOfASide_when_sampled_then_theOppositeBorderIsNotMixed) {
    CubeMapBackground background(nullptr, &images[0], &images[1], &images[2], &images[3], &images[4], &images[5]);
    const float in = 0.9999f;
    // Top left and bottom right of each image, as seen from inside
    const Vector3Df corners[CubeMapBackground::SIDE_COUNT][2] = {
        {Vector3Df(-in, 1, in), Vector3Df(in, 1, -in)}, {Vector3Df(1, in, in), Vector3Df(1, -in, -in)},
        {Vector3Df(in, -1, in), Vector3Df(-in, -1, -in)}, {Vector3Df(-1, -in, in), Vector3Df(-1, in, -in)},
        {Vector3Df(-in, in, -1), Vector3Df(in, -in, -1)}, {Vector3Df(-in, -in, 1), Vector3Df(in, in, 1)}};
    for (int i = 0; i < CubeMapBackground::SIDE_COUNT; ++i) {
        EXPECT_EQ(10*i + 1, background.sampleInsideImage(corners[i][0]).getR()) << i;
        EXPECT_EQ(10*i + 4, background.sampleInsideImage(corners[i][1]).getR()) << i;
    }
}

TEST_F(CubeMapBackgroundImagesTest, given_aSide_when_itIsAFaceOfTheCard_then_onlyTheOnesAroundAreTurned) {
    CubeMapBackground background(nullptr, &images[0], &images[1], &images[2], &images[3], &images[4], nullptr);
    for (int i = 0; i < CubeMapBackground::UP; ++i) {
        RGBAImageUncompressed* face = background.createCubeMapFace(i);
        ASSERT_NE(nullptr, face);
        EXPECT_EQ(10*i + (i == CubeMapBackground::DOWN ? 1 : 4), redOf(*face, 0, 0)) << i;
        EXPECT_EQ(10*i + (i == CubeMapBackground::DOWN ? 2 : 3), redOf(*face, 1, 0)) << i;
        delete face;
    }
    EXPECT_EQ(nullptr, background.createCubeMapFace(CubeMapBackground::UP));
    EXPECT_EQ(0, background.sampleInsideImage(Vector3Df(0, 0, 1)).getA());
}

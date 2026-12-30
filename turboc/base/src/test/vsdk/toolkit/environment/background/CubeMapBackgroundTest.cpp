#include "vsdk/toolkit/VitralTest.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Df.h"
#include "vsdk/toolkit/environment/background/CubeMapBackground.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBAPixel.h"

TEST(CubeMapBackgroundTest, AxisDirectionsChooseTheCorrespondingFaces)
{
    RGBAImageUncompressed images[6];
    const unsigned char colors[6][3] = {
        {255, 0, 0}, {0, 255, 0}, {0, 0, 255},
        {255, 255, 0}, {255, 0, 255}, {0, 255, 255}
    };
    int i;
    for ( i = 0; i < 6; i++ ) {
        ASSERT_TRUE(images[i].init(2, 2));
        for ( int y = 0; y < 2; y++ ) {
            for ( int x = 0; x < 2; x++ ) {
                images[i].putPixel(x, y, (char)colors[i][0], (char)colors[i][1], (char)colors[i][2], (char)255);
            }
        }
    }
    CubeMapBackground background(NULL, &images[0], &images[1], &images[2],
        &images[3], &images[4], &images[5]);
    const Vector3Dd directions[6] = {
        Vector3Dd(0, 1, 0), Vector3Dd(1, 0, 0), Vector3Dd(0, -1, 0),
        Vector3Dd(-1, 0, 0), Vector3Dd(0, 0, -1), Vector3Dd(0, 0, 1)
    };
    const double scales[2] = {1.0, 7.0};
    for ( i = 0; i < 6; i++ ) {
        for ( int j = 0; j < 2; j++ ) {
            ColorRgb color = background.colorInDireccion(directions[i].multiply(scales[j]));
            EXPECT_DOUBLE_EQ(colors[i][0] / 255.0, color.r());
            EXPECT_DOUBLE_EQ(colors[i][1] / 255.0, color.g());
            EXPECT_DOUBLE_EQ(colors[i][2] / 255.0, color.b());
        }
    }
}

TEST(CubeMapBackgroundTest, MissingFaceAndZeroDirectionReturnBlack)
{
    CubeMapBackground background(NULL, NULL, NULL, NULL, NULL, NULL, NULL);
    const Vector3Dd directions[2] = {Vector3Dd(0, 0, 0), Vector3Dd(1, 0, 0)};
    for ( int i = 0; i < 2; i++ ) {
        ColorRgb color = background.colorInDireccion(directions[i]);
        EXPECT_DOUBLE_EQ(0.0, color.r());
        EXPECT_DOUBLE_EQ(0.0, color.g());
        EXPECT_DOUBLE_EQ(0.0, color.b());
    }
}

// Six images of 2 x 2 pixels, whose red is 10*side + 1, 2, 3 and 4 from the top left one
static void
fillImages(RGBAImageUncompressed *images)
{
    for ( int i = 0; i < CubeMapBackground::SIDE_COUNT; i++ ) {
        images[i].init(2, 2);
        for ( int j = 0; j < 4; j++ ) {
            images[i].putPixel(j % 2, j / 2, (char)(10*i + j + 1), 0, 0, (char)255);
        }
    }
}

static int
redOf(const RGBAImageUncompressed &image, int x, int y)
{
    RGBAPixel pixel;
    image.getPixelRgba(x, y, &pixel);
    return pixel.getR();
}

TEST(CubeMapBackgroundTest, given_theCornersOfASide_when_sampled_then_theOppositeBorderIsNotMixed)
{
    RGBAImageUncompressed images[6];
    fillImages(images);
    CubeMapBackground background(NULL, &images[0], &images[1], &images[2], &images[3], &images[4], &images[5]);
    const float in = 0.9999f;
    // Top left and bottom right of each image, as seen from inside
    const Vector3Df corners[6][2] = {
        {Vector3Df(-in, 1, in), Vector3Df(in, 1, -in)}, {Vector3Df(1, in, in), Vector3Df(1, -in, -in)},
        {Vector3Df(in, -1, in), Vector3Df(-in, -1, -in)}, {Vector3Df(-1, -in, in), Vector3Df(-1, in, -in)},
        {Vector3Df(-in, in, -1), Vector3Df(in, -in, -1)}, {Vector3Df(-in, -in, 1), Vector3Df(in, in, 1)}};
    for ( int i = 0; i < CubeMapBackground::SIDE_COUNT; i++ ) {
        EXPECT_EQ(10*i + 1, background.sampleInsideImage(corners[i][0]).getR());
        EXPECT_EQ(10*i + 4, background.sampleInsideImage(corners[i][1]).getR());
    }
}

TEST(CubeMapBackgroundTest, given_aSide_when_itIsAFaceOfTheCard_then_onlyTheOnesAroundAreTurned)
{
    RGBAImageUncompressed images[6];
    fillImages(images);
    CubeMapBackground background(NULL, &images[0], &images[1], &images[2], &images[3], &images[4], NULL);
    for ( int i = 0; i < CubeMapBackground::UP; i++ ) {
        /// OWN: deleted here.
        RGBAImageUncompressed *face = background.createCubeMapFace(i);
        ASSERT_TRUE(face != NULL);
        EXPECT_EQ(10*i + (i == CubeMapBackground::DOWN ? 1 : 4), redOf(*face, 0, 0));
        EXPECT_EQ(10*i + (i == CubeMapBackground::DOWN ? 2 : 3), redOf(*face, 1, 0));
        delete face;
    }
    EXPECT_TRUE(background.createCubeMapFace(CubeMapBackground::UP) == NULL);
    EXPECT_EQ(0, background.sampleInsideImage(Vector3Df(0, 0, 1)).getA());
}

VITRAL_TEST_MAIN()

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBAPixel.h"
#include "vsdk/toolkit/media/palette/RGBColorPalette.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
#include "vsdk/toolkit/media/doom/DoomPicture.h"

/**
The tests of DoomPicture, with their helpers.
*/
class DoomPictureTest
{
  protected:
    static ArrayList<unsigned char> bytesOf(const long *values, long count);
};

ArrayList<unsigned char> DoomPictureTest::bytesOf(const long *values, long count)
{
    ArrayList<unsigned char> bytes;
    for (long i = 0; i < count; i++)
    {
        bytes.add(((unsigned char)(values[i])));
    }
    return bytes;
}

TEST_F(DoomPictureTest, IsEmptyWithoutTexels)
{
    // Arrange
    const DoomPicture empty;

    // Action and assert
    EXPECT_TRUE(empty.isEmpty());
    EXPECT_FALSE(empty.hasTransparency());
    EXPECT_EQ(0, empty.getWidth());
}

TEST_F(DoomPictureTest, ExportsTheColorsOfItsTexelsAndBlackForTheTransparentOnes)
{
    // Arrange: two texels of the color 1 and a transparent one, with a palette whose color 1 is (255, 128, 0)
    const long indexes[] = { 1, 7, 1 };
    const long opaque[] = { 1, 0, 1 };
    const DoomPicture picture(3, 1, 0, 0, bytesOf(indexes, 3), bytesOf(opaque, 3));
    RGBColorPalette palette;
    palette.setColorAt(1, 1.0, 128 / 255.0, 0.0);
    palette.setColorAt(7, 1.0, 1.0, 1.0);

    // Action
    RGBImageUncompressed *image = picture.exportToRgbImage(palette);

    // Assert
    RGBPixel texel;
    image->getPixelRgb(0, 0, &texel);
    EXPECT_EQ(255, ((unsigned char)(texel.getR())));
    EXPECT_EQ(128, ((unsigned char)(texel.getG())));
    EXPECT_EQ(0, ((unsigned char)(texel.getB())));
    image->getPixelRgb(1, 0, &texel);
    EXPECT_EQ(0, ((unsigned char)(texel.getR())));
    EXPECT_EQ(0, ((unsigned char)(texel.getG())));
    EXPECT_TRUE(picture.hasTransparency());
    delete image;
}

TEST_F(DoomPictureTest, ExportsItsTransparentTexelsWithoutAlpha)
{
    // Arrange: a texel of the color 1 and a transparent one
    const long indexes[] = { 1, 7 };
    const long opaque[] = { 1, 0 };
    const DoomPicture picture(2, 1, 0, 0, bytesOf(indexes, 2), bytesOf(opaque, 2));
    RGBColorPalette palette;
    palette.setColorAt(1, 1.0, 128 / 255.0, 0.0);
    palette.setColorAt(7, 1.0, 1.0, 1.0);

    // Action
    RGBAImageUncompressed *image = picture.exportToRgbaImage(palette);

    // Assert
    RGBAPixel texel;
    image->getPixelRgba(0, 0, &texel);
    EXPECT_EQ(255, ((unsigned char)(texel.getR())));
    EXPECT_EQ(128, ((unsigned char)(texel.getG())));
    EXPECT_EQ(255, ((unsigned char)(texel.getA())));
    image->getPixelRgba(1, 0, &texel);
    EXPECT_EQ(0, ((unsigned char)(texel.getA())));
    delete image;
}

VITRAL_TEST_MAIN()

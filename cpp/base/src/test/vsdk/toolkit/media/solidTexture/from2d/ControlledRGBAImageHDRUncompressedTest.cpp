#include <gtest/gtest.h>
#include "vsdk/toolkit/media/solidTexture/from2d/ControlledRGBAImageHDRUncompressed.h"

/**
C++ port of `java/base/src/test/vsdk/toolkit/media/solidTexture/from2d/`:
`ControlledRGBAImageHDRUncompressedTest`, and the conversion of the numbers of
the scene files of `ImageToSolidTextureProjectionMethodsTest` and
`ImageToSolidTextureInterpolationTypesTest`, that in C++ is done by the image.
*/
TEST(ControlledRGBAImageHDRUncompressedTest, given_newImage_when_read_then_itIsARepeatedPlanarMapOfColors)
{
    // Action
    const ControlledRGBAImageHDRUncompressed image;

    // Assert
    EXPECT_EQ(image.getMapType(), PLANAR_MAP);
    EXPECT_EQ(image.getInterpolationType(), NO_INTERPOLATION);
    EXPECT_FALSE(image.getOnceFlag());
    EXPECT_TRUE(image.getUseColorFlag());
    EXPECT_EQ(image.getIndexedData(), nullptr);
    EXPECT_TRUE(image.getImageGradient() == Vector3Dd());
}

TEST(ControlledRGBAImageHDRUncompressedTest, given_controlsAsNumbersOrConstants_when_set_then_bothViewsAgree)
{
    // 1. Arrange
    ControlledRGBAImageHDRUncompressed image;
    IndexedColorImageHDRUncompressed *indexed = new IndexedColorImageHDRUncompressed();

    // Action
    image.setMapType(5);
    image.setInterpolationType(BI_LINEAR);
    image.setOnceFlag(true);
    image.setUseColorFlag(false);
    image.setImageGradient(Vector3Dd(1, -1, 0));
    // The image becomes the owner
    image.setIndexedData(indexed);
    const int interpolation = image.getInterpolationType();
    image.setInterpolationType(4);

    // Assert
    EXPECT_EQ(image.getMapType(), TORUS_MAP);
    EXPECT_EQ(interpolation, 2);
    EXPECT_EQ(image.getInterpolationType(), NORMALIZED_DIST);
    EXPECT_TRUE(image.getOnceFlag());
    EXPECT_FALSE(image.getUseColorFlag());
    EXPECT_TRUE(image.getImageGradient() == Vector3Dd(1, -1, 0));
    EXPECT_EQ(image.getIndexedData(), indexed);
}

TEST(ImageToSolidTextureProjectionMethodsTest, given_number_when_fromInt_then_itIsTheOneOfTheConstant)
{
    // 1. Arrange
    const ImageToSolidTextureProjectionMethods types[] = {PLANAR_MAP, SPHERICAL_MAP, CYLINDRICAL_MAP, TORUS_MAP};
    const int numbers[] = {0, 1, 2, 5};
    ControlledRGBAImageHDRUncompressed image;

    for ( int i = 0; i < 4; i++ ) {
        // Action
        image.setMapType(numbers[i]);

        // Assert
        EXPECT_EQ(image.getMapType(), types[i]);
        EXPECT_EQ(image.getMapType(), numbers[i]);
    }
}

TEST(ImageToSolidTextureProjectionMethodsTest, given_unknownNumber_when_fromInt_then_defaultIsUsed)
{
    for ( const int number : {-1, 6, 100} ) {
        // 1. Arrange
        ControlledRGBAImageHDRUncompressed image;
        image.setMapType(TORUS_MAP);

        // Action
        image.setMapType(number);

        // Assert
        EXPECT_EQ(image.getMapType(), PLANAR_MAP);
    }
}

TEST(ImageToSolidTextureInterpolationTypesTest, given_number_when_fromInt_then_itIsTheOneOfTheConstant)
{
    // 1. Arrange
    const ImageToSolidTextureInterpolationTypes types[] = {
        NO_INTERPOLATION, NEAREST_NEIGHBOR, BI_LINEAR, CUBIC_SPLINE, NORMALIZED_DIST};
    ControlledRGBAImageHDRUncompressed image;

    for ( int number = 0; number < 5; number++ ) {
        // Action
        image.setInterpolationType(number);

        // Assert
        EXPECT_EQ(image.getInterpolationType(), types[number]);
        EXPECT_EQ(image.getInterpolationType(), number);
    }
}

TEST(ImageToSolidTextureInterpolationTypesTest, given_unknownNumber_when_fromInt_then_defaultIsUsed)
{
    for ( const int number : {-1, 6, 100} ) {
        // 1. Arrange
        ControlledRGBAImageHDRUncompressed image;
        image.setInterpolationType(CUBIC_SPLINE);

        // Action
        image.setInterpolationType(number);

        // Assert
        EXPECT_EQ(image.getInterpolationType(), NO_INTERPOLATION);
    }
}

#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/common/color/ColorRgba.h"
#include "vsdk/toolkit/media/image/RGBAPixelHDR.h"
#include "vsdk/toolkit/media/solidTexture/from2d/ImageTexture.h"

// Planar maps over the unit square of the plane xy, with an image of 8 x 4
// pixels: the center of the pixel (i, j) is at ((i + 0.5) / 8, (3.5 - j) / 4)
static const int WIDTH = 8;
static const int HEIGHT = 4;
static const double TOLERANCE = 1.0e-6;

static void setLevels(
    ControlledRGBAImageHDRUncompressed *image, int x, int y, int r, int g, int b) {
    RGBAPixelHDR pixel;

    pixel.r = (unsigned short)r;
    pixel.g = (unsigned short)g;
    pixel.b = (unsigned short)b;
    pixel.a = 0;
    image->setPixel(x, y, pixel);
}

// The levels of the pixel (i, j) are those of the first column plus i times
// the ones of `stepX` and j times the ones of `stepY`
static void buildRamp(ControlledRGBAImageHDRUncompressed *image,
    const Vector3Dd &origin, const Vector3Dd &stepX, const Vector3Dd &stepY) {
    int i;
    int j;

    image->allocate(WIDTH, HEIGHT);
    image->setImageGradient(Vector3Dd(1, -1, 0));
    for ( j = 0; j < HEIGHT; j++ ) {
        for ( i = 0; i < WIDTH; i++ ) {
            const Vector3Dd levels =
                origin.add(stepX.multiply((double)i)).add(stepY.multiply((double)j));
            setLevels(image, i, j, (int)levels.x(), (int)levels.y(), (int)levels.z());
        }
    }
}

static void buildColorRamps(ControlledRGBAImageHDRUncompressed *image) {
    buildRamp(image, Vector3Dd(0, 0, 51), Vector3Dd(20, 0, 0), Vector3Dd(0, 40, 0));
}

static void expectLevels(const ControlledRGBAImageHDRUncompressed &image,
    double x, double y, double r, double g, double b) {
    ColorRgba color(0, 0, 0, 0);

    ImageTexture().imageMap(x, y, 0, &image, &color, TOLERANCE);
    EXPECT_NEAR(255 * color.getR(), r, 0.03);
    EXPECT_NEAR(255 * color.getG(), g, 0.03);
    EXPECT_NEAR(255 * color.getB(), b, 0.03);
}

// The position of the interpolated pixel (column, row)
static double atColumn(double column) {
    return column / WIDTH;
}

static double atRow(double row) {
    return (HEIGHT - 1.0 - row) / HEIGHT;
}

TEST(ImageTextureTest, InterpolationsKeepAConstantImage) {
    // 1. Arrange
    ControlledRGBAImageHDRUncompressed image;
    buildRamp(&image, Vector3Dd(100, 150, 200), Vector3Dd(), Vector3Dd());
    int type;
    double t;

    for ( type = NO_INTERPOLATION; type <= NORMALIZED_DIST; type++ ) {
        image.setInterpolationType(type);
        for ( t = 0.03; t < 1.0; t += 0.11 ) {
            // Action / Assert
            expectLevels(image, t, 1 - t * t, 100, 150, 200);
        }
    }
}

TEST(ImageTextureTest, InterpolationsGiveThePixelsAtTheirPositions) {
    // 1. Arrange
    const ImageToSolidTextureInterpolationTypes types[] = {
        NEAREST_NEIGHBOR, BI_LINEAR, CUBIC_SPLINE};
    ControlledRGBAImageHDRUncompressed image;
    buildColorRamps(&image);
    int k;
    int i;
    int j;

    for ( k = 0; k < 3; k++ ) {
        image.setInterpolationType(types[k]);
        for ( j = 0; j < HEIGHT; j++ ) {
            for ( i = 0; i < WIDTH; i++ ) {
                // Action / Assert
                expectLevels(image, atColumn(i), atRow(j), 20 * i, 40 * j, 51);
            }
        }
    }
}

TEST(ImageTextureTest, NearestNeighborTakesTheClosestPixel) {
    // 1. Arrange
    ControlledRGBAImageHDRUncompressed image;
    buildColorRamps(&image);
    image.setInterpolationType(NEAREST_NEIGHBOR);

    // Action / Assert
    expectLevels(image, atColumn(3.4), atRow(2.4), 60, 80, 51);
    expectLevels(image, atColumn(3.6), atRow(2.4), 80, 80, 51);
    expectLevels(image, atColumn(3.4), atRow(2.6), 60, 120, 51);
    expectLevels(image, atColumn(2.9), atRow(1.1), 60, 40, 51);
}

// A Catmull-Rom spline reproduces linear functions, and at the middle of a
// step it is halfway
TEST(ImageTextureTest, CubicSplineInterpolatesRampsAndSteps) {
    // 1. Arrange
    ControlledRGBAImageHDRUncompressed ramps;
    buildColorRamps(&ramps);
    ramps.setInterpolationType(CUBIC_SPLINE);
    ControlledRGBAImageHDRUncompressed step;
    buildRamp(&step, Vector3Dd(), Vector3Dd(), Vector3Dd());
    step.setInterpolationType(CUBIC_SPLINE);
    int i;
    int j;
    for ( j = 0; j < HEIGHT; j++ ) {
        for ( i = 4; i < WIDTH; i++ ) {
            setLevels(&step, i, j, 200, 0, 0);
        }
    }

    // Action / Assert
    expectLevels(ramps, atColumn(3.3), atRow(1.25), 66, 50, 51);
    expectLevels(step, atColumn(3.5), atRow(1.25), 100, 0, 0);
    // The spline goes under zero there, and colors are not negative
    expectLevels(step, atColumn(2.5), atRow(1.25), 0, 0, 0);
}

TEST(ImageTextureTest, RedLevelIsTheMaterialOfAColorImage) {
    // 1. Arrange
    ControlledRGBAImageHDRUncompressed image;
    buildRamp(&image, Vector3Dd(), Vector3Dd(), Vector3Dd());
    setLevels(&image, 3, 2, 31, 99, 99);
    const Vector3Dd point(3.5 / WIDTH, 1.5 / HEIGHT, 0);

    // Action
    const int material = ImageTexture().materialMap(&point, nullptr, &image, 256, TOLERANCE);
    const int repeated = ImageTexture().materialMap(&point, nullptr, &image, 10, TOLERANCE);

    // Assert
    EXPECT_EQ(material, 31);
    EXPECT_EQ(repeated, 1);
}

// The weights of the luminance are those of Rec. 601: they add up to 1
TEST(ImageTextureTest, BumpHeightIsTheLuminance) {
    // 1. Arrange
    const double steps[][3] = {{51, 0, 0}, {0, 51, 0}, {0, 0, 51}, {51, 51, 51}};
    const double weights[] = {0.299, 0.587, 0.114, 1.0};
    int k;

    for ( k = 0; k < 4; k++ ) {
        ControlledRGBAImageHDRUncompressed image;
        buildRamp(&image, Vector3Dd(), Vector3Dd(),
            Vector3Dd(steps[k][0], steps[k][1], steps[k][2]));
        Vector3Dd normal(0, 1, 0);

        // Action
        ImageTexture().bumpMap(
            3.5 / WIDTH, 2.5 / HEIGHT, 0, &image, 2.0, &normal, TOLERANCE);

        // Assert
        EXPECT_NEAR(normal.y(), cos(atan(2.0 * weights[k] / 5)), 1.0e-9);
    }
}


// Cases of `java/base/src/test/vsdk/toolkit/media/solidTexture/from2d/ImageTextureTest.java`

// The index of the pixel (i, j) is stepX * i + stepY * j; its color is gray
static void buildIndexRamp(ControlledRGBAImageHDRUncompressed *image, int stepX, int stepY) {
    IndexedColorImageHDRUncompressed *indexed = new IndexedColorImageHDRUncompressed();
    RGBAPixelHDR *colors = new RGBAPixelHDR[256];
    int i;
    int j;

    image->allocate(WIDTH, HEIGHT);
    image->setImageGradient(Vector3Dd(1, -1, 0));
    for ( i = 0; i < 256; i++ ) {
        colors[i].r = colors[i].g = colors[i].b = (unsigned short)i;
        colors[i].a = (unsigned short)(255 - i);
    }
    indexed->allocate(WIDTH, HEIGHT);
    indexed->setColorTable(colors);
    indexed->setColorMapSize(256);
    for ( j = 0; j < HEIGHT; j++ ) {
        for ( i = 0; i < WIDTH; i++ ) {
            indexed->setPixel(i, j, (unsigned char)(stepX * i + stepY * j));
        }
    }
    image->setIndexedData(indexed);
}

// The position of the center of the pixel (i, j) without interpolation
static double centerX(double i) {
    return (i + 0.5) / WIDTH;
}

static double centerY(double j) {
    return (HEIGHT - 0.5 - j) / HEIGHT;
}

static ColorRgba colorAt(const ControlledRGBAImageHDRUncompressed &image, double x, double y) {
    ColorRgba color(0, 0, 0, 0);

    ImageTexture().imageMap(x, y, 0, &image, &color, TOLERANCE);
    return color;
}

static int materialAt(const ControlledRGBAImageHDRUncompressed &image,
    double x, double y, const Matrix4x4d *transformation, int numberOfMaterials) {
    const Vector3Dd point(x, y, 0);

    return ImageTexture().materialMap(&point, transformation, &image, numberOfMaterials, TOLERANCE);
}

static Vector3Dd bumpAt(const ControlledRGBAImageHDRUncompressed &image,
    double x, double y, double amount, const Vector3Dd &normal) {
    Vector3Dd result(normal);

    ImageTexture().bumpMap(x, y, 0, &image, amount, &result, TOLERANCE);
    return result;
}

TEST(ImageTextureTest, given_noInterpolation_when_imageMap_then_eachPixelCoversItsCell) {
    // 1. Arrange
    ControlledRGBAImageHDRUncompressed image;
    buildColorRamps(&image);
    int i;
    int j;

    for ( j = 0; j < HEIGHT; j++ ) {
        for ( i = 0; i < WIDTH; i++ ) {
            // Action / Assert
            expectLevels(image, centerX(i), centerY(j), 20 * i, 40 * j, 51);
            expectLevels(image, centerX(i + 0.4), centerY(j - 0.4), 20 * i, 40 * j, 51);
        }
    }
}

TEST(ImageTextureTest, given_previousColor_when_imageMap_then_itIsAdded) {
    // 1. Arrange
    ControlledRGBAImageHDRUncompressed image;
    buildColorRamps(&image);
    ColorRgba color(1, 2, 3, 4);

    // Action
    ImageTexture().imageMap(centerX(1), centerY(0), 0, &image, &color, TOLERANCE);

    // Assert
    EXPECT_NEAR(255 * color.getR(), 255 + 20, 0.03);
    EXPECT_NEAR(255 * color.getG(), 2 * 255, 0.03);
    EXPECT_NEAR(255 * color.getB(), 3 * 255 + 51, 0.03);
    EXPECT_EQ(color.getA(), 4);
}

TEST(ImageTextureTest, given_indexedImage_when_imageMap_then_colorTableIsUsed) {
    // 1. Arrange
    ControlledRGBAImageHDRUncompressed image;
    buildIndexRamp(&image, 3, 50);

    // Action
    const ColorRgba color = colorAt(image, centerX(5), centerY(2));

    // Assert
    EXPECT_NEAR(255 * color.getR(), 115, 0.03);
    EXPECT_NEAR(255 * color.getG(), 115, 0.03);
    EXPECT_NEAR(255 * color.getB(), 115, 0.03);
    EXPECT_NEAR(255 * color.getA(), 140, 1.0e-4);
}

TEST(ImageTextureTest, given_pointOutOfAnImageUsedOnce_when_mapped_then_itIsWhiteWithoutBumps) {
    // 1. Arrange
    ControlledRGBAImageHDRUncompressed image;
    buildColorRamps(&image);
    image.setOnceFlag(true);
    const Vector3Dd normal(0, 0.6, 0.8);

    // Action
    const ColorRgba color = colorAt(image, 1.5, 0.5);
    const Vector3Dd bumped = bumpAt(image, 1.5, 0.5, 3, normal);
    const int material = materialAt(image, 1.5, 0.5, nullptr, 4);

    // Assert
    EXPECT_EQ(color.getR(), 1.0);
    EXPECT_EQ(color.getG(), 1.0);
    EXPECT_EQ(color.getB(), 1.0);
    EXPECT_EQ(color.getA(), 1.0);
    EXPECT_TRUE(bumped == normal);
    EXPECT_EQ(material, 0);
}

// A bilinear interpolation reproduces a linear function: the red level is 20
// per column, and the green one changes 40 levels per row
TEST(ImageTextureTest, given_linearImage_when_biLinear_then_itIsReproducedInsideTheImage) {
    // 1. Arrange
    ControlledRGBAImageHDRUncompressed image;
    buildColorRamps(&image);
    image.setInterpolationType(BI_LINEAR);
    const double reference = 255 * colorAt(image, 0.4, 0.5 - 0.01).getG();
    double t;

    for ( t = 0.02; t < 0.49; t += 0.05 ) {
        // Action
        const ColorRgba color = colorAt(image, 2 * t * 0.85, 0.5 - t);

        // Assert
        EXPECT_NEAR(255 * color.getR(), 20 * WIDTH * 2 * t * 0.85, 1.0e-3);
        EXPECT_NEAR(255 * color.getG() - reference, 40 * HEIGHT * (t - 0.01), 1.0e-3);
    }
}

// At the center of four pixels all of them have the same weight
TEST(ImageTextureTest, given_pointAmongFourPixels_when_interpolated_then_itIsTheirAverage) {
    for ( const ImageToSolidTextureInterpolationTypes type : {BI_LINEAR, NORMALIZED_DIST} ) {
        // 1. Arrange
        ControlledRGBAImageHDRUncompressed image;
        buildIndexRamp(&image, 4, 20);
        image.setInterpolationType(type);

        // Action
        // Columns 3 and 4, rows 1 and 2
        const ColorRgba color = colorAt(image, 3.5 / WIDTH, (HEIGHT - 2.5) / HEIGHT);

        // Assert
        const double average = (32 + 36 + 52 + 56) / 4.0;
        EXPECT_NEAR(255 * color.getR(), average, 0.01);
        EXPECT_NEAR(255 * color.getA(), 255 - average, 0.01);
    }
}

TEST(ImageTextureTest, given_pointNextToAPixel_when_normalizedDistance_then_itDominates) {
    // 1. Arrange
    ControlledRGBAImageHDRUncompressed image;
    buildColorRamps(&image);
    image.setInterpolationType(NORMALIZED_DIST);

    // Action
    const ColorRgba color = colorAt(image, (3 + 1.0e-4) / WIDTH, (HEIGHT - 2 - 1.0e-4) / HEIGHT);

    // Assert
    // The four rows and columns around (3, 2) are 3 and 4, 1 and 2
    EXPECT_NEAR(255 * color.getR(), 60, 0.01);
    EXPECT_NEAR(255 * color.getG(), 40, 0.01);
}

TEST(ImageTextureTest, given_indexedMaterials_when_materialMap_then_indexIsRepeated) {
    // 1. Arrange
    const int cases[][2] = {{256, 23}, {10, 3}, {23, 0}, {24, 23}, {1, 0}, {0, -1}};
    ControlledRGBAImageHDRUncompressed image;
    buildIndexRamp(&image, 1, 10);

    for ( const int *c : cases ) {
        // Action / Assert
        EXPECT_EQ(materialAt(image, centerX(3), centerY(2), nullptr, c[0]), c[1]) << c[0];
    }
}

TEST(ImageTextureTest, given_interpolatedMaterials_when_materialMap_then_indexIsRounded) {
    for ( const ImageToSolidTextureInterpolationTypes type : {BI_LINEAR, NORMALIZED_DIST} ) {
        // 1. Arrange
        ControlledRGBAImageHDRUncompressed image;
        buildIndexRamp(&image, 0, 0);
        image.getIndexedData()->setPixel(3, 1, 7);
        image.getIndexedData()->setPixel(4, 1, 7);
        image.getIndexedData()->setPixel(3, 2, 7);
        image.setInterpolationType(type);

        // Action
        // The average of the four pixels is 21 / 4
        const int material = materialAt(image, 3.5 / WIDTH, (HEIGHT - 2.5) / HEIGHT, nullptr, 256);

        // Assert
        EXPECT_EQ(material, 5);
    }
}

TEST(ImageTextureTest, given_textureTransformation_when_materialMap_then_pointIsMovedToTheTexture) {
    // 1. Arrange
    ControlledRGBAImageHDRUncompressed image;
    buildIndexRamp(&image, 1, 10);
    const Matrix4x4d scale = Matrix4x4d().scale(0.1, 0.25, 1.0);

    // Action
    const int material = materialAt(image, 10 * centerX(6), 4 * centerY(1), &scale, 256);

    // Assert
    EXPECT_EQ(material, 16);
}

TEST(ImageTextureTest, given_flatHeights_when_bumpMap_then_normalIsKept) {
    // 1. Arrange
    const Vector3Dd normals[] = {
        Vector3Dd(0, 1, 0), Vector3Dd(0, -1, 0), Vector3Dd(1, 0, 0), Vector3Dd(0, 0, -1),
        Vector3Dd(0.6, 0.8, 0), Vector3Dd(0.48, -0.6, 0.64)};
    ControlledRGBAImageHDRUncompressed flat;
    buildIndexRamp(&flat, 0, 0);
    ControlledRGBAImageHDRUncompressed ramps;
    buildColorRamps(&ramps);

    for ( const Vector3Dd &normal : normals ) {
        // Action
        const Vector3Dd bumped = bumpAt(flat, 0.3, 0.6, 5, normal);
        const Vector3Dd withoutAmount = bumpAt(ramps, 0.3, 0.6, 0, normal);

        // Assert
        EXPECT_NEAR(bumped.subtract(normal).length(), 0.0, 1.0e-12);
        EXPECT_NEAR(withoutAmount.subtract(normal).length(), 0.0, 1.0e-12);
    }
}

// Three samples of the heights, on two rows and two columns, are a plane whose
// inclination is the one of the normal: a height step d between rows turns it
// by atan(d), whatever the normal is
TEST(ImageTextureTest, given_slopeBetweenRows_when_bumpMap_then_normalTurnsItsAngle) {
    // 1. Arrange
    const Vector3Dd normals[] = {
        Vector3Dd(0, 1, 0), Vector3Dd(0, -1, 0), Vector3Dd(1, 0, 0), Vector3Dd(0.48, -0.6, 0.64)};
    ControlledRGBAImageHDRUncompressed indices;
    buildIndexRamp(&indices, 0, 2);
    indices.setUseColorFlag(false);
    ControlledRGBAImageHDRUncompressed colors;
    buildRamp(&colors, Vector3Dd(), Vector3Dd(), Vector3Dd(0, 51, 0));

    for ( const Vector3Dd &normal : normals ) {
        // Action
        const Vector3Dd byIndex = bumpAt(indices, centerX(3), centerY(1), 0.25, normal);
        const Vector3Dd byColor = bumpAt(colors, centerX(3), centerY(1), 2.0, normal);

        // Assert
        EXPECT_NEAR(byIndex.length(), 1.0, 1.0e-12);
        EXPECT_NEAR(byIndex.dotProduct(normal), cos(atan(0.5)), 1.0e-9);
        // The luminance of green is 0.587, and the step is 1/5 of its range
        EXPECT_NEAR(byColor.dotProduct(normal), cos(atan(2.0 * 0.587 / 5)), 1.0e-9);
    }
}

// At the borders of the image the neighbor samples are taken from the other side
TEST(ImageTextureTest, given_bordersOfTheImage_when_bumpMap_then_heightsAreRepeated) {
    // 1. Arrange
    ControlledRGBAImageHDRUncompressed columns;
    buildIndexRamp(&columns, 1, 0);
    columns.setUseColorFlag(false);
    ControlledRGBAImageHDRUncompressed rows;
    buildIndexRamp(&rows, 0, 2);
    rows.setUseColorFlag(false);
    const Vector3Dd normal(0, 1, 0);

    // Action
    // Heights 0 (column 0), 7 (column -1) and 1 (column 1)
    const Vector3Dd left = bumpAt(columns, centerX(0), centerY(1), 1.0, normal);
    // Heights 6 (row 3) and 0 (row 4)
    const Vector3Dd bottom = bumpAt(rows, centerX(3), centerY(3), 0.25, normal);

    // Assert
    // The plane through (0, 0, 0), (0, 7, 1) and (1, 1, 1): y = 7 z - 6 x
    EXPECT_NEAR(left.y(), 1 / sqrt(1.0 + 49 + 36), 1.0e-9);
    // The plane has a slope of (6 - 0) / 4
    EXPECT_NEAR(bottom.y(), cos(atan(1.5)), 1.0e-9);
}

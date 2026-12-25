#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/media/solidTexture/from2d/SolidTextureCoordinateMapper.h"

static const int WIDTH = 8;
static const int HEIGHT = 4;

// Both ends of each axis are the same place, as the image repeats itself
static double periodicDistance(double a, double b, double period) {
    const double d = fabs(a - b);
    return d < period - d ? d : period - d;
}

static void expectMapped(const ControlledRGBAImageHDRUncompressed &image,
    double x, double y, double z, double column, double height) {
    const double tolerance = 1.0e-6;
    double u = -100;
    double v = -100;

    const bool isOutside = SolidTextureCoordinateMapper().map(x, y, z, &image, &u, &v, tolerance);

    EXPECT_FALSE(isOutside);
    EXPECT_NEAR(periodicDistance(u, column * WIDTH, WIDTH), 0.0, 3 * tolerance);
    EXPECT_NEAR(periodicDistance(v, (1 - height) * HEIGHT, HEIGHT), 0.0, 3 * tolerance);
}

// Longitude from the x axis towards z, latitude from the south pole
TEST(SolidTextureCoordinateMapperTest, SphericalMapIsLongitudeAndLatitude) {
    // 1. Arrange
    ControlledRGBAImageHDRUncompressed image;
    image.allocate(WIDTH, HEIGHT);
    image.setMapType(SPHERICAL_MAP);

    // Action / Assert
    expectMapped(image, 1, 0, 0, 0.0, 0.5);
    expectMapped(image, 0, 0, 1, 0.25, 0.5);
    expectMapped(image, -1, 0, 0, 0.5, 0.5);
    expectMapped(image, -1, 1, 0, 0.5, 0.75);
    expectMapped(image, -2, 0, -2, 0.625, 0.5);
}

// Torus around the y axis with a center circle of radius 2. On that circle
// the angle around the tube is taken as zero
TEST(SolidTextureCoordinateMapperTest, TorusMapIsItsTwoAngles) {
    // 1. Arrange
    ControlledRGBAImageHDRUncompressed image;
    image.allocate(WIDTH, HEIGHT);
    image.setMapType(TORUS_MAP);
    image.setImageGradient(Vector3Dd(2, 0, 0));

    // Action / Assert
    expectMapped(image, 3, 0, 0, 0.0, 0.5);
    expectMapped(image, 0, 0, 3, 0.25, 0.5);
    expectMapped(image, 2, -1, 0, 0.0, 0.25);
    expectMapped(image, 2, 0, 0, 0.0, 0.0);
    expectMapped(image, 0, 0, 2, 0.25, 0.0);
}


// Cases of `java/base/src/test/vsdk/toolkit/media/solidTexture/from2d/SolidTextureCoordinateMapperTest.java`

static bool isOutside(const ControlledRGBAImageHDRUncompressed &image, double x, double y, double z) {
    double u = 0;
    double v = 0;

    return SolidTextureCoordinateMapper().map(x, y, z, &image, &u, &v, 1.0e-6);
}

// The positive axis of the gradient is the column, the negative one the row
TEST(SolidTextureCoordinateMapperTest, given_planarMap_when_map_then_gradientSelectsTheAxes) {
    // 1. Arrange
    const double cases[][6] = {
        {1, -1, 0, 0.25, 0.75, 9.0},
        {0, 1, -1, 9.0, 0.25, 0.75},
        {-1, 0, 1, 0.75, 9.0, 0.25},
        {1, 0, -1, 3.25, 9.0, 5.75},
        {0, -1, 1, 9.0, -3.25, -2.75},
        {-1, 1, 0, -0.25, -0.75, 9.0}};

    for ( const double *c : cases ) {
        SCOPED_TRACE(::testing::Message() << c[0] << ", " << c[1] << ", " << c[2]);
        ControlledRGBAImageHDRUncompressed image;
        image.allocate(WIDTH, HEIGHT);
        image.setImageGradient(Vector3Dd(c[0], c[1], c[2]));

        // Action / Assert
        expectMapped(image, c[3], c[4], c[5], 0.25, 0.75);
    }
}

TEST(SolidTextureCoordinateMapperTest, given_planarMapUsedOnce_when_map_then_onlyTheUnitSquareIsCovered) {
    // 1. Arrange
    const struct { double gx, gy, gz, x, y, z; bool expected; } cases[] = {
        {1, -1, 0, 0.5, 0.5, 7.0, false},
        {1, -1, 0, -0.1, 0.5, 0.5, true},
        {1, -1, 0, 1.1, 0.5, 0.5, true},
        {1, -1, 0, 0.5, -0.1, 0.5, true},
        {1, -1, 0, 0.5, 1.1, 0.5, true},
        {0, 1, -1, 7.0, 0.5, 0.5, false},
        {0, 1, -1, 0.5, 0.5, -0.1, true},
        {0, 1, -1, 0.5, 0.5, 1.1, true}};

    for ( const auto &c : cases ) {
        ControlledRGBAImageHDRUncompressed image;
        image.allocate(WIDTH, HEIGHT);
        image.setImageGradient(Vector3Dd(c.gx, c.gy, c.gz));
        image.setOnceFlag(true);

        // Action / Assert
        EXPECT_EQ(isOutside(image, c.x, c.y, c.z), c.expected) << c.x << ", " << c.y << ", " << c.z;
    }
}

// Longitude from the x axis towards z, latitude from the south pole; any radius
TEST(SolidTextureCoordinateMapperTest, given_sphericalMap_when_map_then_coordinatesAreLongitudeAndLatitude) {
    // 1. Arrange
    const double cases[][5] = {
        {1, 0, 0, 0.0, 0.5}, {0, 0, 1, 0.25, 0.5}, {0, 0, -5, 0.75, 0.5}, {-1, 0, 0, 0.5, 0.5},
        {-1, 1, 0, 0.5, 0.75}, {-2, 0, 2, 0.375, 0.5}, {-2, 0, -2, 0.625, 0.5}, {1, 1, 0, 0.0, 0.75},
        {0, -1, 1, 0.25, 0.25}, {0, 1, 0, 0.0, 1.0}, {0, -3, 0, 0.0, 0.0}};
    ControlledRGBAImageHDRUncompressed image;
    image.allocate(WIDTH, HEIGHT);
    image.setMapType(SPHERICAL_MAP);

    for ( const double *c : cases ) {
        SCOPED_TRACE(::testing::Message() << c[0] << ", " << c[1] << ", " << c[2]);

        // Action / Assert
        expectMapped(image, c[0], c[1], c[2], c[3], c[4]);
    }
}

TEST(SolidTextureCoordinateMapperTest, given_cylindricalMap_when_map_then_coordinatesAreAngleAndHeight) {
    // 1. Arrange
    const double cases[][5] = {
        {1, 0.5, 0, 0.0, 0.5}, {-3, 0.25, 0, 0.5, 0.25}, {0, 0.75, 2, 0.25, 0.75},
        {0, 0.25, -2, 0.75, 0.25}, {1, 1.5, 1, 0.125, 0.5}, {1, -0.25, 1, 0.125, 0.75}};
    ControlledRGBAImageHDRUncompressed image;
    image.allocate(WIDTH, HEIGHT);
    image.setMapType(CYLINDRICAL_MAP);

    for ( const double *c : cases ) {
        SCOPED_TRACE(::testing::Message() << c[0] << ", " << c[1] << ", " << c[2]);

        // Action / Assert
        expectMapped(image, c[0], c[1], c[2], c[3], c[4]);
    }
}

TEST(SolidTextureCoordinateMapperTest, given_cylindricalMapUsedOnce_when_map_then_onlyUnitHeightIsCovered) {
    // 1. Arrange
    ControlledRGBAImageHDRUncompressed image;
    image.allocate(WIDTH, HEIGHT);
    image.setMapType(CYLINDRICAL_MAP);
    image.setOnceFlag(true);

    // Action / Assert
    EXPECT_FALSE(isOutside(image, 1, 0.5, 0));
    EXPECT_TRUE(isOutside(image, 1, -0.5, 0));
    EXPECT_TRUE(isOutside(image, 1, 1.5, 0));
}

// The first angle goes around the axis and the second one around the tube, from
// its inner side and through its lower side
TEST(SolidTextureCoordinateMapperTest, given_torusMap_when_map_then_coordinatesAreItsTwoAngles) {
    // 1. Arrange
    const double cases[][5] = {
        {3, 0, 0, 0.0, 0.5}, {0, 0, 3, 0.25, 0.5}, {0, 0, -3, 0.75, 0.5}, {-3, 0, 0, 0.5, 0.5},
        {2, -1, 0, 0.0, 0.25}, {0, 1, 2, 0.25, 0.75}, {1, 0, 0, 0.0, 0.0}, {2, 0, 0, 0.0, 0.0},
        {0, 0, 2, 0.25, 0.0}};
    ControlledRGBAImageHDRUncompressed image;
    image.allocate(WIDTH, HEIGHT);
    image.setMapType(TORUS_MAP);
    image.setImageGradient(Vector3Dd(2, 0, 0));

    for ( const double *c : cases ) {
        SCOPED_TRACE(::testing::Message() << c[0] << ", " << c[1] << ", " << c[2]);

        // Action / Assert
        expectMapped(image, c[0], c[1], c[2], c[3], c[4]);
    }
}

TEST(SolidTextureCoordinateMapperTest, given_pointWithoutProjection_when_map_then_itIsOutside) {
    // 1. Arrange
    const struct { ImageToSolidTextureProjectionMethods type; double y; } cases[] = {
        {SPHERICAL_MAP, 0}, {CYLINDRICAL_MAP, 0}, {CYLINDRICAL_MAP, 0.5}, {TORUS_MAP, 0.5}};

    for ( const auto &c : cases ) {
        ControlledRGBAImageHDRUncompressed image;
        image.allocate(WIDTH, HEIGHT);
        image.setMapType(c.type);
        image.setImageGradient(Vector3Dd(2, 0, 0));

        // Action / Assert
        EXPECT_TRUE(isOutside(image, 0, c.y, 0)) << c.type;
    }
}

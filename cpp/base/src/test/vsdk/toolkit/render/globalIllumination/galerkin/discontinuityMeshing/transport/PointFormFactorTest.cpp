#include <cmath>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/transport/PointFormFactor.h"

/**
The analytic form factor from a point to a triangle against the closed forms
of the form factors from a differential area to a rectangle.
*/
namespace {

/** The form factor of the point to the parallelogram of the corner and edges, by its two triangles */
double
toParallelogram(
    const Vector3Dd &point, const Vector3Dd &normal, const Vector3Dd &corner, const Vector3Dd &edge1, const Vector3Dd &edge2) {
    const Vector3Dd sourceNormal = edge1.crossProduct(edge2).normalized();
    const Vector3Dd opposite = corner.add(edge1).add(edge2);
    const Vector3Dd first[3] = {corner, corner.add(edge1), opposite};
    const Vector3Dd second[3] = {corner, opposite, corner.add(edge2)};
    return PointFormFactor::toTriangle(point, normal, first, sourceNormal)
        + PointFormFactor::toTriangle(point, normal, second, sourceNormal);
}

/** A rectangle a x b parallel to the differential area, at distance c, one corner over it */
double
parallelRectangle(double a, double b, double c) {
    const double x = a / c;
    const double y = b / c;
    const double rx = std::sqrt(1.0 + x * x);
    const double ry = std::sqrt(1.0 + y * y);
    return (x / rx * std::atan(y / rx) + y / ry * std::atan(x / ry)) / (2.0 * M_PI);
}

} // namespace

TEST(PointFormFactorTest, parallelRectangleAboveTheCorner) {
    // Arrange
    const Vector3Dd up(0, 0, 1);

    // Act
    const double unit = toParallelogram(
        Vector3Dd(0, 0, 0), up, Vector3Dd(0, 0, 1), Vector3Dd(0, 1, 0), Vector3Dd(1, 0, 0));
    const double wide = toParallelogram(
        Vector3Dd(5, 6, 7), up, Vector3Dd(5, 6, 7.5), Vector3Dd(0, 2, 0), Vector3Dd(3, 0, 0));

    // Assert
    EXPECT_NEAR(parallelRectangle(1, 1, 1), unit, 1.0e-12);
    EXPECT_NEAR(parallelRectangle(3, 2, 0.5), wide, 1.0e-12);
}

TEST(PointFormFactorTest, perpendicularRectangleIsClippedByTheTangentPlane) {
    // Arrange: a wall of width 2 and height 1.5 at distance 1, one side in front of the point
    const Vector3Dd up(0, 0, 1);
    const double c = 1.0;
    const double height = 1.5;
    const double width = 2.0;
    const double r = std::sqrt(height * height + c * c);
    const double expected = (std::atan(width / c) - c / r * std::atan(width / r)) / (2.0 * M_PI);

    // Act: the wall over the plane, and one that also goes 4 units under it
    const double above = toParallelogram(
        Vector3Dd(0, 0, 0), up, Vector3Dd(1, 0, 0), Vector3Dd(0, 0, height), Vector3Dd(0, width, 0));
    const double both = toParallelogram(
        Vector3Dd(0, 0, 0), up, Vector3Dd(1, 0, -4), Vector3Dd(0, 0, 4 + height), Vector3Dd(0, width, 0));

    // Assert
    EXPECT_NEAR(expected, above, 1.0e-12);
    EXPECT_NEAR(expected, both, 1.0e-12);
}

TEST(PointFormFactorTest, aVeryLargeRectangleFillsTheHemisphere) {
    // Act
    const double all = toParallelogram(
        Vector3Dd(0, 0, 0), Vector3Dd(0, 0, 1), Vector3Dd(-1.0e6, -1.0e6, 1), Vector3Dd(0, 2.0e6, 0), Vector3Dd(2.0e6, 0, 0));

    // Assert
    EXPECT_NEAR(1.0, all, 1.0e-5);
}

TEST(PointFormFactorTest, nothingArrivesFromTheBackNorFromUnderTheTangentPlane) {
    // Arrange
    const Vector3Dd up(0, 0, 1);

    // Act: a source that looks away, one under the plane, and a point on the vertices
    const double back = toParallelogram(
        Vector3Dd(0, 0, 0), up, Vector3Dd(0, 0, 1), Vector3Dd(1, 0, 0), Vector3Dd(0, 1, 0));
    const double under = toParallelogram(
        Vector3Dd(0, 0, 0), up, Vector3Dd(0, 0, -1), Vector3Dd(1, 0, 0), Vector3Dd(0, 1, 0));
    const double coplanar = toParallelogram(
        Vector3Dd(0, 0, 0), up, Vector3Dd(0, 0, 0), Vector3Dd(0, 1, 0), Vector3Dd(1, 0, 0));

    // Assert
    EXPECT_DOUBLE_EQ(0.0, back);
    EXPECT_DOUBLE_EQ(0.0, under);
    EXPECT_NEAR(0.0, coplanar, 1.0e-12);
}

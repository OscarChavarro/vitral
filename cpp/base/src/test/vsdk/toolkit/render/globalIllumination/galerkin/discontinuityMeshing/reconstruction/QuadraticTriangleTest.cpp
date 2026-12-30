#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/reconstruction/QuadraticTriangle.h"

/**
The quadratic interpolation of the local mesh reproduces quadratic functions.
*/
namespace {

double
quadratic(const Vector2Dd &p) {
    return 5.0 + 0.5 * p.x() - 0.25 * p.y() + 0.3 * p.x() * p.x() + 0.7 * p.x() * p.y() - 0.2 * p.y() * p.y();
}

} // namespace

TEST(QuadraticTriangleTest, aQuadraticFunctionIsReproduced) {
    // Arrange
    const Vector2Dd corner[3] = {Vector2Dd(1, 1), Vector2Dd(3, 1.5), Vector2Dd(1.5, 4)};
    ColorRgb values[6];
    for ( int i = 0; i < 3; i++ ) {
        const double vertex = quadratic(corner[i]);
        const double middle = quadratic(corner[i].add(corner[(i + 1) % 3]).multiply(0.5));
        values[i] = ColorRgb(vertex, 2.0 * vertex, 1.0);
        values[3 + i] = ColorRgb(middle, 2.0 * middle, 1.0);
    }
    const QuadraticTriangle triangle(corner[0], corner[1], corner[2], values);

    for ( int i = 0; i <= 4; i++ ) {
        for ( int j = 0; i + j <= 4; j++ ) {
            // Act
            const double u = 0.25 * i;
            const double v = 0.25 * j;
            const Vector2Dd p = corner[0].multiply(1.0 - u - v).add(corner[1].multiply(u)).add(corner[2].multiply(v));
            double lambda[3];
            const double smallest = triangle.barycentric(p, lambda);
            const ColorRgb value = triangle.valueAt(lambda);

            // Assert: the constant component is the partition of unity
            EXPECT_NEAR(u, lambda[1], 1.0e-12);
            EXPECT_NEAR(v, lambda[2], 1.0e-12);
            EXPECT_GE(smallest, -1.0e-12);
            EXPECT_NEAR(quadratic(p), value.getR(), 1.0e-12);
            EXPECT_NEAR(2.0 * quadratic(p), value.getG(), 1.0e-12);
            EXPECT_NEAR(1.0, value.getB(), 1.0e-12);
        }
    }
    double outside[3];
    EXPECT_LT(triangle.barycentric(Vector2Dd(9, 9), outside), 0.0);
    EXPECT_DOUBLE_EQ(3.0, triangle.getVertex(1).x());
}

TEST(QuadraticTriangleTest, theRadianceIsNeverNegative) {
    // Arrange: only a vertex value: at a quarter of it the parabola is -1/8
    ColorRgb values[6];
    for ( int i = 0; i < 6; i++ ) {
        values[i] = ColorRgb(0, 0, 0);
    }
    values[0] = ColorRgb(1, 1, 1);
    const QuadraticTriangle triangle(Vector2Dd(0, 0), Vector2Dd(1, 0), Vector2Dd(0, 1), values);
    const double lambda[3] = {0.25, 0.5, 0.25};
    const double vertex[3] = {1.0, 0.0, 0.0};

    // Act / Assert
    EXPECT_DOUBLE_EQ(0.0, triangle.valueAt(lambda).getR());
    EXPECT_DOUBLE_EQ(0.0, triangle.valueAt(lambda).getG());
    EXPECT_DOUBLE_EQ(0.0, triangle.valueAt(lambda).getB());
    EXPECT_DOUBLE_EQ(1.0, triangle.valueAt(vertex).getR());
}

TEST(QuadraticTriangleTest, aTriangleWithoutAreaHoldsNoPoint) {
    // Arrange
    ColorRgb values[6];
    for ( int i = 0; i < 6; i++ ) {
        values[i] = ColorRgb(1, 1, 1);
    }
    const QuadraticTriangle triangle(Vector2Dd(0, 0), Vector2Dd(1, 0), Vector2Dd(2, 0), values);
    double lambda[3];

    // Act / Assert
    EXPECT_LT(triangle.barycentric(Vector2Dd(1, 0), lambda), 0.0);
    EXPECT_NEAR(1.0, lambda[0] + lambda[1] + lambda[2], 1.0e-15);
}

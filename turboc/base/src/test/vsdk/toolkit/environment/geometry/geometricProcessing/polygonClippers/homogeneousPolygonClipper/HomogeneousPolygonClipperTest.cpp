#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector4Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/homogeneousPolygonClipper/HomogeneousPolygonClipper.h"

/*
C++ counterpart of Java's `HomogeneousPolygonClipperTest`.
*/
static const double EPS = 1.0e-9;

TEST(HomogeneousPolygonClipperTest, given_points_when_tested_then_onlyThoseInsideTheVolumeAreContained)
{
    // 1. Arrange
    Vector4Dd inside(0.5, -0.5, 0.2, 1.0);
    Vector4Dd border(2.0, 2.0, -2.0, 2.0);
    Vector4Dd outside(1.5, 0.0, 0.0, 1.0);
    Vector4Dd behind(0.0, 0.0, 0.5, -1.0);

    // Action / Assert
    EXPECT_TRUE(HomogeneousPolygonClipper::contains(inside));
    EXPECT_TRUE(HomogeneousPolygonClipper::contains(border));
    EXPECT_FALSE(HomogeneousPolygonClipper::contains(outside));
    EXPECT_FALSE(HomogeneousPolygonClipper::contains(behind));
}

TEST(HomogeneousPolygonClipperTest, given_segmentInside_when_clipped_then_isKept)
{
    // 1. Arrange
    Vector4Dd a(-0.5, 0.0, 0.0, 1.0);
    Vector4Dd b(0.5, 0.5, 0.5, 1.0);
    Vector4Dd c0;
    Vector4Dd c1;

    // Action
    BOOLEAN kept = HomogeneousPolygonClipper::clipSegment(a, b, c0, c1);

    // Assert
    ASSERT_TRUE(kept);
    EXPECT_TRUE(c0.epsilonEquals(a, EPS));
    EXPECT_TRUE(c1.epsilonEquals(b, EPS));
}

TEST(HomogeneousPolygonClipperTest, given_segmentCrossingTwoSides_when_clipped_then_endsAreOnTheBorders)
{
    // 1. Arrange
    Vector4Dd a(-3.0, 0.0, 0.0, 1.0);
    Vector4Dd b(3.0, 0.0, 0.0, 1.0);
    Vector4Dd c0;
    Vector4Dd c1;

    // Action
    BOOLEAN kept = HomogeneousPolygonClipper::clipSegment(a, b, c0, c1);

    // Assert
    ASSERT_TRUE(kept);
    EXPECT_NEAR(c0.dividedByW().x(), -1.0, EPS);
    EXPECT_NEAR(c1.dividedByW().x(), 1.0, EPS);
}

TEST(HomogeneousPolygonClipperTest, given_segmentOutsideOrBehind_when_clipped_then_nothingIsLeft)
{
    // 1. Arrange
    Vector4Dd a(2.0, 0.0, 0.0, 1.0);
    Vector4Dd b(3.0, 0.5, 0.0, 1.0);
    Vector4Dd c(0.0, 0.0, 0.0, -1.0);
    Vector4Dd d(0.1, 0.0, 0.0, -2.0);
    Vector4Dd c0;
    Vector4Dd c1;

    // Action / Assert
    EXPECT_FALSE(HomogeneousPolygonClipper::clipSegment(a, b, c0, c1));
    EXPECT_FALSE(HomogeneousPolygonClipper::clipSegment(c, d, c0, c1));
}

TEST(HomogeneousPolygonClipperTest, given_segmentFromBehindTheViewer_when_clipped_then_keepsTheVisiblePart)
{
    // 1. Arrange
    // From a point behind the viewer (w < 0) to one inside the volume
    Vector4Dd behind(0.0, 0.0, -3.0, -1.0);
    Vector4Dd inside(0.0, 0.0, 0.5, 1.0);
    Vector4Dd c0;
    Vector4Dd c1;

    // Action
    BOOLEAN kept = HomogeneousPolygonClipper::clipSegment(behind, inside, c0, c1);

    // Assert
    ASSERT_TRUE(kept);
    EXPECT_TRUE(HomogeneousPolygonClipper::contains(c0));
    EXPECT_GT(c0.w(), 0.0);
    EXPECT_NEAR(c0.dividedByW().z(), -1.0, EPS);
}

TEST(HomogeneousPolygonClipperTest, given_triangleOverACorner_when_clipped_then_onlyItsInsidePartIsLeft)
{
    // 1. Arrange
    ArrayList<Vector4Dd> triangle;
    triangle.add(Vector4Dd(0.0, 0.0, 0.0, 1.0));
    triangle.add(Vector4Dd(3.0, 0.0, 0.0, 1.0));
    triangle.add(Vector4Dd(0.0, 3.0, 0.0, 1.0));

    // Action
    ArrayList<Vector4Dd> clipped =
        HomogeneousPolygonClipper::clipPolygon(triangle);

    // Assert
    // The triangle minus the parts beyond x = 1 and y = 1: a quad
    // (0,0) (1,0) (1,1) (0,1)
    ASSERT_EQ(clipped.size(), 4);
    for ( long i = 0; i < clipped.size(); i++ ) {
        EXPECT_TRUE(HomogeneousPolygonClipper::contains(clipped.get(i)));
    }
}

TEST(HomogeneousPolygonClipperTest, given_polygonOutside_when_clipped_then_isEmpty)
{
    // 1. Arrange
    ArrayList<Vector4Dd> triangle;
    triangle.add(Vector4Dd(2.0, 2.0, 0.0, 1.0));
    triangle.add(Vector4Dd(3.0, 2.0, 0.0, 1.0));
    triangle.add(Vector4Dd(2.0, 3.0, 0.0, 1.0));

    // Action
    ArrayList<Vector4Dd> clipped =
        HomogeneousPolygonClipper::clipPolygon(triangle);

    // Assert
    EXPECT_EQ(clipped.size(), 0);
}

VITRAL_TEST_MAIN()

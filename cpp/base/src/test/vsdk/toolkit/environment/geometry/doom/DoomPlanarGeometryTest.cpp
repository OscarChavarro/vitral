#include <gtest/gtest.h>

#include "vsdk/toolkit/environment/geometry/doom/DoomPlanarGeometry.h"

TEST(DoomPlanarGeometryTest, PointToAngleGivesTheAnglesOfTheAxesAndTheDiagonals)
{
    EXPECT_EQ(0u, DoomPlanarGeometry::pointToAngle(0, 0, FRACUNIT, 0));
    EXPECT_EQ(static_cast<angle_t>(ANG90 - 1), DoomPlanarGeometry::pointToAngle(0, 0, 0, FRACUNIT));
    EXPECT_EQ(static_cast<angle_t>(ANG180), DoomPlanarGeometry::pointToAngle(0, 0, -FRACUNIT, 0) + 1);
    EXPECT_NEAR(static_cast<double>(ANG45), DoomPlanarGeometry::pointToAngle(0, 0, FRACUNIT, FRACUNIT), 1 << 20);
    // The same point
    EXPECT_EQ(0u, DoomPlanarGeometry::pointToAngle(FRACUNIT, FRACUNIT, FRACUNIT, FRACUNIT));
}

TEST(DoomPlanarGeometryTest, AproxDistanceAddsHalfTheShorterSide)
{
    EXPECT_EQ(6 * FRACUNIT, DoomPlanarGeometry::aproxDistance(3 * FRACUNIT, -4 * FRACUNIT) + FRACUNIT / 2);
    EXPECT_EQ(10 * FRACUNIT, DoomPlanarGeometry::aproxDistance(-10 * FRACUNIT, 0));
}

TEST(DoomPlanarGeometryTest, ClassifiesLinesAndBoxes)
{
    // Arrange: the line from (0, 0) to (0, 64), whose front is the east
    const fixed_t dy = 64 * FRACUNIT;
    const Bounds2Di east(Vector2Di(8 * FRACUNIT, 0), Vector2Di(24 * FRACUNIT, 16 * FRACUNIT));
    const Bounds2Di west(Vector2Di(-24 * FRACUNIT, 0), Vector2Di(-8 * FRACUNIT, 16 * FRACUNIT));
    const Bounds2Di across(Vector2Di(-8 * FRACUNIT, 0), Vector2Di(8 * FRACUNIT, 16 * FRACUNIT));

    // Action
    const int slope = DoomPlanarGeometry::slopeOf(0, dy);

    // Assert
    EXPECT_EQ(DoomPlanarGeometry::VERTICAL, slope);
    EXPECT_EQ(DoomPlanarGeometry::HORIZONTAL, DoomPlanarGeometry::slopeOf(dy, 0));
    EXPECT_EQ(DoomPlanarGeometry::POSITIVE, DoomPlanarGeometry::slopeOf(dy, dy));
    EXPECT_EQ(DoomPlanarGeometry::NEGATIVE, DoomPlanarGeometry::slopeOf(dy, -dy));
    EXPECT_EQ(0, DoomPlanarGeometry::boxOnLineSide(east, 0, 0, 0, dy, slope));
    EXPECT_EQ(1, DoomPlanarGeometry::boxOnLineSide(west, 0, 0, 0, dy, slope));
    EXPECT_EQ(-1, DoomPlanarGeometry::boxOnLineSide(across, 0, 0, 0, dy, slope));
    EXPECT_EQ(0, DoomPlanarGeometry::pointOnLineSide(FRACUNIT, FRACUNIT, 0, 0, 0, dy));
    EXPECT_EQ(1, DoomPlanarGeometry::pointOnSide(-FRACUNIT, FRACUNIT, 0, 0, 0, dy));
}

TEST(DoomPlanarGeometryTest, InterceptVectorIsTheFractionOfTheFirstLine)
{
    // Arrange: a trace from (0, 0) to (10, 0) and the line x = 5
    const DoomDirectedLine trace(0, 0, 10 * FRACUNIT, 0);
    const DoomDirectedLine wall(5 * FRACUNIT, -FRACUNIT, 0, 2 * FRACUNIT);

    // Action
    const fixed_t fraction = DoomPlanarGeometry::interceptVector(&trace, &wall);

    // Assert
    EXPECT_EQ(FRACUNIT / 2, fraction);
    EXPECT_EQ(0, DoomPlanarGeometry::pointOnDivlineSide(FRACUNIT, -FRACUNIT, &trace));
    EXPECT_EQ(1, DoomPlanarGeometry::pointOnDivlineSide(FRACUNIT, FRACUNIT, &trace));
}

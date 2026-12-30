package vsdk.toolkit.environment.geometry.doom;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Bounds2Di;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.mathCore.numericalAnalysis.fixedPointArithmetic.FixedPointDefs.FRACUNIT;
import static vsdk.toolkit.mathCore.numericalAnalysis.lookUpTables.LookUpTableTrigonometricDefs.ANG180;
import static vsdk.toolkit.mathCore.numericalAnalysis.lookUpTables.LookUpTableTrigonometricDefs.ANG45;
import static vsdk.toolkit.mathCore.numericalAnalysis.lookUpTables.LookUpTableTrigonometricDefs.ANG90;

class DoomPlanarGeometryTest
{
    @Test
    void pointToAngleGivesTheAnglesOfTheAxesAndTheDiagonals()
    {
        expectEq(0, DoomPlanarGeometry.pointToAngle(0, 0, FRACUNIT, 0));
        expectEq(ANG90 - 1, DoomPlanarGeometry.pointToAngle(0, 0, 0, FRACUNIT));
        expectEq(ANG180, DoomPlanarGeometry.pointToAngle(0, 0, -FRACUNIT, 0) + 1);
        expectNear((double)Integer.toUnsignedLong(ANG45),
            (double)Integer.toUnsignedLong(DoomPlanarGeometry.pointToAngle(0, 0, FRACUNIT, FRACUNIT)), 1 << 20);
        // The same point
        expectEq(0, DoomPlanarGeometry.pointToAngle(FRACUNIT, FRACUNIT, FRACUNIT, FRACUNIT));
    }

    @Test
    void aproxDistanceAddsHalfTheShorterSide()
    {
        expectEq(6 * FRACUNIT, DoomPlanarGeometry.aproxDistance(3 * FRACUNIT, -4 * FRACUNIT) + FRACUNIT / 2);
        expectEq(10 * FRACUNIT, DoomPlanarGeometry.aproxDistance(-10 * FRACUNIT, 0));
    }

    @Test
    void classifiesLinesAndBoxes()
    {
        // Arrange: the line from (0, 0) to (0, 64), whose front is the east
        final int dy = 64 * FRACUNIT;
        final Bounds2Di east = new Bounds2Di(new Vector2Di(8 * FRACUNIT, 0), new Vector2Di(24 * FRACUNIT, 16 * FRACUNIT));
        final Bounds2Di west = new Bounds2Di(new Vector2Di(-24 * FRACUNIT, 0), new Vector2Di(-8 * FRACUNIT, 16 * FRACUNIT));
        final Bounds2Di across = new Bounds2Di(new Vector2Di(-8 * FRACUNIT, 0), new Vector2Di(8 * FRACUNIT, 16 * FRACUNIT));

        // Action
        final int slope = DoomPlanarGeometry.slopeOf(0, dy);

        // Assert
        expectEq(DoomPlanarGeometry.VERTICAL, slope);
        expectEq(DoomPlanarGeometry.HORIZONTAL, DoomPlanarGeometry.slopeOf(dy, 0));
        expectEq(DoomPlanarGeometry.POSITIVE, DoomPlanarGeometry.slopeOf(dy, dy));
        expectEq(DoomPlanarGeometry.NEGATIVE, DoomPlanarGeometry.slopeOf(dy, -dy));
        expectEq(0, DoomPlanarGeometry.boxOnLineSide(east, 0, 0, 0, dy, slope));
        expectEq(1, DoomPlanarGeometry.boxOnLineSide(west, 0, 0, 0, dy, slope));
        expectEq(-1, DoomPlanarGeometry.boxOnLineSide(across, 0, 0, 0, dy, slope));
        expectEq(0, DoomPlanarGeometry.pointOnLineSide(FRACUNIT, FRACUNIT, 0, 0, 0, dy));
        expectEq(1, DoomPlanarGeometry.pointOnSide(-FRACUNIT, FRACUNIT, 0, 0, 0, dy));
    }

    @Test
    void interceptVectorIsTheFractionOfTheFirstLine()
    {
        // Arrange: a trace from (0, 0) to (10, 0) and the line x = 5
        final DoomDirectedLine trace = new DoomDirectedLine(0, 0, 10 * FRACUNIT, 0);
        final DoomDirectedLine wall = new DoomDirectedLine(5 * FRACUNIT, -FRACUNIT, 0, 2 * FRACUNIT);

        // Action
        final int fraction = DoomPlanarGeometry.interceptVector(trace, wall);

        // Assert
        expectEq(FRACUNIT / 2, fraction);
        expectEq(0, DoomPlanarGeometry.pointOnDivlineSide(FRACUNIT, -FRACUNIT, trace));
        expectEq(1, DoomPlanarGeometry.pointOnDivlineSide(FRACUNIT, FRACUNIT, trace));
    }

    @Test
    void given_pointsInAnyDirection_when_theirDistanceIsAsked_then_itIsTheEuclideanOne()
    {
        // 1. Arrange
        final int[][] vectors = {{3, 4, 5}, {4, 3, 5}, {-3, 4, 5}, {-12, -5, 13}, {0, 7, 7}, {7, 0, 7}, {0, 0, 0}};

        for ( int[] v : vectors ) {
            // Action
            final int distance = DoomPlanarGeometry.pointToDist(
                10 * FRACUNIT, -20 * FRACUNIT, (10 + v[0]) * FRACUNIT, (-20 + v[1]) * FRACUNIT);

            // Assert: the tables have 2048 slopes and 8192 angles
            expectNear(v[2], (double)distance / FRACUNIT, 0.01);
        }
    }

    @Test
    void given_parallelLines_when_theirInterceptIsAsked_then_itIsZero()
    {
        // 1. Arrange
        final DoomDirectedLine first = new DoomDirectedLine(0, 0, 10 * FRACUNIT, 0);
        final DoomDirectedLine second = new DoomDirectedLine(0, 5 * FRACUNIT, -20 * FRACUNIT, 0);

        // Action
        final int fraction = DoomPlanarGeometry.interceptVector(first, second);

        // Assert
        expectEq(0, fraction);
    }
}

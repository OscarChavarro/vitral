package vsdk.toolkit.processing;

import java.util.Random;

import org.junit.jupiter.api.Timeout;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

class ComputationalGeometryTest
{
    private static final Vector3Dd START = new Vector3Dd(1, 1, 0);
    private static final Vector3Dd END = new Vector3Dd(5, 1, 0);
    private static final Vector2Dd MINIMUM = new Vector2Dd(0, 0);
    private static final Vector2Dd MAXIMUM = new Vector2Dd(4, 2);

    @ParameterizedTest
    @CsvSource({
        "3, 1, 0, 0.0",
        "2, 4, 4, 5.0",
        "1, 1, 2, 2.0",
        "5, -2, 0, 3.0"
    })
    void given_pointBesideTheSegment_when_lineToPointDistance_then_itIsPerpendicular(
        double x, double y, double z, double expected)
    {
        // 1. Arrange
        final Vector3Dd point = new Vector3Dd(x, y, z);

        // Action
        final double distance = ComputationalGeometry.lineToPointDistance(START, END, point);
        final double inverse = ComputationalGeometry.lineToPointDistance(END, START, point);

        // Assert
        assertThat(distance).isCloseTo(expected, within(1.0e-12));
        assertThat(inverse).isCloseTo(expected, within(1.0e-12));
    }

    @Test
    void given_equalPoints_when_lineToPointDistance_then_thereIsNoLine()
    {
        // Action / Assert
        assertThat(ComputationalGeometry.lineToPointDistance(START, START, END)).isNaN();
        assertThat(ComputationalGeometry.lineContainmentTest(START, START, START, 0.1))
            .isEqualTo(Containment.OUTSIDE.value());
        assertThat(ComputationalGeometry.lineSegmentContainmentTest(START, START, START, 0.1))
            .isEqualTo(Containment.OUTSIDE.value());
    }

    @ParameterizedTest
    @CsvSource({
        "3, 1, 0, 0",
        "1, 1, 0, 0",
        "5, 1, 0, 0",
        "3, 1.009, 0, 0",
        "3, 1, -0.011, -1"
    })
    void given_pointBesideTheSegment_when_containmentTests_then_toleranceDecides(
        double x, double y, double z, int expected)
    {
        // 1. Arrange
        final Vector3Dd point = new Vector3Dd(x, y, z);

        // Action
        final int inLine = ComputationalGeometry.lineContainmentTest(START, END, point, 0.01);
        final int inSegment =
            ComputationalGeometry.lineSegmentContainmentTest(START, END, point, 0.01);

        // Assert
        assertThat(inLine).isEqualTo(expected);
        assertThat(inSegment).isEqualTo(expected);
    }

    @ParameterizedTest
    @CsvSource({"0.9", "5.1", "-3.0", "100.0"})
    void given_pointOfTheLineOutOfTheSegment_when_lineSegmentContainmentTest_then_itIsOutside(
        double x)
    {
        // Action
        final int containment = ComputationalGeometry.lineSegmentContainmentTest(
            START, END, new Vector3Dd(x, 1, 0), 0.01);

        // Assert
        assertThat(containment).isEqualTo(Containment.OUTSIDE.value());
    }

    /// Rectangle from (0, 0) to (4, 2)
    @ParameterizedTest
    @CsvSource({
        "1, 1, 3, 1, 1, 1, 3, 1",
        "-2, 1, 6, 1, 0, 1, 4, 1",
        "6, 1, -2, 1, 4, 1, 0, 1",
        "1, -3, 1, 5, 1, 0, 1, 2",
        "1, 5, 1, -3, 1, 2, 1, 0",
        "-1, -1, 3, 3, 0, 0, 2, 2",
        "2, 1, 10, 5, 2, 1, 4, 2",
        "-4, 3, 8, -3, 0, 1, 2, 0",
        "0, 0, 4, 2, 0, 0, 4, 2"
    })
    void given_lineThroughTheRectangle_when_clipped_then_insidePortionIsLeft(
        double x0, double y0, double x1, double y1,
        double expectedX0, double expectedY0, double expectedX1, double expectedY1)
    {
        // 1. Arrange
        final Vector2Dd first = new Vector2Dd(x0, y0);
        final Vector2Dd second = new Vector2Dd(x1, y1);

        // Action
        final ComputationalGeometry.ClippedLine2DResult result = ComputationalGeometry
            .cohenSutherlandLineClipping2DResult(first, second, MINIMUM, MAXIMUM, 0);
        // The corners of the rectangle may come in any order
        final ComputationalGeometry.ClippedLine2DResult exchanged = ComputationalGeometry
            .cohenSutherlandLineClipping2DResult(first, second, MAXIMUM, MINIMUM, 0);

        // Assert
        assertThat(result.accepted()).isTrue();
        assertThat(result.clipped0().x()).isCloseTo(expectedX0, within(1.0e-12));
        assertThat(result.clipped0().y()).isCloseTo(expectedY0, within(1.0e-12));
        assertThat(result.clipped1().x()).isCloseTo(expectedX1, within(1.0e-12));
        assertThat(result.clipped1().y()).isCloseTo(expectedY1, within(1.0e-12));
        assertThat(exchanged.clipped0()).isEqualTo(result.clipped0());
        assertThat(exchanged.clipped1()).isEqualTo(result.clipped1());
        assertThat(ComputationalGeometry.cohenSutherlandLineClipping2D(
            first, second, MINIMUM, MAXIMUM, 0)).isTrue();
    }

    @ParameterizedTest
    @CsvSource({
        "-2, 0, -1, 2", "5, 0, 6, 2", "0, 3, 4, 4", "0, -1, 4, -2",
        "-1, 1.5, 1, 3.5", "3, -1, 6, 1"
    })
    void given_lineOutOfTheRectangle_when_clipped_then_itIsRejected(
        double x0, double y0, double x1, double y1)
    {
        // Action
        final boolean isAccepted = ComputationalGeometry.cohenSutherlandLineClipping2D(
            new Vector2Dd(x0, y0), new Vector2Dd(x1, y1), MINIMUM, MAXIMUM, 0);

        // Assert
        assertThat(isAccepted).isFalse();
    }

    @Test
    void given_rectangleWithoutArea_when_clipped_then_lineIsRejectedWithoutChanges()
    {
        // 1. Arrange
        final Vector2Dd first = new Vector2Dd(-1, 0);
        final Vector2Dd second = new Vector2Dd(9, 0);

        // Action
        final ComputationalGeometry.ClippedLine2DResult withoutHeight = ComputationalGeometry
            .cohenSutherlandLineClipping2DResult(first, second, MINIMUM, new Vector2Dd(4, 0), 0);
        final ComputationalGeometry.ClippedLine2DResult withoutWidth = ComputationalGeometry
            .cohenSutherlandLineClipping2DResult(first, second, MINIMUM, new Vector2Dd(0, 4), 0);

        // Assert
        assertThat(withoutHeight.accepted()).isFalse();
        assertThat(withoutHeight.clipped0()).isEqualTo(first);
        assertThat(withoutHeight.clipped1()).isEqualTo(second);
        assertThat(withoutWidth.accepted()).isFalse();
    }

    /// A line crosses the rectangle when some of its samples are inside
    @Test
    void given_randomLines_when_clipped_then_resultMatchesSamplesOfTheLine()
    {
        // 1. Arrange
        final Random random = new Random(21L);
        int accepted = 0;

        for ( int i = 0; i < 300; i++ ) {
            final Vector2Dd first =
                new Vector2Dd(12 * random.nextDouble() - 4, 8 * random.nextDouble() - 3);
            final Vector2Dd second =
                new Vector2Dd(12 * random.nextDouble() - 4, 8 * random.nextDouble() - 3);

            // Action
            final ComputationalGeometry.ClippedLine2DResult result = ComputationalGeometry
                .cohenSutherlandLineClipping2DResult(first, second, MINIMUM, MAXIMUM, 0);

            // Assert
            double firstInside = 2;
            double lastInside = -1;
            for ( int k = 0; k <= 400; k++ ) {
                final double t = k / 400.0;
                final double x = first.x() + t * (second.x() - first.x());
                final double y = first.y() + t * (second.y() - first.y());
                if ( x >= 0 && x <= 4 && y >= 0 && y <= 2 ) {
                    firstInside = Math.min(firstInside, t);
                    lastInside = t;
                }
            }
            if ( lastInside >= 0 ) {
                accepted++;
                final double dx = second.x() - first.x();
                assertThat(result.accepted()).isTrue();
                assertThat((result.clipped0().x() - first.x()) / dx)
                    .isCloseTo(firstInside, within(1.0 / 400 + 1.0e-9));
                assertThat((result.clipped1().x() - first.x()) / dx)
                    .isCloseTo(lastInside, within(1.0 / 400 + 1.0e-9));
            }
        }
        assertThat(accepted).isBetween(50, 290);
    }

    @Test
    void given_positiveTolerance_when_clipped_then_rectangleIsSmaller()
    {
        // 1. Arrange
        final double tolerance = 0.25;

        // Action
        final ComputationalGeometry.ClippedLine2DResult result =
            ComputationalGeometry.cohenSutherlandLineClipping2DResult(
                new Vector2Dd(-1, 1), new Vector2Dd(9, 1), MINIMUM, MAXIMUM, tolerance);
        final boolean isBorderAccepted = ComputationalGeometry.cohenSutherlandLineClipping2D(
            new Vector2Dd(1, 1.9), new Vector2Dd(3, 1.9), MINIMUM, MAXIMUM, tolerance);
        // Between one and two times the tolerance
        final boolean isInsideAccepted = ComputationalGeometry.cohenSutherlandLineClipping2D(
            new Vector2Dd(1, 1.6), new Vector2Dd(3, 1.6), MINIMUM, MAXIMUM, tolerance);

        // Assert
        assertThat(result.accepted()).isTrue();
        assertThat(result.clipped0().x()).isCloseTo(tolerance, within(1.0e-12));
        assertThat(result.clipped1().x()).isCloseTo(4 - tolerance, within(1.0e-12));
        assertThat(isBorderAccepted).isFalse();
        assertThat(isInsideAccepted).isTrue();
    }

    @Test
    @Timeout(10)
    void given_negativeTolerance_when_clipped_then_rectangleIsLarger()
    {
        // Action
        final ComputationalGeometry.ClippedLine2DResult result =
            ComputationalGeometry.cohenSutherlandLineClipping2DResult(
                new Vector2Dd(-5, 1), new Vector2Dd(9, 1), MINIMUM, MAXIMUM, -0.5);

        // Assert
        assertThat(result.accepted()).isTrue();
        assertThat(result.clipped0().x()).isCloseTo(-0.5, within(1.0e-12));
        assertThat(result.clipped1().x()).isCloseTo(4.5, within(1.0e-12));
    }

    @Test
    @Timeout(10)
    void given_toleranceLargerThanTheRectangle_when_clipped_then_lineIsRejected()
    {
        // Action
        final boolean isAccepted = ComputationalGeometry.cohenSutherlandLineClipping2D(
            new Vector2Dd(-5, 0.5), new Vector2Dd(9, 1.5), MINIMUM, MAXIMUM, 1.5);

        // Assert
        assertThat(isAccepted).isFalse();
    }

    /// The line is infinite, so the nearest point may be out of [START, END]
    @ParameterizedTest
    @CsvSource({"9, 1, 0, 0.0, 0", "-4, 1, 0, 0.0, 0", "100, 4, 4, 5.0, -1", "0, 1, 2, 2.0, -1"})
    void given_pointBeyondTheEnds_when_lineQueries_then_lineIsInfinite(
        double x, double y, double z, double expected, int containment)
    {
        // 1. Arrange
        final Vector3Dd point = new Vector3Dd(x, y, z);

        // Action
        final double distance = ComputationalGeometry.lineToPointDistance(START, END, point);
        final int inLine = ComputationalGeometry.lineContainmentTest(START, END, point, 0.01);

        // Assert
        assertThat(distance).isCloseTo(expected, within(1.0e-12));
        assertThat(inLine).isEqualTo(containment);
    }
}

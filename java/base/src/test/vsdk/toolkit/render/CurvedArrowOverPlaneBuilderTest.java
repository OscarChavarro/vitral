package vsdk.toolkit.render;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Exercises the segments of the arrows curved over a plane.
*/
class CurvedArrowOverPlaneBuilderTest
{
    private static final double EPS = 1.0e-9;

    @Test
    void given_curveFunctions_when_evaluated_then_areAHalfSineAndItsSlope()
    {
        // Action / Assert
        assertThat(CurvedArrowOverPlaneBuilder.curveFactor(0, 10, 0.1)).isCloseTo(0.0, offset(EPS));
        assertThat(CurvedArrowOverPlaneBuilder.curveFactor(5, 10, 0.1)).isCloseTo(1.0, offset(EPS));
        assertThat(CurvedArrowOverPlaneBuilder.curveSlope(0, 10, 0.1)).isCloseTo(0.1 * Math.PI, offset(EPS));
        assertThat(CurvedArrowOverPlaneBuilder.curveSlope(5, 10, 0.1)).isCloseTo(0.0, offset(EPS));
    }

    @Test
    void given_arrowOverPlane_when_built_then_bodyIsCurvedInThePlaneAndHeadHasTwoSegments()
    {
        // 1. Arrange
        Vector3Dd start = new Vector3Dd(0, 0, 0);
        Vector3Dd end = new Vector3Dd(10, 0, 0);
        Vector3Dd normal = new Vector3Dd(0, 0, 1);

        // Action
        ArrayList<Vector3Dd> segments = CurvedArrowOverPlaneBuilder.buildSegments(
            start, end, normal, 1.0, 0.8, 0.1);

        // Assert
        assertThat(segments).hasSize(2 * (CurvedArrowOverPlaneBuilder.SEGMENTS + 2));
        assertThat(Vector3Dd.distance(segments.get(0), start)).isLessThan(EPS);
        // Connected body, in the plane z = 0, curved to -Y (x cross z)
        for ( int i = 0; i < 2 * CurvedArrowOverPlaneBuilder.SEGMENTS; i++ ) {
            assertThat(segments.get(i).z()).isCloseTo(0.0, offset(EPS));
            assertThat(segments.get(i).y()).isLessThanOrEqualTo(EPS);
        }
        for ( int i = 1; i + 1 < 2 * CurvedArrowOverPlaneBuilder.SEGMENTS; i += 2 ) {
            assertThat(Vector3Dd.distance(segments.get(i), segments.get(i + 1))).isLessThan(EPS);
        }
        // The body ends at 80% of the line, where the head starts
        Vector3Dd tip = segments.get(2 * CurvedArrowOverPlaneBuilder.SEGMENTS - 1);
        assertThat(tip.x()).isCloseTo(8.0, offset(EPS));
        assertThat(Vector3Dd.distance(segments.get(2 * CurvedArrowOverPlaneBuilder.SEGMENTS), tip))
            .isLessThan(EPS);
    }

    @Test
    void given_degenerateCases_when_built_then_straightLineOrNothing()
    {
        // 1. Arrange
        Vector3Dd start = new Vector3Dd(0, 0, 0);
        Vector3Dd end = new Vector3Dd(0, 0, 5);

        // Action
        // The plane normal is along the line: no side to curve to
        ArrayList<Vector3Dd> straight = CurvedArrowOverPlaneBuilder.buildSegments(
            start, end, new Vector3Dd(0, 0, 1), 1.0, 0.8, 0.1);
        ArrayList<Vector3Dd> none = CurvedArrowOverPlaneBuilder.buildSegments(
            start, start, new Vector3Dd(0, 0, 1), 1.0, 0.8, 0.1);

        // Assert
        assertThat(straight).containsExactly(start, end);
        assertThat(none).isEmpty();
    }
}

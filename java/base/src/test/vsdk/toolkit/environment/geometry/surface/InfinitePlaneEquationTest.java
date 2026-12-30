package vsdk.toolkit.environment.geometry.surface;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayHit;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

/**
Operations of `InfinitePlane` based on the equation ax + by + cz + d = 0, also
when the normal (a, b, c) is not unitary.
*/
class InfinitePlaneEquationTest
{
    private static final double EPSILON = 1e-9;

    private static void assertNear(Vector3Dd actual, Vector3Dd expected)
    {
        assertThat(actual.subtract(expected).length()).isLessThan(EPSILON);
    }

    @ParameterizedTest
    @CsvSource({ "1", "4", "0.1" })
    void given_aPointAndAPlaneOfAnyScale_when_projectedOrMirrored_then_itsDistanceIsRight(double scale)
    {
        // 1. Arrange
        // The plane 2x + y + 2z = 9, at distance 3 from the origin
        InfinitePlane plane = new InfinitePlane(2*scale, scale, 2*scale, -9*scale);
        Vector3Dd p = new Vector3Dd(1, -1, 2).add(new Vector3Dd(2, 1, 2).multiply(2));

        // Action
        Vector3Dd projected = plane.projectPoint(p);
        Vector3Dd mirrored = plane.mirrorPoint(p);
        Vector3Dd origin = plane.projectPoint(new Vector3Dd());

        // Assert
        assertThat(plane.pointDistance(projected)).isCloseTo(0, within(EPSILON));
        assertNear(projected.add(projected).subtract(p), mirrored);
        assertNear(p.subtract(projected).crossProduct(new Vector3Dd(2, 1, 2)), new Vector3Dd());
        assertNear(origin, new Vector3Dd(2, 1, 2));
    }

    @Test
    void given_aNormalOfAnyLength_when_setFromAPoint_then_thePlaneContainsThePoint()
    {
        // 1. Arrange
        InfinitePlane plane = new InfinitePlane(1, 0, 0, 0);
        Vector3Dd p = new Vector3Dd(3, 4, 5);

        // Action
        plane.setFromPointNormal(p, new Vector3Dd(0, 0, 10));

        // Assert
        assertThat(plane.pointDistance(p)).isCloseTo(0, within(EPSILON));
        assertNear(plane.getNormal(), new Vector3Dd(0, 0, 1));
        assertThat(plane.getD()).isCloseTo(-5, within(EPSILON));
    }

    @Test
    void given_threePoints_when_created_then_thePlaneContainsThem()
    {
        // 1. Arrange
        Vector3Dd p0 = new Vector3Dd(1, 0, 2);
        Vector3Dd p1 = new Vector3Dd(4, 0, 2);
        Vector3Dd p2 = new Vector3Dd(1, 5, 2);

        // Action
        InfinitePlane plane = new InfinitePlane(p0, p1, p2);

        // Assert
        assertNear(plane.getNormal(), new Vector3Dd(0, 0, 1));
        for ( Vector3Dd p : new Vector3Dd[] { p0, p1, p2 } ) {
            assertThat(plane.pointDistance(p)).isCloseTo(0, within(EPSILON));
        }
    }

    @Test
    void given_twoPlanes_when_compared_then_theyOverlapIfTheyAreTheSameHalfSpace()
    {
        // 1. Arrange
        InfinitePlane plane = new InfinitePlane(0, 0, 2, -4);

        // Action
        boolean scaled = plane.overlapsWith(new InfinitePlane(0, 0, 1, -2), EPSILON);
        boolean moved = plane.overlapsWith(new InfinitePlane(0, 0, 2, -5), EPSILON);
        boolean opposite = plane.overlapsWith(new InfinitePlane(0, 0, -2, 4), EPSILON);
        boolean rotated = plane.overlapsWith(new InfinitePlane(0, 2, 0, -4), EPSILON);

        // Assert
        assertThat(scaled).isTrue();
        assertThat(moved).isFalse();
        assertThat(opposite).isFalse();
        assertThat(rotated).isFalse();
    }

    @Test
    void given_aPoint_when_testingContainment_then_onlyTheHalfSpaceHasAnInterior()
    {
        // 1. Arrange
        InfinitePlane plane = new InfinitePlane(0, 0, 1, 0);
        Vector3Dd above = new Vector3Dd(0, 0, 1);
        Vector3Dd on = new Vector3Dd(5, 5, 0.01);
        Vector3Dd below = new Vector3Dd(0, 0, -1);

        // Action
        int[] halfSpace = {
            plane.doContainmentTestHalfSpace(above, 0.1),
            plane.doContainmentTestHalfSpace(on, 0.1),
            plane.doContainmentTestHalfSpace(below, 0.1) };
        int[] surface = {
            plane.doContainmentTest(above, 0.1),
            plane.doContainmentTest(on, 0.1),
            plane.doContainmentTest(below, 0.1) };

        // Assert
        assertThat(halfSpace).containsExactly(
            InfinitePlane.OUTSIDE, InfinitePlane.LIMIT, InfinitePlane.INSIDE);
        assertThat(surface).containsExactly(
            InfinitePlane.OUTSIDE, InfinitePlane.LIMIT, InfinitePlane.OUTSIDE);
    }

    @Test
    void given_aLine_when_intersectedWithNegative_then_thePointsBehindAreAlsoFound()
    {
        // 1. Arrange
        InfinitePlane plane = new InfinitePlane(0, 0, 1, -2);
        Ray away = new Ray(new Vector3Dd(1, 1, 5), new Vector3Dd(0, 0, 1));
        Ray parallel = new Ray(new Vector3Dd(1, 1, 5), new Vector3Dd(1, 0, 0));
        RayHit hit = new RayHit();

        // Action
        Ray behind = plane.doIntersectionWithNegative(away);
        boolean inFront = plane.doIntersectionFirstHit(away, hit);

        // Assert
        assertThat(behind.getT()).isCloseTo(-3, within(EPSILON));
        assertThat(inFront).isFalse();
        assertThat(plane.doIntersectionWithNegative(parallel)).isNull();
        assertThat(plane.doIntersectionFirstHit(parallel)).isNull();
        assertThat(plane.doIntersectionFirstHit(
            new Ray(new Vector3Dd(1, 1, 5), new Vector3Dd(0, 0, -1)), null)).isTrue();
    }

    @ParameterizedTest
    @CsvSource({ "0, 0, 3", "0, 2, 0", "-1, 2, 0.5" })
    void given_aPlaneOfAnyScale_when_exportedToQuads_then_theyAreOnThePlaneNearThePoint(
        double a, double b, double c)
    {
        // 1. Arrange
        InfinitePlane plane = new InfinitePlane(a, b, c, 4);
        Vector3Dd near = new Vector3Dd(20, -30, 40);

        // Action
        QuadMesh mesh = plane.exportToQuadMesh(near, 8, 4);
        mesh.calculateNormals();

        // Assert
        double[] p = mesh.getVertexPositions();
        Vector3Dd center = new Vector3Dd();
        assertThat(mesh.getNumVertices()).isEqualTo(25);
        assertThat(mesh.getNumQuads()).isEqualTo(16);
        for ( int i = 0; i < 25; i++ ) {
            Vector3Dd vertex = new Vector3Dd(p[3*i], p[3*i+1], p[3*i+2]);
            center = center.add(vertex.multiply(1.0/25.0));
            assertThat(plane.pointDistance(vertex)).isCloseTo(0, within(EPSILON));
            assertNear(new Vector3Dd(mesh.getVertexNormals()[3*i], mesh.getVertexNormals()[3*i+1],
                mesh.getVertexNormals()[3*i+2]), plane.getNormal());
        }
        // At most half of the diagonal of a cell of side 2
        assertThat(center.subtract(plane.projectPoint(near)).length())
            .isLessThanOrEqualTo(Math.sqrt(2) + EPSILON);
    }

    @Test
    void given_aDegeneratedPlane_when_exportedToQuads_then_thereIsNoMesh()
    {
        // 1. Arrange
        InfinitePlane plane = new InfinitePlane(0, 0, 0, 1);

        // Action
        QuadMesh mesh = plane.exportToQuadMesh(new Vector3Dd(), 8, 4);
        QuadMesh withoutTiles = new InfinitePlane(0, 0, 1, 1).exportToQuadMesh(new Vector3Dd(), 8, 0);

        // Assert
        assertThat(mesh).isNull();
        assertThat(withoutTiles).isNull();
    }

    @Test
    void given_aPlane_when_itsCoefficientsChange_then_theyAreReadBack()
    {
        // 1. Arrange
        InfinitePlane plane = new InfinitePlane(new Vector3Dd(0, 0, 2), new Vector3Dd(0, 0, 3));
        InfinitePlane copy = new InfinitePlane(plane);

        // Action
        plane.setA(1);
        plane.setB(2);
        plane.setC(3);
        plane.setD(4);

        // Assert
        assertThat(plane.getCoefficients()).isEqualTo(new Vector3Dd(1, 2, 3));
        assertThat(plane.getConstantCoefficient()).isEqualTo(4);
        assertThat(new double[] { plane.getA(), plane.getB(), plane.getC() }).containsExactly(1, 2, 3);
        assertThat(copy.getD()).isEqualTo(-3);
        assertThat(copy.toString()).contains("<0.00, 0.00, 1.00>", "D=-3.00");
        assertThat(plane.getMinMax()).containsExactly(-Double.MAX_VALUE, -Double.MAX_VALUE,
            -Double.MAX_VALUE, Double.MAX_VALUE, Double.MAX_VALUE, Double.MAX_VALUE);
    }
}

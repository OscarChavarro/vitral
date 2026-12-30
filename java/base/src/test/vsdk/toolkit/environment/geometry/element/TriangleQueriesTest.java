package vsdk.toolkit.environment.geometry.element;

import java.util.Random;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;
import org.junit.jupiter.params.provider.ValueSource;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.processing.Containment;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

/** Containment, limits and ray queries with special arithmetic of Triangle. */
class TriangleQueriesTest
{
    private static final Vector3Dd A = new Vector3Dd(0, 0, 0);
    private static final Vector3Dd B = new Vector3Dd(4, 0, 0);
    private static final Vector3Dd C = new Vector3Dd(0, 4, 0);

    private static RayFirstHitStatus query(Vector3Dd origin, Vector3Dd direction,
        Vector3Dd a, Vector3Dd b, Vector3Dd c, RayCrossingQuery query)
    {
        return Triangle.queryIntersection(Ray.fromAffine(origin, direction), a, b, c,
            query, new double[1], new double[1], new double[1]);
    }

    private static RayCrossingQuery all()
    {
        return new RayCrossingQuery(0, Double.POSITIVE_INFINITY);
    }

    @Test
    void given_indices_when_readAndSet_then_theyAreKept()
    {
        // 1. Arrange
        Triangle triangle = new Triangle();
        Triangle other = new Triangle(4, 5, 6);

        // Action
        triangle.setPoint0(1);
        triangle.setPoint1(2);
        triangle.setPoint2(3);
        triangle.setNormal(new Vector3Dd(0, 0, 1));

        // Assert
        assertThat(triangle).hasToString("f < 1, 2, 3 >");
        assertThat(triangle.getNormal()).isEqualTo(new Vector3Dd(0, 0, 1));
        assertThat(other.getPoint0()).isEqualTo(4);
        assertThat(other.getPoint1()).isEqualTo(5);
        assertThat(other.getPoint2()).isEqualTo(6);
        assertThat(other.getNormal()).isEqualTo(new Vector3Dd());
    }

    /** One point for each of the seven regions, at distance 1 of the triangle. */
    @ParameterizedTest
    @CsvSource({
        "1, 1, 1", "2, -1, 0", "-1, 2, 0", "2.7071067811865, 2.7071067811865, 0",
        "-0.6, -0.8, 0", "4.8, -0.6, 0", "-0.6, 4.8, 0"
    })
    void given_aPoint_when_testedForContainment_then_theToleranceIsTheDistance(
        double x, double y, double z)
    {
        // 1. Arrange
        Vector3Dd p = new Vector3Dd(x, y, z);

        // Action
        int near = Triangle.containmentTest(A, B, C, p, 1.001);
        int far = Triangle.containmentTest(A, B, C, p, 0.999);

        // Assert
        assertThat(near).isEqualTo(Containment.LIMIT.value());
        assertThat(far).isEqualTo(Containment.OUTSIDE.value());
    }

    @Test
    void given_threePoints_when_askingTheLimits_then_theyAreTheBox()
    {
        // 1. Arrange
        double[] mm = new double[6];

        // Action
        Triangle.minMax(new Vector3Dd(1, -2, 3), new Vector3Dd(-4, 5, 6), new Vector3Dd(0, 0, -7), mm);

        // Assert
        assertThat(mm).containsExactly(-4, -2, -7, 1, 5, 6);
    }

    @Test
    void given_aRay_when_intersected_then_thePointIsOnTheTriangle()
    {
        Random random = new Random(3);
        for ( int i = 0; i < 1000; i++ ) {
            // 1. Arrange
            double u = random.nextDouble()*1.4 - 0.2;
            double v = random.nextDouble()*1.4 - 0.2;
            Vector3Dd target = new Vector3Dd(4*u, 4*v, 0);
            Vector3Dd origin = new Vector3Dd(
                random.nextDouble()*4, random.nextDouble()*4, 1 + random.nextDouble());
            Ray ray = new Ray(origin, target.subtract(origin));

            // Action
            Intersection hit = Triangle.doIntersectionWithTriangle(ray, A, B, C);

            // Assert
            if ( u < 0 || v < 0 || u + v > 1 ) {
                assertThat(hit).isNull();
            } else {
                assertThat(hit.getPoint().subtract(target).length()).isCloseTo(0, within(1e-9));
                assertThat(hit.getT()).isCloseTo(target.subtract(origin).length(), within(1e-9));
                assertThat(hit.getNormal()).isEqualTo(new Vector3Dd(0, 0, 1));
            }
        }
    }

    @ParameterizedTest
    @ValueSource(doubles = {Double.NaN, Double.POSITIVE_INFINITY, Double.NEGATIVE_INFINITY})
    void given_anyCoordinateWhichIsNotFinite_when_queried_then_theInputIsInvalid(double bad)
    {
        for ( int i = 0; i < 15; i++ ) {
            // 1. Arrange
            double[] c = {1, 1, 5,  0, 0, -1,  0, 0, 0,  4, 0, 0,  0, 4, 0};
            c[i] = bad;

            // Action
            RayFirstHitStatus status = query(
                new Vector3Dd(c[0], c[1], c[2]), new Vector3Dd(c[3], c[4], c[5]),
                new Vector3Dd(c[6], c[7], c[8]), new Vector3Dd(c[9], c[10], c[11]),
                new Vector3Dd(c[12], c[13], c[14]), all());

            // Assert
            assertThat(status).as("coordinate %d", i).isEqualTo(RayFirstHitStatus.InvalidInput);
        }
    }

    @Test
    void given_aWrongQuery_when_queried_then_itIsReported()
    {
        // 1. Arrange
        Vector3Dd origin = new Vector3Dd(1, 1, 5);
        Vector3Dd down = new Vector3Dd(0, 0, -1);
        RayCrossingQuery reversed = all();
        RayCrossingQuery nanMinimum = all();
        RayCrossingQuery nanMaximum = all();
        RayCrossingQuery negativeChord = all();
        RayCrossingQuery chord = all();
        RayCrossingQuery approach = all();
        reversed.setMinT(6);
        reversed.setMaxT(5);
        nanMinimum.setMinT(Double.NaN);
        nanMaximum.setMaxT(Double.NaN);
        negativeChord.setMinimumChordSquared(-1);
        chord.setMinimumChordSquared(1);
        approach.setMinimumExteriorApproach(Double.NaN);

        // Action
        RayFirstHitStatus valid = query(origin, down, A, B, C, all());

        // Assert
        assertThat(valid).isEqualTo(RayFirstHitStatus.Hit);
        assertThat(new RayCrossingQuery[] {reversed, nanMinimum, nanMaximum, negativeChord, approach})
            .allSatisfy(q -> assertThat(query(origin, down, A, B, C, q))
                .isEqualTo(RayFirstHitStatus.InvalidInput));
        assertThat(query(origin, down, A, B, C, chord)).isEqualTo(RayFirstHitStatus.Unsupported);
        assertThat(query(origin, new Vector3Dd(), A, B, C, all()))
            .isEqualTo(RayFirstHitStatus.InvalidInput);
    }

    @Test
    void given_degenerateConfigurations_when_queried_then_theStatusIsConservative()
    {
        // 1. Arrange
        Vector3Dd along = new Vector3Dd(1, 0, 0);
        double huge = 1e200;

        // Action
        RayFirstHitStatus parallel = query(new Vector3Dd(-1, 1, 1), along, A, B, C, all());
        RayFirstHitStatus coplanar = query(new Vector3Dd(-1, 1, 0), along, A, B, C, all());
        RayFirstHitStatus collinear = query(new Vector3Dd(1, 0, 5), new Vector3Dd(0, 0, -1),
            A, B, new Vector3Dd(2, 0, 0), all());
        RayFirstHitStatus overflow = query(new Vector3Dd(1, 1, 5), new Vector3Dd(0, 0, -1),
            A, new Vector3Dd(huge, 0, 0), new Vector3Dd(0, huge, 0), all());
        RayFirstHitStatus shortDirection = query(new Vector3Dd(1, 1, 5),
            new Vector3Dd(0, 0, -1e-200), A, B, C, all());

        // Assert
        assertThat(parallel).isEqualTo(RayFirstHitStatus.Miss);
        assertThat(coplanar).isEqualTo(RayFirstHitStatus.Indeterminate);
        assertThat(collinear).isEqualTo(RayFirstHitStatus.Miss);
        assertThat(overflow).isEqualTo(RayFirstHitStatus.Indeterminate);
        assertThat(shortDirection).isEqualTo(RayFirstHitStatus.Indeterminate);
    }

    @Test
    void given_collinearPoints_when_askingThePlane_then_thereIsNone()
    {
        // 1. Arrange
        Vector3Dd[] normal = new Vector3Dd[1];
        double[] distance = new double[1];

        // Action
        boolean collinear = Triangle.supportingPlane(A, B, new Vector3Dd(2, 0, 0), 0, normal, distance);
        boolean small = Triangle.supportingPlane(A, B, C, 17, normal, distance);
        boolean valid = Triangle.supportingPlane(A.add(new Vector3Dd(0, 0, 3)),
            B.add(new Vector3Dd(0, 0, 3)), C.add(new Vector3Dd(0, 0, 3)), 15, normal, distance);

        // Assert
        assertThat(collinear).isFalse();
        assertThat(small).isFalse();
        assertThat(valid).isTrue();
        assertThat(Math.abs(normal[0].z())).isEqualTo(1);
        assertThat(normal[0].z()*3 + distance[0]).isZero();
    }
}

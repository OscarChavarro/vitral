package vsdk.toolkit.environment.geometry.element;

import java.util.Random;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;
import org.junit.jupiter.params.provider.ValueSource;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

/**
The parametric mappings of PlanarFace on random faces: triangles, and convex
quadrilaterals, with normals along any axis.
*/
class PlanarFaceMappingTest
{
    private static Vector3Dd onPlane(int axis, double a, double b)
    {
        // Plane with a small slope with respect to the given axis
        double c = 0.3*a - 0.2*b + 1;
        return switch ( axis ) {
            case 0 -> new Vector3Dd(c, a, b);
            case 1 -> new Vector3Dd(a, c, b);
            default -> new Vector3Dd(a, b, c);
        };
    }

    /** Vertices around the origin, in order: the polygon is convex. */
    private static PlanarFace buildFace(Random random, int axis, int n)
    {
        Vector3Dd[] p = new Vector3Dd[n];
        for ( int i = 0; i < n; i++ ) {
            double angle = 2*Math.PI*(i + 0.5*random.nextDouble())/n;
            p[i] = onPlane(axis, 2*Math.cos(angle), 2*Math.sin(angle));
        }
        return new PlanarFace(n, p);
    }

    @ParameterizedTest
    @CsvSource({"0, 3", "1, 3", "2, 3", "0, 4", "1, 4", "2, 4"})
    void given_randomFaces_when_mappedAndBack_then_theParametersAreTheSame(int axis, int n)
    {
        Random random = new Random(31*axis + n);
        for ( int k = 0; k < 500; k++ ) {
            // 1. Arrange
            PlanarFace face = buildFace(random, axis, n);
            double u = 0.02 + 0.96*random.nextDouble();
            double v = (0.02 + 0.96*random.nextDouble())*(n == 3 ? 1 - u : 1);
            Vector2Dd biLinear = new Vector2Dd();
            Vector2Dd uniform = new Vector2Dd();

            // Action
            boolean inside = face.parameters(face.pointAt(u, v), biLinear);
            boolean uniformInside = face.uniformParameters(face.uniformPointAt(u, v), uniform);

            // Assert
            assertThat(face.getDominantAxis()).isEqualTo(axis);
            assertThat(inside).isTrue();
            assertThat(biLinear.x()).isCloseTo(u, within(1e-6));
            assertThat(biLinear.y()).isCloseTo(v, within(1e-6));
            assertThat(uniformInside).isTrue();
            assertThat(uniform.x()).isCloseTo(u, within(1e-5));
            assertThat(uniform.y()).isCloseTo(v, within(1e-5));
        }
    }

    @ParameterizedTest
    @CsvSource({"0, 3", "1, 3", "2, 3", "0, 4", "1, 4", "2, 4"})
    void given_randomFaces_when_aPointIsTested_then_itAgreesWithTheEdges(int axis, int n)
    {
        Random random = new Random(7*axis + n);
        for ( int k = 0; k < 2000; k++ ) {
            // 1. Arrange
            PlanarFace face = buildFace(random, axis, n);
            Vector3Dd p = onPlane(axis, 5*random.nextDouble() - 2.5, 5*random.nextDouble() - 2.5);
            double distance = Double.MAX_VALUE;
            for ( int i = 0; i < n; i++ ) {
                Vector3Dd a = face.getPosition(i);
                Vector3Dd edge = face.getPosition((i + 1) % n).subtract(a).normalized();
                distance = Math.min(distance,
                    edge.crossProduct(p.subtract(a)).dotProduct(face.getNormal()));
            }
            if ( Math.abs(distance) < 1e-4 ) {
                continue;
            }

            // Action
            boolean inside = face.parameters(p, new Vector2Dd());

            // Assert
            assertThat(inside).isEqualTo(distance > 0);
        }
    }

    /** Opposite edges which are parallel, in each of the two possible ways. */
    @ParameterizedTest
    @ValueSource(booleans = {false, true})
    void given_aTrapezoid_when_mappedAndBack_then_theParametersAreTheSame(boolean rotated)
    {
        // 1. Arrange
        Vector3Dd[] p = {
            new Vector3Dd(0, 0, 0), new Vector3Dd(4, 0, 0), new Vector3Dd(3, 2, 0), new Vector3Dd(1, 2, 0)
        };
        if ( rotated ) {
            p = new Vector3Dd[] {p[1], p[2], p[3], p[0]};
        }
        PlanarFace face = new PlanarFace(4, p);
        Vector2Dd uv = new Vector2Dd();

        // Action
        boolean inside = face.parameters(face.pointAt(0.3, 0.6), uv);
        boolean outside = face.parameters(new Vector3Dd(0.1, 1.9, 0), new Vector2Dd());
        boolean farAway = face.parameters(new Vector3Dd(2, 5, 0), new Vector2Dd());

        // Assert
        assertThat(inside).isTrue();
        assertThat(uv.x()).isCloseTo(0.3, within(1e-9));
        assertThat(uv.y()).isCloseTo(0.6, within(1e-9));
        assertThat(outside).isFalse();
        assertThat(farAway).isFalse();
    }

    @Test
    void given_aTriangle_when_theParametersAreOutside_then_thePointIsReflectedToTheInside()
    {
        // 1. Arrange
        PlanarFace face = new PlanarFace(3, new Vector3Dd[] {
            new Vector3Dd(0, 0, 0), new Vector3Dd(1, 0, 0), new Vector3Dd(0, 1, 0)});

        // Action
        Vector3Dd point = face.pointAt(0.75, 0.5);

        // Assert
        assertThat(point).isEqualTo(new Vector3Dd(0.25, 0.5, 0));
    }

    /** The order of the vertices crosses: the two halves have opposite areas. */
    @Test
    void given_aSelfCrossingQuadrilateral_when_built_then_theAreaIsNotNegative()
    {
        // Action
        PlanarFace face = new PlanarFace(4, new Vector3Dd[] {
            new Vector3Dd(0, 0, 0), new Vector3Dd(2, 2, 0), new Vector3Dd(2, 0, 0), new Vector3Dd(0, 1, 0)});

        // Assert
        assertThat(face.isValid()).isTrue();
        assertThat(face.getArea()).isCloseTo(1, within(1e-12));
        assertThat(face.getNormal()).isEqualTo(new Vector3Dd(0, 0, -1));
    }
}

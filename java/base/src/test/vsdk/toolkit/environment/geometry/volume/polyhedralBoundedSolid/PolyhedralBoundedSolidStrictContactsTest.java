package vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid;

import java.util.ArrayList;
import java.util.List;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static org.assertj.core.api.Assertions.assertThat;

/**
Elements of a solid that are near each other without touching, and elements
that do touch: what the strict validation must tell apart ([MANT1988] Sec.
15.2, criterion 3).
 */
class PolyhedralBoundedSolidStrictContactsTest
{
    private static PolyhedralBoundedSolid solidOf(double[][] positions,
        int[][] faces)
    {
        List<Vector3Dd> points = new ArrayList<Vector3Dd>();
        List<int[]> polygons = new ArrayList<int[]>();
        int i;

        for ( i = 0; i < positions.length; i++ ) {
            points.add(new Vector3Dd(positions[i][0], positions[i][1],
                positions[i][2]));
        }
        for ( i = 0; i < faces.length; i++ ) {
            polygons.add(faces[i]);
        }
        return PolyhedralBoundedSolidMeshConstructions.createFromPolygonMesh(
            points, polygons);
    }

    /**
    Wedge of unit length whose thick end has the given height. Seen from
    above, the two edges of that end are one on the other.
    */
    private static PolyhedralBoundedSolid wedge(double height)
    {
        return solidOf(
            new double[][] { {0, 0, 0}, {1, 0, 0}, {1, 1, 0}, {0, 1, 0},
                {1, -0.2, height}, {1, 1.2, height} },
            new int[][] { {0, 3, 2, 1}, {0, 4, 5, 3}, {1, 2, 5, 4},
                {0, 1, 4}, {3, 5, 2} });
    }

    @Test
    void given_wedgeOfASmallAngle_when_validated_then_itsSidesAreNotTakenForCoplanar()
    {
        // Action and Assert
        assertThat(PolyhedralBoundedSolidValidationEngine.validateStrict(
            wedge(0.5))).isTrue();
        assertThat(PolyhedralBoundedSolidValidationEngine.validateStrict(
            wedge(0.005))).isTrue();
    }

    /** Prism over a square with a notch that ends near the opposite side. */
    private static PolyhedralBoundedSolid notched(double remaining)
    {
        double[][] profile = { {0, 0}, {1, 0}, {1, 1}, {0.6, 1},
            {0.5, remaining}, {0.4, 1}, {0, 1} };
        int n = profile.length;
        double[][] positions = new double[2 * n][];
        int[][] faces = new int[n + 2][];
        int i;

        faces[n] = new int[n];
        faces[n + 1] = new int[n];
        for ( i = 0; i < n; i++ ) {
            positions[i] = new double[] { profile[i][0], profile[i][1], 0 };
            positions[n + i] = new double[] { profile[i][0], profile[i][1],
                1 };
            faces[i] = new int[] { i, (i + 1) % n, n + (i + 1) % n, n + i };
            faces[n][i] = n - 1 - i;
            faces[n + 1][i] = n + i;
        }
        return solidOf(positions, faces);
    }

    @Test
    void given_notchThatReachesTheOppositeSide_when_validated_then_isRejected()
    {
        // Action and Assert
        assertThat(PolyhedralBoundedSolidValidationEngine.validateStrict(
            notched(0.2))).isTrue();
        assertThat(PolyhedralBoundedSolidValidationEngine.validateStrict(
            notched(1.0e-3))).isTrue();
        assertThat(PolyhedralBoundedSolidValidationEngine.validateStrict(
            notched(0.0))).isFalse();
        assertThat(PolyhedralBoundedSolidValidationEngine.validateStrict(
            notched(-0.1))).isFalse();
    }
}

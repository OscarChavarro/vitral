package vsdk.toolkit.environment.geometry.element;

import java.util.ArrayList;
import java.util.List;
import java.util.Random;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

/**
The ray queries of the table have to be the ones of a loop which asks each
`PlanarFace`, bit for bit.
*/
class PlanarFaceTableTest
{
    private static final int NUMBER_OF_FACES = 60;
    private static final PlanarFaceTable.Filter ACCEPT_ALL = face -> true;

    /** Triangle or convex quadrilateral around a center, almost normal to an axis. */
    private static PlanarFace buildFace(Random random, int axis, int n)
    {
        double[] center = new double[3];
        for ( int i = 0; i < 3; i++ ) {
            center[i] = 4*random.nextDouble() - 2;
        }
        double turn = random.nextBoolean() ? 1 : -1;
        Vector3Dd[] p = new Vector3Dd[n];
        for ( int i = 0; i < n; i++ ) {
            double angle = turn*2*Math.PI*(i + 0.5*random.nextDouble())/n;
            double a = 2*Math.cos(angle);
            double b = 2*Math.sin(angle);
            double c = 0.3*a - 0.2*b;
            double x = axis == 0 ? c : a;
            double y = axis == 0 ? a : axis == 1 ? c : b;
            double z = axis == 2 ? c : b;
            p[i] = new Vector3Dd(center[0] + x, center[1] + y, center[2] + z);
        }
        return new PlanarFace(n, p);
    }

    /** Faces of the six kinds, in runs of one or more of the same kind. */
    private static void buildFaces(Random random, List<PlanarFace> faces, PlanarFaceTable table)
    {
        int kind = 0;
        for ( int i = 0; i < NUMBER_OF_FACES; i++ ) {
            if ( random.nextInt(3) == 0 ) {
                kind = random.nextInt(6);
            }
            faces.add(buildFace(random, kind % 3, 3 + kind / 3));
            assertThat(table.addFace(faces.get(i))).isEqualTo(i);
        }
        table.close();
    }

    private static int loopHit(List<PlanarFace> faces, int first, int count, Vector3Dd origin,
        Vector3Dd direction, boolean front, boolean back, double minimumDistance,
        double[] bestDistance, boolean anyHit, PlanarFaceTable.Filter filter, PlanarFace.RayHit hit)
    {
        int found = -1;
        for ( int i = first; i < first + count; i++ ) {
            PlanarFace.RayHit candidate = new PlanarFace.RayHit();
            if ( faces.get(i).rayHit(origin, direction, front, back, minimumDistance, bestDistance[0], candidate) &&
                 filter.accepts(i) ) {
                found = i;
                hit.assign(candidate);
                bestDistance[0] = candidate.getDistance();
                if ( anyHit ) {
                    break;
                }
            }
        }
        return found;
    }

    private static void compareQueries(long seed, PlanarFaceTable.Filter filter)
    {
        Random random = new Random(seed);
        List<PlanarFace> faces = new ArrayList<>();
        PlanarFaceTable table = new PlanarFaceTable();
        PlanarFaceTable.Scratch scratch = new PlanarFaceTable.Scratch();
        buildFaces(random, faces, table);
        int[] hitsPerKind = new int[6];
        int misses = 0;
        assertThat(table.getNumberOfFaces()).isEqualTo(NUMBER_OF_FACES);

        for ( int k = 0; k < 4000; k++ ) {
            // 1. Arrange
            double[] c = new double[6];
            for ( int i = 0; i < 6; i++ ) {
                c[i] = 8*random.nextDouble() - 4;
            }
            Vector3Dd origin = new Vector3Dd(c[0], c[1], c[2]);
            Vector3Dd direction = new Vector3Dd(c[3], c[4], c[5]).normalized();
            int first = random.nextInt(NUMBER_OF_FACES);
            int count = random.nextInt(NUMBER_OF_FACES - first + 1);
            boolean front = random.nextInt(4) > 0;
            boolean back = random.nextInt(4) > 0;
            boolean anyHit = random.nextInt(3) == 0;
            double minimumDistance = random.nextDouble();
            double maximumDistance = random.nextBoolean() ? 1e30 : 5*random.nextDouble();
            double[] expectedDistance = { maximumDistance };
            double[] distance = { maximumDistance };
            PlanarFace.RayHit expectedHit = new PlanarFace.RayHit();
            PlanarFace.RayHit hit = new PlanarFace.RayHit();
            int expected = loopHit(faces, first, count, origin, direction, front, back, minimumDistance,
                expectedDistance, anyHit, filter, expectedHit);

            // Action
            int face = table.rangeHit(first, count, origin, direction, front, back, minimumDistance,
                distance, anyHit, filter, hit, scratch);

            // Assert
            assertThat(face).isEqualTo(expected);
            assertThat(distance).isEqualTo(expectedDistance);
            assertThat(hit).usingRecursiveComparison().isEqualTo(expectedHit);
            if ( face >= 0 ) {
                hitsPerKind[3*(faces.get(face).getNumberOfVertices() - 3) + faces.get(face).getDominantAxis()]++;
            } else {
                misses++;
            }
        }
        assertThat(hitsPerKind).doesNotContain(0);
        assertThat(misses).isPositive();
    }

    /** A unit square on the plane z = height. */
    private static PlanarFace square(double height)
    {
        return new PlanarFace(4, new Vector3Dd[] {
            new Vector3Dd(0, 0, height), new Vector3Dd(1, 0, height),
            new Vector3Dd(1, 1, height), new Vector3Dd(0, 1, height)});
    }

    @Test
    void given_randomFaces_when_raysAreTraced_then_theAnswersAreTheOnesOfEachFace()
    {
        compareQueries(11, ACCEPT_ALL);
    }

    @Test
    void given_aFilter_when_raysAreTraced_then_theRejectedFacesDoNotHideTheOthers()
    {
        compareQueries(20, face -> face % 3 != 0);
    }

    @Test
    void given_facesAtTheSameDistance_when_aRayIsTraced_then_theLastOneIsHit()
    {
        // 1. Arrange
        Vector3Dd origin = new Vector3Dd(0.25, 0.5, 5);
        Vector3Dd down = new Vector3Dd(0, 0, -1);
        PlanarFaceTable.Scratch scratch = new PlanarFaceTable.Scratch();
        PlanarFaceTable table = new PlanarFaceTable();
        table.addFace(square(0));
        table.addFace(square(1));
        table.addFace(square(1));
        table.addFace(square(-1));
        table.close();
        double[] nearest = { 100 };
        double[] any = { 100 };
        PlanarFace.RayHit nearestHit = new PlanarFace.RayHit();
        PlanarFace.RayHit anyHit = new PlanarFace.RayHit();

        // Action
        int nearestFace =
            table.rangeHit(0, 4, origin, down, true, true, 0, nearest, false, ACCEPT_ALL, nearestHit, scratch);
        int anyFace = table.rangeHit(0, 4, origin, down, true, true, 0, any, true, ACCEPT_ALL, anyHit, scratch);

        // Assert
        assertThat(nearestFace).isEqualTo(2);
        assertThat(nearest[0]).isEqualTo(4);
        assertThat(nearestHit.getSide()).isEqualTo(PlanarFace.Side.FRONT);
        assertThat(nearestHit.getPointZ()).isEqualTo(1);
        assertThat(nearestHit.getU()).isCloseTo(0.25, within(1e-12));
        assertThat(nearestHit.getV()).isCloseTo(0.5, within(1e-12));
        assertThat(anyFace).isZero();
        assertThat(any[0]).isEqualTo(5);
    }

    @Test
    void given_noAcceptedFace_when_aRayIsTraced_then_theHitIsNotWritten()
    {
        // 1. Arrange
        Vector3Dd origin = new Vector3Dd(0.25, 0.5, 5);
        Vector3Dd down = new Vector3Dd(0, 0, -1);
        PlanarFaceTable.Scratch scratch = new PlanarFaceTable.Scratch();
        PlanarFaceTable table = new PlanarFaceTable();
        table.addFace(square(0));
        table.close();
        PlanarFaceTable empty = new PlanarFaceTable();
        empty.close();
        double[] distance = { 100 };
        PlanarFace.RayHit hit = new PlanarFace.RayHit();
        hit.setDistance(-7);

        // Action
        int parallel = table.rangeHit(0, 1, origin, new Vector3Dd(1, 0, 0), true, true, 0, distance, false,
            ACCEPT_ALL, hit, scratch);
        int fromTheFront =
            table.rangeHit(0, 1, origin, down, false, true, 0, distance, false, ACCEPT_ALL, hit, scratch);
        int withoutFaces =
            table.rangeHit(0, 0, origin, down, true, true, 0, distance, false, ACCEPT_ALL, hit, scratch);
        int inEmptyTable =
            empty.rangeHit(0, 0, origin, down, true, true, 0, distance, false, ACCEPT_ALL, hit, scratch);

        // Assert
        assertThat(new int[] { parallel, fromTheFront, withoutFaces, inEmptyTable })
            .containsOnly(-1);
        assertThat(distance[0]).isEqualTo(100);
        assertThat(hit.getDistance()).isEqualTo(-7);
    }

    @Test
    void given_aClosedTable_when_itIsRead_then_theRowsAreTheOnesOfTheFaces()
    {
        // 1. Arrange
        Vector3Dd[] triangle = { new Vector3Dd(5, 0, 0), new Vector3Dd(5, 1, 0), new Vector3Dd(5, 0, 2) };
        PlanarFaceTable table = new PlanarFaceTable();
        table.addFace(square(3));
        table.addFace(new PlanarFace(3, triangle));

        // Action
        table.close();

        // Assert
        double[][] rows = {
            { 0, 0, 1, -3, 0, 0, 1, 0, 1, 1, 0, 1 }, { 1, 0, 0, -5, 0, 0, 1, 0, 0, 2, 0, 0 } };
        for ( int face = 0; face < 2; face++ ) {
            for ( int i = 0; i < PlanarFaceTable.STRIDE; i++ ) {
                assertThat(table.getValue(face, i)).isEqualTo(rows[face][i]);
            }
        }
        assertThat(table.getKind(0)).isEqualTo(5);
        assertThat(table.getKind(1)).isZero();
    }
}

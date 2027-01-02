package vsdk.toolkit.environment.geometry.spatialIndex.bsp;

import java.util.ArrayList;
import java.util.List;
import java.util.Random;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;

import static org.assertj.core.api.Assertions.assertThat;

class BinarySpacePartitionReachabilityTest {
    private static final double TOLERANCE = 1e-6;

    private static BinarySpacePartitionSubdivision divide(ArrayList<ArrayList<Vector3Dd>> polygons)
    {
        return BinarySpacePartitionPolygonBuilder.build(polygons,
            new AxisAlignedBoundingBox(new Vector3Dd(-2, -2, -2), new Vector3Dd(2, 2, 2)), TOLERANCE,
            BinarySpacePartitionPolygonBuilder.DEFAULT_SPLIT_WEIGHT);
    }

    private static ArrayList<Vector3Dd> wall(double x, double y0, double y1)
    {
        return new ArrayList<>(List.of(new Vector3Dd(x, y0, -2), new Vector3Dd(x, y1, -2), new Vector3Dd(x, y1, 2),
            new Vector3Dd(x, y0, 2)));
    }

    /** Three walls across x, in -1, 0 and 1, each one with an opening 0.5 wide from the given y */
    private static ArrayList<ArrayList<Vector3Dd>> walls(double... starts)
    {
        final ArrayList<ArrayList<Vector3Dd>> polygons = new ArrayList<>();
        for ( int i = 0; i < 3; i++ ) {
            polygons.add(wall(i - 1, -2, starts[i]));
            polygons.add(wall(i - 1, starts[i] + 0.5, 2));
        }
        return polygons;
    }

    private static BinarySpacePartitionLeafMatrix reachOf(BinarySpacePartitionSubdivision subdivision,
        ArrayList<ArrayList<Vector3Dd>> polygons, boolean isThroughPolygons)
    {
        final BinarySpacePartitionLinks links = BinarySpacePartitionLinks.ofSubdivision(subdivision, polygons);
        final ArrayList<Integer> ways = new ArrayList<>();
        for ( int i = 0; i < links.getLinkCount(); i++ ) {
            if ( isThroughPolygons || links.getLink(i).isOpen() ) {
                ways.add(i);
            }
        }
        return BinarySpacePartitionReachability.findReachable(subdivision.getTree(), links, ways, TOLERANCE);
    }

    private static int leafAt(BinarySpacePartitionSubdivision subdivision, double x)
    {
        return subdivision.getTree().findLeaf(new Vector3Dd(x, 0, 0));
    }

    private static double volumeOf(Vector3Dd a, Vector3Dd b, Vector3Dd c, Vector3Dd d)
    {
        return b.subtract(a).crossProduct(c.subtract(a)).dotProduct(d.subtract(a));
    }

    /** Whether a segment goes through a triangle */
    private static boolean crosses(Vector3Dd start, Vector3Dd end, ArrayList<Vector3Dd> triangle)
    {
        final Vector3Dd a = triangle.get(0);
        final Vector3Dd b = triangle.get(1);
        final Vector3Dd c = triangle.get(2);
        if ( volumeOf(a, b, c, start)*volumeOf(a, b, c, end) > 0 ) {
            return false;
        }
        final double first = volumeOf(start, end, a, b);
        return first*volumeOf(start, end, b, c) >= 0 && first*volumeOf(start, end, c, a) >= 0;
    }

    @Test
    void given_openingsInALine_when_searched_then_allIsReached()
    {
        final ArrayList<ArrayList<Vector3Dd>> polygons = walls(0, 0, 0);
        final BinarySpacePartitionSubdivision subdivision = divide(polygons);

        final BinarySpacePartitionLeafMatrix reach = reachOf(subdivision, polygons, false);

        assertThat(subdivision.getTree().getLeafCount()).isEqualTo(4);
        assertThat(reach.contains(leafAt(subdivision, -1.5), leafAt(subdivision, 1.5))).isTrue();
    }

    /** The line through the first two openings arrives to the third wall far from its opening */
    @Test
    void given_openingsOutOfLine_when_searched_then_theLastIsNotReached()
    {
        final ArrayList<ArrayList<Vector3Dd>> polygons = walls(-1.9, 1.4, -1.9);
        final BinarySpacePartitionSubdivision subdivision = divide(polygons);

        final BinarySpacePartitionLeafMatrix reach = reachOf(subdivision, polygons, false);

        final double[] places = {-1.5, -0.5, 0.5, 1.5};
        for ( int i = 0; i < 4; i++ ) {
            for ( int j = 0; j < 4; j++ ) {
                final boolean isReached = (i != 0 || j != 3) && (i != 3 || j != 0);
                assertThat(reach.contains(leafAt(subdivision, places[i]), leafAt(subdivision, places[j])))
                    .as(i + " " + j).isEqualTo(isReached);
            }
        }
    }

    @Test
    void given_theWays_when_searched_then_onlyTheyAreCrossed()
    {
        final ArrayList<ArrayList<Vector3Dd>> polygons = walls(-1.9, 1.4, -1.9);
        final BinarySpacePartitionSubdivision subdivision = divide(polygons);
        final BinarySpacePartitionLinks links = BinarySpacePartitionLinks.ofSubdivision(subdivision, polygons);

        final BinarySpacePartitionLeafMatrix none = BinarySpacePartitionReachability.findReachable(
            subdivision.getTree(), links, new ArrayList<>(), TOLERANCE);
        final BinarySpacePartitionLeafMatrix all = reachOf(subdivision, polygons, true);

        for ( int i = 0; i < 4; i++ ) {
            for ( int j = 0; j < 4; j++ ) {
                assertThat(none.contains(i, j)).isEqualTo(i == j);
                assertThat(all.contains(i, j)).isTrue();
            }
        }
    }

    @Test
    void given_trianglesAtRandom_when_aSegmentIsFree_then_itsEndsReachEachOther()
    {
        for ( int seed = 0; seed < 10; seed++ ) {
            final Random random = new Random(seed);
            final ArrayList<ArrayList<Vector3Dd>> polygons = new ArrayList<>();
            for ( int i = 0; i < 5; i++ ) {
                final ArrayList<Vector3Dd> triangle = new ArrayList<>();
                for ( int j = 0; j < 3; j++ ) {
                    triangle.add(pointAtRandom(random));
                }
                polygons.add(triangle);
            }
            final BinarySpacePartitionSubdivision subdivision = divide(polygons);
            final BinarySpacePartitionLeafMatrix reach = reachOf(subdivision, polygons, false);
            for ( int i = 0; i < 2000; i++ ) {
                final Vector3Dd start = pointAtRandom(random);
                final Vector3Dd end = pointAtRandom(random);
                final boolean isFree = polygons.stream().noneMatch(triangle -> crosses(start, end, triangle));
                final int first = subdivision.getTree().findLeaf(start);
                final int last = subdivision.getTree().findLeaf(end);
                assertThat(!isFree || reach.contains(first, last)).as(seed + " " + i).isTrue();
                assertThat(reach.contains(first, last)).isEqualTo(reach.contains(last, first));
            }
        }
    }

    private static Vector3Dd pointAtRandom(Random random)
    {
        final double x = 4*random.nextDouble() - 2;
        final double y = 4*random.nextDouble() - 2;
        return new Vector3Dd(x, y, 4*random.nextDouble() - 2);
    }
}

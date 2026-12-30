package vsdk.toolkit.common.dataStructures;

import org.junit.jupiter.api.Test;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import java.util.Random;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

class KDTreeTest {
    private static final class Point {
        final Vector3Dd position;
        Point(double x, double y, double z) { position = new Vector3Dd(x, y, z); }
    }
    private static final class Adapter implements KDTreeAdapter<Point> {
        public Vector3Dd getKDPosition(Point point) { return point.position; }
        public Point copy(Point point) { return new Point(point.position.x(), point.position.y(), point.position.z()); }
    }

    @Test
    void findsNearestAndFiltersBeforeAndAfterBalancing() {
        // 1. Arrange
        KDTree<Point> tree = new KDTree<>(new Adapter(), true);
        tree.addPoint(new Point(0, 0, 0), (short)0x10);
        tree.addPoint(new Point(1, 0, 0), (short)0x20);
        tree.addPoint(new Point(3, 0, 0), (short)0);
        Point[] results = new Point[2];
        double[] distances = new double[2];

        for (int i = 0; i < 2; ++i) {
            // Action
            int result = tree.query(new Vector3Dd(0, 0, 0), 2, results, distances, 100, (short)0x10);
            tree.balance();

            // Assert
            assertThat(result).isEqualTo(2);
            assertThat(distances[0]).isEqualTo(9);
            assertThat(distances[1]).isEqualTo(1);
        }
    }

    @Test
    void mixedBalancedAndNewNodesMatchBruteForce() {
        // 1. Arrange
        KDTree<Point> tree = new KDTree<>(new Adapter(), true);
        List<Point> points = new ArrayList<>();

        // Action
        for (int i = 0; i < 80; ++i) {
            Point point = new Point((i * 17) % 101, (i * 31) % 97, (i * 23) % 89);
            points.add(point);
            tree.addPoint(point, (short)(i % 3 == 0 ? 0x10 : 0));
            if (i == 49) tree.balance();
        }

        for (int i = 0; i < 50; ++i) {
            // 1. Arrange
            Vector3Dd query = new Vector3Dd(i, (i * 5) % 79, 7.5);
            short excluded = (short)(i % 2 == 0 ? 0x10 : 0);
            List<Double> expected = new ArrayList<>();
            for (int j = 0; j < points.size(); ++j) {
                if (excluded != 0 && j % 3 == 0) continue;
                Vector3Dd position = points.get(j).position;
                double dx = position.x() - query.x(), dy = position.y() - query.y(), dz = position.z() - query.z();
                double distance = dx * dx;
                distance += dy * dy;
                distance += dz * dz;
                expected.add(distance);
            }
            Collections.sort(expected);
            Point[] results = new Point[5];
            double[] distances = new double[5];

            // Action
            int result = tree.query(query, 5, results, distances, 1e10, excluded);
            java.util.Arrays.sort(distances);

            // Assert
            assertThat(result).isEqualTo(5);
            for (int j = 0; j < 5; ++j) assertThat(distances[j]).isEqualTo(expected.get(j));
        }
    }

    @Test
    void given_invalidRequest_when_query_then_nothingIsFound()
    {
        // 1. Arrange
        KDTree<Point> tree = new KDTree<>(new Adapter(), false);
        Point[] results = new Point[1001];
        Vector3Dd origin = new Vector3Dd();
        int foundInEmptyTree = tree.query(origin, 1, results, null, 100, (short)0);
        tree.addPoint(new Point(1, 0, 0), (short)0);

        // Action
        int foundWithoutCount = tree.query(origin, 0, results, null, 100, (short)0);
        int foundWithTooLargeCount = tree.query(origin, 1001, results, null, 100, (short)0);

        // Assert
        assertThat(foundInEmptyTree).isZero();
        assertThat(foundWithoutCount).isZero();
        assertThat(foundWithTooLargeCount).isZero();
        assertThat(results).containsOnlyNulls();
    }

    @Test
    void given_noDistancesArray_when_query_then_storedObjectsAreStillReturned()
    {
        // 1. Arrange
        KDTree<Point> tree = new KDTree<>(new Adapter(), false);
        Point near = new Point(1, 0, 0);
        tree.addPoint(new Point(5, 0, 0), (short)0);
        tree.addPoint(near, (short)0);
        Point[] results = new Point[1];

        // Action
        int found = tree.query(new Vector3Dd(), 1, results, null, 100, (short)0);

        // Assert
        assertThat(found).isEqualTo(1);
        // The tree was created without copies
        assertThat(results[0]).isSameAs(near);
    }

    /**
    Radius and distances are squared: points at distance 2 or more are out of
    a query of squared radius 4.
    */
    @Test
    void given_radius_when_query_then_onlyPointsInsideTheSphereAreFound()
    {
        // 1. Arrange
        KDTree<Point> tree = new KDTree<>(new Adapter(), false);
        Random random = new Random(20261204L);
        int expected = 0;
        for ( int i = 0; i < 200; i++ ) {
            Point point = new Point(6 * random.nextDouble() - 3,
                6 * random.nextDouble() - 3, 6 * random.nextDouble() - 3);
            tree.addPoint(point, (short)0);
            if ( point.position.length() < 2.0 ) {
                expected++;
            }
        }
        Point[] results = new Point[200];
        double[] distances = new double[200];

        // Action
        int foundUnbalanced = tree.query(new Vector3Dd(), 200, results, distances, 4.0, (short)0);
        tree.balance();
        int foundBalanced = tree.query(new Vector3Dd(), 200, results, distances, 4.0, (short)0);

        // Assert
        assertThat(expected).isBetween(1, 199);
        assertThat(foundUnbalanced).isEqualTo(expected);
        assertThat(foundBalanced).isEqualTo(expected);
        for ( int i = 0; i < foundBalanced; i++ ) {
            assertThat(distances[i]).isLessThan(4.0)
                .isCloseTo(results[i].position.lengthSquared(), within(1.0e-12));
        }
    }

    @Test
    void given_tree_when_iterated_then_everyPointIsVisitedOnceOnlyAfterBalancing()
    {
        // 1. Arrange
        KDTree<Point> tree = new KDTree<>(new Adapter(), false);
        List<Point> points = new ArrayList<>();
        for ( int i = 0; i < 10; i++ ) {
            Point point = new Point(i % 3, i, -i);
            points.add(point);
            tree.addPoint(point, (short)0);
        }
        List<Point> visitedBefore = new ArrayList<>();
        List<Point> visitedAfter = new ArrayList<>();
        int unbalancedBefore = tree.getUnbalancedCount();

        // Action
        tree.iterateNodes(visitedBefore::add);
        tree.balance();
        tree.iterateNodes(visitedAfter::add);

        // Assert
        assertThat(unbalancedBefore).isEqualTo(10);
        assertThat(visitedBefore).isEmpty();
        assertThat(visitedAfter).containsExactlyInAnyOrderElementsOf(points);
        assertThat(tree.getUnbalancedCount()).isZero();
        assertThat(tree.getBalancedCount()).isEqualTo(10);
    }

    /**
    The balanced tree is stored as a heap: the children of node i are 2 i + 1
    and 2 i + 2, and each node splits its two subtrees along its axis.
    */
    @Test
    void given_balancedTree_when_nodesAreRead_then_eachOneSplitsItsSubtrees()
    {
        // 1. Arrange
        KDTree<Point> tree = new KDTree<>(new Adapter(), false);
        Random random = new Random(7L);
        for ( int i = 0; i < 37; i++ ) {
            tree.addPoint(new Point(random.nextDouble(), 2 * random.nextDouble(),
                random.nextDouble()), (short)0);
        }

        // Action
        tree.balance();

        // Assert
        // The points are spread twice as much along y, the axis of the root
        assertThat(tree.getBalancedNode(0).discriminator()).isEqualTo(1);
        // Nodes from the first leaf on have no children
        assertThat(2 * tree.getFirstLeaf() + 1).isGreaterThanOrEqualTo(37);
        for ( int i = 1; i < tree.getBalancedCount(); i++ ) {
            Vector3Dd position = tree.getBalancedNode(i).getData().position;
            for ( int child = i, parent = (i - 1) / 2; child > 0;
                  child = parent, parent = (parent - 1) / 2 ) {
                BalancedKDTreeNode<Point> split = tree.getBalancedNode(parent);
                int axis = split.discriminator();
                double difference =
                    position.component(axis) - split.getData().position.component(axis);
                if ( child == 2 * parent + 1 ) {
                    assertThat(difference).isLessThanOrEqualTo(0.0);
                }
                else {
                    assertThat(difference).isGreaterThanOrEqualTo(0.0);
                }
            }
        }
    }
}

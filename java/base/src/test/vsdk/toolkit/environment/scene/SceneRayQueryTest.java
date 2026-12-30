package vsdk.toolkit.environment.scene;

import java.util.ArrayList;
import java.util.Random;
import java.util.stream.IntStream;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.EnumSource;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.spatialIndex.GridSpatialIndex;
import vsdk.toolkit.environment.geometry.spatialIndex.PrimitiveRangeRayTest;
import vsdk.toolkit.environment.geometry.spatialIndex.PrimitiveRayTest;
import vsdk.toolkit.environment.geometry.spatialIndex.SpatialGroupTree;
import vsdk.toolkit.environment.geometry.spatialIndex.SpatialIndexWorkspace;
import vsdk.toolkit.environment.geometry.spatialIndex.SpatialQueryResult;

import static org.assertj.core.api.Assertions.assertThat;

/**
The queries of a scene of boxes and planes: with any index they have to give
the answers of a loop over all the primitives.
*/
class SceneRayQueryTest
{
    private static final int NUMBER_OF_BOXES = 80;
    private static final int NUMBER_OF_PLANES = 2;
    private static final int TOTAL = NUMBER_OF_BOXES + NUMBER_OF_PLANES;

    private enum Index { BRUTE_FORCE, BINNED_SAH, GRID, GRID_OF_GROUPS }

    /** Boxes 0 to 79, in two halves of the space, and the planes z = -12 and z = 12, which have no bounds. */
    private static final class BoxesAndPlanes
    {
        private final double[][] boxes = new double[NUMBER_OF_BOXES][6];

        BoxesAndPlanes(Random random)
        {
            for ( int i = 0; i < NUMBER_OF_BOXES; i++ ) {
                for ( int k = 0; k < 3; k++ ) {
                    boxes[i][k] = 9*random.nextDouble();
                }
                boxes[i][0] -= i < NUMBER_OF_BOXES/2 ? 10 : 0;
                for ( int k = 0; k < 3; k++ ) {
                    boxes[i][3 + k] = boxes[i][k] + 0.1 + 0.8*random.nextDouble();
                }
            }
        }

        /** Parameter where the ray enters the primitive, or -1. */
        double enter(int primitive, Ray ray)
        {
            double[] o = {ray.getOrigin().x(), ray.getOrigin().y(), ray.getOrigin().z()};
            double[] d = {ray.getDirection().x(), ray.getDirection().y(), ray.getDirection().z()};
            if ( primitive >= NUMBER_OF_BOXES ) {
                return ((primitive == NUMBER_OF_BOXES ? -12 : 12) - o[2])/d[2];
            }
            double nearT = -1e30;
            double farT = 1e30;
            for ( int k = 0; k < 3; k++ ) {
                double a = (boxes[primitive][k] - o[k])/d[k];
                double b = (boxes[primitive][3 + k] - o[k])/d[k];
                nearT = Math.max(nearT, Math.min(a, b));
                farT = Math.min(farT, Math.max(a, b));
            }
            return nearT <= farT ? nearT : -1;
        }

        /** The primitives have the type 0 (boxes) or 1 (planes). */
        PreparedScene prepare(Index index)
        {
            PreparedScene scene = new PreparedScene();
            for ( int i = 0; i < TOTAL; i++ ) {
                scene.addPrimitive(i < NUMBER_OF_BOXES ? 0 : 1, i < NUMBER_OF_BOXES ? boxes[i] : null, 10*i);
            }
            switch ( index ) {
                case BRUTE_FORCE -> scene.buildIndex(SceneIndexMethod.BRUTE_FORCE);
                case BINNED_SAH -> scene.buildIndex(SceneIndexMethod.WALD2007_BINNED_SAH);
                case GRID -> scene.buildIndex(SceneIndexMethod.VOXEL_GRID);
                default -> scene.buildGridIndex(groups());
            }
            return scene;
        }

        /** A group for each half, too large for a cell, with half of its boxes in another group. */
        private SpatialGroupTree groups()
        {
            double[][] halves = {{-10, 0, 0, 0, 10, 10}, {0, 0, 0, 10, 10, 10}};
            ArrayList<Double> values = new ArrayList<>();
            for ( double[] box : boxes ) {
                for ( double value : box ) {
                    values.add(value);
                }
            }
            SpatialGroupTree groups = new SpatialGroupTree(values, new double[] {-10, 0, 0, 10, 10, 10});
            for ( int half = 0; half < 2; half++ ) {
                int outer = groups.addGroup(0, halves[half]);
                int inner = groups.addGroup(outer, halves[half]);
                for ( int i = 0; i < NUMBER_OF_BOXES/2; i++ ) {
                    groups.addPrimitive(i % 2 == 0 ? outer : inner, half*NUMBER_OF_BOXES/2 + i);
                }
            }
            return groups;
        }
    }

    private static PrimitiveRayTest enterTest(BoxesAndPlanes world, Ray ray)
    {
        return (primitive, minimumT, maximumT, hitT) -> {
            double t = world.enter(primitive, ray);
            if ( t < minimumT || t > maximumT ) {
                return false;
            }
            hitT[0] = t;
            return true;
        };
    }

    /** Counts how many times each primitive that the ray enters is offered, and ends at the given one. */
    private static PrimitiveRayTest visitor(BoxesAndPlanes world, Ray ray, int last, int[] offers)
    {
        PrimitiveRayTest enterTest = enterTest(world, ray);
        return (primitive, minimumT, maximumT, hitT) -> {
            if ( !enterTest.test(primitive, minimumT, maximumT, hitT) ) {
                return false;
            }
            offers[primitive]++;
            return primitive == last;
        };
    }

    /** Tests the positions of a range by runs of one type, as the raytracers do. */
    private static PrimitiveRangeRayTest rangeTest(PreparedScene scene, PrimitiveRayTest enterTest, int[] wrongRuns)
    {
        return (first, count, minimumT, inOutBestT, anyHit, position) -> {
            boolean found = false;
            int runEnd = first;
            for ( int i = first; i < first + count && !(anyHit && found); i++ ) {
                if ( i == runEnd ) {
                    runEnd = scene.getRunEnd(i);
                }
                if ( runEnd <= i || scene.getType(scene.getPrimitiveAt(i)) !=
                     scene.getType(scene.getPrimitiveAt(Math.min(runEnd, first + count) - 1)) ) {
                    wrongRuns[0]++;
                    runEnd = i + 1;
                }
                double[] hitT = new double[1];
                if ( enterTest.test(scene.getPrimitiveAt(i), minimumT, inOutBestT[0], hitT) ) {
                    found = true;
                    inOutBestT[0] = hitT[0];
                    position[0] = i;
                }
            }
            return found;
        };
    }

    /** Not normalized, and never parallel to an axis. */
    private static Ray randomRay(Random random)
    {
        double[] c = new double[6];
        for ( int i = 0; i < 6; i++ ) {
            c[i] = random.nextDouble();
        }
        return Ray.fromAffine(new Vector3Dd(24*c[0] - 12, 14*c[1] - 2, 14*c[2] - 2),
            new Vector3Dd(2*c[3] - 1, 2*c[4] - 1, 2*c[5] - 1));
    }

    @ParameterizedTest
    @EnumSource(Index.class)
    void given_anyIndex_when_queried_then_theAnswersAreTheOnesOfALoop(Index index)
    {
        Random random = new Random(5);
        BoxesAndPlanes world = new BoxesAndPlanes(random);
        PreparedScene scene = world.prepare(index);
        SpatialIndexWorkspace workspace = new SpatialIndexWorkspace(scene.getWorkspaceSize());
        int boxHits = 0;
        int planeHits = 0;
        int misses = 0;

        for ( int k = 0; k < 1000; k++ ) {
            // 1. Arrange
            Ray ray = randomRay(random);
            double maximumT = k % 4 == 0 ? 3 : 1000;
            int expected = -1;
            double expectedT = maximumT;
            int crossings = 0;
            for ( int i = 0; i < TOTAL; i++ ) {
                double t = world.enter(i, ray);
                crossings += t >= 0.01 && t <= maximumT ? 1 : 0;
                if ( t >= 0.01 && t <= expectedT ) {
                    expected = i;
                    expectedT = t;
                }
            }
            PrimitiveRayTest test = enterTest(world, ray);
            int[] wrongRuns = {0};
            PrimitiveRangeRayTest rangeTest = rangeTest(scene, test, wrongRuns);
            int[] offers = new int[TOTAL];
            int[] offersUpToTheNearest = new int[TOTAL];

            // Action
            SpatialQueryResult closest =
                SceneRayQuery.closestHit(scene, ray, 0.01, maximumT, test, workspace);
            SpatialQueryResult any = SceneRayQuery.anyHit(scene, ray, 0.01, maximumT, test, workspace);
            SpatialQueryResult closestInRanges =
                SceneRayQuery.closestHitInRanges(scene, ray, 0.01, maximumT, rangeTest, workspace);
            SpatialQueryResult anyInRanges =
                SceneRayQuery.anyHitInRanges(scene, ray, 0.01, maximumT, rangeTest, workspace);
            boolean ended = SceneRayQuery.allCrossings(
                scene, ray, 0.01, maximumT, visitor(world, ray, -1, offers), workspace);
            boolean endedAtTheNearest = SceneRayQuery.allCrossings(
                scene, ray, 0.01, maximumT, visitor(world, ray, expected, offersUpToTheNearest), workspace);

            // Assert
            assertThat(closest.hasHit()).isEqualTo(expected >= 0);
            assertThat(any.hasHit()).isEqualTo(expected >= 0);
            assertThat(closestInRanges.hasHit()).isEqualTo(expected >= 0);
            assertThat(anyInRanges.hasHit()).isEqualTo(expected >= 0);
            assertThat(wrongRuns[0]).isZero();
            assertThat(ended).isFalse();
            assertThat(endedAtTheNearest).isEqualTo(expected >= 0);
            if ( expected >= 0 ) {
                assertThat(closest.getPrimitive()).isEqualTo(expected);
                assertThat(closest.getParameter()).isEqualTo(expectedT);
                assertThat(any.getParameter()).isEqualTo(world.enter(any.getPrimitive(), ray));
                assertThat(offersUpToTheNearest[expected]).isEqualTo(1);
                assertThat(closestInRanges.getPrimitive()).isEqualTo(expected);
                assertThat(closestInRanges.getParameter()).isEqualTo(expectedT);
                assertThat(anyInRanges.getParameter()).isEqualTo(world.enter(anyInRanges.getPrimitive(), ray));
            }
            for ( int i = 0; i < TOTAL; i++ ) {
                assertThat(offers[i]).isLessThanOrEqualTo(1);
            }
            assertThat(IntStream.of(offers).sum()).isEqualTo(crossings);
            boxHits += expected >= 0 && expected < NUMBER_OF_BOXES ? 1 : 0;
            planeHits += expected >= NUMBER_OF_BOXES ? 1 : 0;
            misses += expected < 0 ? 1 : 0;
        }

        assertThat(boxHits).isGreaterThan(20);
        assertThat(planeHits).isGreaterThan(20);
        assertThat(misses).isGreaterThan(20);
    }

    @ParameterizedTest
    @EnumSource(Index.class)
    void given_preparedPrimitives_when_read_then_theyKeepTheirDataWithAnyIndex(Index index)
    {
        // 1. Arrange
        BoxesAndPlanes world = new BoxesAndPlanes(new Random(6));

        // Action
        PreparedScene scene = world.prepare(index);

        // Assert
        assertThat(scene.getNumberOfPrimitives()).isEqualTo(TOTAL);
        assertThat(scene.getUnboundedPrimitives()).containsExactly(80, 81);
        boolean[] found = new boolean[TOTAL];
        for ( int i = 0; i < TOTAL; i++ ) {
            assertThat(scene.isBounded(i)).isEqualTo(i < NUMBER_OF_BOXES);
            assertThat(scene.getFirstMaterialIndex(i)).isEqualTo(10*i);
            found[scene.getPrimitiveAt(i)] = true;
            // A run has primitives of one type, and ends where the type changes
            int type = scene.getType(scene.getPrimitiveAt(i));
            int end = i + 1;
            while ( end < TOTAL && scene.getType(scene.getPrimitiveAt(end)) == type ) {
                end++;
            }
            assertThat(Math.min(scene.getRunEnd(i), TOTAL)).isEqualTo(end);
        }
        assertThat(found).containsOnly(true);
    }

    /** The index accounts for its tables: a box takes at least its item and its place in a cell. */
    @Test
    void given_aGrid_when_measured_then_itsSizeHasItsItems()
    {
        // 1. Arrange
        PreparedScene scene = new BoxesAndPlanes(new Random(7)).prepare(Index.GRID);
        GridSpatialIndex grid = (GridSpatialIndex)scene.getIndex();

        // Action
        int size = grid.getSizeInBytes();

        // Assert
        assertThat(grid.getNumberOfItems()).isEqualTo(NUMBER_OF_BOXES);
        assertThat(size).isBetween(NUMBER_OF_BOXES*3*4, 100000);
    }
}

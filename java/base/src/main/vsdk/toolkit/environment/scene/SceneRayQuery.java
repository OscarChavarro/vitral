package vsdk.toolkit.environment.scene;

import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.spatialIndex.BinnedSahSpatialIndex;
import vsdk.toolkit.environment.geometry.spatialIndex.GridSpatialIndex;
import vsdk.toolkit.environment.geometry.spatialIndex.PrimitiveRangeRayTest;
import vsdk.toolkit.environment.geometry.spatialIndex.PrimitiveRayTest;
import vsdk.toolkit.environment.geometry.spatialIndex.SpatialIndexWorkspace;
import vsdk.toolkit.environment.geometry.spatialIndex.SpatialQueryMode;
import vsdk.toolkit.environment.geometry.spatialIndex.SpatialQueryResult;

/**
The three questions a raytracer asks to a `PreparedScene`. What a hit is
belongs to the integrator, in its `PrimitiveRayTest`: the arithmetic, the
tolerance against self intersections (`minimumT`), the exclusions and the
rule for hits at equal distances.

The queries are generic on the class of the test (templates in cpp, so that
the compiler inlines a final class; here the JIT decides).

One test object serves one query, or one thread, and so does the workspace.
The scene is only read.

A grid (`VOXEL_GRID`) may offer a primitive once per cell unless the workspace
has the size of `PreparedScene.getWorkspaceSize`: `allCrossings`, and the tests
that accumulate, need a workspace of that size.
*/
public final class SceneRayQuery {
    private SceneRayQuery()
    {
    }

    /** A range test as the test of the grid, that offers primitives one by one */
    private static final class RangeOfOne implements PrimitiveRayTest {
        private PrimitiveRangeRayTest rangeTest;
        private boolean anyHit;
        private final int[] position = new int[1];

        void set(PrimitiveRangeRayTest inTest, boolean inAnyHit)
        {
            rangeTest = inTest;
            anyHit = inAnyHit;
        }

        /// BORROW: `hitTRef`: valid during the call.
        @Override
        public boolean test(int primitive, double minimumT, double maximumT, double[] hitTRef)
        {
            position[0] = 0;
            hitTRef[0] = maximumT;
            return rangeTest.testRange(primitive, 1, minimumT, hitTRef, anyHit, position);
        }
    }

    /**
    `closestHit` for a test that answers many primitives at once, in place of
    a call per primitive. It has

        boolean testRange(int first, int count, double minimumT, double[] inOutBestT, boolean anyHit, int[] position)

    which tests the primitives at the positions [first, first + count) of
    `PreparedScene.getPrimitiveAt`, in this order (the ties depend on it),
    and gives true if one was accepted: its parameter in `inOutBestT` and its
    position. With `anyHit` it ends at the first one. The scene is WALD2007 or
    BRUTE_FORCE (one range), or a grid (ranges of one primitive).
    */
    public static <T extends PrimitiveRangeRayTest> SpatialQueryResult closestHitInRanges(PreparedScene scene,
        Ray ray, double minimumT, double maximumT, T test, SpatialIndexWorkspace workspace)
    {
        return traceRanges(scene, ray, minimumT, maximumT, SpatialQueryMode.CLOSEST_HIT, test, workspace);
    }

    /** `anyHit` with a test of ranges, as in `closestHitInRanges` */
    public static <T extends PrimitiveRangeRayTest> SpatialQueryResult anyHitInRanges(PreparedScene scene,
        Ray ray, double minimumT, double maximumT, T test, SpatialIndexWorkspace workspace)
    {
        return traceRanges(scene, ray, minimumT, maximumT, SpatialQueryMode.ANY_HIT, test, workspace);
    }

    /** @return the nearest hit in [minimumT, maximumT] that the test accepts */
    public static <T extends PrimitiveRayTest> SpatialQueryResult closestHit(PreparedScene scene, Ray ray,
        double minimumT, double maximumT, T test, SpatialIndexWorkspace workspace)
    {
        return trace(scene, ray, minimumT, maximumT, SpatialQueryMode.CLOSEST_HIT, test, workspace);
    }

    /** @return the first hit found that the test accepts: the query ends there */
    public static <T extends PrimitiveRayTest> SpatialQueryResult anyHit(PreparedScene scene, Ray ray,
        double minimumT, double maximumT, T test, SpatialIndexWorkspace workspace)
    {
        return trace(scene, ray, minimumT, maximumT, SpatialQueryMode.ANY_HIT, test, workspace);
    }

    /**
    Offers to the visitor every primitive the ray may cross, for the queries
    that read all the crossings (CSG, media, filtered shadows). The visitor is
    a test that gathers what it needs and answers false to go on, or true to
    end the visit.
    @return true if the visitor ended the visit
    */
    public static <T extends PrimitiveRayTest> boolean allCrossings(PreparedScene scene, Ray ray,
        double minimumT, double maximumT, T visitor, SpatialIndexWorkspace workspace)
    {
        return trace(scene, ray, minimumT, maximumT, SpatialQueryMode.ANY_HIT, visitor, workspace).hasHit();
    }

    private static <T extends PrimitiveRangeRayTest> SpatialQueryResult traceRanges(PreparedScene scene, Ray ray,
        double minimumT, double maximumT, SpatialQueryMode mode, T test, SpatialIndexWorkspace workspace)
    {
        final boolean any = mode == SpatialQueryMode.ANY_HIT;
        if ( scene.getIndexMethod() == SceneIndexMethod.WALD2007_BINNED_SAH ) {
            return ((BinnedSahSpatialIndex)scene.getIndex()).queryRangesWith(
                ray, minimumT, maximumT, mode, test, workspace);
        }
        if ( scene.getIndexMethod() == SceneIndexMethod.VOXEL_GRID ) {
            final RangeOfOne single = workspace.scratch(RangeOfOne.class, RangeOfOne::new);
            single.set(test, any);
            return trace(scene, ray, minimumT, maximumT, mode, single, workspace);
        }
        final double[] bestT = workspace.getBestT();
        final int[] position = workspace.getPosition();
        bestT[0] = maximumT;
        position[0] = 0;
        final int n = scene.getNumberOfPrimitives();
        workspace.addPrimitiveTests(n);
        return n > 0 && test.testRange(0, n, minimumT, bestT, any, position)
            ? new SpatialQueryResult(position[0], bestT[0]) : new SpatialQueryResult();
    }

    private static <T extends PrimitiveRayTest> SpatialQueryResult trace(PreparedScene scene, Ray ray,
        double minimumT, double maximumT, SpatialQueryMode mode, T test, SpatialIndexWorkspace workspace)
    {
        if ( scene.getIndexMethod() == SceneIndexMethod.WALD2007_BINNED_SAH ) {
            return ((BinnedSahSpatialIndex)scene.getIndex()).queryWith(
                ray, minimumT, maximumT, mode, test, workspace);
        }

        // Every primitive, or only the ones a grid can not hold
        final boolean grid = scene.getIndexMethod() == SceneIndexMethod.VOXEL_GRID;
        int found = SpatialQueryResult.NO_PRIMITIVE;
        double bestT = maximumT;
        final double[] hitT = workspace.getBestT();
        final int n = grid ? scene.getUnboundedPrimitives().length : scene.getNumberOfPrimitives();
        for ( int i = 0; i < n; i++ ) {
            final int primitive = grid ? scene.getUnboundedPrimitives()[i] : i;
            if ( test.test(primitive, minimumT, bestT, hitT) ) {
                bestT = hitT[0];
                found = primitive;
                if ( mode == SpatialQueryMode.ANY_HIT ) {
                    workspace.addPrimitiveTests(i + 1);
                    return new SpatialQueryResult(found, bestT);
                }
            }
        }
        workspace.addPrimitiveTests(n);
        if ( grid ) {
            final SpatialQueryResult gridResult = ((GridSpatialIndex)scene.getIndex()).queryWith(
                ray, minimumT, bestT, mode, test, workspace);
            if ( gridResult.hasHit() ) {
                return gridResult;
            }
        }
        return found != SpatialQueryResult.NO_PRIMITIVE
            ? new SpatialQueryResult(found, bestT) : new SpatialQueryResult();
    }
}

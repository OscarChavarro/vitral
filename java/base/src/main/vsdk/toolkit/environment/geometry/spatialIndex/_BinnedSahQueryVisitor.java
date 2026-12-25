package vsdk.toolkit.environment.geometry.spatialIndex;

import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.BinnedSahStoppingLeafVisitor;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.BinnedSahTraversal;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.BinnedSahTraversalVisitor;

/** Leaf visitor of one query: runs the caller's exact test */
final class _BinnedSahQueryVisitor<T extends PrimitiveRayTest> implements BinnedSahStoppingLeafVisitor,
    BinnedSahTraversalVisitor {
    private final T test;
    private final double minimumT;
    private final boolean anyHit;
    private SpatialQueryResult result;
    private long tests;
    private final double[] hitT = new double[1];

    _BinnedSahQueryVisitor(T inTest, double inMinimumT, boolean inAnyHit)
    {
        test = inTest;
        minimumT = inMinimumT;
        anyHit = inAnyHit;
        result = new SpatialQueryResult();
        tests = 0;
    }

    @Override
    public boolean visit(int primitive, double[] inOutBestT)
    {
        tests++;
        if ( test.test(primitive, minimumT, inOutBestT[0], hitT) ) {
            inOutBestT[0] = hitT[0];
            result = new SpatialQueryResult(primitive, hitT[0]);
            return anyHit;
        }
        return false;
    }

    /// BORROW: `orderRef`: primitive order array of the hierarchy; valid during the call.
    @Override
    public boolean visitLeaf(int[] orderRef, int first, int count, double[] inOutBestT, long[] entryTests)
    {
        return BinnedSahTraversal.visitPrimitives(this, orderRef, first, count, inOutBestT, entryTests);
    }

    SpatialQueryResult getResult()
    {
        return result;
    }

    long getTests()
    {
        return tests;
    }
}

package vsdk.toolkit.environment.geometry.spatialIndex;

import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.BinnedSahTraversalVisitor;

/**
Leaf visitor of one query by ranges: the test receives the positions of the
leaf.

Java adaptation: one per `SpatialIndexWorkspace`, set by each query (cpp: a
local of the query).
*/
final class _BinnedSahRangeVisitor implements BinnedSahTraversalVisitor {
    private PrimitiveRangeRayTest test;
    private double minimumT;
    private boolean anyHit;
    private boolean found;
    private final int[] position = new int[1];

    _BinnedSahRangeVisitor()
    {
    }

    void set(PrimitiveRangeRayTest inTest, double inMinimumT, boolean inAnyHit)
    {
        test = inTest;
        minimumT = inMinimumT;
        anyHit = inAnyHit;
        found = false;
        position[0] = -1;
    }

    @Override
    public boolean visitLeaf(int[] order, int first, int count, double[] inOutBestT, long[] entryTests)
    {
        entryTests[0] += count;
        if ( test.testRange(first, count, minimumT, inOutBestT, anyHit, position) ) {
            found = true;
            return anyHit;
        }
        return false;
    }

    boolean hasHit()
    {
        return found;
    }

    int getPosition()
    {
        return position[0];
    }
}

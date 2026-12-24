package vsdk.toolkit.environment.geometry.boundingVolumeHierarchy;

/**
Adapts the visitor interface that may stop the traversal to the shared loop
(`BinnedSahTraversal`). Reused through a `BinnedSahTraversalWorkspace` (cpp: a
local of the traversal).
*/
class _BinnedSahStoppingVisitor implements BinnedSahStoppingLeafVisitor,
    BinnedSahTraversalVisitor {
    private BinnedSahStoppingLeafVisitor visitor;

    _BinnedSahStoppingVisitor()
    {
        visitor = null;
    }

    void setVisitor(BinnedSahStoppingLeafVisitor inVisitor)
    {
        visitor = inVisitor;
    }

    @Override
    public boolean visit(int primitive, double[] inOutBestT)
    {
        return visitor.visit(primitive, inOutBestT);
    }

    @Override
    public boolean visitLeaf(int[] order, int first, int count, double[] inOutBestT, long[] entryTests)
    {
        return BinnedSahTraversal.visitPrimitives(this, order, first, count, inOutBestT, entryTests);
    }
}

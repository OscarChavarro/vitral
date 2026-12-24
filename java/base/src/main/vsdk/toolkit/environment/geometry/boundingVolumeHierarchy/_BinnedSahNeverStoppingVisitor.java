package vsdk.toolkit.environment.geometry.boundingVolumeHierarchy;

/**
Adapts a closest hit visitor, which never stops, to the traversal loop
shared with `BinnedSahHierarchy.traverse`. Reused through a
`BinnedSahTraversalWorkspace` (cpp: a local of the traversal).
*/
class _BinnedSahNeverStoppingVisitor implements BinnedSahStoppingLeafVisitor,
    BinnedSahTraversalVisitor {
    private BinnedSahLeafVisitor visitor;

    _BinnedSahNeverStoppingVisitor()
    {
        visitor = null;
    }

    void setVisitor(BinnedSahLeafVisitor inVisitor)
    {
        visitor = inVisitor;
    }

    @Override
    public boolean visit(int primitive, double[] inOutBestT)
    {
        visitor.visit(primitive, inOutBestT);
        return false;
    }

    @Override
    public boolean visitLeaf(int[] order, int first, int count, double[] inOutBestT, long[] entryTests)
    {
        return BinnedSahTraversal.visitPrimitives(this, order, first, count, inOutBestT, entryTests);
    }
}

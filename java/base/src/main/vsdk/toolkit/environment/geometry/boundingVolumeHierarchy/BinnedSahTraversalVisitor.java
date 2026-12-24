package vsdk.toolkit.environment.geometry.boundingVolumeHierarchy;

/**
Leaf visitor of `BinnedSahTraversal.traverseNodes`: it receives a whole leaf
at once.

Java adaptation: in cpp `traverseNodes` is a template on the class of the
visitor, which only needs this method; Java needs an interface that says so.
*/
public interface BinnedSahTraversalVisitor {
    /**
    @param order primitive ids in leaf order; the leaf is the positions
    [first, first + count)
    @param inOutBestT one-element input/output holder
    @param entryTests one-element accumulator of the primitives tested
    @return true to end the traversal
    */
    boolean visitLeaf(int[] order, int first, int count, double[] inOutBestT, long[] entryTests);
}

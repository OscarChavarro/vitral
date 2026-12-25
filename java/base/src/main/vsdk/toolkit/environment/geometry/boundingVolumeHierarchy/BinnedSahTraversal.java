package vsdk.toolkit.environment.geometry.boundingVolumeHierarchy;

import vsdk.toolkit.environment.geometry.element.Ray;

/**
Traversal loop of a `BinnedSahHierarchy`, shared by the leaf visitors that
answer one primitive at a time (`visitPrimitives`) and the ones that answer a
whole leaf.

Java adaptation: cpp has a template on the class of the leaf visitor, so that
the leaf test is inlined in the loop; here the visitor is an interface
(`BinnedSahTraversalVisitor`) and the JIT decides.
*/
public final class BinnedSahTraversal {
    private BinnedSahTraversal()
    {
    }

    /**
    The `visitLeaf` of the visitors with `boolean visit(int primitive,
    double[] inOutBestT)`
    @param inOutBestT one-element input/output holder
    @param entryTests one-element accumulator
    */
    /// BORROW: `orderRef`: valid during the call.
    public static boolean visitPrimitives(BinnedSahStoppingLeafVisitor visitor,
        int[] orderRef, int first, int count, double[] inOutBestT, long[] entryTests)
    {
        for ( int i = first; i < first + count; i++ ) {
            if ( visitor.visit(orderRef[i], inOutBestT) ) {
                entryTests[0] += i - first + 1;
                return true;
            }
        }
        entryTests[0] += count;
        return false;
    }

    /**
    The traversal loop of every query, on a non empty hierarchy: a stack,
    nearest child first, nodes farther than the closest hit skipped. Counts
    node visits and leaf entries locally; returns false on stack overflow. The
    stacks and the slab are those of one level of the workspace.
    @param inOutBestT one-element input/output holder
    @param nodeVisits one-element accumulator (cpp reference)
    @param entryTests one-element accumulator (cpp reference)
    */
    /// BORROW: `boundsRef`, `linksRef`, `workspaceRef`: valid during the call.
    /// BORROW: `orderRef`: primitive order array of the hierarchy; valid during the traversal.
    public static boolean traverseNodes(
        double[] boundsRef,
        int[] linksRef,
        int[] orderRef,
        Ray ray,
        BinnedSahTraversalVisitor visitor,
        double[] inOutBestT,
        long[] nodeVisits,
        long[] entryTests,
        BinnedSahTraversalWorkspace workspaceRef,
        int level)
    {
        final BinnedSahHierarchy.RaySlab slab = workspaceRef.getRaySlab(level, ray);
        final double rootDistance = slab.entry(boundsRef, 0, inOutBestT[0]);
        if ( rootDistance < 0.0 ) {
            return true;
        }
        int[] nodeStack = workspaceRef.getNodeStack(level);
        double[] distanceStack = workspaceRef.getDistanceStack(level);
        int sp = 0;
        nodeStack[sp] = 0;
        distanceStack[sp] = rootDistance;
        sp++;
        while ( sp > 0 ) {
            sp--;
            if ( distanceStack[sp] > inOutBestT[0] ) {
                continue;
            }
            final int node = nodeStack[sp];
            final int leftOrFirst = linksRef[2 * node];
            final int count = linksRef[2 * node + 1];
            nodeVisits[0]++;
            if ( count > 0 ) {
                if ( visitor.visitLeaf(orderRef, leftOrFirst, count, inOutBestT, entryTests) ) {
                    return true;
                }
                continue;
            }
            int left = leftOrFirst;
            int right = left + 1;
            double dl = slab.entry(boundsRef, left, inOutBestT[0]);
            double dr = slab.entry(boundsRef, right, inOutBestT[0]);
            // Push the farther child first, so the nearer one is visited first.
            if ( dl >= 0.0 && dr >= 0.0 && dl < dr ) {
                final int swapNode = left;
                left = right;
                right = swapNode;
                final double swapDistance = dl;
                dl = dr;
                dr = swapDistance;
            }
            if ( sp + 2 > BinnedSahHierarchy.STACK_SIZE ) {
                return false;
            }
            if ( dl >= 0.0 ) {
                nodeStack[sp] = left;
                distanceStack[sp] = dl;
                sp++;
            }
            if ( dr >= 0.0 ) {
                nodeStack[sp] = right;
                distanceStack[sp] = dr;
                sp++;
            }
        }
        return true;
    }
}

//= References:                                                             =
//= [WALD2007] Wald, Ingo. "On fast Construction of SAH-based Bounding      =
//=     Volume Hierarchies". Proceedings of the 2007 IEEE Symposium on      =
//=     Interactive Ray Tracing, 2007, pp. 33-40.                           =

package vsdk.toolkit.environment.geometry.spatialIndex;

import java.util.ArrayList;

import vsdk.toolkit.common.memoryManagement.ArrayAllocator;
import vsdk.toolkit.common.memoryManagement.HeapArrayAllocator;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.BinnedSahHierarchy;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.BinnedSahTraversal;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.BinnedSahTraversalWorkspace;
import vsdk.toolkit.environment.geometry.element.Ray;

/**
`SpatialIndex` over a `BinnedSahHierarchy` ([WALD2007]): the binned SAH
builder and its nearest-first traversal, through
`BinnedSahHierarchy.traverse`, which can stop at the first accepted hit and
counts into the workspace instead of `RaytraceStatistics`.

Unbounded primitives are kept out of the hierarchy, on an explicit list that
every query tests first, in list order. Candidates of the hierarchy come in
traversal order, so with hits at equal parameters the accepted one depends on
the caller's tie rule; ANY_HIT stops at the first accepted candidate.

The queries over the type of the test (cpp `BinnedSahSpatialIndex.txx`,
templates) are generic methods here, with the same traversal.
*/
public final class BinnedSahSpatialIndex extends SpatialIndex {
    private final BinnedSahHierarchy hierarchy;
    private final ArrayList<Integer> unboundedPrimitives;
    private final ArrayList<Boolean> unbounded;
    private final int numberOfPrimitives;

    /**
    `BinnedSahSpatialIndex(boxes, inUnboundedPrimitives,
    BinnedSahHierarchy.DEFAULT_MAXIMUM_LEAF_SIZE)` (cpp default argument)
    */
    public BinnedSahSpatialIndex(
        ArrayList<Double> boxes,
        ArrayList<Integer> inUnboundedPrimitives)
    {
        this(boxes, inUnboundedPrimitives, BinnedSahHierarchy.DEFAULT_MAXIMUM_LEAF_SIZE);
    }

    /**
    @param boxes six values per primitive (lo x, y, z, hi x, y, z), padded by
    the caller; the box of an unbounded primitive is ignored
    @param inUnboundedPrimitives ids of the primitives without a box
    @param maximumLeafSize as in `BinnedSahHierarchy.build`
    */
    public BinnedSahSpatialIndex(
        ArrayList<Double> boxes,
        ArrayList<Integer> inUnboundedPrimitives,
        int maximumLeafSize)
    {
        this(boxes, inUnboundedPrimitives, maximumLeafSize,
            HeapArrayAllocator.getInstance());
    }

    /**
    The index with the arrays of its hierarchy allocated by the given
    allocator.
    @param boxes as in `BinnedSahSpatialIndex(boxes, inUnboundedPrimitives,
    maximumLeafSize)`
    @param inUnboundedPrimitives ids of the primitives without a box
    @param maximumLeafSize as in `BinnedSahHierarchy.build`
    @param inArrayAllocatorRef allocator of the arrays of the hierarchy
    */
    /// BORROW: `inArrayAllocatorRef`: kept in attribute `arrayAllocatorRef` (see its owner).
    public BinnedSahSpatialIndex(
        ArrayList<Double> boxes,
        ArrayList<Integer> inUnboundedPrimitives,
        int maximumLeafSize,
        ArrayAllocator inArrayAllocatorRef)
    {
        hierarchy = new BinnedSahHierarchy();
        hierarchy.setArrayAllocator(inArrayAllocatorRef);
        unboundedPrimitives = new ArrayList<>();
        unbounded = new ArrayList<>();
        numberOfPrimitives = boxes.size() / 6;

        for ( int i = 0; i < numberOfPrimitives; i++ ) {
            unbounded.add(false);
        }
        for ( int i = 0; i < inUnboundedPrimitives.size(); i++ ) {
            final int primitive = inUnboundedPrimitives.get(i);
            if ( primitive >= 0 && primitive < numberOfPrimitives && !unbounded.get(primitive) ) {
                unbounded.set(primitive, true);
                unboundedPrimitives.add(primitive);
            }
        }

        // The hierarchy has only the bounded primitives, each with its id
        ArrayList<Double> boundedBoxes = new ArrayList<>();
        ArrayList<Integer> boundedPrimitives = new ArrayList<>();
        for ( int i = 0; i < numberOfPrimitives; i++ ) {
            if ( unbounded.get(i) ) {
                continue;
            }
            for ( int k = 0; k < 6; k++ ) {
                boundedBoxes.add(boxes.get(6 * i + k));
            }
            boundedPrimitives.add(i);
        }
        hierarchy.build(boundedBoxes, maximumLeafSize);
        hierarchy.renumberPrimitives(boundedPrimitives);
    }

    @Override
    public int getNumberOfPrimitives()
    {
        return numberOfPrimitives;
    }

    @Override
    public int getWorkspaceSize()
    {
        return 0;
    }

    public BinnedSahHierarchy getHierarchy()
    {
        return hierarchy;
    }

    @Override
    public SpatialQueryResult query(
        Ray ray,
        double minimumT,
        double maximumT,
        SpatialQueryMode mode,
        PrimitiveRayTest test,
        SpatialIndexWorkspace workspace)
    {
        return queryWith(ray, minimumT, maximumT, mode, test, workspace);
    }

    /**
    `query` with the exact test given by its own type: the same traversal
    (cpp `BinnedSahSpatialIndex.txx`, a template so that a final test class is
    inlined); `query` is this method for `PrimitiveRayTest`.
    */
    public <T extends PrimitiveRayTest> SpatialQueryResult queryWith(
        Ray ray,
        double minimumT,
        double maximumT,
        SpatialQueryMode mode,
        T test,
        SpatialIndexWorkspace workspace)
    {
        _BinnedSahQueryVisitor<T> visitor = new _BinnedSahQueryVisitor<>(test, minimumT,
            mode == SpatialQueryMode.ANY_HIT);
        double[] bestT = {maximumT};

        boolean stopped = false;
        for ( int i = 0; i < unboundedPrimitives.size() && !stopped; i++ ) {
            stopped = visitor.visit(unboundedPrimitives.get(i), bestT);
        }

        if ( !stopped && hierarchy.getNodeCount() > 0 && hierarchy.getPrimitiveOrder().length > 0 ) {
            long[] nodeVisits = {0};
            long[] entryTests = {0};
            if ( !BinnedSahTraversal.traverseNodes(
                    hierarchy.getNodeBounds(),
                    hierarchy.getNodeLinks(),
                    hierarchy.getPrimitiveOrder(),
                    ray, visitor, bestT, nodeVisits, entryTests,
                    workspace.getTraversal(), BinnedSahTraversalWorkspace.INSTANCE_LEVEL) ) {
                // Stack overflow (not reachable while MAXIMUM_DEPTH < STACK_SIZE):
                // the bounded primitives are tested linearly instead
                for ( int primitive = 0; primitive < numberOfPrimitives; primitive++ ) {
                    if ( !unbounded.get(primitive) && visitor.visit(primitive, bestT) ) {
                        break;
                    }
                }
            }
            workspace.addNodeVisits(nodeVisits[0]);
        }

        workspace.addPrimitiveTests(visitor.getTests());
        return visitor.getResult();
    }

    /**
    `queryWith` for a test that answers a whole leaf at once: see
    `SceneRayQuery.closestHitInRanges`. The unbounded primitives are the range
    that follows those of the hierarchy.
    */
    public <T extends PrimitiveRangeRayTest> SpatialQueryResult queryRangesWith(
        Ray ray,
        double minimumT,
        double maximumT,
        SpatialQueryMode mode,
        T test,
        SpatialIndexWorkspace workspace)
    {
        final _BinnedSahRangeVisitor visitor = workspace.rangeVisitor();
        visitor.set(test, minimumT, mode == SpatialQueryMode.ANY_HIT);
        final int boundedCount = hierarchy.getPrimitiveOrder().length;
        final double[] bestT = workspace.getBestT();
        bestT[0] = maximumT;
        final long[] tests = workspace.clearedEntryTests();

        final int unboundedCount = unboundedPrimitives.size();
        final boolean stopped = unboundedCount > 0 &&
            visitor.visitLeaf(null, boundedCount, unboundedCount, bestT, tests);
        if ( !stopped && hierarchy.getNodeCount() > 0 && boundedCount > 0 ) {
            final long[] nodeVisits = workspace.clearedNodeVisits();
            if ( !BinnedSahTraversal.traverseNodes(
                    hierarchy.getNodeBounds(),
                    hierarchy.getNodeLinks(),
                    hierarchy.getPrimitiveOrder(),
                    ray, visitor, bestT, nodeVisits, tests,
                    workspace.getTraversal(), BinnedSahTraversalWorkspace.INSTANCE_LEVEL) ) {
                // Stack overflow, as in `queryWith`
                visitor.visitLeaf(null, 0, boundedCount, bestT, tests);
            }
            workspace.addNodeVisits(nodeVisits[0]);
        }
        workspace.addPrimitiveTests(tests[0]);
        if ( !visitor.hasHit() ) {
            return new SpatialQueryResult();
        }
        final int position = visitor.getPosition();
        return new SpatialQueryResult(position < boundedCount
            ? hierarchy.getPrimitiveOrder()[position] : unboundedPrimitives.get(position - boundedCount), bestT[0]);
    }
}

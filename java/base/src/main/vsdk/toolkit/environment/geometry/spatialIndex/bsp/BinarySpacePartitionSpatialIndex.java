//= References:                                                             =
//= [WALD2007] Wald, Ingo. "On fast Construction of SAH-based Bounding      =
//=     Volume Hierarchies". Proceedings of the 2007 IEEE Symposium on      =
//=     Interactive Ray Tracing, 2007, pp. 33-40.                           =

package vsdk.toolkit.environment.geometry.spatialIndex.bsp;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.spatialIndex.PrimitiveRayTest;
import vsdk.toolkit.environment.geometry.spatialIndex.SpatialIndex;
import vsdk.toolkit.environment.geometry.spatialIndex.SpatialIndexWorkspace;
import vsdk.toolkit.environment.geometry.spatialIndex.SpatialQueryMode;
import vsdk.toolkit.environment.geometry.spatialIndex.SpatialQueryResult;

/**
`SpatialIndex` over a `BinarySpacePartitionTree` whose leaves have lists of
primitives (`BinarySpacePartitionLeafObjects`). A query goes down the tree with
the ray, visits the leaves in the order in which the ray enters them, and ends
when the accepted hit is before the next one. A primitive that is in several
leaves is tested once (the mailbox of the workspace, with an entry for each
primitive).

The tree can be one that the program has already, with planes in any direction,
as the one of a map; or one that is made for the boxes of the primitives, with
planes across the axes, where the surface area heuristic says ([WALD2007]).

Unbounded primitives are in no leaf: every query tests them first, as
`BinnedSahSpatialIndex` does.
*/
public final class BinarySpacePartitionSpatialIndex extends SpatialIndex {
    public static final int DEFAULT_MAXIMUM_LEAF_SIZE = 4;

    /// BORROW: the tree of the program, or the one made for the boxes.
    private final BinarySpacePartitionTree treeRef;
    private final ArrayList<Integer> unboundedPrimitives;
    // The box of each primitive, and an empty one for the unbounded ones
    private final ArrayList<Double> boundedBoxes;
    private final BinarySpacePartitionLeafObjects objects;
    // Around all the primitives with a box
    private AxisAlignedBoundingBox bounds;

    /**
    Over a finished tree of the program, of which only the first tree is used
    @param boxes six values for each primitive (minimum x, y, z, maximum x, y, z),
    padded by the caller; the box of an unbounded primitive is ignored
    @param inUnboundedPrimitives the primitives without a box
    */
    /// BORROW: `tree`: kept in attribute `treeRef`.
    public BinarySpacePartitionSpatialIndex(BinarySpacePartitionTree tree, ArrayList<Double> boxes,
        ArrayList<Integer> inUnboundedPrimitives)
    {
        treeRef = tree;
        unboundedPrimitives = new ArrayList<>();
        boundedBoxes = new ArrayList<>();
        bounds = AxisAlignedBoundingBox.empty();
        prepareBoxes(boxes, inUnboundedPrimitives);
        objects = new BinarySpacePartitionLeafObjects(tree, boundedBoxes);
    }

    /**
    `BinarySpacePartitionSpatialIndex(boxes, inUnboundedPrimitives,
    DEFAULT_MAXIMUM_LEAF_SIZE)` (cpp default argument)
    */
    public BinarySpacePartitionSpatialIndex(ArrayList<Double> boxes, ArrayList<Integer> inUnboundedPrimitives)
    {
        this(boxes, inUnboundedPrimitives, DEFAULT_MAXIMUM_LEAF_SIZE);
    }

    /**
    Over a new tree, made for the boxes
    @param maximumLeafSize a leaf with no more primitives is not divided
    */
    public BinarySpacePartitionSpatialIndex(ArrayList<Double> boxes, ArrayList<Integer> inUnboundedPrimitives,
        int maximumLeafSize)
    {
        treeRef = new BinarySpacePartitionTree();
        unboundedPrimitives = new ArrayList<>();
        boundedBoxes = new ArrayList<>();
        bounds = AxisAlignedBoundingBox.empty();
        prepareBoxes(boxes, inUnboundedPrimitives);
        new _BinarySpacePartitionBuilder(boundedBoxes, maximumLeafSize, treeRef).build(bounds);
        objects = new BinarySpacePartitionLeafObjects(treeRef, boundedBoxes);
    }

    private void prepareBoxes(ArrayList<Double> boxes, ArrayList<Integer> inUnboundedPrimitives)
    {
        final int count = boxes.size()/6;
        final ArrayList<Boolean> unbounded = new ArrayList<>(count);
        for ( int i = 0; i < count; i++ ) {
            unbounded.add(false);
        }
        for ( int i = 0; i < inUnboundedPrimitives.size(); i++ ) {
            final int primitive = inUnboundedPrimitives.get(i);
            if ( primitive >= 0 && primitive < count && !unbounded.get(primitive) ) {
                unbounded.set(primitive, true);
                unboundedPrimitives.add(primitive);
            }
        }
        final AxisAlignedBoundingBox none = AxisAlignedBoundingBox.empty();
        for ( int i = 0; i < count; i++ ) {
            final AxisAlignedBoundingBox box = unbounded.get(i) ? none : new AxisAlignedBoundingBox(
                new Vector3Dd(boxes.get(6*i), boxes.get(6*i + 1), boxes.get(6*i + 2)),
                new Vector3Dd(boxes.get(6*i + 3), boxes.get(6*i + 4), boxes.get(6*i + 5)));
            for ( int k = 0; k < 6; k++ ) {
                boundedBoxes.add(k < 3 ? box.getMin().component(k) : box.getMax().component(k - 3));
            }
            bounds = bounds.enclosing(box);
        }
    }

    /**
    The part of a ray that is in the box around the primitives. `entryRef` and
    `exitRef` are one-element in/out holders.
    */
    /// BORROW: `entryRef`, `exitRef`: valid during the call.
    private boolean clip(Ray ray, double[] entryRef, double[] exitRef)
    {
        final double ROUNDING = 1e-14;
        for ( int axis = 0; axis < 3; axis++ ) {
            final double origin = ray.getOrigin().component(axis);
            final double direction = ray.getDirection().component(axis);
            final double low = bounds.getMin().component(axis);
            final double high = bounds.getMax().component(axis);
            final double margin = ROUNDING*(Math.abs(origin) + Math.abs(low) + Math.abs(high));
            final double toLow = low - margin - origin;
            final double toHigh = high + margin - origin;
            if ( direction == 0 ) {
                if ( toLow > 0 || toHigh < 0 ) {
                    return false;
                }
                continue;
            }
            final double first = (direction > 0 ? toLow : toHigh)/direction;
            final double last = (direction > 0 ? toHigh : toLow)/direction;
            entryRef[0] = Math.max(entryRef[0], first - ROUNDING*Math.abs(first));
            exitRef[0] = Math.min(exitRef[0], last + ROUNDING*Math.abs(last));
        }
        return entryRef[0] <= exitRef[0];
    }

    /** The tree of the index itself: only to be read */
    public BinarySpacePartitionTree getTree()
    {
        return treeRef;
    }

    /** The primitives of each leaf, without the unbounded ones */
    public BinarySpacePartitionLeafObjects getObjects()
    {
        return objects;
    }

    @Override
    public int getNumberOfPrimitives()
    {
        return objects.getObjectCount();
    }

    @Override
    public int getWorkspaceSize()
    {
        return objects.getObjectCount();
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
        final _BinarySpacePartitionRayWalk walk = new _BinarySpacePartitionRayWalk(treeRef, objects, ray, minimumT,
            maximumT, mode, test, workspace);
        for ( int i = 0; i < unboundedPrimitives.size(); i++ ) {
            if ( walk.testPrimitive(unboundedPrimitives.get(i)) ) {
                return walk.getResult();
            }
        }
        final double[] entry = {minimumT};
        final double[] exit = {maximumT};
        if ( clip(ray, entry, exit) ) {
            workspace.beginMailboxQuery();
            walk.walk(entry[0], exit[0]);
        }
        return walk.getResult();
    }
}

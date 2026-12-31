//= References:                                                             =
//= [WALD2007] Wald, Ingo. "On fast Construction of SAH-based Bounding      =
//=     Volume Hierarchies". Proceedings of the 2007 IEEE Symposium on      =
//=     Interactive Ray Tracing, 2007, pp. 33-40.                           =

package vsdk.toolkit.environment.geometry.spatialIndex.bsp;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;

/**
Makes a `BinarySpacePartitionTree` for some boxes, with planes across the axes.
It divides a part of space where the surface area heuristic says that a ray needs
the fewest tests, among `PLANES` places in each axis, and stops when no plane is
better than testing all the boxes ([WALD2007], with planes instead of groups).
*/
final class _BinarySpacePartitionBuilder {
    /** The places where a plane is tried, in each axis */
    static final int PLANES = 33;

    // A part of space that is or will be an element of the tree
    private static final class Part {
        private final AxisAlignedBoundingBox space;
        private final ArrayList<Integer> boxes;
        // The plane that divides it, if the axis is not negative
        private int axis;
        private double place;

        Part(AxisAlignedBoundingBox space)
        {
            this.space = space;
            boxes = new ArrayList<>();
            axis = -1;
            place = 0;
        }

        AxisAlignedBoundingBox getSpace()
        {
            return space;
        }

        ArrayList<Integer> getBoxes()
        {
            return boxes;
        }

        void add(int box)
        {
            boxes.add(box);
        }

        boolean isDivided()
        {
            return axis >= 0;
        }

        int getAxis()
        {
            return axis;
        }

        double getPlace()
        {
            return place;
        }

        void divide(int inAxis, double inPlace)
        {
            axis = inAxis;
            place = inPlace;
        }
    }

    /// BORROW: boxes of the caller.
    private final ArrayList<Double> boxes;
    /// BORROW: tree of the caller, which this object fills.
    private final BinarySpacePartitionTree tree;
    private final int maximumLeafSize;

    _BinarySpacePartitionBuilder(ArrayList<Double> boxes, int maximumLeafSize, BinarySpacePartitionTree tree)
    {
        this.boxes = boxes;
        this.tree = tree;
        this.maximumLeafSize = Math.max(maximumLeafSize, 1);
    }

    private double getMinimum(int box, int axis)
    {
        return boxes.get(6*box + axis);
    }

    private double getMaximum(int box, int axis)
    {
        return boxes.get(6*box + 3 + axis);
    }

    private static double areaOf(double x, double y, double z)
    {
        return x*y + y*z + z*x;
    }

    /**
    Tries the planes across an axis, from the first box of the part to the last
    one. `leastCostRef`, `bestAxisRef` and `bestPlaceRef` are one-element in/out
    holders.
    */
    /// BORROW: `leastCostRef`, `bestAxisRef`, `bestPlaceRef`: valid during the call.
    private void tryAxis(Part part, int axis, double[] leastCostRef, int[] bestAxisRef, double[] bestPlaceRef)
    {
        // What a visit to a node costs, in tests of a primitive, and what is saved if a side is empty
        final double VISIT_COST = 1;
        final double EMPTY_SIDE_FACTOR = 0.8;
        final double low = part.getSpace().getMin().component(axis);
        final double high = part.getSpace().getMax().component(axis);
        final int count = part.getBoxes().size();
        double first = high;
        double last = low;
        for ( int i = 0; i < count; i++ ) {
            first = Math.min(first, getMinimum(part.getBoxes().get(i), axis));
            last = Math.max(last, getMaximum(part.getBoxes().get(i), axis));
        }
        first = Math.max(first, low);
        last = Math.min(last, high);
        final double step = (last - first)/(PLANES - 1);
        if ( !(step > 0) ) {
            return;
        }

        // How many boxes start and end between each plane and the one before
        final int[] starts = new int[PLANES + 1];
        final int[] ends = new int[PLANES + 1];
        for ( int i = 0; i < count; i++ ) {
            final double start = (getMinimum(part.getBoxes().get(i), axis) - first)/step;
            final double end = (getMaximum(part.getBoxes().get(i), axis) - first)/step;
            starts[(int)Math.ceil(Math.max(0.0, Math.min(start, (double)PLANES)))]++;
            ends[(int)Math.ceil(Math.max(0.0, Math.min(end, (double)PLANES)))]++;
        }
        final double across = part.getSpace().extent((axis + 1) % 3);
        final double up = part.getSpace().extent((axis + 2) % 3);
        final double area = areaOf(high - low, across, up);
        int behind = 0;
        int ended = 0;
        for ( int i = 0; i < PLANES; i++ ) {
            behind += starts[i];
            ended += ends[i];
            final double place = first + i*step;
            if ( place <= low || place >= high ) {
                continue;
            }
            final int behindHere = i == 0 ? 0 : behind;
            final int inFrontHere = i == PLANES - 1 ? 0 : count - ended;
            final double tests = (areaOf(place - low, across, up)*behindHere +
                areaOf(high - place, across, up)*inFrontHere)/area;
            final double cost = VISIT_COST + (behindHere == 0 || inFrontHere == 0 ? EMPTY_SIDE_FACTOR : 1)*tests;
            if ( cost < leastCostRef[0] ) {
                leastCostRef[0] = cost;
                bestAxisRef[0] = axis;
                bestPlaceRef[0] = place;
            }
        }
    }

    private void choosePlane(Part part)
    {
        if ( part.getBoxes().size() <= maximumLeafSize ) {
            return;
        }
        final double[] leastCost = {part.getBoxes().size()};
        final int[] axis = {-1};
        final double[] place = {0};
        for ( int i = 0; i < 3; i++ ) {
            tryAxis(part, i, leastCost, axis, place);
        }
        if ( axis[0] >= 0 ) {
            part.divide(axis[0], place[0]);
        }
    }

    /**
    Adds everything to the tree, which has to be empty, and finishes it
    @param space the box around all the boxes; the empty ones are left out
    */
    void build(AxisAlignedBoundingBox space)
    {
        final Part whole = new Part(space);
        for ( int i = 0; i < boxes.size()/6; i++ ) {
            if ( getMinimum(i, 0) <= getMaximum(i, 0) && getMinimum(i, 1) <= getMaximum(i, 1) &&
                 getMinimum(i, 2) <= getMaximum(i, 2) ) {
                whole.add(i);
            }
        }
        // More levels than these are for boxes that no plane can separate
        int levels = 8;
        for ( int i = whole.getBoxes().size(); i > 0; i /= 2 ) {
            levels += 1 + i % 2;
        }
        choosePlane(whole);
        if ( !whole.isDivided() ) {
            tree.addLeaf(space);
            tree.finish();
            return;
        }

        // The parts of a level, which are nodes in the order of their numbers
        ArrayList<Part> parts = new ArrayList<>();
        parts.add(whole);
        int nodeCount = 1;
        for ( int level = 1; !parts.isEmpty(); level++ ) {
            final ArrayList<Part> nextParts = new ArrayList<>();
            for ( int i = 0; i < parts.size(); i++ ) {
                final Part part = parts.get(i);
                final int axis = part.getAxis();
                final Vector3Dd low = part.getSpace().getMin();
                final Vector3Dd high = part.getSpace().getMax();
                final Part[] sides = {
                    new Part(new AxisAlignedBoundingBox(low.withComponent(axis, part.getPlace()), high)),
                    new Part(new AxisAlignedBoundingBox(low, high.withComponent(axis, part.getPlace())))};
                for ( int k = 0; k < part.getBoxes().size(); k++ ) {
                    final int box = part.getBoxes().get(k);
                    if ( getMaximum(box, axis) > part.getPlace() ) {
                        sides[0].add(box);
                    }
                    if ( getMinimum(box, axis) < part.getPlace() || getMaximum(box, axis) <= part.getPlace() ) {
                        sides[1].add(box);
                    }
                }
                final BinarySpacePartitionElement[] children = new BinarySpacePartitionElement[2];
                for ( int side = 0; side < 2; side++ ) {
                    if ( level < levels ) {
                        choosePlane(sides[side]);
                    }
                    if ( sides[side].isDivided() ) {
                        children[side] = BinarySpacePartitionElement.ofNode(nodeCount++);
                        nextParts.add(sides[side]);
                    } else {
                        children[side] = BinarySpacePartitionElement.ofLeaf(tree.addLeaf(sides[side].getSpace()));
                    }
                }
                final Vector3Dd normal = new Vector3Dd().withComponent(axis, 1);
                final int plane = tree.addPlane(
                    new InfinitePlane(normal.x(), normal.y(), normal.z(), -part.getPlace()));
                tree.addNode(plane, children[0], children[1], part.getSpace());
            }
            parts = nextParts;
        }
        tree.finish();
    }
}

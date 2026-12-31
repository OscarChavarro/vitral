package vsdk.toolkit.environment.geometry.spatialIndex.bsp;

import java.util.ArrayList;
import java.util.Random;
import java.util.function.DoubleSupplier;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionLeafObjectsTest.cpp`;
each test method has the name of its cpp test, except the one of the boxes that are empty in
one axis.
*/
class BinarySpacePartitionLeafObjectsTest
{
    private static final AxisAlignedBoundingBox BOX =
        new AxisAlignedBoundingBox(new Vector3Dd(-8, -8, -8), new Vector3Dd(8, 8, 8));

    private static BinarySpacePartitionElement node(int index)
    {
        return BinarySpacePartitionElement.ofNode(index);
    }

    private static BinarySpacePartitionElement leaf(int index)
    {
        return BinarySpacePartitionElement.ofLeaf(index);
    }

    private static void addBox(ArrayList<Double> boxes, Vector3Dd low, Vector3Dd high)
    {
        for ( int k = 0; k < 6; k++ ) {
            boxes.add(k < 3 ? low.component(k) : high.component(k - 3));
        }
    }

    private static boolean contains(BinarySpacePartitionLeafObjects objects, int leafIndex, int object)
    {
        for ( int i = 0; i < objects.getCount(leafIndex); i++ ) {
            if ( objects.getObject(leafIndex, i) == object ) {
                return true;
            }
        }
        return false;
    }

    /* In front of x = 0 the leaf 0; behind it, in front of y = 0 the leaf 1, and behind both, the leaf 0 again */
    private static void buildTreeWithASharedLeaf(BinarySpacePartitionTree tree)
    {
        tree.addPlane(new InfinitePlane(1, 0, 0, 0));
        tree.addPlane(new InfinitePlane(0, 1, 0, 0));
        tree.addNode(0, leaf(0), node(1), BOX);
        tree.addNode(1, leaf(1), leaf(0), BOX);
        tree.addLeaf(BOX);
        tree.addLeaf(BOX);
        tree.finish();
    }

    @Test
    void given_boxesInATree_when_theirLeavesAreFound_then_eachLeafHasTheOnesThatTouchIt()
    {
        // 1. Arrange
        final BinarySpacePartitionTree tree = new BinarySpacePartitionTree();
        buildTreeWithASharedLeaf(tree);
        final ArrayList<Double> boxes = new ArrayList<>();
        addBox(boxes, new Vector3Dd(1, 1, 1), new Vector3Dd(2, 2, 2));
        addBox(boxes, new Vector3Dd(-2, 1, 1), new Vector3Dd(-1, 2, 2));
        addBox(boxes, new Vector3Dd(-1, -1, -1), new Vector3Dd(1, 1, 1));

        // 2. Action
        final BinarySpacePartitionLeafObjects objects = new BinarySpacePartitionLeafObjects(tree, boxes);

        // 3. Assert: the last one is at the three sides. The leaf 0 has the list of its parent, the node 1
        expectEq(3, objects.getObjectCount());
        expectEq(BinarySpacePartitionLeafObjects.NO_LIST, objects.getList(0, 1));
        expectEq(1, objects.getList(1, 0));
        expectEq(0, objects.getList(1, 1));
        expectEq(1, objects.getCount(0));
        expectEq(2, objects.getObject(0, 0));
        final int front = objects.getList(0, 0);
        expectEq(2, front);
        expectEq(2, objects.getCount(front));
        expectEq(0, objects.getObject(front, 0));
        expectEq(2, objects.getObject(front, 1));
        expectEq(2, objects.getCount(1));
        expectEq(1, objects.getObject(1, 0));
        expectEq(2, objects.getObject(1, 1));
    }

    @Test
    void given_aBoxThatEndsOnAPlane_when_itsLeavesAreFound_then_itIsAtBothSides()
    {
        final BinarySpacePartitionTree tree = new BinarySpacePartitionTree();
        buildTreeWithASharedLeaf(tree);
        final ArrayList<Double> boxes = new ArrayList<>();
        addBox(boxes, new Vector3Dd(0, 1, 1), new Vector3Dd(2, 2, 2));
        addBox(boxes, new Vector3Dd(-2, 1, 1), new Vector3Dd(0, 2, 2));

        final BinarySpacePartitionLeafObjects objects = new BinarySpacePartitionLeafObjects(tree, boxes);

        expectEq(2, objects.getCount(objects.getList(0, 0)));
        expectEq(2, objects.getCount(1));
        expectEq(0, objects.getCount(0));
    }

    @Test
    void given_aNodeWithTheSameLeafAtBothSides_when_itsListsAreAsked_then_theyAreTwo()
    {
        final BinarySpacePartitionTree tree = new BinarySpacePartitionTree();
        tree.addPlane(new InfinitePlane(1, 0, 0, 0));
        tree.addNode(0, leaf(0), leaf(0), BOX);
        tree.addLeaf(BOX);
        tree.finish();
        final ArrayList<Double> boxes = new ArrayList<>();
        addBox(boxes, new Vector3Dd(-2, 1, 1), new Vector3Dd(-1, 2, 2));

        final BinarySpacePartitionLeafObjects objects = new BinarySpacePartitionLeafObjects(tree, boxes);

        expectEq(0, objects.getList(0, 0));
        expectEq(1, objects.getList(0, 1));
        expectEq(0, objects.getCount(0));
        expectEq(1, objects.getCount(1));
    }

    @Test
    void given_anEmptyBox_when_theLeavesAreFound_then_itIsInNone()
    {
        final BinarySpacePartitionTree tree = new BinarySpacePartitionTree();
        buildTreeWithASharedLeaf(tree);
        final ArrayList<Double> boxes = new ArrayList<>();
        final AxisAlignedBoundingBox none = AxisAlignedBoundingBox.empty();
        addBox(boxes, none.getMin(), none.getMax());

        final BinarySpacePartitionLeafObjects objects = new BinarySpacePartitionLeafObjects(tree, boxes);

        expectEq(1, objects.getObjectCount());
        expectEq(0, objects.getCount(0));
        expectEq(0, objects.getCount(1));
    }

    @Test
    void given_boxesThatEndBeforeTheirStartInOneAxis_when_theLeavesAreFound_then_theyAreInNone()
    {
        final BinarySpacePartitionTree tree = new BinarySpacePartitionTree();
        buildTreeWithASharedLeaf(tree);
        final ArrayList<Double> boxes = new ArrayList<>();
        for ( int axis = 0; axis < 3; axis++ ) {
            addBox(boxes, new Vector3Dd(-1, -1, -1), new Vector3Dd(1, 1, 1).withComponent(axis, -2));
        }

        final BinarySpacePartitionLeafObjects objects = new BinarySpacePartitionLeafObjects(tree, boxes);

        expectEq(3, objects.getObjectCount());
        for ( int list = 0; list < 3; list++ ) {
            expectEq(0, objects.getCount(list));
        }
    }

    @Test
    void given_aTreeWithoutNodes_when_theLeavesAreFound_then_itsLeafHasAll()
    {
        final BinarySpacePartitionTree tree = new BinarySpacePartitionTree();
        tree.addLeaf(BOX);
        tree.finish();
        final ArrayList<Double> boxes = new ArrayList<>();
        addBox(boxes, new Vector3Dd(1, 1, 1), new Vector3Dd(2, 2, 2));
        addBox(boxes, new Vector3Dd(20, 1, 1), new Vector3Dd(22, 2, 2));

        final BinarySpacePartitionLeafObjects objects = new BinarySpacePartitionLeafObjects(tree, boxes);

        expectEq(2, objects.getCount(0));
    }

    @Test
    void given_randomPointsOfBoxes_when_theirLeavesAreFound_then_theyHaveTheBox()
    {
        // 1. Arrange
        final Random random = new Random(3);
        final DoubleSupplier place = () -> 16*random.nextDouble() - 8;
        final int NODES = 31;
        final BinarySpacePartitionTree tree = new BinarySpacePartitionTree();
        for ( int i = 0; i < NODES; i++ ) {
            tree.addPlane(new InfinitePlane(
                new Vector3Dd(place.getAsDouble(), place.getAsDouble(), place.getAsDouble()),
                new Vector3Dd(place.getAsDouble(), place.getAsDouble(), place.getAsDouble())));
            final int child = 2*i + 1;
            tree.addNode(i, child < NODES ? node(child) : leaf(child - NODES),
                child < NODES ? node(child + 1) : leaf(child + 1 - NODES), BOX);
        }
        for ( int i = 0; i <= NODES; i++ ) {
            tree.addLeaf(BOX);
        }
        tree.finish();
        final ArrayList<Double> boxes = new ArrayList<>();
        final int COUNT = 100;
        for ( int i = 0; i < COUNT; i++ ) {
            final Vector3Dd low = new Vector3Dd(place.getAsDouble(), place.getAsDouble(), place.getAsDouble());
            addBox(boxes, low, low.add(new Vector3Dd(random.nextDouble(), random.nextDouble(), random.nextDouble())));
        }

        // 2. Action
        final BinarySpacePartitionLeafObjects objects = new BinarySpacePartitionLeafObjects(tree, boxes);

        // 3. Assert
        for ( int i = 0; i < COUNT; i++ ) {
            for ( int k = 0; k < 50; k++ ) {
                Vector3Dd point = new Vector3Dd();
                for ( int axis = 0; axis < 3; axis++ ) {
                    final double low = boxes.get(6*i + axis);
                    point = point.withComponent(axis, low + (boxes.get(6*i + 3 + axis) - low)*random.nextDouble());
                }
                expectTrue(contains(objects, tree.findLeaf(point), i));
            }
        }
    }
}

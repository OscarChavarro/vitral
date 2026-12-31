package vsdk.toolkit.environment.geometry.spatialIndex.bsp;

import java.util.ArrayList;
import java.util.Random;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectLe;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionTraversalTest.cpp`;
each test method has the name of its cpp test.

The walks that the programs do over a partition: the cell of a leaf, the order
from the eye, the leaves of a box and the copy of the tables. They use the
public interface alone, over a tree of random planes. All the numbers are small
integers: each test is exact, and many points are on a plane.
*/
class BinarySpacePartitionTraversalTest
{
    private static final int LEVELS = 7;
    private static final int NODE_COUNT = (1 << LEVELS) - 1;
    private static final int LEAF_COUNT = 1 << LEVELS;

    private static double integer(Random random, int limit)
    {
        return random.nextInt(2*limit + 1) - limit;
    }

    private static Vector3Dd latticePoint(Random random)
    {
        final double x = integer(random, 8);
        final double y = integer(random, 8);
        final double z = integer(random, 8);
        return new Vector3Dd(x, y, z);
    }

    private static BinarySpacePartitionElement childOf(int nodeIndex, int side)
    {
        final int child = 2*nodeIndex + 1 + side;
        return child < NODE_COUNT ? BinarySpacePartitionElement.ofNode(child) :
            BinarySpacePartitionElement.ofLeaf(child - NODE_COUNT);
    }

    /* All the branches have `LEVELS` nodes: the children of the node i are 2i + 1 and 2i + 2 */
    private static BinarySpacePartitionTree buildRandomTree(Random random)
    {
        final BinarySpacePartitionTree tree = new BinarySpacePartitionTree();
        final AxisAlignedBoundingBox bounds =
            new AxisAlignedBoundingBox(new Vector3Dd(-8, -8, -8), new Vector3Dd(8, 8, 8));
        for ( int i = 0; i < NODE_COUNT; i++ ) {
            Vector3Dd normal = new Vector3Dd(0, 0, 0);
            while ( normal.equals(new Vector3Dd(0, 0, 0)) ) {
                normal = new Vector3Dd(integer(random, 2), integer(random, 2), integer(random, 2));
            }
            final Vector3Dd point = latticePoint(random);
            tree.addPlane(new InfinitePlane(normal.x(), normal.y(), normal.z(), -normal.dotProduct(point)));
            tree.addNode(i, childOf(i, 0), childOf(i, 1), bounds);
        }
        for ( int i = 0; i < LEAF_COUNT; i++ ) {
            tree.addLeaf(bounds);
        }
        tree.finish();
        return tree;
    }

    /* If a point is on the side of the leaf of all the planes of its branch */
    private static boolean isInCell(BinarySpacePartitionTree tree, int leaf, Vector3Dd point)
    {
        BinarySpacePartitionElement child = BinarySpacePartitionElement.ofLeaf(leaf);
        for ( BinarySpacePartitionElement node = tree.getParent(child); !node.isNone(); node = tree.getParent(node) ) {
            final boolean leafIsInFront = tree.getChild(node, 0).equals(child);
            if ( (tree.getPlaneOf(node).pointDistance(point) > 0) != leafIsInFront ) {
                return false;
            }
            child = node;
        }
        return true;
    }

    @Test
    void given_randomPoints_when_theCellsAreMadeFromTheirBranches_then_eachPointIsInOne()
    {
        // 1. Arrange
        final Random random = new Random(11);
        final BinarySpacePartitionTree tree = buildRandomTree(random);
        int pointsOnAPlane = 0;

        for ( int i = 0; i < 2000; i++ ) {
            final Vector3Dd point = latticePoint(random);

            // 2. Action
            final int leaf = tree.findLeaf(point);

            // 3. Assert
            for ( int j = 0; j < LEAF_COUNT; j++ ) {
                expectEq(j == leaf, isInCell(tree, j, point));
            }
            for ( int j = 0; j < NODE_COUNT; j++ ) {
                pointsOnAPlane += tree.getPlane(j).pointDistance(point) == 0 ? 1 : 0;
            }
        }
        expectGt(pointsOnAPlane, 1000);
    }

    private static void visitFromFrontToBack(BinarySpacePartitionTree tree, BinarySpacePartitionElement element,
        Vector3Dd eye, ArrayList<Integer> order)
    {
        if ( element.isLeaf() ) {
            order.add(element.getIndex());
            return;
        }
        final int side = tree.getPlaneOf(element).pointDistance(eye) > 0 ? 0 : 1;
        visitFromFrontToBack(tree, tree.getChild(element, side), eye, order);
        visitFromFrontToBack(tree, tree.getChild(element, 1 - side), eye, order);
    }

    @Test
    void given_anEye_when_theSideOfTheEyeGoesFirst_then_aRayMeetsTheLeavesInThatOrder()
    {
        final Random random = new Random(12);
        final BinarySpacePartitionTree tree = buildRandomTree(random);
        for ( int i = 0; i < 50; i++ ) {
            // 1. Arrange
            final Vector3Dd eye = latticePoint(random);

            // 2. Action
            final ArrayList<Integer> order = new ArrayList<>();
            visitFromFrontToBack(tree, tree.getRoot(), eye, order);

            // 3. Assert
            expectEq(LEAF_COUNT, order.size());
            final int[] places = new int[LEAF_COUNT];
            for ( int j = 0; j < LEAF_COUNT; j++ ) {
                places[j] = -1;
            }
            for ( int j = 0; j < LEAF_COUNT; j++ ) {
                expectEq(-1, places[order.get(j)]);
                places[order.get(j)] = j;
            }
            expectEq(0, places[tree.findLeaf(eye)]);
            for ( int j = 0; j < 20; j++ ) {
                final Vector3Dd step = latticePoint(random);
                int last = 0;
                for ( int k = 0; k <= 64; k++ ) {  // Sixty-fourths are exact
                    final int place = places[tree.findLeaf(eye.add(step.multiply(k/64.0)))];
                    expectLe(last, place);
                    last = place;
                }
            }
        }
    }

    private static void addLeavesOfBox(BinarySpacePartitionTree tree, BinarySpacePartitionElement element,
        AxisAlignedBoundingBox box, BinarySpacePartitionLeafSet leaves)
    {
        if ( element.isLeaf() ) {
            leaves.add(element.getIndex());
            return;
        }
        final int sides = tree.getSidesOfBox(element, box);
        if ( (sides & BinarySpacePartitionTree.FRONT) != 0 ) {
            addLeavesOfBox(tree, tree.getChild(element, 0), box, leaves);
        }
        if ( (sides & BinarySpacePartitionTree.BACK) != 0 ) {
            addLeavesOfBox(tree, tree.getChild(element, 1), box, leaves);
        }
    }

    @Test
    void given_randomBoxes_when_theirLeavesAreCollected_then_theyHaveTheInsideOfTheBox()
    {
        final Random random = new Random(13);
        final BinarySpacePartitionTree tree = buildRandomTree(random);
        int discarded = 0;
        for ( int i = 0; i < 300; i++ ) {
            // 1. Arrange
            final Vector3Dd minimum = latticePoint(random);
            final Vector3Dd size =
                new Vector3Dd(1 + random.nextInt(4), 1 + random.nextInt(4), 1 + random.nextInt(4));

            // 2. Action
            final BinarySpacePartitionLeafSet leaves = new BinarySpacePartitionLeafSet(tree.getLeafCount());
            addLeavesOfBox(tree, tree.getRoot(), new AxisAlignedBoundingBox(minimum, minimum.add(size)), leaves);

            // 3. Assert: the points inside. One on a face can belong to a leaf that the box only touches
            for ( int j = 0; j < 50; j++ ) {
                final Vector3Dd inside = minimum.add(new Vector3Dd(size.x()*(1 + random.nextInt(63))/64,
                    size.y()*(1 + random.nextInt(63))/64, size.z()*(1 + random.nextInt(63))/64));
                expectTrue(leaves.contains(tree.findLeaf(inside)));
            }
            for ( int j = 0; j < LEAF_COUNT; j++ ) {
                discarded += leaves.contains(j) ? 0 : 1;
            }
        }
        expectGt(discarded, 300*LEAF_COUNT/2);
    }

    @Test
    void given_theTablesOfATree_when_anotherOneIsMadeFromThem_then_itIsTheSame()
    {
        // 1. Arrange
        final Random random = new Random(14);
        final BinarySpacePartitionTree tree = buildRandomTree(random);

        // 2. Action
        final BinarySpacePartitionTree copy = new BinarySpacePartitionTree();
        for ( int i = 0; i < tree.getPlaneCount(); i++ ) {
            copy.addPlane(tree.getPlane(i));
        }
        for ( int i = 0; i < tree.getNodeCount(); i++ ) {
            final BinarySpacePartitionElement node = BinarySpacePartitionElement.ofNode(i);
            copy.addNode(tree.getPlaneIndexOf(node), tree.getChild(node, 0), tree.getChild(node, 1), tree.getBounds(node));
        }
        for ( int i = 0; i < tree.getLeafCount(); i++ ) {
            copy.addLeaf(tree.getBounds(BinarySpacePartitionElement.ofLeaf(i)));
        }
        copy.finish();

        // 3. Assert
        for ( int i = 0; i < 2000; i++ ) {
            final Vector3Dd point = latticePoint(random);
            expectEq(tree.findLeaf(point), copy.findLeaf(point));
        }
    }
}

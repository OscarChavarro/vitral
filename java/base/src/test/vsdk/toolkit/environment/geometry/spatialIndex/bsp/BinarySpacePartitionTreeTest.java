package vsdk.toolkit.environment.geometry.spatialIndex.bsp;

import java.util.Random;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectThrow;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionTreeTest.cpp`;
each test method has the name of its cpp test.
The test of the plane that its caller changes is only of the ports with references.
*/
class BinarySpacePartitionTreeTest
{
    private static AxisAlignedBoundingBox box(double x0, double y0, double x1, double y1)
    {
        return new AxisAlignedBoundingBox(new Vector3Dd(x0, y0, 0), new Vector3Dd(x1, y1, 1));
    }

    private static BinarySpacePartitionElement node(int index)
    {
        return BinarySpacePartitionElement.ofNode(index);
    }

    private static BinarySpacePartitionElement leaf(int index)
    {
        return BinarySpacePartitionElement.ofLeaf(index);
    }

    private static double coordinate(Random random)
    {
        return 4*random.nextDouble() - 2;
    }

    /*
    The square [-1, 1] x [-1, 1]: x = 0 splits it, y = 0 splits the front, and the
    diagonal x + y = -0.5 the back. The leaf 0 is shared by both branches. The
    node 3 is the root of a second tree, over the same planes.
    */
    private static BinarySpacePartitionTree buildTree()
    {
        final BinarySpacePartitionTree tree = new BinarySpacePartitionTree();
        tree.addPlane(new InfinitePlane(1, 0, 0, 0));
        tree.addPlane(new InfinitePlane(0, 1, 0, 0));
        tree.addPlane(new InfinitePlane(1, 1, 0, 0.5));
        tree.addNode(0, node(1), node(2), box(-1, -1, 1, 1));
        tree.addNode(1, leaf(1), leaf(0), box(0, -1, 1, 1));
        tree.addNode(2, leaf(2), leaf(0), box(-1, -1, 0, 1));
        tree.addNode(1, leaf(3), leaf(4), box(-1, -1, 1, 1));
        for ( int i = 0; i < 5; i++ ) {
            tree.addLeaf(box(-i, -1, i, 1));
        }
        tree.finish();
        return tree;
    }

    @Test
    void given_randomPoints_when_theirLeafIsSearched_then_itIsTheOneThatHasThem()
    {
        final BinarySpacePartitionTree tree = buildTree();
        final Random random = new Random(1);
        for ( int i = 0; i < 2000; i++ ) {
            // 1. Arrange
            final double x = 2*random.nextDouble() - 1;
            final double y = 2*random.nextDouble() - 1;
            final int expected = x > 0 ? (y > 0 ? 1 : 0) : (x + y > -0.5 ? 2 : 0);

            // 2. Action and assert
            expectEq(expected, tree.findLeaf(new Vector3Dd(x, y, 0.5)));
            expectEq(y > 0 ? 3 : 4, tree.findLeaf(new Vector3Dd(x, y, 0.5), node(3)));
        }
    }

    @Test
    void given_aPointOnAPlane_when_itsLeafIsSearched_then_itIsBehindThePlane()
    {
        final BinarySpacePartitionTree tree = buildTree();
        expectEq(2, tree.findLeaf(new Vector3Dd(0, 0.5, 0)));
        expectEq(0, tree.findLeaf(new Vector3Dd(0.5, 0, 0)));
        expectEq(0, tree.findLeaf(new Vector3Dd(-0.25, -0.25, 0)));
    }

    @Test
    void given_randomBoxes_when_theirSidesAreAsked_then_theyAreThoseOfTheirCorners()
    {
        final Random random = new Random(3);
        for ( int i = 0; i < 5000; i++ ) {
            // 1. Arrange
            final int axis = i % 4;  // The last one is an oblique plane
            final InfinitePlane plane = axis == 3 ?
                new InfinitePlane(coordinate(random), coordinate(random), coordinate(random), coordinate(random)) :
                new InfinitePlane(axis == 0 ? 1 : 0, axis == 1 ? 1 : 0, axis == 2 ? 1 : 0, coordinate(random));
            final BinarySpacePartitionTree tree = new BinarySpacePartitionTree();
            tree.addPlane(plane);
            tree.addNode(0, leaf(0), leaf(0), box(0, 0, 1, 1));
            tree.addLeaf(box(0, 0, 1, 1));
            tree.finish();
            final Vector3Dd minimum = new Vector3Dd(coordinate(random), coordinate(random), coordinate(random));
            final AxisAlignedBoundingBox given = new AxisAlignedBoundingBox(minimum, minimum.add(
                new Vector3Dd(random.nextDouble(), random.nextDouble(), random.nextDouble())));

            // 2. Action
            final int sides = tree.getSidesOfBox(tree.getRoot(), given);

            // 3. Assert
            final Vector3Dd[] corners = new Vector3Dd[8];
            given.corners(corners);
            int expected = 0;
            for ( int corner = 0; corner < 8; corner++ ) {
                expected |= plane.pointDistance(corners[corner]) > 0 ?
                    BinarySpacePartitionTree.FRONT : BinarySpacePartitionTree.BACK;
            }
            expectEq(expected, sides);
        }
    }

    @Test
    void given_boxesThatTouchAPlane_when_theirSidesAreAsked_then_theyAreWhereTheBoxIs()
    {
        final BinarySpacePartitionTree tree = buildTree();
        expectEq(BinarySpacePartitionTree.FRONT, tree.getSidesOfBox(node(0), box(0, 0, 1, 1)));
        expectEq(BinarySpacePartitionTree.BACK, tree.getSidesOfBox(node(0), box(-1, 0, 0, 1)));
        expectEq(BinarySpacePartitionTree.FRONT, tree.getSidesOfBox(node(2), box(-0.25, -0.25, 1, 1)));
        expectEq(BinarySpacePartitionTree.BACK, tree.getSidesOfBox(node(2), box(-1, -1, -0.25, -0.25)));
    }

    @Test
    void given_aTree_when_itsElementsAreAsked_then_theirPartsAreKnown()
    {
        final BinarySpacePartitionTree tree = buildTree();
        expectTrue(tree.getRoot().equals(node(0)));
        expectTrue(tree.getChild(node(0), 1).equals(node(2)));
        expectTrue(tree.getParent(node(0)).isNone());
        expectTrue(tree.getParent(node(3)).isNone());
        expectTrue(tree.getParent(node(2)).equals(node(0)));
        expectTrue(tree.getParent(leaf(1)).equals(node(1)));
        expectTrue(tree.getParent(leaf(0)).equals(node(2)));  // shared: the last one
        expectTrue(tree.getPlane(1) == tree.getPlaneOf(node(3)));
        expectEq(1, tree.getPlaneIndexOf(node(3)));
        expectEq(3.0, tree.getBounds(leaf(3)).getMax().x());
        expectEq(0.0, tree.getBounds(node(1)).getMin().x());
    }

    @Test
    void given_noNodes_when_aLeafIsSearched_then_itIsTheOnlyOne()
    {
        final BinarySpacePartitionTree tree = new BinarySpacePartitionTree();
        tree.addLeaf(box(0, 0, 1, 1));
        tree.finish();
        expectEq(0, tree.findLeaf(new Vector3Dd(5, 5, 5)));
    }

    @Test
    void given_wrongIndices_when_aTreeIsFinished_then_itIsRejected()
    {
        final int[] planeIndices = {1, -1, 0, 0, 0, 0};
        final BinarySpacePartitionElement[][] children = {
            {leaf(0), leaf(0)}, {leaf(0), leaf(0)}, {leaf(1), leaf(0)}, {leaf(0), node(2)},
            {leaf(0), new BinarySpacePartitionElement()}, {node(1), node(1)}};
        for ( int i = 0; i < 6; i++ ) {
            final BinarySpacePartitionTree tree = new BinarySpacePartitionTree();
            tree.addPlane(new InfinitePlane(1, 0, 0, 0));
            tree.addNode(planeIndices[i], children[i][0], children[i][1], box(0, 0, 1, 1));
            tree.addNode(0, leaf(0), leaf(0), box(0, 0, 1, 1));
            tree.addLeaf(box(0, 0, 1, 1));
            expectThrow(IllegalArgumentException.class, tree::finish, "" + i);
        }
        expectThrow(IllegalArgumentException.class, () -> new BinarySpacePartitionTree().finish());
    }

    @Test
    void given_nodesInACycle_when_aTreeIsFinished_then_itIsRejected()
    {
        // The children in front of the nodes 0, 1 and 2; behind them there is a leaf
        final BinarySpacePartitionElement[][] fronts = {
            {node(0), leaf(0), leaf(0)},   // The node 0 is below itself
            {leaf(0), node(0), leaf(0)},   // The node 0 is not a root
            {leaf(0), node(2), node(1)}};  // A cycle out of the first tree
        for ( int i = 0; i < 3; i++ ) {
            final BinarySpacePartitionTree tree = new BinarySpacePartitionTree();
            tree.addPlane(new InfinitePlane(1, 0, 0, 0));
            tree.addLeaf(box(0, 0, 1, 1));
            for ( int j = 0; j < 3; j++ ) {
                tree.addNode(0, fronts[i][j], leaf(0), box(0, 0, 1, 1));
            }
            expectThrow(IllegalArgumentException.class, tree::finish, "" + i);
        }
    }

    @Test
    void given_planesThatAreNotNormalized_when_theyAreAsked_then_theyAreAsTheyWereGiven()
    {
        final BinarySpacePartitionTree tree = new BinarySpacePartitionTree();
        expectEq(0, tree.addPlane(new InfinitePlane(0, 3, 4, -10)));
        expectEq(1, tree.addPlane(new InfinitePlane(0, 0, -2, 1)));
        expectEq(2, tree.getPlaneCount());
        expectTrue(tree.getPlane(0).getCoefficients().equals(new Vector3Dd(0, 3, 4)));
        expectEq(-10.0, tree.getPlane(0).getConstantCoefficient());
        expectEq(15.0, tree.getPlane(0).pointDistance(new Vector3Dd(7, 3, 4)));
        expectEq(3.0, tree.getPlane(0).signedDistance(new Vector3Dd(7, 3, 4)));
    }

    @Test
    void given_aPlaneOfTheCaller_when_itChangesAfterwards_then_theTreeKeepsTheFirstOne()
    {
        // 1. Arrange
        final InfinitePlane plane = new InfinitePlane(1, 0, 0, 0);
        final BinarySpacePartitionTree tree = new BinarySpacePartitionTree();
        tree.addPlane(plane);
        tree.addNode(0, leaf(0), leaf(1), box(-1, -1, 1, 1));
        tree.addLeaf(box(0, -1, 1, 1));
        tree.addLeaf(box(-1, -1, 0, 1));
        tree.finish();

        // 2. Action
        plane.setCoefficients(new Vector3Dd(-1, 0, 0), 5);

        // 3. Assert
        expectTrue(tree.getPlane(0).getCoefficients().equals(new Vector3Dd(1, 0, 0)));
        expectEq(0.0, tree.getPlane(0).getConstantCoefficient());
        expectEq(0, tree.findLeaf(new Vector3Dd(0.5, 0, 0)));
        expectEq(1, tree.findLeaf(new Vector3Dd(-0.5, 0, 0)));
    }

    @Test
    void given_aFinishedTree_when_somethingIsAdded_then_itIsRejected()
    {
        final BinarySpacePartitionTree tree = buildTree();
        expectThrow(IllegalStateException.class, () -> tree.addPlane(new InfinitePlane(1, 0, 0, 0)));
        expectThrow(IllegalStateException.class, () -> tree.addNode(0, leaf(0), leaf(0), box(0, 0, 1, 1)));
        expectThrow(IllegalStateException.class, () -> tree.addLeaf(box(0, 0, 1, 1)));
        expectThrow(IllegalStateException.class, tree::finish);
    }
}

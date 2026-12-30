package vsdk.toolkit.environment.geometry.doom;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Bounds2Di;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;

import static vsdk.toolkit.GTestAssertions.expectEq;

/**
A tree of three nodes written as the node builders do, the root last: node 2
has node 0 at its right and node 1 at its left, and the children of nodes 0
and 1 are the leaves 0 to 3.
*/
class DoomBspTreeTest
{
    private static DoomBspNode node(int rightChild, int leftChild)
    {
        return new DoomBspNode(new Vector2Di(0, 0), new Vector2Di(0, 64), new Bounds2Di(), new Bounds2Di(),
            rightChild, leftChild);
    }

    private static ArrayList<DoomBspNode> threeNodes()
    {
        ArrayList<DoomBspNode> nodes = new ArrayList<DoomBspNode>();
        nodes.add(node(0 | DoomBspNode.LEAF_FLAG, 1 | DoomBspNode.LEAF_FLAG));
        nodes.add(node(2 | DoomBspNode.LEAF_FLAG, 3 | DoomBspNode.LEAF_FLAG));
        nodes.add(node(0, 1));
        return nodes;
    }

    @Test
    void rootIsTheNodeWithoutParent()
    {
        // Action
        final DoomBspTree tree = new DoomBspTree(threeNodes());

        // Assert
        expectEq(tree.getNumberOfNodes(), 3);
        expectEq(tree.getRoot(), 2);
        expectEq(tree.getParent(2), DoomBspTree.NO_NODE);
        expectEq(tree.getParent(0), 2);
        expectEq(tree.getParent(1), 2);
    }

    @Test
    void childrenAreNodesOrLeaves()
    {
        // Action
        final DoomBspTree tree = new DoomBspTree(threeNodes());

        // Assert
        expectEq(tree.getChildNode(2, 0), 0);
        expectEq(tree.getChildNode(2, 1), 1);
        expectEq(tree.getChildNode(0, 0), DoomBspTree.NO_NODE);
        expectEq(tree.getChildNode(1, 1), DoomBspTree.NO_NODE);
        expectEq(tree.getDepth(2), 0);
        expectEq(tree.getDepth(0), 1);
        expectEq(tree.getDepth(1), 1);
    }

    @Test
    void withoutASingleRootThereIsNone()
    {
        // Arrange
        ArrayList<DoomBspNode> twoRoots = threeNodes();
        twoRoots.add(node(4 | DoomBspNode.LEAF_FLAG, 5 | DoomBspNode.LEAF_FLAG));

        // Action
        final DoomBspTree tree = new DoomBspTree(twoRoots);
        final DoomBspTree empty = new DoomBspTree(new ArrayList<DoomBspNode>());

        // Assert
        expectEq(tree.getRoot(), DoomBspTree.NO_NODE);
        expectEq(tree.getDepth(0), -1);
        expectEq(empty.getRoot(), DoomBspTree.NO_NODE);
        expectEq(empty.getNumberOfNodes(), 0);
    }

    @Test
    void childOutOfTheListIsNoNode()
    {
        // Arrange
        ArrayList<DoomBspNode> nodes = new ArrayList<DoomBspNode>();
        nodes.add(node(7, 1 | DoomBspNode.LEAF_FLAG));

        // Action
        final DoomBspTree tree = new DoomBspTree(nodes);

        // Assert
        expectEq(tree.getChildNode(0, 0), DoomBspTree.NO_NODE);
        expectEq(tree.getRoot(), 0);
    }

    @Test
    void subtreeOfANodeHasItsNodesAndItsLeaves()
    {
        // Action
        final DoomBspTree tree = new DoomBspTree(threeNodes());

        // Assert: the root and its right subtree first; node 0 holds the leaves 0 and 1
        expectEq(tree.getSubtreeNodes(2).size(), 3);
        expectEq(tree.getSubtreeNodes(2).get(0), 2);
        expectEq(tree.getSubtreeNodes(2).get(1), 0);
        expectEq(tree.getSubtreeNodes(2).get(2), 1);
        expectEq(tree.getSubtreeLeaves(2).size(), 4);
        expectEq(tree.getSubtreeNodes(0).size(), 1);
        expectEq(tree.getSubtreeLeaves(0).get(0), 0);
        expectEq(tree.getSubtreeLeaves(0).get(1), 1);
        expectEq(tree.getSubtreeLeaves(1).get(0), 2);
    }

    @Test
    void leafParentIsTheNodeThatNamesTheLeaf()
    {
        // Action
        final DoomBspTree tree = new DoomBspTree(threeNodes());

        // Assert
        expectEq(tree.getLeafParent(0), 0);
        expectEq(tree.getLeafParent(1), 0);
        expectEq(tree.getLeafParent(3), 1);
        expectEq(tree.getLeafParent(4), DoomBspTree.NO_NODE);
    }
}

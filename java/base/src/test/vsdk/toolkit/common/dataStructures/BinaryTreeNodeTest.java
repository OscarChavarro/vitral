package vsdk.toolkit.common.dataStructures;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

class BinaryTreeNodeTest
{
    @Test
    void given_newNode_when_linked_then_childAndSiblingAreIndependent()
    {
        // 1. Arrange
        final BinaryTreeNode<String> node = new BinaryTreeNode<String>("node");
        final BinaryTreeNode<String> child = new BinaryTreeNode<String>("child");
        final BinaryTreeNode<String> sibling = new BinaryTreeNode<String>("sibling");
        final BinaryTreeNode<String> initialChild = node.getChild();
        final BinaryTreeNode<String> initialSibling = node.getSibling();

        // Action
        node.setChild(child);
        node.setSibling(sibling);
        node.setData("renamed");

        // Assert
        assertThat(initialChild).isNull();
        assertThat(initialSibling).isNull();
        assertThat(node.getChild()).isSameAs(child);
        assertThat(node.getSibling()).isSameAs(sibling);
        assertThat(node.getData()).isEqualTo("renamed");
        assertThat(child.getData()).isEqualTo("child");
    }
}

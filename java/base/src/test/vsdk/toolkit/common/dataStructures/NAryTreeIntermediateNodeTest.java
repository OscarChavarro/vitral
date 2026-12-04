package vsdk.toolkit.common.dataStructures;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

class NAryTreeIntermediateNodeTest
{
    @Test
    void given_child_when_replaceChild_then_itsPlaceIsTakenByASubtreeWithTheNewNode()
    {
        // 1. Arrange
        final _NAryTreeIntermediateNode<String> node = new _NAryTreeIntermediateNode<String>("root");
        final _NAryTreeLeafNode<String> first = new _NAryTreeLeafNode<String>("first");
        final _NAryTreeLeafNode<String> second = new _NAryTreeLeafNode<String>("second");
        final _NAryTreeLeafNode<String> added = new _NAryTreeLeafNode<String>("added");
        node.getChildren().add(first);
        node.getChildren().add(second);

        // Action
        final boolean isReplaced = node.replaceChild(first, added);

        // Assert
        assertThat(isReplaced).isTrue();
        assertThat(node.getChildren()).hasSize(2);
        assertThat(node.getChildren().get(1)).isSameAs(second);
        assertThat(node.getChildren().get(0)).isInstanceOf(_NAryTreeIntermediateNode.class);
        final _NAryTreeIntermediateNode<String> subtree =
            (_NAryTreeIntermediateNode<String>)node.getChildren().get(0);
        assertThat(subtree.getData()).isEqualTo("first");
        assertThat(subtree.getChildren()).containsExactly(added);
    }

    @Test
    void given_nodeThatIsNotAChild_when_replaceChild_then_nothingChanges()
    {
        // 1. Arrange
        final _NAryTreeIntermediateNode<String> node = new _NAryTreeIntermediateNode<String>("root");
        final _NAryTreeLeafNode<String> child = new _NAryTreeLeafNode<String>("child");
        node.getChildren().add(child);

        // Action
        // Same data but another node: children are compared by identity
        final boolean isReplaced = node.replaceChild(
            new _NAryTreeLeafNode<String>("child"), new _NAryTreeLeafNode<String>("added"));

        // Assert
        assertThat(isReplaced).isFalse();
        assertThat(node.getChildren()).containsExactly(child);
    }

    @Test
    void given_node_when_setData_then_onlyItsContentChanges()
    {
        // 1. Arrange
        final _NAryTreeIntermediateNode<String> node = new _NAryTreeIntermediateNode<String>("root");
        node.getChildren().add(new _NAryTreeLeafNode<String>("child"));

        // Action
        node.setData("renamed");

        // Assert
        assertThat(node.getData()).isEqualTo("renamed");
        assertThat(node.getChildren()).hasSize(1);
    }
}

package vsdk.toolkit.common.dataStructures;

import java.io.Serial;
import java.util.List;

import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.VSDKFatalException;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

class NAryTreeTest
{
    private NAryTree<String> tree;

    /**
    animal
      - bird
          . eagle
          . owl
      - mammal
          . cat
    */
    @BeforeEach
    void createTree()
    {
        tree = new NAryTree<String>("animal");
        tree.addChild("animal", "bird");
        tree.addChild("animal", "mammal");
        tree.addChild("bird", "eagle");
        tree.addChild("bird", "owl");
        tree.addChild("mammal", "cat");
    }

    private static List<String> childrenOf(_NAryTreeNode<String> node)
    {
        if ( node instanceof _NAryTreeIntermediateNode ) {
            return ((_NAryTreeIntermediateNode<String>)node).getChildren().stream()
                .map(_NAryTreeNode::getData).toList();
        }
        return List.of();
    }

    @Test
    void given_addedChildren_when_traversed_then_structureAndOrderAreKept()
    {
        // Action
        final _NAryTreeNode<String> root = tree.getRoot();

        // Assert
        assertThat(root.getData()).isEqualTo("animal");
        assertThat(childrenOf(root)).containsExactly("bird", "mammal");
        assertThat(childrenOf(tree.searchNodeByContent("bird"))).containsExactly("eagle", "owl");
        assertThat(childrenOf(tree.searchNodeByContent("mammal"))).containsExactly("cat");
        assertThat(childrenOf(tree.searchNodeByContent("owl"))).isEmpty();
    }

    @Test
    void given_parentWithChildren_when_addChild_then_itIsAppendedAndReported()
    {
        // Action
        final boolean isAdded = tree.addChild("bird", "duck");

        // Assert
        assertThat(isAdded).isTrue();
        assertThat(childrenOf(tree.searchNodeByContent("bird")))
            .containsExactly("eagle", "owl", "duck");
    }

    @Test
    void given_unknownParent_when_addChild_then_nothingIsAdded()
    {
        // Action
        final boolean isAdded = tree.addChild("fish", "shark");

        // Assert
        assertThat(isAdded).isFalse();
        assertThat(tree.searchNodeByContent("shark")).isNull();
    }

    @Test
    void given_emptyTree_when_searchedOrExtended_then_itStaysEmpty()
    {
        // 1. Arrange
        final NAryTree<String> empty = new NAryTree<String>();

        // Action
        final boolean isAdded = empty.addChild("animal", "bird");
        final _NAryTreeNode<String> found = empty.searchNodeByContent("animal");

        // Assert
        assertThat(isAdded).isFalse();
        assertThat(found).isNull();
        assertThat(empty.getRoot()).isNull();
    }

    @Test
    void given_otherRoot_when_setRoot_then_searchesUseTheNewTree()
    {
        // 1. Arrange
        final _NAryTreeIntermediateNode<String> root = new _NAryTreeIntermediateNode<String>("plant");
        root.getChildren().add(new _NAryTreeLeafNode<String>("moss"));

        // Action
        tree.setRoot(root);

        // Assert
        assertThat(tree.searchNodeByContent("moss")).isSameAs(root.getChildren().get(0));
        assertThat(tree.searchNodeByContent("animal")).isNull();
    }

    @Test
    void given_leafAtAnInnerLevel_when_addChild_then_itKeepsItsPlaceAndGetsTheChild()
    {
        // Action
        tree.addChild("cat", "kitten");
        tree.addChild("kitten", "toy");

        // Assert
        assertThat(childrenOf(tree.searchNodeByContent("mammal"))).containsExactly("cat");
        assertThat(childrenOf(tree.searchNodeByContent("cat"))).containsExactly("kitten");
        assertThat(childrenOf(tree.searchNodeByContent("kitten"))).containsExactly("toy");
        assertThat(childrenOf(tree.searchNodeByContent("bird"))).containsExactly("eagle", "owl");
    }

    /// A kind of node that the tree does not know
    private static final class ForeignNode extends _NAryTreeNode<String>
    {
        @Serial private static final long serialVersionUID = 20261204L;

        private ForeignNode()
        {
            super("foreign");
        }
    }

    @Test
    void given_corruptStructure_when_searched_then_fatalErrorIsRaised()
    {
        // 1. Arrange
        final NAryTree<String> withForeignNode = new NAryTree<String>();
        withForeignNode.setRoot(new ForeignNode());
        final _NAryTreeIntermediateNode<String> root =
            new _NAryTreeIntermediateNode<String>("root");
        root.getChildren().add(null);
        final NAryTree<String> withNullChild = new NAryTree<String>();
        withNullChild.setRoot(root);

        // Action / Assert
        assertThatThrownBy(() -> withForeignNode.searchNodeByContent("foreign"))
            .isInstanceOf(VSDKFatalException.class)
            .hasMessageContaining("ForeignNode");
        assertThatThrownBy(() -> withNullChild.addChild("missing", "new"))
            .isInstanceOf(VSDKFatalException.class)
            .hasMessageContaining("Null node");
    }

    @Test
    void given_leafParents_when_addChild_then_itIsReported()
    {
        // 1. Arrange
        final NAryTree<String> small = new NAryTree<String>("root");

        // Action
        final boolean isAddedToTheRoot = small.addChild("root", "child");
        final boolean isAddedToALeaf = small.addChild("child", "grandchild");

        // Assert
        assertThat(isAddedToTheRoot).isTrue();
        assertThat(isAddedToALeaf).isTrue();
        assertThat(childrenOf(small.getRoot())).containsExactly("child");
        assertThat(childrenOf(small.searchNodeByContent("child"))).containsExactly("grandchild");
    }
}

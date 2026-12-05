package vsdk.toolkit.gui.dialog.components;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

class DialogTreeNodeTest
{
    @Test
    void given_tree_when_addingNodes_then_keepsTheirLabelsIdentitiesAndChildren()
    {
        // 1. Arrange
        Object element = Integer.valueOf(7);
        DialogTreeNode root = new DialogTreeNode("Scene", null);
        DialogTreeNode group = new DialogTreeNode("Lights", null);
        root.add(group);

        // Action
        group.add(new DialogTreeNode("Light 1", element));

        // Assert
        assertThat(root.getChildren()).hasSize(1);
        DialogTreeNode light = root.getChildren().get(0).getChildren().get(0);
        assertThat(light.getLabel()).isEqualTo("Light 1");
        assertThat(light.getIdentity()).isSameAs(element);
        assertThat(root.getIdentity()).isNull();
        assertThat(group.toString()).isEqualTo("Lights");
        assertThatThrownBy(() -> root.getChildren().add(group))
            .isInstanceOf(UnsupportedOperationException.class);
    }
}

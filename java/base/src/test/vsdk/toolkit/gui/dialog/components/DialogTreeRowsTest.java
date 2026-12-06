package vsdk.toolkit.gui.dialog.components;

import java.util.HashSet;
import java.util.List;
import java.util.Set;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

/**
Exercises the rows of the tree views drawn by their hosts.
*/
class DialogTreeRowsTest
{
    @Test
    void given_partlyExpandedTree_when_flattened_then_rowsOfExpandedNodesOnly()
    {
        // 1. Arrange
        DialogTreeNode root = new DialogTreeNode("root", null);
        DialogTreeNode scene = new DialogTreeNode("scene", null);
        DialogTreeNode lights = new DialogTreeNode("lights", null);
        DialogTreeNode body = new DialogTreeNode("body", null);
        DialogTreeNode part = new DialogTreeNode("part", null);
        DialogTreeNode light = new DialogTreeNode("light", null);
        root.add(scene);
        root.add(lights);
        scene.add(body);
        body.add(part);
        lights.add(light);
        Set<DialogTreeNode> expanded = new HashSet<DialogTreeNode>();
        expanded.add(scene);
        expanded.add(body);

        // Action
        List<DialogTreeRows.Row> rows = DialogTreeRows.flatten(root, expanded);

        // Assert
        assertThat(rows).extracting(r -> r.getNode().getLabel())
            .containsExactly("scene", "body", "part", "lights");
        assertThat(rows).extracting(DialogTreeRows.Row::getDepth)
            .containsExactly(0, 1, 2, 0);
    }

    @Test
    void given_noRoot_when_flattened_then_noRows()
    {
        // 1. Arrange
        Set<DialogTreeNode> expanded = new HashSet<DialogTreeNode>();

        // Action
        List<DialogTreeRows.Row> rows = DialogTreeRows.flatten(null, expanded);

        // Assert
        assertThat(rows).isEmpty();
    }
}

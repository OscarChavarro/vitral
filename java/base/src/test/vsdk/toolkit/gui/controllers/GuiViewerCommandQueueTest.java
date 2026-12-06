package vsdk.toolkit.gui.controllers;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

/**
The commands that wait for the thread that draws a viewer.
*/
class GuiViewerCommandQueueTest
{
    @Test
    void given_pushedCommands_when_applied_then_theyRunInOrderOnce()
    {
        // 1. Arrange
        GuiViewerCommandQueue queue = new GuiViewerCommandQueue();
        RecordingGuiViewer viewer = new RecordingGuiViewer();
        queue.push(GuiViewerCommand.selectElement("md2.triangles[1]",
            "int[][]"));
        queue.push(GuiViewerCommand.unselectAllElements());
        queue.push(GuiViewerCommand.selectElement("md2.glCommands[2]",
            "Md2GlCommand"));

        // Action
        int applied = queue.applyPending(viewer);
        int appliedAgain = queue.applyPending(viewer);

        // Assert
        assertThat(applied).isEqualTo(3);
        assertThat(appliedAgain).isZero();
        assertThat(queue.isEmpty()).isTrue();
        assertThat(viewer.getCalls()).containsExactly(
            "select md2.triangles[1] int[][]", "unselect",
            "select md2.glCommands[2] Md2GlCommand");
    }
}

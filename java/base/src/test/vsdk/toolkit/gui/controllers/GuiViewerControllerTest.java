package vsdk.toolkit.gui.controllers;

import java.util.ArrayList;
import java.util.List;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatCode;

/**
The default commands of a viewer controller do nothing, and a viewer
overrides only the ones it understands.
*/
class GuiViewerControllerTest
{
    private static final class IgnoringViewer implements GuiViewerController
    {
    }

    private static final class RecordingViewer implements GuiViewerController
    {
        private final List<String> calls = new ArrayList<>();

        @Override
        public void selectElement(String elementName, String type)
        {
            calls.add("select " + elementName + " " + type);
        }

        public List<String> getCalls()
        {
            return calls;
        }
    }

    @Test
    void given_aViewerThatOverridesNothing_when_commandsArrive_then_theyAreIgnored()
    {
        // 1. Arrange
        IgnoringViewer viewer = new IgnoringViewer();

        // Action / Assert
        assertThatCode(() -> {
            viewer.selectElement("md2.glCommands.glCommand[5]",
                "Md2GlCommand");
            viewer.unselectAllElements();
        }).doesNotThrowAnyException();
    }

    @Test
    void given_aViewerThatOverridesSelect_when_commandsArrive_then_onlySelectIsHandled()
    {
        // 1. Arrange
        RecordingViewer viewer = new RecordingViewer();

        // Action
        viewer.selectElement("md2.triangles.triangle[66]", "int[][]");
        viewer.unselectAllElements();

        // Assert
        assertThat(viewer.getCalls())
            .containsExactly("select md2.triangles.triangle[66] int[][]");
    }
}

package vsdk.toolkit.gui.controllers;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

/**
The NDJSON lines of the commands of a host to a viewer, shared by every
port of Vitral.
*/
class GuiViewerCommandTest
{
    @Test
    void given_aSelectCommand_when_writtenAndRead_then_itIsTheSameCommand()
    {
        // 1. Arrange
        GuiViewerCommand command = GuiViewerCommand.selectElement(
            "md2.triangles.triangle[66]", "int[][]");

        // Action
        String line = command.toJson();
        GuiViewerCommand read = GuiViewerCommand.fromJson(line);

        // Assert
        assertThat(line).isEqualTo("{\"command\":\"selectElement\"," +
            "\"elementName\":\"md2.triangles.triangle[66]\"," +
            "\"type\":\"int[][]\"}");
        assertThat(read).isEqualTo(command);
        assertThat(read.getCommand())
            .isEqualTo(GuiViewerCommand.SELECT_ELEMENT);
        assertThat(read.getElementName())
            .isEqualTo("md2.triangles.triangle[66]");
        assertThat(read.getType()).isEqualTo("int[][]");
    }

    @Test
    void given_anUnselectCommand_when_writtenAndRead_then_itIsTheSameCommand()
    {
        // 1. Arrange
        GuiViewerCommand command = GuiViewerCommand.unselectAllElements();

        // Action
        String line = command.toJson();
        GuiViewerCommand read = GuiViewerCommand.fromJson(line);

        // Assert
        assertThat(line).isEqualTo("{\"command\":\"unselectAllElements\"}");
        assertThat(read).isEqualTo(command);
        assertThat(read.getCommand())
            .isEqualTo(GuiViewerCommand.UNSELECT_ALL_ELEMENTS);
        assertThat(read.getElementName()).isNull();
        assertThat(read.getType()).isNull();
    }

    @Test
    void given_malformedLines_when_read_then_theyGiveNull()
    {
        // 1. Arrange
        String[] lines = {
            "",
            "not json",
            "[\"selectElement\"]",
            "{\"command\":\"selectElement\"",
            "{\"elementName\":\"md2\",\"type\":\"Md2Mesh\"}",
            "{\"command\":\"zoom\"}",
            "{\"command\":5}",
            "{\"command\":\"selectElement\",\"type\":\"int[][]\"}",
            "{\"command\":\"selectElement\",\"elementName\":\"md2\"}",
            "{\"command\":\"selectElement\",\"elementName\":7,\"type\":\"x\"}"
        };

        for ( String line : lines ) {
            // Action
            GuiViewerCommand read = GuiViewerCommand.fromJson(line);

            // Assert
            assertThat(read).as(line).isNull();
        }
    }

    @Test
    void given_commands_when_appliedToAController_then_eachCallsItsMethod()
    {
        // 1. Arrange
        RecordingGuiViewer viewer = new RecordingGuiViewer();

        // Action
        GuiViewerCommand.selectElement("md2.glCommands[3]", "Md2GlCommand")
            .applyTo(viewer);
        GuiViewerCommand.unselectAllElements().applyTo(viewer);

        // Assert
        assertThat(viewer.getCalls()).containsExactly(
            "select md2.glCommands[3] Md2GlCommand", "unselect");
    }

    @Test
    void given_specialCharacters_when_writtenAndRead_then_theyAreEscaped()
    {
        // 1. Arrange
        GuiViewerCommand command = GuiViewerCommand.selectElement("a\"b\\c\nd\re\tf\037g", "x");

        // Action
        String line = command.toString();
        GuiViewerCommand read = GuiViewerCommand.fromJson(line);

        // Assert
        assertThat(line).isEqualTo("{\"command\":\"selectElement\"," +
            "\"elementName\":\"a\\\"b\\\\c\\nd\\re\\tf\\u001fg\"," +
            "\"type\":\"x\"}");
        assertThat(read).isEqualTo(command);
    }
}

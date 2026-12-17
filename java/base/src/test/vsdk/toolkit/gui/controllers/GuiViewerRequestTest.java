package vsdk.toolkit.gui.controllers;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

/**
The NDJSON lines of the requests of a viewer to its host, shared by every
port of Vitral.
*/
class GuiViewerRequestTest
{
    /** A listener that counts the requests it receives. */
    private static final class RecordingGuiViewerListener
        implements GuiViewerListener
    {
        private int unselectAllElementsRequestedCalls = 0;
        private String elementName = null;
        private String type = null;

        @Override
        public void unselectAllElementsRequested()
        {
            unselectAllElementsRequestedCalls++;
        }

        @Override
        public void selectElementRequested(String elementName, String type)
        {
            this.elementName = elementName;
            this.type = type;
        }
    }

    @Test
    void given_unselectAllElementsRequested_when_toJson_then_itsLine()
    {
        // 1. Arrange
        GuiViewerRequest request =
            GuiViewerRequest.unselectAllElementsRequested();

        // Action
        String line = request.toJson();

        // Assert
        assertThat(line)
            .isEqualTo("{\"request\":\"unselectAllElementsRequested\"}");
        assertThat(request.getRequest())
            .isEqualTo(GuiViewerRequest.UNSELECT_ALL_ELEMENTS_REQUESTED);
    }

    @Test
    void given_itsLine_when_fromJson_then_theSameRequest()
    {
        // 1. Arrange
        GuiViewerRequest request =
            GuiViewerRequest.unselectAllElementsRequested();
        String line = request.toJson();

        // Action
        GuiViewerRequest read = GuiViewerRequest.fromJson(line);
        GuiViewerRequest readWithLineEnd =
            GuiViewerRequest.fromJson(line + "\n");

        // Assert
        assertThat(read).isEqualTo(request);
        assertThat(read.getRequest())
            .isEqualTo(GuiViewerRequest.UNSELECT_ALL_ELEMENTS_REQUESTED);
        assertThat(readWithLineEnd).isEqualTo(request);
        assertThat(readWithLineEnd.getRequest())
            .isEqualTo(GuiViewerRequest.UNSELECT_ALL_ELEMENTS_REQUESTED);
    }

    @Test
    void given_malformedLines_when_fromJson_then_null()
    {
        // 1. Arrange
        String[] lines = {
            "not json",
            "[1]",
            "{}",
            "{\"request\":5}",
            "{\"request\":\"other\"}",
            "{\"request\":\"selectElementRequested\",\"type\":\"Vector2Di\"}",
            null
        };

        for ( String line : lines ) {
            // Action
            GuiViewerRequest read = GuiViewerRequest.fromJson(line);

            // Assert
            assertThat(read).as(String.valueOf(line)).isNull();
        }
    }

    @Test
    void given_request_when_appliedTo_then_theListenerIsCalled()
    {
        // 1. Arrange
        RecordingGuiViewerListener listener = new RecordingGuiViewerListener();

        // Action
        GuiViewerRequest.unselectAllElementsRequested().applyTo(listener);

        // Assert
        assertThat(listener.unselectAllElementsRequestedCalls).isEqualTo(1);
    }

    @Test
    void given_selectElementRequested_when_writtenReadAndApplied_then_theSameElement()
    {
        // 1. Arrange
        RecordingGuiViewerListener listener = new RecordingGuiViewerListener();
        GuiViewerRequest request = GuiViewerRequest.selectElementRequested(
            "wad.contents.E1M1.Geometry.vertices.vertex[7]", "Vector2Di");

        // Action
        String line = request.toJson();
        GuiViewerRequest read = GuiViewerRequest.fromJson(line);
        read.applyTo(listener);

        // Assert
        assertThat(line).isEqualTo("{\"request\":\"selectElementRequested\"," +
            "\"elementName\":\"wad.contents.E1M1.Geometry.vertices.vertex[7]\",\"type\":\"Vector2Di\"}");
        assertThat(read).isEqualTo(request);
        assertThat(listener.elementName).isEqualTo("wad.contents.E1M1.Geometry.vertices.vertex[7]");
        assertThat(listener.type).isEqualTo("Vector2Di");
        assertThat(listener.unselectAllElementsRequestedCalls).isZero();
    }
}

package vsdk.toolkit.gui.controllers;

import java.io.File;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatCode;
import static vsdk.toolkit.GTestAssertions.removeFile;
import static vsdk.toolkit.GTestAssertions.tempDir;

/**
The requests a viewer appends to an NDJSON file for its host.
*/
class GuiViewerRequestFileWriterTest
{
    private static String path(String name)
    {
        return tempDir() + "guiViewerRequests_" + name + "_" +
            Thread.currentThread().getId() + ".ndjson";
    }

    @Test
    void given_twoRequests_when_written_then_twoLinesAppended()
        throws IOException
    {
        // 1. Arrange
        String path = path("two");
        removeFile(path);
        GuiViewerRequestFileWriter writer =
            new GuiViewerRequestFileWriter(new File(path));
        String text;
        try {
            // Action
            writer.unselectAllElementsRequested();
            writer.unselectAllElementsRequested();
            text = Files.readString(new File(path).toPath(),
                StandardCharsets.UTF_8);
        }
        finally {
            removeFile(path);
        }

        // Assert
        String line = "{\"request\":\"unselectAllElementsRequested\"}";
        assertThat(text).isEqualTo(line + "\n" + line + "\n");
        for ( String written : text.split("\n") ) {
            assertThat(GuiViewerRequest.fromJson(written))
                .isEqualTo(GuiViewerRequest.unselectAllElementsRequested());
        }
    }

    @Test
    void given_folderThatDoesNotExist_when_written_then_noException()
    {
        // 1. Arrange
        File file = new File(tempDir() + "guiViewerRequestsMissingFolder_" +
            Thread.currentThread().getId() + "/requests.ndjson");
        GuiViewerRequestFileWriter writer = new GuiViewerRequestFileWriter(file);

        // Action and Assert
        assertThatCode(writer::unselectAllElementsRequested)
            .doesNotThrowAnyException();
        assertThat(file.exists()).isFalse();
    }
}

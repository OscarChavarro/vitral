package vsdk.toolkit.gui.controllers;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;
import static vsdk.toolkit.GTestAssertions.removeFile;
import static vsdk.toolkit.GTestAssertions.tempDir;

/**
The commands a host appends to an NDJSON file.
*/
class GuiViewerCommandFilePollerTest
{
    private static String path(String name)
    {
        return tempDir() + "guiViewerCommands_" + name + "_" +
            Thread.currentThread().getId() + ".ndjson";
    }

    private static void append(String path, String text) throws IOException
    {
        try ( FileOutputStream out = new FileOutputStream(path, true) ) {
            out.write(text.getBytes(StandardCharsets.UTF_8));
        }
    }

    @Test
    void given_completeLines_when_polled_then_theirCommandsArePushedInOrder()
        throws IOException
    {
        // 1. Arrange
        String path = path("complete");
        removeFile(path);
        GuiViewerCommandQueue queue = new GuiViewerCommandQueue();
        RecordingGuiViewer viewer = new RecordingGuiViewer();
        GuiViewerCommandFilePoller poller =
            new GuiViewerCommandFilePoller(new File(path));
        int beforeTheFile;
        int pushed;
        try {
            beforeTheFile = poller.poll(queue);
            append(path, GuiViewerCommand.selectElement(
                "md2.triangles.triangle[66]", "int[][]").toJson() + "\n" +
                "not a command\n" +
                GuiViewerCommand.unselectAllElements().toJson() + "\n");

            // Action
            pushed = poller.poll(queue);
        }
        finally {
            removeFile(path);
        }

        // Assert
        assertThat(beforeTheFile).isZero();
        assertThat(pushed).isEqualTo(2);
        assertThat(queue.applyPending(viewer)).isEqualTo(2);
        assertThat(viewer.getCalls()).containsExactly(
            "select md2.triangles.triangle[66] int[][]", "unselect");
    }

    @Test
    void given_aPartialLastLine_when_polled_then_itWaitsForTheNextPoll()
        throws IOException
    {
        // 1. Arrange
        String path = path("partial");
        removeFile(path);
        String line = GuiViewerCommand.selectElement("md2.glCommands[5]",
            "Md2GlCommand").toJson();
        GuiViewerCommandQueue queue = new GuiViewerCommandQueue();
        RecordingGuiViewer viewer = new RecordingGuiViewer();
        GuiViewerCommandFilePoller poller =
            new GuiViewerCommandFilePoller(new File(path));
        int first;
        int second;
        try {
            append(path, GuiViewerCommand.unselectAllElements().toJson() +
                "\n" + line.substring(0, 20));

            // Action
            first = poller.poll(queue);
            append(path, line.substring(20) + "\n");
            second = poller.poll(queue);
        }
        finally {
            removeFile(path);
        }

        // Assert
        assertThat(first).isEqualTo(1);
        assertThat(second).isEqualTo(1);
        assertThat(queue.applyPending(viewer)).isEqualTo(2);
        assertThat(viewer.getCalls()).containsExactly("unselect",
            "select md2.glCommands[5] Md2GlCommand");
    }
}

package vsdk.toolkit.common.logging;

import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;

import static org.assertj.core.api.Assertions.assertThat;

class LogFileTest
{
    @TempDir
    Path folder;

    @Test
    void given_fileName_when_written_then_theFileHoldsThePiecesInOrder() throws IOException
    {
        // 1. Arrange
        final Path file = folder.resolve("net.log");
        final LogFile log = new LogFile();

        // Action
        final boolean opened = log.open(file.toString());
        log.write("first ");
        log.write("");
        log.write("line\n");
        log.write("árbol\n");
        log.close();

        // Assert
        assertThat(opened).isTrue();
        assertThat(log.isOpen()).isFalse();
        assertThat(Files.readString(file, StandardCharsets.UTF_8)).isEqualTo("first line\nárbol\n");
    }

    @Test
    void given_existingFile_when_opened_then_itIsTruncated() throws IOException
    {
        // 1. Arrange
        final Path file = folder.resolve("debug0.txt");
        Files.writeString(file, "old contents");
        final LogFile log = new LogFile();

        // Action
        log.open(file.toString());
        log.close();

        // Assert
        assertThat(Files.size(file)).isZero();
    }

    @Test
    void given_missingFolder_when_opened_then_itIsNotOpen()
    {
        // 1. Arrange
        final LogFile log = new LogFile();

        // Action
        final boolean opened = log.open(folder.resolve("missing").resolve("net.log").toString());
        log.write("lost");

        // Assert
        assertThat(opened).isFalse();
        assertThat(log.isOpen()).isFalse();
    }

    @Test
    void given_stream_when_writtenAndClosed_then_itGetsTheTextAndIsClosed()
    {
        // 1. Arrange
        final boolean[] closed = {false};
        final ByteArrayOutputStream bytes = new ByteArrayOutputStream() {
            @Override
            public void close()
            {
                closed[0] = true;
            }
        };
        final LogFile log = new LogFile();

        // Action
        final boolean opened = log.open(bytes);
        log.write("to the stream");
        log.close();
        log.write(" after closing");

        // Assert
        assertThat(opened).isTrue();
        assertThat(bytes.toString(StandardCharsets.UTF_8)).isEqualTo("to the stream");
        assertThat(closed[0]).isTrue();
    }

    @Test
    void given_failingStream_when_written_then_theLogClosesItself()
    {
        // 1. Arrange
        final OutputStream failing = new OutputStream() {
            @Override
            public void write(int value) throws IOException
            {
                throw new IOException("disk full");
            }
        };
        final LogFile log = new LogFile();
        log.open(failing);

        // Action
        log.write("lost");

        // Assert
        assertThat(log.isOpen()).isFalse();
    }

    @Test
    void given_nullStream_when_opened_then_itIsNotOpen()
    {
        // Action
        final boolean opened = new LogFile().open((OutputStream)null);

        // Assert
        assertThat(opened).isFalse();
    }
}

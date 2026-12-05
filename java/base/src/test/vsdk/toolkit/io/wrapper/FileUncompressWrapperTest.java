package vsdk.toolkit.io.wrapper;

import java.io.InputStream;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;

import static org.assertj.core.api.Assertions.assertThat;

/**
Files written and read through the compression programs, the commands of the
pipes and directly. The programs are the ones of a POSIX system (gzip and
bzip2).
*/
class FileUncompressWrapperTest
{
    private static final String TEXT = "first line\nsecond line\n";

    private static void write(OutputStream stream, String text) throws Exception
    {
        stream.write(text.getBytes(StandardCharsets.UTF_8));
    }

    private static String readAll(InputStream stream) throws Exception
    {
        return new String(stream.readAllBytes(), StandardCharsets.UTF_8);
    }

    @Test
    void given_compressedFileNames_when_writingAndReadingThem_then_passThroughTheirPrograms(
        @TempDir Path temporary)
        throws Exception
    {
        // 1. Arrange
        // Names with spaces and quotes are quoted for the shell
        String[] names = {"plain text's.gz", "text.bz2"};
        byte[][] magics = {{(byte)0x1f, (byte)0x8b}, {'B', 'Z'}};

        for ( int i = 0; i < names.length; i++ ) {
            String name = temporary.resolve(names[i]).toString();
            int[] writePipe = {-1};
            int[] readPipe = {-1};

            // Action
            OutputStream output = FileUncompressWrapper.openOutputStreamCompressWrapper(name, writePipe);
            write(output, TEXT);
            FileUncompressWrapper.closeOutputStream(output);
            InputStream input = FileUncompressWrapper.openInputStreamCompressWrapper(name, readPipe);
            String read = readAll(input);
            FileUncompressWrapper.closeInputStream(input);

            // Assert
            assertThat(writePipe[0]).isEqualTo(1);
            assertThat(readPipe[0]).isEqualTo(1);
            assertThat(Files.readAllBytes(Path.of(name))).startsWith(magics[i]);
            assertThat(read).isEqualTo(TEXT);
        }
    }

    @Test
    void given_plainFileName_when_writingAndReadingIt_then_isNotAPipe(
        @TempDir Path temporary)
        throws Exception
    {
        // 1. Arrange
        String name = temporary.resolve("text.txt").toString();
        int[] writePipe = {-1};
        int[] readPipe = {-1};

        // Action
        OutputStream output = FileUncompressWrapper.openOutputStreamCompressWrapper(name, writePipe);
        write(output, TEXT);
        FileUncompressWrapper.closeOutputStream(output);
        InputStream input = FileUncompressWrapper.openInputStreamCompressWrapper(name, readPipe);
        String read = readAll(input);
        FileUncompressWrapper.closeInputStream(input);

        // Assert
        assertThat(writePipe[0]).isZero();
        assertThat(readPipe[0]).isZero();
        assertThat(Files.readString(Path.of(name))).isEqualTo(TEXT);
        assertThat(read).isEqualTo(TEXT);
    }

    @Test
    void given_commandNames_when_writingAndReadingThem_then_passThroughTheCommands(
        @TempDir Path temporary)
        throws Exception
    {
        // 1. Arrange
        Path file = temporary.resolve("copy.txt");
        int[] writePipe = {-1};
        int[] readPipe = {-1};

        // Action
        OutputStream output = FileUncompressWrapper.openOutputStreamCompressWrapper(
            "|cat > '" + file + "'", writePipe);
        write(output, TEXT);
        FileUncompressWrapper.closeOutputStream(output);
        InputStream input = FileUncompressWrapper.openInputStreamCompressWrapper(
            "|tr a-z A-Z < '" + file + "'", readPipe);
        String read = readAll(input);
        FileUncompressWrapper.closeInputStream(input);

        // Assert
        assertThat(writePipe[0]).isEqualTo(1);
        assertThat(readPipe[0]).isEqualTo(1);
        assertThat(Files.readString(file)).isEqualTo(TEXT);
        assertThat(read).isEqualTo("FIRST LINE\nSECOND LINE\n");
    }

    @Test
    void given_namesThatCanNotBeOpened_when_openingThem_then_giveNoStream(
        @TempDir Path temporary)
    {
        // 1. Arrange
        String[] names = {null, "", temporary + "/", temporary.toString(),
                          temporary.resolve("missing.txt").toString()};
        int[] isPipe = {-1};

        for ( int i = 0; i < names.length; i++ ) {
            // Action
            InputStream input = FileUncompressWrapper.openInputStreamCompressWrapper(names[i], isPipe);

            // Assert
            assertThat(input).as("reading %s", names[i]).isNull();
            assertThat(isPipe[0]).isZero();

            // The missing file is created
            if ( i < 4 ) {
                // Action
                OutputStream output = FileUncompressWrapper.openOutputStreamCompressWrapper(names[i], isPipe);

                // Assert
                assertThat(output).as("writing %s", names[i]).isNull();
                assertThat(isPipe[0]).isZero();
            }
        }
        FileUncompressWrapper.closeInputStream(null);
        FileUncompressWrapper.closeOutputStream(null);
    }

    @Test
    void given_pipesWithoutCommand_when_usingThem_then_areClosedAndIgnoreTheirUse()
    {
        // 1. Arrange
        PipeInputStream input = new PipeInputStream(null);
        PipeOutputStream output = new PipeOutputStream("");
        byte[] buffer = new byte[4];

        // Action
        output.write(1);
        output.write(buffer, 0, 4);
        output.flush();
        output.dispose();
        int value = input.read();
        int count = input.read(buffer, 0, 4);
        input.dispose();

        // Assert
        assertThat(input.isOpen()).isFalse();
        assertThat(output.isOpen()).isFalse();
        assertThat(value).isEqualTo(-1);
        assertThat(count).isEqualTo(-1);
    }

    @Test
    void given_pipes_when_usingThemWithNullBuffersOrNegativeRanges_then_readAndWriteNothing(
        @TempDir Path temporary)
        throws Exception
    {
        // 1. Arrange
        Path file = temporary.resolve("bytes");
        PipeOutputStream output = new PipeOutputStream("cat > '" + file + "'");
        PipeInputStream input = new PipeInputStream("printf abc");
        byte[] buffer = new byte[4];

        // Action
        output.write(null, 0, 1);
        output.write(buffer, -1, 2);
        output.write(buffer, 0, 0);
        output.write('x');
        output.close();
        int nullCount = input.read(null, 0, 1);
        int negativeCount = input.read(buffer, 0, -1);
        int emptyCount = input.read(buffer, 0, 0);
        int first = input.read();
        int count = input.read(buffer, 0, 4);
        input.close();

        // Assert
        assertThat(Files.readString(file)).isEqualTo("x");
        assertThat(nullCount).isEqualTo(-1);
        assertThat(negativeCount).isEqualTo(-1);
        assertThat(emptyCount).isZero();
        assertThat(first).isEqualTo('a');
        assertThat(count).isEqualTo(2);
        assertThat(buffer).startsWith('b', 'c');
    }
}

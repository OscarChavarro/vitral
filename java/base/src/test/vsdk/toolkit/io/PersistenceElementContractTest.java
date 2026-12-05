package vsdk.toolkit.io;

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.EOFException;
import java.io.File;
import java.io.IOException;
import java.nio.file.Path;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

/**
The instance operations of `PersistenceElement`, on the sources of
`FilePersistenceElement`: a file, a memory buffer and plain streams.
*/
class PersistenceElementContractTest
{
    private static void writeSample(PersistenceElement out) throws IOException
    {
        out.writeInt8(-2);
        out.writeInt16LE(0x1234);
        out.writeInt16BE(0x1234);
        out.writeInt32LE(0x12345678);
        out.writeInt32BE(0x12345678);
        out.writeInt64LE(0x0102030405060708L);
        out.writeInt64BE(0x0102030405060708L);
        out.writeFloat32LE(1.5f);
        out.writeFloat32BE(-2.0f);
        out.writeFloat64LE(0.1);
        out.writeFloat64BE(-0.25);
        out.writeBoolean(true);
        out.writeAsciiString("name");
        out.writeUtf8Line("ñandú");
    }

    private static void assertSample(PersistenceElement in) throws IOException
    {
        assertThat(in.readInt8()).isEqualTo(-2);
        assertThat(in.readUInt16LE()).isEqualTo(0x1234);
        assertThat(in.readInt16BE()).isEqualTo(0x1234);
        assertThat(in.readInt32LE()).isEqualTo(0x12345678);
        assertThat(in.readUInt32BE()).isEqualTo(0x12345678L);
        assertThat(in.readInt64LE()).isEqualTo(0x0102030405060708L);
        assertThat(in.readInt64BE()).isEqualTo(0x0102030405060708L);
        assertThat(in.readFloat32LE()).isEqualTo(1.5f);
        assertThat(in.readFloat32BE()).isEqualTo(-2.0f);
        assertThat(in.readFloat64LE()).isEqualTo(0.1);
        assertThat(in.readFloat64BE()).isEqualTo(-0.25);
        assertThat(in.readBoolean()).isTrue();
        assertThat(in.readAsciiString()).isEqualTo("name");
        assertThat(in.readUtf8Line()).isEqualTo("ñandú");
    }

    private static final int SAMPLE_SIZE =
        1 + 2 + 2 + 4 + 4 + 8 + 8 + 4 + 4 + 8 + 8 + 1 + 5 + 8;

    @Test
    void given_aFile_when_writingAndReadingTheSample_then_readsItBackAndSeeks(
        @TempDir Path folder) throws Exception
    {
        // 1. Arrange
        File fd = folder.resolve("sample.bin").toFile();
        try ( PersistenceElement out = new FilePersistenceElement(fd,
            FilePersistenceElement.Mode.WRITE) ) {
            writeSample(out);

            // Assert
            assertThat(out.position()).isEqualTo(SAMPLE_SIZE);
        }

        // Action
        try ( PersistenceElement in = new FilePersistenceElement(fd) ) {

            // Assert
            assertThat(in.isSeekable()).isTrue();
            assertThat(in.length()).isEqualTo(SAMPLE_SIZE);
            assertSample(in);
            assertThat(in.position()).isEqualTo(SAMPLE_SIZE);
            in.seek(1);
            assertThat(in.readInt16LE()).isEqualTo(0x1234);
            in.skip(2);
            assertThat(in.readInt32LE()).isEqualTo(0x12345678);
            assertThat(in.position()).isEqualTo(9);
        }
    }

    @Test
    void given_streams_when_writingAndReadingTheSample_then_countPositions()
        throws Exception
    {
        // 1. Arrange
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        try ( PersistenceElement out = new FilePersistenceElement(bytes) ) {
            writeSample(out);
        }

        // Action
        try ( PersistenceElement in = new FilePersistenceElement(
            new ByteArrayInputStream(bytes.toByteArray())) ) {

            // Assert
            assertThat(in.isSeekable()).isFalse();
            assertThat(in.length()).isEqualTo(-1);
            in.skip(1);
            assertThat(in.position()).isEqualTo(1);
            assertThatThrownBy(() -> in.seek(0)).isInstanceOf(IOException.class);
        }
        try ( PersistenceElement in = FilePersistenceElement.ofBytes(
            bytes.toByteArray()) ) {
            assertThat(in.isSeekable()).isTrue();
            assertSample(in);
        }
    }

    @Test
    void given_shortData_when_readingPastTheirEnd_then_throwEOFException()
        throws Exception
    {
        // 1. Arrange
        PersistenceElement in = FilePersistenceElement.ofBytes(
            new byte[] {1, 2, 3});

        // Action / Assert
        assertThatThrownBy(in::readInt32LE).isInstanceOf(EOFException.class);
        in.seek(2);
        assertThatThrownBy(() -> in.skip(5)).isInstanceOf(EOFException.class);
        assertThat(in.position()).isEqualTo(3);
        assertThatThrownBy(() -> in.seek(4)).isInstanceOf(EOFException.class);
    }

    @Test
    void given_paddedNames_when_readingFixedSizeStrings_then_dropThePadding()
        throws Exception
    {
        // 1. Arrange
        PersistenceElement in = FilePersistenceElement.ofBytes(new byte[] {
            's', 't', 'a', 'n', 'd', 0, 0, 0, 'r', 'u', 'n', '\r', '\n',
            'a', ',', 'b'});

        // Action / Assert
        assertThat(in.readFixedSizeAsciiString(8)).isEqualTo("stand");
        assertThat(in.readAsciiLine()).isEqualTo("run");
        assertThat(in.readAsciiToken(new byte[] {','})).isEqualTo("a");
        assertThat(in.position()).isEqualTo(15);
    }

    @Test
    void given_theFileElement_when_usingLabels_then_ignoresThem()
        throws Exception
    {
        // 1. Arrange
        PersistenceElement in = FilePersistenceElement.ofBytes(new byte[4]);

        // Action
        PersistenceLabel label = in.startLabel(Object.class, "value");
        in.readInt32LE();
        in.endLabel(label);

        // Assert
        assertThat(label).isSameAs(PersistenceLabel.NONE);
        assertThat(in.position()).isEqualTo(4);
    }
}

//===========================================================================
//= EOF                                                                     =
//===========================================================================

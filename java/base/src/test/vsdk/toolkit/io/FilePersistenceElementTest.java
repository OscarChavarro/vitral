package vsdk.toolkit.io;

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.EOFException;
import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

/**
Numbers and texts written and read in their binary encodings, and the file
system helpers.
*/
class FilePersistenceElementTest
{
    private static byte[] bytes(int... values)
    {
        byte[] out = new byte[values.length];
        for ( int i = 0; i < values.length; i++ ) {
            out[i] = (byte)values[i];
        }
        return out;
    }

    @Test
    void given_numbers_when_writingThemInBothByteOrders_then_haveTheirBytesAndAreReadBack()
        throws Exception
    {
        // 1. Arrange
        ByteArrayOutputStream os = new ByteArrayOutputStream();

        // Action
        FilePersistenceElement.writeSignedShortLE(os, 0x1234);
        FilePersistenceElement.writeSignedShortBE(os, 0x1234);
        FilePersistenceElement.writeInt32LE(os, 0x12345678);
        FilePersistenceElement.writeLongBE(os, 0x01020304);
        FilePersistenceElement.writeFloatLE(os, 1.5f);
        FilePersistenceElement.writeFloatBE(os, -2.0f);
        FilePersistenceElement.writeInt64LE(os, 0x0102030405060708L);
        FilePersistenceElement.writeDoubleLE(os, 0.1);
        FilePersistenceElement.writeBool(os, true);
        FilePersistenceElement.writeByte(os, (byte)0x80);

        // Assert
        assertThat(os.toByteArray()).containsExactly(bytes(
            0x34, 0x12, 0x12, 0x34,
            0x78, 0x56, 0x34, 0x12, 0x01, 0x02, 0x03, 0x04,
            0x00, 0x00, 0xc0, 0x3f, 0xc0, 0x00, 0x00, 0x00,
            0x08, 0x07, 0x06, 0x05, 0x04, 0x03, 0x02, 0x01,
            0x9a, 0x99, 0x99, 0x99, 0x99, 0x99, 0xb9, 0x3f,
            0x01, 0x80));

        // Action
        ByteArrayInputStream is = new ByteArrayInputStream(os.toByteArray());

        // Assert
        assertThat(FilePersistenceElement.readSignedShortLE(is)).isEqualTo(0x1234);
        assertThat(FilePersistenceElement.readSignedShortBE(is)).isEqualTo(0x1234);
        assertThat(FilePersistenceElement.readLongLE(is)).isEqualTo(0x12345678L);
        assertThat(FilePersistenceElement.readLongBE(is)).isEqualTo(0x01020304L);
        assertThat(FilePersistenceElement.readFloatLE(is)).isEqualTo(1.5f);
        assertThat(FilePersistenceElement.readFloatBE(is)).isEqualTo(-2.0f);
        assertThat(FilePersistenceElement.readLongLE(is)).isEqualTo(0x05060708L);
        assertThat(FilePersistenceElement.readLongLE(is)).isEqualTo(0x01020304L);
        assertThat(FilePersistenceElement.readDoubleLE(is)).isEqualTo(0.1);
        assertThat(FilePersistenceElement.readByteUnsignedInt(is)).isEqualTo(1);
        assertThat(FilePersistenceElement.readByteInt(is)).isEqualTo(-128);
    }

    @Test
    void given_bytesOfNumbers_when_convertingThem_then_giveTheNumbersInEachByteOrder()
        throws Exception
    {
        // 1. Arrange
        byte[] floatBE = bytes(0x3f, 0x80, 0x00, 0x00);
        byte[] floatLE = bytes(0x00, 0x00, 0x80, 0x3f);
        byte[] doubleBE = bytes(0x3f, 0xf0, 0, 0, 0, 0, 0, 0);
        byte[] doubleLE = bytes(0, 0, 0, 0, 0, 0, 0xf0, 0x3f);
        byte[] integers = bytes(0x01, 0x02, 0x03, 0x04);
        byte[] written = new byte[8];

        // Action
        FilePersistenceElement.float2byteArrayBE(written, 0, 1.0f);
        FilePersistenceElement.float2byteArrayLE(written, 4, 1.0f);

        // Assert
        assertThat(FilePersistenceElement.byteArray2floatBE(floatBE, 0)).isEqualTo(1.0f);
        assertThat(FilePersistenceElement.byteArray2floatLE(floatLE, 0)).isEqualTo(1.0f);
        assertThat(FilePersistenceElement.byteArray2doubleBE(doubleBE, 0)).isEqualTo(1.0);
        assertThat(FilePersistenceElement.byteArray2doubleLE(doubleLE, 0)).isEqualTo(1.0);
        assertThat(FilePersistenceElement.byteArray2longBE(integers, 0)).isEqualTo(0x01020304L);
        assertThat(FilePersistenceElement.byteArray2longLE(integers, 0)).isEqualTo(0x04030201L);
        assertThat(FilePersistenceElement.byteArray2signedShortBE(integers, 1)).isEqualTo(0x0203);
        assertThat(FilePersistenceElement.byteArray2signedShortLE(integers, 1)).isEqualTo(0x0302);
        assertThat(FilePersistenceElement.readDoubleBE(new ByteArrayInputStream(doubleBE))).isEqualTo(1.0);
        assertThat(written).containsExactly(bytes(0x3f, 0x80, 0, 0, 0, 0, 0x80, 0x3f));

        // Action
        FilePersistenceElement.signedShort2byteArrayBE(written, 0, 0x0102);
        FilePersistenceElement.signedShort2byteArrayLE(written, 2, 0x0102);

        // Assert
        assertThat(written).startsWith(bytes(0x01, 0x02, 0x02, 0x01));
    }

    @Test
    void given_textLines_when_readingThem_then_dropTheirEndsAndKeepTheLastLineWithoutEnd()
        throws Exception
    {
        // 1. Arrange
        ByteArrayInputStream is = new ByteArrayInputStream(
            bytes('f', 'i', 'r', 's', 't', '\r', '\n', '\n',
                  'l', 'a', 's', 't', ' ', 0xe9));

        // Action
        String first = FilePersistenceElement.readAsciiLine(is);
        String empty = FilePersistenceElement.readAsciiLine(is);
        String last = FilePersistenceElement.readAsciiLine(is);

        // Assert
        assertThat(first).isEqualTo("first");
        assertThat(empty).isEmpty();
        assertThat(last).isEqualTo("last é");
    }

    @Test
    void given_streamAtItsEnd_when_readingALine_then_throwsEOFException()
    {
        // 1. Arrange
        ByteArrayInputStream is = new ByteArrayInputStream(new byte[0]);

        // Action + Assert
        assertThatThrownBy(() -> FilePersistenceElement.readAsciiLine(is))
            .isInstanceOf(EOFException.class);
        assertThatThrownBy(() -> FilePersistenceElement.readUtf8Line(is))
            .isInstanceOf(EOFException.class);
    }

    @Test
    void given_writtenTexts_when_readingThem_then_haveTheirCharacters()
        throws Exception
    {
        // 1. Arrange
        ByteArrayOutputStream os = new ByteArrayOutputStream();
        FilePersistenceElement.writeUtf8Line(os, "año 5€");
        FilePersistenceElement.writeUtf8String(os, "ñandú");
        FilePersistenceElement.writeAsciiString(os, "abc");
        FilePersistenceElement.writeAsciiLine(os, null);
        FilePersistenceElement.writeUtf8Line(os, null);
        os.write(bytes(0xc3, 0xa9, 't', 0xc3, 0xa9));
        ByteArrayInputStream is = new ByteArrayInputStream(os.toByteArray());

        // Action
        String utf8Line = FilePersistenceElement.readUtf8Line(is);
        String utf8String = FilePersistenceElement.readUtf8String(is);
        String asciiString = FilePersistenceElement.readAsciiString(is);
        String emptyAsciiLine = FilePersistenceElement.readAsciiLine(is);
        String emptyUtf8Line = FilePersistenceElement.readUtf8Line(is);
        String lastUtf8Line = FilePersistenceElement.readUtf8Line(is);

        // Assert
        assertThat(utf8Line).isEqualTo("año 5€");
        assertThat(utf8String).isEqualTo("ñandú");
        assertThat(asciiString).isEqualTo("abc");
        assertThat(emptyAsciiLine).isEmpty();
        assertThat(emptyUtf8Line).isEmpty();
        assertThat(lastUtf8Line).isEqualTo("été");
    }

    @Test
    void given_stringWithoutItsNullCharacter_when_readingIt_then_throwsEOFException()
    {
        // 1. Arrange
        byte[] text = "abc".getBytes(StandardCharsets.UTF_8);

        // Action + Assert
        assertThatThrownBy(() -> FilePersistenceElement.readAsciiString(
            new ByteArrayInputStream(text))).isInstanceOf(EOFException.class);
        assertThatThrownBy(() -> FilePersistenceElement.readUtf8String(
            new ByteArrayInputStream(text))).isInstanceOf(EOFException.class);
    }

    @Test
    void given_bytePairs_when_buildingUtf8Characters_then_onlyTwoByteEncodingsGiveOne()
    {
        // 1. Arrange
        byte[] enye = bytes(0xc3, 0xb1);
        byte[] euroStart = bytes(0xe2, 0x82);
        byte[] ascii = bytes('a', 'b');

        // Action
        String fromEnye = FilePersistenceElement.buildUtf8Char(enye);
        String fromEuroStart = FilePersistenceElement.buildUtf8Char(euroStart);
        String fromAscii = FilePersistenceElement.buildUtf8Char(ascii);

        // Assert
        assertThat(fromEnye).isEqualTo("ñ");
        assertThat(fromEuroStart).isNull();
        assertThat(fromAscii).isNull();
    }

    @Test
    void given_separatedTokens_when_readingThem_then_stopAtEachSeparatorNullCharacterAndEnd()
    {
        // 1. Arrange
        ByteArrayInputStream is = new ByteArrayInputStream(
            bytes('a', 'b', ' ', 'c', ';', 0xe9, ',', ',', 'e', 0, 'f'));
        byte[] separators = bytes(' ', ',', ';');

        // Action
        // The ';' is out of the first two separators
        String first = FilePersistenceElement.readAsciiToken(is, separators, 1);
        String second = FilePersistenceElement.readAsciiToken(is, separators, 2);
        String empty = FilePersistenceElement.readAsciiToken(is, separators, 2);
        String beforeNull = FilePersistenceElement.readAsciiToken(is, separators, 2);
        String last = FilePersistenceElement.readAsciiToken(is, separators, 2);

        // Assert
        assertThat(first).isEqualTo("ab");
        assertThat(second).isEqualTo("c;é");
        assertThat(empty).isEmpty();
        assertThat(beforeNull).isEqualTo("e");
        assertThat(last).isEqualTo("f");
    }

    @Test
    void given_separatedTokens_when_readingThemWithAllSeparators_then_throwsEOFExceptionAtTheEnd()
        throws Exception
    {
        // 1. Arrange
        ByteArrayInputStream is = new ByteArrayInputStream(
            bytes('g', 'h', '\t', 0xe9));
        byte[] separators = bytes(' ', '\t');

        // Action
        String first = FilePersistenceElement.readAsciiToken(is, separators);

        // Assert
        assertThat(first).isEqualTo("gh");
        assertThatThrownBy(() -> FilePersistenceElement.readAsciiToken(is, separators))
            .isInstanceOf(EOFException.class);
    }

    // Strings of fixed size: `size` bytes and one more that is skipped

    @Test
    void given_fixedSizeStrings_when_readingThem_then_readTheirSizeAndOneMoreByte()
        throws Exception
    {
        // 1. Arrange
        ByteArrayInputStream is = new ByteArrayInputStream(
            bytes('w', 'h', 'e', 'e', 'l', 0, 'a', 'b', 0, 0, 7, 42));

        // Action
        String wheel = FilePersistenceElement.readAsciiFixedSizeString(is, 5);
        // Padded with null characters
        String padded = FilePersistenceElement.readAsciiFixedSizeString(is, 4);
        String withoutSize = FilePersistenceElement.readAsciiFixedSizeString(is, 0);

        // Assert
        assertThat(wheel).isEqualTo("wheel");
        assertThat(padded).isEqualTo("ab\0\0");
        assertThat(withoutSize).isEmpty();
        assertThat(is.read()).isEqualTo(42);
    }

    @Test
    void given_fileNames_when_extractingTheirExtensions_then_giveTheTextAfterTheirLastDot()
    {
        // 1. Arrange
        File archive = new File("dir.d/scene.tar.gz");
        File image = new File("image.PNG");
        File withoutDot = new File("README");

        // Action
        String archiveExtension = FilePersistenceElement.extractExtensionFromFile(archive);
        String imageExtension = FilePersistenceElement.extractExtensionFromFile(image);
        String withoutDotExtension = FilePersistenceElement.extractExtensionFromFile(withoutDot);

        // Assert
        assertThat(archiveExtension).isEqualTo("gz");
        assertThat(imageExtension).isEqualTo("PNG");
        assertThat(withoutDotExtension).isEqualTo("README");
    }

    @Test
    void given_directoryNames_when_checkingThem_then_createTheMissingOnesAndRejectFiles(
        @TempDir Path temporary)
        throws Exception
    {
        // 1. Arrange
        Path missing = temporary.resolve("a").resolve("b");
        Path file = Files.writeString(temporary.resolve("file"), "x");

        // Action
        boolean missingAccepted = FilePersistenceElement.checkDirectory(missing.toString());
        boolean existingAccepted = FilePersistenceElement.checkDirectory(temporary.toString());
        boolean fileAccepted = FilePersistenceElement.checkDirectory(file.toString());
        boolean emptyAccepted = FilePersistenceElement.checkDirectory("");

        // Assert
        assertThat(missingAccepted).isTrue();
        assertThat(Files.isDirectory(missing)).isTrue();
        assertThat(existingAccepted).isTrue();
        assertThat(fileAccepted).isFalse();
        assertThat(emptyAccepted).isFalse();
    }

    @Test
    void given_libraryPath_when_verifyingLibraries_then_findOnlyTheFilesInIt(
        @TempDir Path temporary)
        throws Exception
    {
        // 1. Arrange
        Path directory = Files.createDirectory(temporary.resolve("lib"));
        Files.writeString(directory.resolve(
            System.mapLibraryName("vtest")), "x");
        String previous = System.getProperty("java.library.path");
        System.setProperty("java.library.path",
            temporary + File.pathSeparator + directory);

        // Action
        boolean present;
        boolean missing;
        try {
            present = FilePersistenceElement.verifyLibrary("vtest");
            missing = FilePersistenceElement.verifyLibrary("vmiss");
        }
        finally {
            System.setProperty("java.library.path", previous);
        }

        // Assert
        assertThat(present).isTrue();
        assertThat(missing).isFalse();
    }

    /** A stream without positions whose `skip` never advances. */
    private static class SequentialInputStream extends InputStream
    {
        private final int size;
        private int next;

        SequentialInputStream(int size)
        {
            this.size = size;
        }

        @Override
        public int read()
        {
            return next < size ? next++ : -1;
        }

        @Override
        public long skip(long count)
        {
            return 0;
        }
    }

    @Test
    void given_anElementOfOneDirection_when_usingTheOther_then_isAnError()
        throws Exception
    {
        // 1. Arrange
        FilePersistenceElement input =
            FilePersistenceElement.ofBytes(bytes(1, 2, 3, 4));
        FilePersistenceElement output =
            new FilePersistenceElement(new ByteArrayOutputStream());
        FilePersistenceElement none = new FilePersistenceElement();

        // Action / Assert
        assertThatThrownBy(() -> input.writeInt32LE(1))
            .isInstanceOf(IOException.class);
        assertThatThrownBy(output::readInt8).isInstanceOf(IOException.class);
        assertThatThrownBy(() -> output.skip(1))
            .isInstanceOf(IOException.class);
        assertThatThrownBy(output::readAsciiString)
            .isInstanceOf(IOException.class);
        assertThatThrownBy(() -> none.seek(0)).isInstanceOf(IOException.class);
        input.flush();
        output.flush();
        assertThat(none.length()).isEqualTo(-1);
        assertThat(none.isSeekable()).isFalse();
    }

    @Test
    void given_aFileForWriting_when_goingBack_then_overwritesAndKeepsItsLength(
        @TempDir Path temporary)
        throws Exception
    {
        // 1. Arrange
        File file = temporary.resolve("numbers").toFile();
        FilePersistenceElement output = new FilePersistenceElement(file,
            FilePersistenceElement.Mode.WRITE);

        // Action
        output.writeInt32BE(1);
        output.writeInt32BE(2);
        output.seek(0);
        output.writeInt32BE(-3);
        long size = output.length();
        boolean seekable = output.isSeekable();
        output.close();

        // Assert
        assertThat(size).isEqualTo(8);
        assertThat(seekable).isTrue();
        try ( FilePersistenceElement input = new FilePersistenceElement(file) ) {
            assertThat(input.readInt32BE()).isEqualTo(-3);
            assertThat(input.readInt32BE()).isEqualTo(2);
        }
    }

    @Test
    void given_aStreamWhoseSkipDoesNotAdvance_when_skipping_then_readsTheBytes()
        throws Exception
    {
        // 1. Arrange
        FilePersistenceElement element =
            new FilePersistenceElement(new SequentialInputStream(5));

        // Action
        element.skip(3);
        int value = element.readUInt8();

        // Assert
        assertThat(value).isEqualTo(3);
        assertThatThrownBy(() -> element.skip(4))
            .isInstanceOf(EOFException.class);
        assertThat(element.position()).isEqualTo(5);
    }

    @Test
    void given_aDirectoryUnderAFile_when_checkingIt_then_isRejected(
        @TempDir Path temporary)
        throws Exception
    {
        // 1. Arrange
        Path file = Files.writeString(temporary.resolve("file"), "x");

        // Action
        boolean accepted = FilePersistenceElement.checkDirectory(
            file.resolve("child").toString());

        // Assert
        assertThat(accepted).isFalse();
    }

    @Test
    void given_aFileWithoutName_when_extractingItsExtension_then_isEmpty()
    {
        // 1. Arrange
        File file = new File("");

        // Action
        String extension =
            FilePersistenceElement.extractExtensionFromFile(file);

        // Assert
        assertThat(extension).isEmpty();
    }
}

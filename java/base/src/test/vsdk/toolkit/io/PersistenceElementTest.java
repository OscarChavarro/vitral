package vsdk.toolkit.io;

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.EOFException;
import java.io.File;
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
class PersistenceElementTest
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
        PersistenceElement.writeSignedShortLE(os, 0x1234);
        PersistenceElement.writeSignedShortBE(os, 0x1234);
        PersistenceElement.writeInt32LE(os, 0x12345678);
        PersistenceElement.writeLongBE(os, 0x01020304);
        PersistenceElement.writeFloatLE(os, 1.5f);
        PersistenceElement.writeFloatBE(os, -2.0f);
        PersistenceElement.writeInt64LE(os, 0x0102030405060708L);
        PersistenceElement.writeDoubleLE(os, 0.1);
        PersistenceElement.writeBool(os, true);
        PersistenceElement.writeByte(os, (byte)0x80);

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
        assertThat(PersistenceElement.readSignedShortLE(is)).isEqualTo(0x1234);
        assertThat(PersistenceElement.readSignedShortBE(is)).isEqualTo(0x1234);
        assertThat(PersistenceElement.readLongLE(is)).isEqualTo(0x12345678L);
        assertThat(PersistenceElement.readLongBE(is)).isEqualTo(0x01020304L);
        assertThat(PersistenceElement.readFloatLE(is)).isEqualTo(1.5f);
        assertThat(PersistenceElement.readFloatBE(is)).isEqualTo(-2.0f);
        assertThat(PersistenceElement.readLongLE(is)).isEqualTo(0x05060708L);
        assertThat(PersistenceElement.readLongLE(is)).isEqualTo(0x01020304L);
        assertThat(PersistenceElement.readDoubleLE(is)).isEqualTo(0.1);
        assertThat(PersistenceElement.readByteUnsignedInt(is)).isEqualTo(1);
        assertThat(PersistenceElement.readByteInt(is)).isEqualTo(-128);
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
        PersistenceElement.float2byteArrayBE(written, 0, 1.0f);
        PersistenceElement.float2byteArrayLE(written, 4, 1.0f);

        // Assert
        assertThat(PersistenceElement.byteArray2floatBE(floatBE, 0)).isEqualTo(1.0f);
        assertThat(PersistenceElement.byteArray2floatLE(floatLE, 0)).isEqualTo(1.0f);
        assertThat(PersistenceElement.byteArray2doubleBE(doubleBE, 0)).isEqualTo(1.0);
        assertThat(PersistenceElement.byteArray2doubleLE(doubleLE, 0)).isEqualTo(1.0);
        assertThat(PersistenceElement.byteArray2longBE(integers, 0)).isEqualTo(0x01020304L);
        assertThat(PersistenceElement.byteArray2longLE(integers, 0)).isEqualTo(0x04030201L);
        assertThat(PersistenceElement.byteArray2signedShortBE(integers, 1)).isEqualTo(0x0203);
        assertThat(PersistenceElement.byteArray2signedShortLE(integers, 1)).isEqualTo(0x0302);
        assertThat(PersistenceElement.readDoubleBE(new ByteArrayInputStream(doubleBE))).isEqualTo(1.0);
        assertThat(written).containsExactly(bytes(0x3f, 0x80, 0, 0, 0, 0, 0x80, 0x3f));

        // Action
        PersistenceElement.signedShort2byteArrayBE(written, 0, 0x0102);
        PersistenceElement.signedShort2byteArrayLE(written, 2, 0x0102);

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
        String first = PersistenceElement.readAsciiLine(is);
        String empty = PersistenceElement.readAsciiLine(is);
        String last = PersistenceElement.readAsciiLine(is);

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
        assertThatThrownBy(() -> PersistenceElement.readAsciiLine(is))
            .isInstanceOf(EOFException.class);
        assertThatThrownBy(() -> PersistenceElement.readUtf8Line(is))
            .isInstanceOf(EOFException.class);
    }

    @Test
    void given_writtenTexts_when_readingThem_then_haveTheirCharacters()
        throws Exception
    {
        // 1. Arrange
        ByteArrayOutputStream os = new ByteArrayOutputStream();
        PersistenceElement.writeUtf8Line(os, "año 5€");
        PersistenceElement.writeUtf8String(os, "ñandú");
        PersistenceElement.writeAsciiString(os, "abc");
        PersistenceElement.writeAsciiLine(os, null);
        PersistenceElement.writeUtf8Line(os, null);
        os.write(bytes(0xc3, 0xa9, 't', 0xc3, 0xa9));
        ByteArrayInputStream is = new ByteArrayInputStream(os.toByteArray());

        // Action
        String utf8Line = PersistenceElement.readUtf8Line(is);
        String utf8String = PersistenceElement.readUtf8String(is);
        String asciiString = PersistenceElement.readAsciiString(is);
        String emptyAsciiLine = PersistenceElement.readAsciiLine(is);
        String emptyUtf8Line = PersistenceElement.readUtf8Line(is);
        String lastUtf8Line = PersistenceElement.readUtf8Line(is);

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
        assertThatThrownBy(() -> PersistenceElement.readAsciiString(
            new ByteArrayInputStream(text))).isInstanceOf(EOFException.class);
        assertThatThrownBy(() -> PersistenceElement.readUtf8String(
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
        String fromEnye = PersistenceElement.buildUtf8Char(enye);
        String fromEuroStart = PersistenceElement.buildUtf8Char(euroStart);
        String fromAscii = PersistenceElement.buildUtf8Char(ascii);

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
        String first = PersistenceElement.readAsciiToken(is, separators, 1);
        String second = PersistenceElement.readAsciiToken(is, separators, 2);
        String empty = PersistenceElement.readAsciiToken(is, separators, 2);
        String beforeNull = PersistenceElement.readAsciiToken(is, separators, 2);
        String last = PersistenceElement.readAsciiToken(is, separators, 2);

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
        String first = PersistenceElement.readAsciiToken(is, separators);

        // Assert
        assertThat(first).isEqualTo("gh");
        assertThatThrownBy(() -> PersistenceElement.readAsciiToken(is, separators))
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
        String wheel = PersistenceElement.readAsciiFixedSizeString(is, 5);
        // Padded with null characters
        String padded = PersistenceElement.readAsciiFixedSizeString(is, 4);
        String withoutSize = PersistenceElement.readAsciiFixedSizeString(is, 0);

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
        String archiveExtension = PersistenceElement.extractExtensionFromFile(archive);
        String imageExtension = PersistenceElement.extractExtensionFromFile(image);
        String withoutDotExtension = PersistenceElement.extractExtensionFromFile(withoutDot);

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
        boolean missingAccepted = PersistenceElement.checkDirectory(missing.toString());
        boolean existingAccepted = PersistenceElement.checkDirectory(temporary.toString());
        boolean fileAccepted = PersistenceElement.checkDirectory(file.toString());
        boolean emptyAccepted = PersistenceElement.checkDirectory("");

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
            present = PersistenceElement.verifyLibrary("vtest");
            missing = PersistenceElement.verifyLibrary("vmiss");
        }
        finally {
            System.setProperty("java.library.path", previous);
        }

        // Assert
        assertThat(present).isTrue();
        assertThat(missing).isFalse();
    }
}

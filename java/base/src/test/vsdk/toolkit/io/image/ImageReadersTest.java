package vsdk.toolkit.io.image;

import java.io.ByteArrayOutputStream;
import java.nio.ByteBuffer;
import java.nio.charset.StandardCharsets;
import java.util.Arrays;
import java.util.List;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.image.dds.ImagePersistenceDds;
import vsdk.toolkit.io.image.exr.ImagePersistenceExr;
import vsdk.toolkit.media.image.HalfFloatMipmaps;
import vsdk.toolkit.media.image.Image;
import vsdk.toolkit.media.image.RGBAImageCompressed;
import vsdk.toolkit.media.image.RGBAImageHDRUncompressed;
import vsdk.toolkit.media.image.RGBAPixelHDR;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

/**
The readers of images from any source of bytes: here, from the memory.
*/
class ImageReadersTest
{
    private static final int EXR_WIDTH = 3;
    private static final int EXR_HEIGHT = 2;

    private static byte[] bytes(int... values)
    {
        final byte[] out = new byte[values.length];
        for ( int i = 0; i < values.length; i++ ) {
            out[i] = (byte)values[i];
        }
        return out;
    }

    private static PersistenceElement openBytes(byte[] bytes)
    {
        return FilePersistenceElement.ofBytes(bytes);
    }

    private static void addNumber(ByteArrayOutputStream bytes, long number, int count)
    {
        for ( int i = 0; i < count; i++ ) {
            bytes.write((int)(number >> (8 * i) & 0xff));
        }
    }

    private static byte[] pixelsOf(Image image)
    {
        final byte[] out = new byte[image.getXSize() * image.getYSize() * image.getBytesPerPixel()];
        final ByteBuffer buffer = image.getRawImageDirectBuffer();
        for ( int i = 0; i < out.length; i++ ) {
            out[i] = buffer.get(i);
        }
        return out;
    }

    private static byte[] createTarga(int type, int width, int height, int depth, int descriptor, byte[] data)
    {
        final byte[] bytes = new byte[18 + data.length];
        bytes[2] = (byte)type;
        bytes[12] = (byte)width;
        bytes[14] = (byte)height;
        bytes[16] = (byte)depth;
        bytes[17] = (byte)descriptor;
        System.arraycopy(data, 0, bytes, 18, data.length);
        return bytes;
    }

    private static Image readTarga(byte[] bytes) throws ImageNotRecognizedException
    {
        return new ImagePersistenceTarga().importImage(openBytes(bytes), "test.tga");
    }

    @Test
    void given_targaOfColors_when_imported_then_theRedIsFirstAndTheBottomRowToo() throws Exception
    {
        // 1. Arrange: from the bottom, blue first
        final byte[] file = createTarga(2, 1, 2, 24, 0, bytes(3, 2, 1, 6, 5, 4));
        final byte[] fromTop = createTarga(2, 1, 2, 24, 0x20, bytes(6, 5, 4, 3, 2, 1));

        // Action
        final Image image = readTarga(file);
        final Image other = readTarga(fromTop);

        // Assert
        assertThat(image.getBytesPerPixel()).isEqualTo(3);
        assertThat(pixelsOf(image)).containsExactly(1, 2, 3, 4, 5, 6);
        assertThat(pixelsOf(other)).isEqualTo(pixelsOf(image));
    }

    @Test
    void given_grayTargas_when_imported_then_theyKeepTheirChannels() throws Exception
    {
        // Action
        final Image gray = readTarga(createTarga(3, 1, 2, 8, 0, bytes(7, 9)));
        final Image grayAlpha = readTarga(createTarga(3, 1, 2, 16, 8, bytes(7, 8, 9, 10)));

        // Assert
        assertThat(gray.getBytesPerPixel()).isEqualTo(1);
        // The gray images begin with the top row
        assertThat(pixelsOf(gray)).containsExactly(9, 7);
        assertThat(grayAlpha.getBytesPerPixel()).isEqualTo(2);
        assertThat(pixelsOf(grayAlpha)).containsExactly(7, 8, 9, 10);
    }

    @Test
    void given_runsInATarga_when_imported_then_theyAreRepeated() throws Exception
    {
        // 1. Arrange: three equal pixels, and one alone
        final byte[] data = bytes(0x82, 3, 2, 1, 4, 0x00, 30, 20, 10, 40);

        // Action
        final Image image = readTarga(createTarga(10, 4, 1, 32, 8, data));

        // Assert
        assertThat(pixelsOf(image)).containsExactly(1, 2, 3, 4, 1, 2, 3, 4, 1, 2, 3, 4, 10, 20, 30, 40);
    }

    /// The Java readers of Targa throw where the C++ ones give null
    @Test
    void given_aTargaCutShort_when_imported_then_thereIsNoImage()
    {
        final byte[] fives = new byte[12];
        Arrays.fill(fives, (byte)5);
        final byte[] plain = createTarga(2, 2, 2, 24, 0, fives);
        final byte[] runs = createTarga(10, 4, 1, 32, 8, bytes(0x82, 3, 2, 1, 4, 0x00, 30, 20, 10, 40));
        for ( byte[] whole : List.of(plain, runs) ) {
            for ( int length = 0; length < whole.length; length++ ) {
                final byte[] cut = Arrays.copyOf(whole, length);
                assertThatThrownBy(() -> readTarga(cut)).as("length " + length)
                    .isInstanceOf(ImageNotRecognizedException.class);
            }
        }
    }

    @Test
    void given_aRunBeyondTheEndOfATarga_when_imported_then_theRestIsNotUsed() throws Exception
    {
        // Action
        final Image image = readTarga(createTarga(10, 1, 1, 24, 0, bytes(0x85, 3, 2, 1)));

        // Assert
        assertThat(pixelsOf(image)).containsExactly(1, 2, 3);
    }

    @Test
    void given_rawBytes_when_imported_then_theFirstRowIsTheTop()
    {
        // 1. Arrange
        final byte[] bytes = bytes(1, 2, 3, 4, 5, 6);

        // Action
        final Image colors = ImagePersistenceRaw.importImage(openBytes(bytes), "test.raw", 1, 2, 3);
        final Image gray = ImagePersistenceRaw.importImage(openBytes(bytes), "test.raw", 2, 3, 1);
        final Image wrong = ImagePersistenceRaw.importImage(openBytes(bytes), "test.raw", 2, 2, 1);

        // Assert
        assertThat(colors).isNotNull();
        assertThat(pixelsOf(colors)).containsExactly(4, 5, 6, 1, 2, 3);
        assertThat(gray).isNotNull();
        assertThat(pixelsOf(gray)).isEqualTo(bytes);
        assertThat(wrong).isNull();
    }

    private static byte[] createDds(int width, int height, int levelCount, byte[] code, int dataSize)
    {
        final ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        bytes.writeBytes("DDS ".getBytes(StandardCharsets.US_ASCII));
        addNumber(bytes, 124, 4);
        addNumber(bytes, 0, 4);
        addNumber(bytes, height, 4);
        addNumber(bytes, width, 4);
        addNumber(bytes, 0, 4);
        addNumber(bytes, 0, 4);
        addNumber(bytes, levelCount, 4);
        bytes.writeBytes(new byte[76 - bytes.size()]);
        addNumber(bytes, 32, 4);
        addNumber(bytes, 4, 4);
        bytes.writeBytes(code);
        bytes.writeBytes(new byte[128 - bytes.size()]);
        for ( int i = 0; i < dataSize; i++ ) {
            bytes.write(i);
        }
        return bytes.toByteArray();
    }

    private static byte[] createDds(int width, int height, int levelCount, String code, int dataSize)
    {
        return createDds(width, height, levelCount, code.getBytes(StandardCharsets.US_ASCII), dataSize);
    }

    @Test
    void given_aCompressedDdsWithLevels_when_imported_then_allOfThemAreThere()
    {
        // 1. Arrange: 8 x 4, 4 x 2, 2 x 1 and 1 x 1: 2, 1, 1 and 1 blocks
        final byte[] bytes = createDds(8, 4, 4, "DXT1", 40);

        // Action
        final List<RGBAImageCompressed> levels = ImagePersistenceDds.importLevels(openBytes(bytes), "test.dds");

        // Assert
        assertThat(levels).hasSize(4);
        final int[][] sides = { {8, 4, 16}, {4, 2, 8}, {2, 1, 8}, {1, 1, 8} };
        int first = 0;
        for ( int i = 0; i < 4; i++ ) {
            assertThat(levels.get(i).getXSize()).isEqualTo(sides[i][0]);
            assertThat(levels.get(i).getYSize()).isEqualTo(sides[i][1]);
            assertThat(levels.get(i).getCompressedDataSize()).isEqualTo(sides[i][2]);
            assertThat(levels.get(i).getCompressionFormat()).isEqualTo(RGBAImageCompressed.COMPRESSION_DXT1);
            assertThat((int)levels.get(i).getRawImageDirectBuffer().get(0)).isEqualTo(first);
            first += sides[i][2];
        }
    }

    @Test
    void given_aDdsCutShortOrOfFloats_when_levelsAreImported_then_thereAreNone()
    {
        // 1. Arrange
        final byte[] whole = createDds(8, 4, 4, "DXT5", 80);
        final byte[] cut = Arrays.copyOf(whole, whole.length - 1);
        final byte[] floats = createDds(2, 2, 1, bytes(114, 0, 0, 0), 16);

        // Action
        final List<RGBAImageCompressed> all = ImagePersistenceDds.importLevels(openBytes(whole), "whole.dds");
        final List<RGBAImageCompressed> some = ImagePersistenceDds.importLevels(openBytes(cut), "cut.dds");
        final List<RGBAImageCompressed> none = ImagePersistenceDds.importLevels(openBytes(floats), "floats.dds");

        // Assert
        assertThat(all).hasSize(4);
        assertThat(some).isEmpty();
        assertThat(none).isEmpty();
    }

    @Test
    void given_aDdsOfFloats_when_readByLevels_then_itsBytesAreGiven()
    {
        // 1. Arrange
        final byte[] bytes = createDds(2, 2, 1, bytes(114, 0, 0, 0), 16);
        try ( ImagePersistenceDds reader = new ImagePersistenceDds() ) {
            // Action
            final boolean opened = reader.open(openBytes(bytes), "floats.dds");
            final byte[] level = reader.readLevel();

            // Assert
            assertThat(opened).isTrue();
            assertThat(level).isNotNull();
            assertThat(reader.getFormat()).isEqualTo(ImagePersistenceDds.FLOATS);
            assertThat(reader.isCompressed()).isFalse();
            assertThat(level).hasSize(16);
            assertThat((int)level[15]).isEqualTo(15);
            assertThat(reader.readLevel()).isNull();
        }
    }

    private static void addText(ByteArrayOutputStream bytes, String text)
    {
        bytes.writeBytes(text.getBytes(StandardCharsets.US_ASCII));
        bytes.write(0);
    }

    private static void addAttribute(ByteArrayOutputStream bytes, String name, String kind, int length)
    {
        addText(bytes, name);
        addText(bytes, kind);
        addNumber(bytes, length, 4);
    }

    private static char exrValue(int x, int y, int channel)
    {
        return (char)(100 * channel + 10 * y + x);
    }

    /// A picture without compression, whose channels are in the order of their names
    private static byte[] createExr()
    {
        final ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        addNumber(bytes, 0x01312f76L, 4);
        addNumber(bytes, 2, 4);
        addAttribute(bytes, "channels", "chlist", 3 * 18 + 1);
        for ( String name : List.of("B", "G", "R") ) {
            addText(bytes, name);
            addNumber(bytes, 1, 4);
            addNumber(bytes, 0, 4);
            addNumber(bytes, 1, 4);
            addNumber(bytes, 1, 4);
        }
        addNumber(bytes, 0, 1);
        addAttribute(bytes, "compression", "compression", 1);
        addNumber(bytes, 0, 1);
        addAttribute(bytes, "dataWindow", "box2i", 16);
        addNumber(bytes, 0, 4);
        addNumber(bytes, 0, 4);
        addNumber(bytes, EXR_WIDTH - 1, 4);
        addNumber(bytes, EXR_HEIGHT - 1, 4);
        addAttribute(bytes, "lineOrder", "lineOrder", 1);
        addNumber(bytes, 0, 1);
        addNumber(bytes, 0, 1);
        final int blockLength = 8 + 6 * EXR_WIDTH;
        final int start = bytes.size() + 8 * EXR_HEIGHT;
        for ( int y = 0; y < EXR_HEIGHT; y++ ) {
            addNumber(bytes, start + y * blockLength, 4);
            addNumber(bytes, 0, 4);
        }
        for ( int y = 0; y < EXR_HEIGHT; y++ ) {
            addNumber(bytes, y, 4);
            addNumber(bytes, 6 * EXR_WIDTH, 4);
            for ( int channel = 2; channel >= 0; channel-- ) {
                for ( int x = 0; x < EXR_WIDTH; x++ ) {
                    addNumber(bytes, exrValue(x, y, channel), 2);
                }
            }
        }
        return bytes.toByteArray();
    }

    private static RGBAImageHDRUncompressed readExr(byte[] bytes)
    {
        return ImagePersistenceExr.importRGBAHDR(openBytes(bytes), "test.exr");
    }

    @Test
    void given_anExr_when_imported_then_itsHalfFloatsAreInTheirPlaces()
    {
        // Action
        final RGBAImageHDRUncompressed image = readExr(createExr());

        // Assert
        assertThat(image).isNotNull();
        assertThat(image.getXSize()).isEqualTo(EXR_WIDTH);
        assertThat(image.getYSize()).isEqualTo(EXR_HEIGHT);
        for ( int y = 0; y < EXR_HEIGHT; y++ ) {
            for ( int x = 0; x < EXR_WIDTH; x++ ) {
                final RGBAPixelHDR pixel = new RGBAPixelHDR();
                image.getPixel(x, y, pixel);
                assertThat((int)pixel.getR()).isEqualTo(exrValue(x, y, 0));
                assertThat((int)pixel.getG()).isEqualTo(exrValue(x, y, 1));
                assertThat((int)pixel.getB()).isEqualTo(exrValue(x, y, 2));
                assertThat((int)pixel.getA()).isEqualTo(HalfFloatMipmaps.ONE);
            }
        }
    }

    @Test
    void given_aDamagedExr_when_imported_then_nothingIsReadOutOfPlace()
    {
        final byte[] whole = createExr();
        for ( int length = 1; length < whole.length; length++ ) {
            assertThat(readExr(Arrays.copyOf(whole, length))).as("length " + length).isNull();
        }
        // Whatever comes out of these ones, but an exception
        for ( int i = 0; i < whole.length; i++ ) {
            final byte[] damaged = whole.clone();
            damaged[i] = (byte)0xff;
            readExr(damaged);
        }
    }
}

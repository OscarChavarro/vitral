package vsdk.toolkit.io.image;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Arrays;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;

import vsdk.toolkit.media.image.Image;
import vsdk.toolkit.media.image.IndexedColorImageUncompressed;
import vsdk.toolkit.media.image.RGBAImageCompressed;
import vsdk.toolkit.media.image.RGBAImageUncompressed;
import vsdk.toolkit.media.image.RGBAPixel;
import vsdk.toolkit.media.palette.RGBColorPalette;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.media.image.RGBPixel;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

/**
Images read from PPM, Targa and DDS files, and written as BMP and PNM files,
through the image persistence front end.
*/
class ImagePersistenceTest
{
    @TempDir
    Path temporary;

    private static byte[] bytes(int... values)
    {
        byte[] out = new byte[values.length];
        for ( int i = 0; i < values.length; i++ ) {
            out[i] = (byte)values[i];
        }
        return out;
    }

    private static byte[] concatenated(byte[] first, byte[] second)
    {
        byte[] out = new byte[first.length + second.length];
        System.arraycopy(first, 0, out, 0, first.length);
        System.arraycopy(second, 0, out, first.length, second.length);
        return out;
    }

    private static int int32LE(byte[] data, int offset)
    {
        return (data[offset] & 0xff) | ((data[offset + 1] & 0xff) << 8) |
            ((data[offset + 2] & 0xff) << 16) | ((data[offset + 3] & 0xff) << 24);
    }

    private File file(String name, byte[] content) throws Exception
    {
        return Files.write(temporary.resolve(name), content).toFile();
    }

    private static String rgb(RGBImageUncompressed image, int x, int y)
    {
        RGBPixel p = image.getPixelRgb(x, y);
        return (p.getR() & 0xff) + " " + (p.getG() & 0xff) + " " + (p.getB() & 0xff);
    }

    private static String rgba(RGBAImageUncompressed image, int x, int y)
    {
        RGBAPixel p = new RGBAPixel();
        image.getPixelRgba(x, y, p);
        return (p.getR() & 0xff) + " " + (p.getG() & 0xff) + " " + (p.getB() & 0xff) + " " + (p.getA() & 0xff);
    }

    /// A targa header: no identification text unless given, no color map
    private static byte[] targaHeader(int idLength, int colorMapType, int type,
        int colorMapLength, int width, int height, int depth, int descriptor)
    {
        return bytes(idLength, colorMapType, type, 0, 0,
            colorMapLength & 0xff, colorMapLength >> 8, 24,
            0, 0, 0, 0, width & 0xff, width >> 8, height & 0xff, height >> 8,
            depth, descriptor);
    }

    @Test
    void given_ppmWithComments_when_importing_then_readsItsRowsFromTheTop()
        throws Exception
    {
        // 1. Arrange
        byte[] header = "P6\n# made by hand\n  # indented comment\n2 2\n255\n"
            .getBytes(StandardCharsets.US_ASCII);
        File ppm = file("image.ppm", concatenated(header, bytes(
            1, 2, 3, 4, 5, 6,
            7, 8, 9, 10, 11, 12)));

        // Action
        RGBImageUncompressed image = ImagePersistence.importRGB(ppm);

        // Assert
        // The first row of the file is the top one of the image (y = 0)
        assertThat(image.getXSize()).isEqualTo(2);
        assertThat(image.getYSize()).isEqualTo(2);
        assertThat(rgb(image, 0, 0)).isEqualTo("1 2 3");
        assertThat(rgb(image, 1, 0)).isEqualTo("4 5 6");
        assertThat(rgb(image, 0, 1)).isEqualTo("7 8 9");
        assertThat(rgb(image, 1, 1)).isEqualTo("10 11 12");
    }

    @Test
    void given_filesThatAreNotImages_when_importing_then_throwsOrGivesATestImage()
        throws Exception
    {
        // 1. Arrange
        File ppm = file("plain.ppm", "P3\n1 1\n255\n0 0 0\n".getBytes(StandardCharsets.US_ASCII));
        File truncated = file("short.ppm", "P6\n4 4\n255\n".getBytes(StandardCharsets.US_ASCII));
        File other = file("image.xyz", bytes(1, 2, 3));

        // Action
        RGBImageUncompressed testImage = ImagePersistence.importRGB(other);

        // Assert
        assertThatThrownBy(() -> ImagePersistence.importRGB(ppm))
            .isInstanceOf(ImageNotRecognizedException.class);
        assertThatThrownBy(() -> ImagePersistence.importRGB(truncated))
            .isInstanceOf(ImageNotRecognizedException.class);
        assertThatThrownBy(() -> ImagePersistence.importRGBA(other))
            .isInstanceOf(ImageNotRecognizedException.class);
        assertThatThrownBy(() -> ImagePersistence.importIndexedColor(other))
            .isInstanceOf(ImageNotRecognizedException.class);
        assertThat(testImage.getXSize()).isEqualTo(256);
        assertThat(testImage.getYSize()).isEqualTo(256);
    }

    @Test
    void given_uncompressedTarga_when_importing_then_skipsItsTextAndColorMap()
        throws Exception
    {
        // 1. Arrange
        // 24 bits, rows from the bottom, an identification text of 2 bytes
        // and a color map of 2 entries of 3 bytes that is not used
        byte[] header = targaHeader(2, 1, 2, 2, 2, 2, 24, 0);
        File tga = file("rgb.tga", concatenated(header, bytes(
            'i', 'd', 9, 9, 9, 9, 9, 9,
            3, 2, 1, 6, 5, 4,
            9, 8, 7, 12, 11, 10)));

        // Action
        RGBImageUncompressed image = ImagePersistence.importRGB(tga);
        RGBAImageUncompressed imageRgba = ImagePersistence.importRGBA(tga);

        // Assert
        assertThat(rgb(image, 0, 1)).isEqualTo("1 2 3");
        assertThat(rgb(image, 1, 1)).isEqualTo("4 5 6");
        assertThat(rgb(image, 0, 0)).isEqualTo("7 8 9");
        assertThat(rgb(image, 1, 0)).isEqualTo("10 11 12");
        assertThat(rgba(imageRgba, 1, 0)).isEqualTo("10 11 12 255");
    }

    @Test
    void given_runLengthTargaFromTheTop_when_importing_then_expandsItsPackets()
        throws Exception
    {
        // 1. Arrange
        // 32 bits, rows from the top: a pixel repeated 3 times and 2 pixels
        byte[] header = targaHeader(0, 0, 10, 0, 5, 1, 32, 0x28);
        File tga = file("rle.tga", concatenated(header, bytes(
            0x82, 3, 2, 1, 128,
            0x01, 6, 5, 4, 255, 9, 8, 7, 0)));
        ImagePersistenceTarga targa = new ImagePersistenceTarga();

        // Action
        RGBAImageUncompressed image = targa.importRGBA(tga);
        RGBImageUncompressed imageRgb = targa.importRGB(tga);

        // Assert
        assertThat(targa.getXSize()).isEqualTo(5);
        assertThat(targa.getYSize()).isEqualTo(1);
        assertThat(targa.getPixelDepth()).isEqualTo(32);
        assertThat(targa.getTexture()).hasSize(20);
        assertThat(rgba(image, 0, 0)).isEqualTo("1 2 3 128");
        assertThat(rgba(image, 2, 0)).isEqualTo("1 2 3 128");
        assertThat(rgba(image, 3, 0)).isEqualTo("4 5 6 255");
        assertThat(rgba(image, 4, 0)).isEqualTo("7 8 9 0");
        assertThat(rgb(imageRgb, 4, 0)).isEqualTo("7 8 9");
    }

    @Test
    void given_unsupportedOrTruncatedTargas_when_importing_then_throwsImageNotRecognized()
        throws Exception
    {
        // 1. Arrange
        File[] files = {
            file("mapped.tga", targaHeader(0, 1, 1, 0, 1, 1, 8, 0)),
            file("mappedrle.tga", targaHeader(0, 1, 9, 0, 1, 1, 8, 0)),
            file("gray.tga", targaHeader(0, 0, 3, 0, 1, 1, 8, 0)),
            file("grayrle.tga", targaHeader(0, 0, 11, 0, 1, 1, 8, 0)),
            file("unknown.tga", targaHeader(0, 0, 5, 0, 1, 1, 24, 0)),
            file("depth.tga", targaHeader(0, 0, 2, 0, 1, 1, 16, 0)),
            file("short.tga", concatenated(targaHeader(0, 0, 2, 0, 2, 2, 24, 0), bytes(1, 2, 3))),
            file("shortrle.tga", concatenated(targaHeader(0, 0, 10, 0, 2, 2, 24, 0), bytes(0x81, 1, 2, 3))),
            file("header.tga", bytes(0, 0, 2))};
        ImagePersistenceTarga targa = new ImagePersistenceTarga();

        for ( File tga : files ) {
            // Action + Assert
            assertThatThrownBy(() -> targa.importRGB(tga))
                .as(tga.getName())
                .isInstanceOf(ImageNotRecognizedException.class);
        }
    }

    @Test
    void given_ddsFiles_when_importing_then_keepsTheirCompressedBlocks()
        throws Exception
    {
        // 1. Arrange
        byte[] header = new byte[128];
        header[0] = 'D';
        header[1] = 'D';
        header[2] = 'S';
        header[3] = ' ';
        header[4] = 124;
        header[12] = 4;
        header[16] = 8;
        header[80] = 0x04;
        header[84] = 'D';
        header[85] = 'X';
        header[86] = 'T';
        header[87] = '5';
        byte[] blocks = new byte[32];
        blocks[0] = 7;
        File dds = file("image.dds", concatenated(header, blocks));

        // Action
        RGBAImageCompressed image = ImagePersistence.importRGB(dds);

        // Assert
        assertThat(image.getXSize()).isEqualTo(8);
        assertThat(image.getYSize()).isEqualTo(4);
        assertThat(image.getCompressionFormat()).isEqualTo(RGBAImageCompressed.COMPRESSION_DXT5);
        assertThat(image.getRawImage()).isEqualTo(blocks);
    }

    @Test
    void given_wrongDdsFiles_when_importing_then_throwsImageNotRecognized()
        throws Exception
    {
        // 1. Arrange
        byte[] valid = new byte[136];
        valid[0] = 'D';
        valid[1] = 'D';
        valid[2] = 'S';
        valid[3] = ' ';
        valid[4] = 124;
        valid[12] = 4;
        valid[16] = 4;
        valid[80] = 0x04;
        valid[84] = 'D';
        valid[85] = 'X';
        valid[86] = 'T';
        valid[87] = '1';
        byte[] signature = valid.clone();
        signature[3] = 'X';
        byte[] headerSize = valid.clone();
        headerSize[4] = 100;
        byte[] noFourCC = valid.clone();
        noFourCC[80] = 0x40;
        byte[] format = valid.clone();
        format[87] = '2';
        byte[] blocks = valid.clone();
        blocks[16] = 8;
        File[] files = {
            file("short.dds", new byte[100]),
            file("signature.dds", signature),
            file("size.dds", headerSize),
            file("fourcc.dds", noFourCC),
            file("format.dds", format),
            file("blocks.dds", blocks)};

        // Action
        RGBAImageCompressed dxt1 = ImagePersistence.importRGB(file("valid.dds", valid));

        // Assert
        assertThat(dxt1.getCompressionFormat()).isEqualTo(RGBAImageCompressed.COMPRESSION_DXT1);
        for ( File dds : files ) {
            assertThatThrownBy(() -> ImagePersistence.importRGB(dds))
                .as(dds.getName())
                .isInstanceOf(ImageNotRecognizedException.class);
        }
    }

    /// A DDS header of 4x4 pixels with DXT1 blocks, and 8 bytes of blocks
    private static byte[] ddsFile()
    {
        byte[] data = new byte[136];
        data[0] = 'D';
        data[1] = 'D';
        data[2] = 'S';
        data[3] = ' ';
        data[4] = 124;
        data[12] = 4;
        data[16] = 4;
        data[80] = 0x04;
        data[84] = 'D';
        data[85] = 'X';
        data[86] = 'T';
        data[87] = '1';
        return data;
    }

    private static byte[] firstBytes(Image image, int from, int to)
    {
        byte[] out = new byte[to - from];
        for ( int i = from; i < to; i++ ) {
            out[i - from] = image.getRawImageDirectBuffer().get(i);
        }
        return out;
    }

    @Test
    void given_compressedDds_when_importingRgba_then_itsFirstRowIsTheFirstOneInMemory()
        throws Exception
    {
        // 1. Arrange: the first row of the block has its first color, red, and the others the second one, blue
        byte[] content = ddsFile();
        content[128] = 0x00;
        content[129] = (byte)0xf8;
        content[130] = 0x1f;
        content[131] = 0x00;
        content[132] = 0x00;
        content[133] = content[134] = content[135] = 0x55;

        // Action
        RGBAImageUncompressed image = ImagePersistence.importRGBA(file("rows.dds", content));

        // Assert
        assertThat(image.getXSize()).isEqualTo(4);
        assertThat(image.getYSize()).isEqualTo(4);
        assertThat(firstBytes(image, 0, 4)).isEqualTo(bytes(255, 0, 0, 255));
        assertThat(firstBytes(image, 16, 20)).isEqualTo(bytes(0, 0, 255, 255));
        // The C++ port gives null
        assertThatThrownBy(() -> ImagePersistence.importRGBA(temporary.resolve("missing.dds").toFile()))
            .isInstanceOf(ImageNotRecognizedException.class);
    }

    @Test
    void given_ddsOfPlainColorsOrGrays_when_importing_then_isNotCompressed()
        throws Exception
    {
        // 1. Arrange: 2 x 1 pixels of blue, green, red and alpha, and of 8 bits
        byte[] colors = ddsFile();
        colors[12] = 1;
        colors[16] = 2;
        colors[80] = 0x41;
        byte[] grays = colors.clone();
        colors[88] = 32;
        colors[94] = (byte)0xff;
        colors[97] = (byte)0xff;
        colors[100] = (byte)0xff;
        colors[107] = (byte)0xff;
        grays[88] = 8;
        for ( int i = 0; i < 8; i++ ) {
            colors[128 + i] = (byte)(i + 1);
            grays[128 + i] = (byte)(i + 1);
        }

        // Action
        Image color = ImagePersistence.importImage(file("colors.dds", colors));
        RGBAImageUncompressed gray = ImagePersistence.importRGBA(file("grays.dds", grays));

        // Assert
        assertThat(color).isInstanceOf(RGBAImageUncompressed.class);
        assertThat(firstBytes(color, 0, 8)).isEqualTo(bytes(3, 2, 1, 4, 7, 6, 5, 8));
        assertThat(firstBytes(gray, 0, 8)).isEqualTo(bytes(1, 1, 1, 255, 2, 2, 2, 255));
    }

    @Test
    void given_image_when_exportingBmp_then_writesItsRowsFromTheBottomPaddedTo4Bytes()
        throws Exception
    {
        // 1. Arrange
        RGBImageUncompressed image = new RGBImageUncompressed();
        image.init(3, 2);
        image.putPixel(0, 0, (byte)1, (byte)2, (byte)3);
        image.putPixel(2, 1, (byte)4, (byte)5, (byte)6);
        File bmp = temporary.resolve("image.bmp").toFile();

        // Action
        boolean exported = ImagePersistence.exportBMP(bmp, image);
        boolean exportedNull = ImagePersistence.exportBMP(bmp, null);
        boolean exportedToFolder = ImagePersistence.exportBMP(temporary.toFile(), image);

        // Assert
        byte[] data = Files.readAllBytes(bmp.toPath());
        assertThat(exported).isTrue();
        assertThat(exportedNull).isFalse();
        assertThat(exportedToFolder).isFalse();
        assertThat(data).hasSize(54 + 2 * 12);
        assertThat(int32LE(data, 2)).isEqualTo(78);
        assertThat(int32LE(data, 18)).isEqualTo(3);
        assertThat(int32LE(data, 22)).isEqualTo(2);
        assertThat(int32LE(data, 34)).isEqualTo(24);
        // The bottom row (y = 1), as blue, green and red, then 3 zeros
        assertThat(Arrays.copyOfRange(data, 54, 66))
            .isEqualTo(bytes(0, 0, 0, 0, 0, 0, 6, 5, 4, 0, 0, 0));
        assertThat(Arrays.copyOfRange(data, 66, 69)).isEqualTo(bytes(3, 2, 1));
    }

    @Test
    void given_image_when_exportingPnm_then_writesItsGrayLevelsFromTheTop()
        throws Exception
    {
        // 1. Arrange
        IndexedColorImageUncompressed image = new IndexedColorImageUncompressed();
        image.init(2, 1);
        image.putPixel(0, 0, (byte)10);
        image.putPixel(1, 0, (byte)200);
        File pnm = temporary.resolve("image.pnm").toFile();

        // Action
        boolean exported = ImagePersistence.exportPNM(pnm, image);
        boolean exportedNull = ImagePersistence.exportPNM(pnm, null);

        // Assert
        byte[] data = Files.readAllBytes(pnm.toPath());
        String text = new String(data, StandardCharsets.US_ASCII);
        assertThat(exported).isTrue();
        assertThat(exportedNull).isFalse();
        assertThat(text).startsWith("P5\n# Image generated by VitralSDK");
        assertThat(text).contains("\n2 1\n255\n");
        assertThat(data[data.length - 2] & 0xff).isEqualTo(10);
        assertThat(data[data.length - 1] & 0xff).isEqualTo(200);
    }

    @Test
    void given_noHelperForAFormat_when_exporting_then_writesNothing()
        throws Exception
    {
        // 1. Arrange
        RGBImageUncompressed image = new RGBImageUncompressed();
        image.init(1, 1);
        File gif = temporary.resolve("image.gif").toFile();
        File jpg = temporary.resolve("image.jpg").toFile();
        ByteArrayOutputStream stream = new ByteArrayOutputStream();

        // Action
        boolean gifExported = ImagePersistence.exportGIF(gif, image);
        boolean jpgExported = ImagePersistence.exportJPG(jpg, image);
        ImagePersistence.exportJPG(stream, image);

        // Assert
        assertThat(gifExported).isFalse();
        assertThat(jpgExported).isFalse();
        assertThat(jpg).doesNotExist();
        assertThat(stream.size()).isZero();
    }

    @Test
    void given_indexedImage_when_exportingPng8bitIndexed_then_writesItsPaletteAndIndexes()
        throws Exception
    {
        // 1. Arrange
        // The color i is (10 i, 255 - i, 7); the index 200 is beyond the palette
        RGBColorPalette palette = new RGBColorPalette();
        palette.init(5);
        for ( int i = 0; i < 5; i++ ) {
            palette.setColorAt(i, 10 * i / 255.0, (255 - i) / 255.0, 7 / 255.0);
        }
        IndexedColorImageUncompressed image = new IndexedColorImageUncompressed(palette);
        image.init(3, 2);
        int[] indexes = {0, 1, 2, 3, 4, 200};
        for ( int i = 0; i < 6; i++ ) {
            image.putPixel(i % 3, i / 3, indexes[i]);
        }
        File png = temporary.resolve("indexed.png").toFile();
        ByteArrayOutputStream stream = new ByteArrayOutputStream();

        // Action
        boolean exportedToFile = ImagePersistence.exportPNG_8bitIndexed(png, image);
        boolean exported = ImagePersistence.exportPNG_8bitIndexed(stream, image);
        RGBImageUncompressed imported = ImagePersistence.importRGB(png);

        // Assert
        // The signature, IHDR (8 bits, color type 3), then PLTE with its 5 colors
        byte[] data = stream.toByteArray();
        assertThat(exportedToFile).isTrue();
        assertThat(exported).isTrue();
        assertThat(Files.readAllBytes(png.toPath())).isEqualTo(data);
        assertThat(data[24]).isEqualTo((byte)8);
        assertThat(data[25]).isEqualTo((byte)3);
        assertThat(data[36]).isEqualTo((byte)15);
        assertThat(new String(data, 37, 4, StandardCharsets.US_ASCII)).isEqualTo("PLTE");
        for ( int i = 0; i < 5; i++ ) {
            assertThat(Arrays.copyOfRange(data, 41 + 3 * i, 44 + 3 * i)).isEqualTo(bytes(10 * i, 255 - i, 7));
        }
        assertThat(imported.getXSize()).isEqualTo(3);
        assertThat(imported.getYSize()).isEqualTo(2);
        assertThat(rgb(imported, 0, 0)).isEqualTo("0 255 7");
        assertThat(rgb(imported, 1, 0)).isEqualTo("10 254 7");
        assertThat(rgb(imported, 2, 0)).isEqualTo("20 253 7");
        assertThat(rgb(imported, 0, 1)).isEqualTo("30 252 7");
        assertThat(rgb(imported, 1, 1)).isEqualTo("40 251 7");
        assertThat(rgb(imported, 2, 1)).isEqualTo("40 251 7");
    }

    @Test
    void given_grayPalettes_when_exportingPng8bitIndexed_then_keepsUpTo256Colors()
    {
        // 1. Arrange
        // Without a palette, the image has the 256 gray levels; the other one has 300 colors
        RGBColorPalette large = new RGBColorPalette();
        large.init(300);
        IndexedColorImageUncompressed[] images = {
            new IndexedColorImageUncompressed(), new IndexedColorImageUncompressed(large)};

        for ( IndexedColorImageUncompressed image : images ) {
            image.init(1, 1);
            ByteArrayOutputStream stream = new ByteArrayOutputStream();

            // Action
            boolean exported = ImagePersistence.exportPNG_8bitIndexed(stream, image);

            // Assert
            byte[] data = stream.toByteArray();
            assertThat(exported).isTrue();
            assertThat(data[25]).isEqualTo((byte)3);
            assertThat((data[35] & 0xff) * 256 + (data[36] & 0xff)).isEqualTo(768);
        }
    }

    @Test
    void given_noPixelsOrColors_when_exportingPng8bitIndexed_then_writesNothing()
    {
        // 1. Arrange
        IndexedColorImageUncompressed withoutPixels = new IndexedColorImageUncompressed();
        RGBColorPalette empty = new RGBColorPalette();
        empty.init(0);
        IndexedColorImageUncompressed withoutColors = new IndexedColorImageUncompressed(empty);
        withoutColors.init(1, 1);
        ByteArrayOutputStream stream = new ByteArrayOutputStream();

        // Action and assert
        assertThat(ImagePersistence.exportPNG_8bitIndexed(stream, null)).isFalse();
        assertThat(ImagePersistence.exportPNG_8bitIndexed(stream, withoutPixels)).isFalse();
        assertThat(ImagePersistence.exportPNG_8bitIndexed(stream, withoutColors)).isFalse();
        assertThat(stream.size()).isZero();
    }

    @Test
    void given_targasCutAtAnyByte_when_importing_then_throwsImageNotRecognized() throws Exception
    {
        // 1. Arrange: with a text and a color map to skip, and with packets
        byte[] plain = concatenated(targaHeader(2, 1, 2, 2, 2, 2, 24, 0), bytes(
            'i', 'd', 9, 9, 9, 9, 9, 9,
            3, 2, 1, 6, 5, 4,
            9, 8, 7, 12, 11, 10));
        byte[] packets = concatenated(targaHeader(0, 0, 10, 0, 5, 1, 32, 0x28), bytes(
            0x82, 3, 2, 1, 128,
            0x01, 6, 5, 4, 255, 9, 8, 7, 0));

        for ( byte[] whole : new byte[][] {plain, packets} ) {
            for ( int length = 0; length < whole.length; length++ ) {
                File tga = file("cut.tga", Arrays.copyOf(whole, length));

                // Action and assert
                assertThatThrownBy(() -> new ImagePersistenceTarga().importRGB(tga)).as("length " + length)
                    .isInstanceOf(ImageNotRecognizedException.class);
                assertThatThrownBy(() -> new ImagePersistenceTarga().importRGBA(tga)).as("length " + length)
                    .isInstanceOf(ImageNotRecognizedException.class);
            }
            assertThat(new ImagePersistenceTarga().importRGB(file("cut.tga", whole))).isNotNull();
        }
    }

    @Test
    void given_ppmsThatEndInTheirHeader_when_importing_then_throwsImageNotRecognized() throws Exception
    {
        for ( String text : new String[] {"", "P6\n", "P6\n2 2\n", "P6\n2 2"} ) {
            // 1. Arrange
            File ppm = file("header.ppm", text.getBytes(StandardCharsets.US_ASCII));

            // Action and assert
            assertThatThrownBy(() -> ImagePersistence.importRGB(ppm)).as(text)
                .isInstanceOf(ImageNotRecognizedException.class);
        }
    }
}

package vsdk.toolkit.io.image.exr;

import java.io.File;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;

import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.media.image.HalfFloatMipmaps;
import vsdk.toolkit.media.image.RGBAImageHDRUncompressed;

/**
Reads the OpenEXR pictures (`.exr`). The components of the images are half precision floating point numbers (see
`HalfFloatMipmaps`), and an image without the channel `A` is opaque. The image has the pixels that the file has
(its data window), whatever their place in the picture (its display window).

This class itself reads the pictures of one part, in rows, with channels of 16 bits (`R`, `G`, `B` and perhaps
`A`), without compression or with the one that is called PIZ, a block of rows at a time. All the others need the
OpenEXR library (`isLibraryAvailable`): other compressions, tiles, several parts (the first one is read), channels
of 32 bits, which are rounded to 16, grays, or luminance and chroma.
*/
public final class ImagePersistenceExr
{
    private static final long MAGIC = 0x01312f76L;
    // The version, and no marks for tiles, long names, deep data or several parts
    private static final long VERSION = 2L;
    private static final int HALF_KIND = 1;
    private static final int NO_COMPRESSION = 0;
    private static final int PIZ_COMPRESSION = 4;
    private static final int PIZ_ROWS = 32;
    private static final int LARGEST_SIDE = 8192;
    private static final int LARGEST_CHANNEL_COUNT = 16;
    private static final int NAME_LIMIT = 256;
    private static final int VALUE_COUNT = 65536;
    private static final int ALPHA_PLACE = 3;

    /// BORROW: source of bytes of the caller; valid while this object lives.
    private final PersistenceElement elementRef;
    private int width;
    private int height;
    private int compression;
    // The place of each channel of the file in a pixel, or -1 if it is not kept
    private final ArrayList<Integer> channels;
    private final _ExrHuffmanDecoder huffman;
    private byte[] bytes;
    // The channels of a block, one after another
    private char[] values;

    /// BORROW: `elementRef`: kept in attribute `elementRef` (see its owner).
    private ImagePersistenceExr(PersistenceElement elementRef)
    {
        this.elementRef = elementRef;
        width = 0;
        height = 0;
        compression = -1;
        channels = new ArrayList<Integer>();
        huffman = new _ExrHuffmanDecoder();
        bytes = null;
        values = null;
    }

    /// Until a byte 0
    /// @return null if it is too long
    private String readName() throws IOException
    {
        final byte[] name = new byte[NAME_LIMIT];
        for ( int i = 0; i < NAME_LIMIT; i++ ) {
            name[i] = (byte)elementRef.readUInt8();
            if ( name[i] == 0 ) {
                return new String(name, 0, i, StandardCharsets.ISO_8859_1);
            }
        }
        return null;
    }

    private boolean readChannels() throws IOException
    {
        final String[] names = {"R", "G", "B", "A"};
        channels.clear();
        for ( int i = 0; i <= LARGEST_CHANNEL_COUNT; i++ ) {
            final String name = readName();
            if ( name == null ) {
                return false;
            }
            if ( name.isEmpty() ) {
                return !channels.isEmpty();
            }
            // Between them, a mark for the programs that show it
            final int kind = elementRef.readInt32LE();
            elementRef.skip(4);
            final int horizontal = elementRef.readInt32LE();
            final int vertical = elementRef.readInt32LE();
            if ( kind != HALF_KIND || horizontal != 1 || vertical != 1 ) {
                return false;
            }
            int place = -1;
            for ( int j = 0; j < RGBAImageHDRUncompressed.COMPONENTS_PER_PIXEL; j++ ) {
                place = name.equals(names[j]) ? j : place;
            }
            channels.add(place);
        }
        return false;
    }

    private boolean readWindow() throws IOException
    {
        final int[] limits = new int[4];
        for ( int i = 0; i < 4; i++ ) {
            limits[i] = elementRef.readInt32LE();
            if ( limits[i] < -LARGEST_SIDE || limits[i] > LARGEST_SIDE ) {
                return false;
            }
        }
        width = limits[2] - limits[0] + 1;
        height = limits[3] - limits[1] + 1;
        return width > 0 && height > 0 && width <= LARGEST_SIDE && height <= LARGEST_SIDE;
    }

    private boolean readHeader() throws IOException
    {
        final long magic = elementRef.readUInt32LE();
        final long version = elementRef.readUInt32LE();
        if ( magic != MAGIC || version != VERSION ) {
            return false;
        }
        String name = readName();
        while ( name != null && !name.isEmpty() ) {
            final String kind = readName();
            if ( kind == null ) {
                return false;
            }
            final int size = elementRef.readInt32LE();
            if ( size < 0 ) {
                return false;
            }
            final long start = elementRef.position();
            if ( (name.equals("channels") && !readChannels()) || (name.equals("dataWindow") && !readWindow()) ) {
                return false;
            }
            if ( name.equals("compression") ) {
                compression = elementRef.readUInt8();
            }
            elementRef.seek(start + size);
            name = readName();
        }
        // Without them it is of grays, or of luminance and chroma
        final boolean colored = channels.contains(0) || channels.contains(1) || channels.contains(2);
        return name != null && width > 0 && colored &&
            (compression == NO_COMPRESSION || compression == PIZ_COMPRESSION);
    }

    /**
    First, which numbers there are (a bit for each one); then the block of each channel with the places among them,
    as averages and differences.
    */
    private boolean decodePiz(int byteCount, int rowCount)
    {
        if ( byteCount < 4 ) {
            return false;
        }
        final int first = (bytes[0] & 0xFF) | (bytes[1] & 0xFF) << 8;
        final int last = (bytes[2] & 0xFF) | (bytes[3] & 0xFF) << 8;
        int place = 4;
        final char[] numbers = new char[VALUE_COUNT];
        int numberCount = 1;
        for ( int i = first; i <= last; i++ ) {
            if ( place >= byteCount || i >= VALUE_COUNT / 8 ) {
                return false;
            }
            final int marks = bytes[place++];
            for ( int j = 0; j < 8; j++ ) {
                if ( (marks & 1 << j) != 0 && (i > 0 || j > 0) ) {
                    numbers[numberCount++] = (char)(8 * i + j);
                }
            }
        }
        if ( place + 4 > byteCount ) {
            return false;
        }
        final long size = (bytes[place] & 0xFFL) | (bytes[place + 1] & 0xFFL) << 8 |
            (bytes[place + 2] & 0xFFL) << 16 | (bytes[place + 3] & 0xFFL) << 24;
        place += 4;
        final int channelSize = width * rowCount;
        final int valueCount = channelSize * channels.size();
        if ( size > byteCount - place || !huffman.decode(bytes, place, (int)size, valueCount, values) ) {
            return false;
        }
        for ( int i = 0; i < channels.size(); i++ ) {
            _ExrWaveletDecoder.decode(values, i * channelSize, width, rowCount, numberCount - 1);
        }
        for ( int i = 0; i < valueCount; i++ ) {
            values[i] = values[i] < numberCount ? numbers[values[i]] : 0;
        }
        return true;
    }

    /// BORROW: `imageRef`: valid during the call.
    private boolean readBlock(RGBAImageHDRUncompressed imageRef, int firstRow, int rowCount) throws IOException
    {
        final int channelCount = channels.size();
        final int valueCount = width * rowCount * channelCount;
        // The number of the row, which is not used: the blocks are in order
        elementRef.readInt32LE();
        final int byteCount = elementRef.readInt32LE();
        if ( byteCount < 0 || byteCount > 2 * valueCount ) {
            return false;
        }
        elementRef.readBytes(bytes, 0, byteCount);
        // A block that does not get smaller is not compressed: then the channels are together in each row
        final boolean plain = byteCount == 2 * valueCount;
        if ( plain ) {
            for ( int i = 0; i < valueCount; i++ ) {
                values[i] = (char)((bytes[2 * i] & 0xFF) | (bytes[2 * i + 1] & 0xFF) << 8);
            }
        }
        else if ( compression != PIZ_COMPRESSION || !decodePiz(byteCount, rowCount) ) {
            return false;
        }
        final char[] pixelsRef = imageRef.getRawImageDirectBuffer();
        for ( int y = 0; y < rowCount; y++ ) {
            final int row = (firstRow + y) * width * RGBAImageHDRUncompressed.COMPONENTS_PER_PIXEL;
            for ( int channel = 0; channel < channelCount; channel++ ) {
                final int place = channels.get(channel);
                final int source = (plain ? y * channelCount + channel : channel * rowCount + y) * width;
                for ( int x = 0; x < width && place >= 0; x++ ) {
                    pixelsRef[row + x * RGBAImageHDRUncompressed.COMPONENTS_PER_PIXEL + place] = values[source + x];
                }
            }
        }
        return true;
    }

    /// OWN (return): new object, or null; the caller holds it.
    private RGBAImageHDRUncompressed readImage() throws IOException
    {
        if ( !readHeader() ) {
            return null;
        }
        final int blockRows = compression == PIZ_COMPRESSION ? PIZ_ROWS : 1;
        final int blockCount = (height + blockRows - 1) / blockRows;
        final int valueCount = width * blockRows * channels.size();
        bytes = new byte[2 * valueCount];
        values = new char[valueCount];
        // The place of each block: they are read in their order
        elementRef.skip(8L * blockCount);
        /// OWN: returned to the caller.
        RGBAImageHDRUncompressed image = new RGBAImageHDRUncompressed();
        image.allocate(width, height);
        if ( !channels.contains(ALPHA_PLACE) ) {
            final char[] pixelsRef = image.getRawImageDirectBuffer();
            for ( int i = 0; i < width * height; i++ ) {
                pixelsRef[i * RGBAImageHDRUncompressed.COMPONENTS_PER_PIXEL + ALPHA_PLACE] = HalfFloatMipmaps.ONE;
            }
        }
        for ( int row = 0; row < height; row += blockRows ) {
            final int rowCount = row + blockRows > height ? height - row : blockRows;
            if ( !readBlock(image, row, rowCount) ) {
                return null;
            }
        }
        return image;
    }

    /// @return true if Vitral has the OpenEXR library: false in this port
    public static boolean isLibraryAvailable()
    {
        return _ExrLibraryReader.isAvailable();
    }

    /// @param elementRef at the start of the picture; it has to be seekable
    /// @param name of the picture, for the message
    /// BORROW: `elementRef`: valid during the call.
    /// OWN (return): new object, or null if it is damaged or of another kind (reported to the `Logger`); the caller
    /// holds it.
    public static RGBAImageHDRUncompressed importRGBAHDR(PersistenceElement elementRef, String name)
    {
        final String[] reason = {"The file can not be read twice"};
        /// OWN: returned to the caller.
        RGBAImageHDRUncompressed image = null;
        long start = -1;
        try {
            start = elementRef.position();
        }
        catch ( IOException e ) {
            // It is not placed: the library does not read it
        }
        try {
            image = new ImagePersistenceExr(elementRef).readImage();
        }
        catch ( IOException e ) {
            image = null;
        }
        if ( image == null && start >= 0 ) {
            try {
                elementRef.seek(start);
                image = _ExrLibraryReader.readImage(elementRef, name, reason);
            }
            catch ( IOException e ) {
                image = null;
            }
        }
        if ( image == null ) {
            Logger.reportMessage(null, Logger.ERROR, "ImagePersistenceExr.importRGBAHDR",
                "It is damaged, or it is not an OpenEXR picture of a known kind: " + name + " (" + reason[0] + ")");
        }
        return image;
    }

    /// OWN (return): new object, or null if it is damaged or of another kind (reported to the `Logger`); the caller
    /// holds it.
    public static RGBAImageHDRUncompressed importRGBAHDR(File file)
    {
        try ( PersistenceElement element = new FilePersistenceElement(file) ) {
            return importRGBAHDR(element, file.getPath());
        }
        catch ( IOException e ) {
            Logger.reportMessage(null, Logger.ERROR, "ImagePersistenceExr.importRGBAHDR", "Can not open " + file.getPath());
            return null;
        }
    }
}

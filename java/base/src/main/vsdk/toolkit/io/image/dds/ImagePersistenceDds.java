package vsdk.toolkit.io.image.dds;

import java.io.File;
import java.io.IOException;
import java.nio.ByteBuffer;
import java.util.ArrayList;

import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.media.image.Image;
import vsdk.toolkit.media.image.ImageOperations;
import vsdk.toolkit.media.image.MipmapSizes;
import vsdk.toolkit.media.image.RGBAImageCompressed;
import vsdk.toolkit.media.image.RGBAImageUncompressed;

/**
Reads the pictures of `.dds` files level by level, from the largest one to the smallest one, so that only one of them is
in memory: compressed in blocks, of plain colors, of half floats, or of floats. The rows are in the order of the file.
*/
public class ImagePersistenceDds implements AutoCloseable
{
    // The kinds of pixels that it gives
    /// Red, green, blue and alpha, a byte each, whatever the order in the file
    public static final int COLORS = 0;
    public static final int GRAY = 1;
    /// DXT1, DXT3 and DXT5
    public static final int BLOCKS_1 = 2;
    public static final int BLOCKS_2 = 3;
    public static final int BLOCKS_3 = 4;
    /// Four half floats
    public static final int HALF_FLOATS = 5;
    public static final int FLOATS = 6;

    private static final int UNKNOWN = -1;
    private static final int LARGEST_SIDE = 16384;
    private static final int LARGEST_LEVEL_COUNT = 15;
    private static final int LAYER_COUNT_OF_CUBE = 6;

    /// OWN: closed in `close`, and when another one is opened.
    private PersistenceElement element;
    private String path;
    private int format;
    private int width;
    private int height;
    private int levelCount;
    private int layerCount;
    private int level;
    private int layer;
    // Only for the plain colors
    private int fileBytesPerPixel;
    private final long[] masks;

    public ImagePersistenceDds()
    {
        element = null;
        path = "";
        format = UNKNOWN;
        width = 0;
        height = 0;
        levelCount = 0;
        layerCount = 0;
        level = 0;
        layer = 0;
        fileBytesPerPixel = 0;
        masks = new long[4];
    }

    /** Closes the source of bytes (the destructor of the C++ port). */
    @Override
    public void close()
    {
        if ( element != null ) {
            try {
                element.close();
            }
            catch ( IOException e ) {
                // Nothing was being written
            }
            element = null;
        }
    }

    private static int findFormat(long code)
    {
        final long kind = 'D' | 'X' << 8 | 'T' << 16;
        if ( (code & 0xffffffL) == kind ) {
            final long number = (code >> 24) - '0';
            if ( number == 1 ) {
                return BLOCKS_1;
            }
            if ( number == 2 || number == 3 ) {
                return BLOCKS_2;
            }
            return number == 4 || number == 5 ? BLOCKS_3 : UNKNOWN;
        }
        // The numbers of the formats of Direct3D 9
        final long fourHalves = 113;
        final long oneFloat = 114;
        if ( code == fourHalves ) {
            return HALF_FLOATS;
        }
        return code == oneFloat ? FLOATS : UNKNOWN;
    }

    private boolean readHeader() throws IOException
    {
        final int wordCount = 32;
        final long headerSize = 124;
        final long signature = 'D' | 'D' << 8 | 'S' << 16 | ' ' << 24;
        final long withCode = 4;
        final long withAlpha = 1;
        final long cube = 0x200;
        final long[] words = new long[wordCount];
        for ( int i = 0; i < wordCount; i++ ) {
            words[i] = element.readUInt32LE();
        }
        if ( words[0] != signature || words[1] != headerSize || words[3] < 1 || words[4] < 1 ||
            words[3] > LARGEST_SIDE || words[4] > LARGEST_SIDE || words[7] > LARGEST_LEVEL_COUNT ) {
            return false;
        }
        height = (int)words[3];
        width = (int)words[4];
        levelCount = words[7] < 1 ? 1 : (int)words[7];
        layerCount = (words[28] & cube) != 0 ? LAYER_COUNT_OF_CUBE : 1;
        if ( (words[20] & withCode) != 0 ) {
            format = findFormat(words[21]);
            return format != UNKNOWN;
        }
        final long bits = words[22];
        if ( bits != 8 && bits != 16 && bits != 24 && bits != 32 ) {
            return false;
        }
        format = bits == 8 ? GRAY : COLORS;
        fileBytesPerPixel = (int)(bits / 8);
        for ( int i = 0; i < 4; i++ ) {
            masks[i] = i < 3 || (words[20] & withAlpha) != 0 ? words[23 + i] : 0;
        }
        return true;
    }

    /// The same, from any source of bytes
    /// OWN: `newElement`: closed in `close`, or when another one is opened, also when this gives false.
    /// @param name of the picture, for the messages
    public boolean open(PersistenceElement newElement, String name)
    {
        path = name;
        close();
        element = newElement;
        level = 0;
        layer = 0;
        if ( element == null ) {
            return false;
        }
        boolean correct;
        try {
            correct = readHeader();
        }
        catch ( IOException e ) {
            correct = false;
        }
        if ( !correct ) {
            Logger.reportMessage(null, Logger.ERROR, "ImagePersistenceDds.open",
                path + " is damaged, or it is of a kind that is not known");
        }
        return correct;
    }

    /// OWN (return): new object, or null if it can not be opened (reported to the `Logger`); the caller closes it.
    private static PersistenceElement openFile(File file)
    {
        try {
            return new FilePersistenceElement(file);
        }
        catch ( IOException e ) {
            Logger.reportMessage(null, Logger.ERROR, "ImagePersistenceDds.open", "Can not open " + file.getPath());
            return null;
        }
    }

    /// @return false if it can not be read (reported to the `Logger`)
    public boolean open(File file)
    {
        return open(openFile(file), file.getPath());
    }

    public int getFormat()
    {
        return format;
    }

    public boolean isCompressed()
    {
        return format == BLOCKS_1 || format == BLOCKS_2 || format == BLOCKS_3;
    }

    public int getWidth()
    {
        return width;
    }

    public int getHeight()
    {
        return height;
    }

    public int getLevelCount()
    {
        return levelCount;
    }

    /// 6 for a cube, or 1
    public int getLayerCount()
    {
        return layerCount;
    }

    private static byte takeColor(long pixel, long mask, int otherwise)
    {
        if ( mask == 0 ) {
            return (byte)otherwise;
        }
        long value = pixel & mask;
        long largest = mask;
        while ( (largest & 1) == 0 ) {
            largest >>= 1;
            value >>= 1;
        }
        return (byte)(value * 255 / largest);
    }

    /**
    The next level: all the ones of the first side of a cube go before the ones of the second.
    @return its bytes, or null if there are no more, or the file is cut short (then it is reported to the `Logger`)
    */
    /// OWN (return): new array, or null; the caller holds it.
    public byte[] readLevel()
    {
        if ( element == null || layer >= layerCount ) {
            return null;
        }
        final int levelWidth = MipmapSizes.computeSide(width, level);
        final int levelHeight = MipmapSizes.computeSide(height, level);
        final int pixelCount = levelWidth * levelHeight;
        long size = pixelCount;
        if ( isCompressed() ) {
            size = ((levelWidth + 3L) / 4) * ((levelHeight + 3L) / 4) * (format == BLOCKS_1 ? 8 : 16);
        }
        else if ( format == HALF_FLOATS ) {
            size *= 8;
        }
        else if ( format != GRAY ) {
            size *= 4;
        }
        // The plain colors are read at the end, and then they go to their places from the first one
        final long fileSize = format == COLORS ? (long)pixelCount * fileBytesPerPixel : size;
        final int start = (int)(size - fileSize);
        byte[] bytes = null;
        try {
            // An array can not have the 2^31 bytes of the largest one of half floats
            if ( size <= Integer.MAX_VALUE ) {
                bytes = new byte[(int)size];
                element.readBytes(bytes, start, (int)fileSize);
            }
        }
        catch ( IOException e ) {
            bytes = null;
        }
        if ( bytes == null ) {
            Logger.reportMessage(null, Logger.ERROR, "ImagePersistenceDds.readLevel", path + " is cut short");
            return null;
        }
        for ( int i = 0; format == COLORS && i < pixelCount; i++ ) {
            long pixel = 0;
            for ( int j = 0; j < fileBytesPerPixel; j++ ) {
                pixel |= (bytes[start + i * fileBytesPerPixel + j] & 0xFFL) << (8 * j);
            }
            for ( int j = 0; j < 4; j++ ) {
                bytes[4 * i + j] = takeColor(pixel, masks[j], j == 3 ? 255 : 0);
            }
        }
        level++;
        if ( level == levelCount ) {
            level = 0;
            layer++;
        }
        return bytes;
    }

    /// OWN (return): new object, or null if it can not be read; the caller holds it.
    private RGBAImageCompressed readCompressedLevel()
    {
        final int[] compressions = {RGBAImageCompressed.COMPRESSION_DXT1, RGBAImageCompressed.COMPRESSION_DXT3,
            RGBAImageCompressed.COMPRESSION_DXT5};
        final int levelWidth = MipmapSizes.computeSide(width, level);
        final int levelHeight = MipmapSizes.computeSide(height, level);
        final byte[] bytes = readLevel();
        if ( bytes == null ) {
            return null;
        }
        /// OWN: returned to the caller.
        RGBAImageCompressed image = new RGBAImageCompressed();
        if ( !image.initCompressed(levelWidth, levelHeight, compressions[format - BLOCKS_1], bytes) ) {
            return null;
        }
        return image;
    }

    /// OWN (return): new object, or null if it can not be read; the caller holds it.
    private RGBAImageUncompressed readColorLevel()
    {
        final int levelWidth = MipmapSizes.computeSide(width, level);
        final int levelHeight = MipmapSizes.computeSide(height, level);
        final byte[] bytes = readLevel();
        if ( bytes == null ) {
            return null;
        }
        /// OWN: returned to the caller.
        RGBAImageUncompressed image = new RGBAImageUncompressed();
        image.init(levelWidth, levelHeight);
        final ByteBuffer pixelsRef = image.getRawImageDirectBuffer();
        if ( format == COLORS ) {
            pixelsRef.put(0, bytes);
            return image;
        }
        for ( int i = 0; i < bytes.length; i++ ) {
            for ( int j = 0; j < 3; j++ ) {
                pixelsRef.put(4 * i + j, bytes[i]);
            }
            pixelsRef.put(4 * i + 3, (byte)255);
        }
        return image;
    }

    /**
    A picture compressed with DXT1, DXT3 or DXT5 and all the smaller versions that its file has, so that a texture
    gets them compressed.
    @return from the largest version to the smallest one; none if it is not such a picture or it is cut short
    (reported to the `Logger`)
    */
    /// OWN: `newElement`: closed here.
    /// OWN (return): new elements; the caller holds them.
    public static ArrayList<RGBAImageCompressed> importLevels(PersistenceElement newElement, String name)
    {
        ArrayList<RGBAImageCompressed> levels = new ArrayList<RGBAImageCompressed>();
        try ( ImagePersistenceDds reader = new ImagePersistenceDds() ) {
            if ( !reader.open(newElement, name) ) {
                return levels;
            }
            if ( !reader.isCompressed() ) {
                Logger.reportMessage(null, Logger.ERROR, "ImagePersistenceDds.importLevels", name + " is not compressed");
                return levels;
            }
            for ( int i = 0; i < reader.levelCount; i++ ) {
                RGBAImageCompressed image = reader.readCompressedLevel();
                if ( image == null ) {
                    levels.clear();
                    return levels;
                }
                levels.add(image);
            }
        }
        return levels;
    }

    /// OWN (return): new elements; the caller holds them.
    public static ArrayList<RGBAImageCompressed> importLevels(File file)
    {
        /// OWN: closed by the other `importLevels`.
        PersistenceElement opened = openFile(file);
        return opened == null ? new ArrayList<RGBAImageCompressed>() : importLevels(opened, file.getPath());
    }

    /**
    The picture without its smaller versions, or the first side of a cube, as it is in the file.
    @return a `RGBAImageCompressed`, or a `RGBAImageUncompressed` if the file has plain colors or grays; null if it
    has floats or it can not be read (reported to the `Logger`)
    */
    /// OWN (return): new object, or null; the caller holds it.
    public static Image importImage(File file)
    {
        try ( ImagePersistenceDds reader = new ImagePersistenceDds() ) {
            if ( !reader.open(file) ) {
                return null;
            }
            if ( reader.isCompressed() ) {
                return reader.readCompressedLevel();
            }
            if ( reader.format == COLORS || reader.format == GRAY ) {
                return reader.readColorLevel();
            }
        }
        Logger.reportMessage(null, Logger.ERROR, "ImagePersistenceDds.importImage", file.getPath() + " is of floats");
        return null;
    }

    /**
    The same picture, decompressed here if it was compressed. The first row of the file is at the start of the memory,
    so a texture made of it has the same coordinates as one made of the picture of `importImage`.
    */
    /// OWN (return): new object, or null; the caller holds it.
    public static RGBAImageUncompressed importRGBA(File file)
    {
        Image image = importImage(file);
        if ( image instanceof RGBAImageCompressed ) {
            return ImageOperations.decompress((RGBAImageCompressed)image);
        }
        return (RGBAImageUncompressed)image;
    }
}

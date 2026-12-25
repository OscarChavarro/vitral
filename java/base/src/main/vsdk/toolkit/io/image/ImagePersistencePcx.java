package vsdk.toolkit.io.image;

import java.io.IOException;
import java.util.ArrayList;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.media.palette.RGBColorPalette;

/**
Writes an image of 256 indexed colors as a PCX file (version 5, one plane of 8 bits, run length encoded), as the
screenshots of the Doom engine: the header of HEADER_SIZE bytes, each index alone (an index with its two high bits
set goes after a run of 1, 0xC1), then PALETTE_MARKER and the 256 colors of the palette, 3 bytes each.
*/
public final class ImagePersistencePcx
{
    public static final int HEADER_SIZE = 128;
    public static final int PALETTE_MARKER = 0x0C;
    public static final int COLORS = 256;

    private ImagePersistencePcx()
    {
    }

    /**
    16 bits, little endian
    */
    private static void addShort(ArrayList<Integer> bytes, int value)
    {
        bytes.add(value & 0xFF);
        bytes.add((value >> 8) & 0xFF);
    }

    private static void addZeros(ArrayList<Integer> bytes, int count)
    {
        for ( int i = 0; i < count; i++ ) {
            bytes.add(0);
        }
    }

    /**
    A component of a color, from 0.0 to 1.0, as a byte
    */
    private static int toByte(double component)
    {
        final int value = (int)(component * 255.0 + 0.5);
        return value < 0 ? 0 : value > 255 ? 255 : value;
    }

    /**
    Writes the image of width x height indexes (unsigned bytes), row by row, with the first COLORS colors of the
    palette. Throws IOException when a write fails. The bytes of the file are put together, then written at once
    */
    public static void exportIndexedImage(PersistenceElement out, ArrayList<Integer> indexes, int width,
                                          int height, RGBColorPalette palette) throws IOException
    {
        ArrayList<Integer> bytes = new ArrayList<Integer>();

        // The header: the identifier, the version 5, the run length encoding and 8 bits for each pixel
        bytes.add(0x0A);
        bytes.add(5);
        bytes.add(1);
        bytes.add(8);
        // The window (from 0, 0 to width - 1, height - 1) and the resolution
        addShort(bytes, 0);
        addShort(bytes, 0);
        addShort(bytes, width - 1);
        addShort(bytes, height - 1);
        addShort(bytes, 1);
        addShort(bytes, 1);
        // The palette of the EGA, a reserved byte, one plane, the bytes of a line, a palette of colors and the filler
        addZeros(bytes, 48);
        bytes.add(0);
        bytes.add(1);
        addShort(bytes, width);
        addShort(bytes, 2);
        addZeros(bytes, 58);

        for ( int i = 0; i < width * height; i++ ) {
            final int index = indexes.get(i) & 0xFF;
            if ( (index & 0xC0) == 0xC0 ) {
                bytes.add(0xC1);
            }
            bytes.add(index);
        }

        bytes.add(PALETTE_MARKER);
        for ( int i = 0; i < COLORS; i++ ) {
            /// OWN: used only in this method; released at its end.
            final ColorRgb color = palette.getColorAt(i);
            bytes.add(color != null ? toByte(color.r()) : 0);
            bytes.add(color != null ? toByte(color.g()) : 0);
            bytes.add(color != null ? toByte(color.b()) : 0);
        }

        byte[] data = new byte[bytes.size()];
        for ( int i = 0; i < data.length; i++ ) {
            data[i] = (byte)(int)bytes.get(i);
        }
        try {
            out.writeBytes(data, 0, data.length);
        }
        catch ( IOException e ) {
            throw new IOException("ImagePersistencePcx: can not write the image", e);
        }
    }
}

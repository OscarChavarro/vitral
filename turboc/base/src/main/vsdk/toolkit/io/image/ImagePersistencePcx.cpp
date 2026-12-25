#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/image/ImagePersistencePcx.h"
#include "vsdk/toolkit/media/palette/RGBColorPalette.h"


/**
16 bits, little endian
*/
void ImagePersistencePcx::addShort(ArrayList<unsigned char> &bytes, long value)
{
    bytes.add(((unsigned char)(value & 0xFF)));
    bytes.add(((unsigned char)((value >> 8) & 0xFF)));
}

void ImagePersistencePcx::addZeros(ArrayList<unsigned char> &bytes, long count)
{
    for (long i = 0; i < count; i++)
    {
        bytes.add(0);
    }
}

/**
A component of a color, from 0.0 to 1.0, as a byte
*/
long ImagePersistencePcx::toByte(double component)
{
    const long value = ((long)(component * 255.0 + 0.5));
    return value < 0 ? 0 : value > 255 ? 255
                                       : value;
}

/**
The bytes of the file are put together, then written at once
*/
BOOLEAN ImagePersistencePcx::exportIndexedImage(PersistenceElement &out, const ArrayList<unsigned char> &indexes,
                                             long width, long height, const RGBColorPalette &palette,
                                             String *outProblemRef)
{
    long i;
    ArrayList<unsigned char> bytes;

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

    for (i = 0; i < width * height; i++)
    {
        const unsigned char index = indexes.get(i);
        if ((index & 0xC0) == 0xC0)
        {
            bytes.add(0xC1);
        }
        bytes.add(index);
    }

    bytes.add(PALETTE_MARKER);
    for (i = 0; i < COLORS; i++)
    {
        /// OWN: deleted in this function.
        const ColorRgb *color = palette.getColorAt(i);
        bytes.add(((unsigned char)(color != NULL ? toByte(color->r()) : 0)));
        bytes.add(((unsigned char)(color != NULL ? toByte(color->g()) : 0)));
        bytes.add(((unsigned char)(color != NULL ? toByte(color->b()) : 0)));
        delete color;
    }

    for (long done = 0; done < bytes.size(); done += 0x4000)
    {
        const long piece = bytes.size() - done < 0x4000 ? bytes.size() - done : 0x4000;

        if (out.writeBytes(&bytes.get(done), 0, (int)piece) != PERSISTENCE_OK)
        {
            *outProblemRef = "ImagePersistencePcx: can not write the image";
            return FALSE;
        }
    }
    return TRUE;
}

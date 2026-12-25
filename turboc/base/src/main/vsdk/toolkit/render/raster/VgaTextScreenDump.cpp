#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/font/VgaFont.h"
#include "vsdk/toolkit/render/raster/VgaTextScreenDump.h"

const long VgaTextScreenDump::COLORS[16] = {
    0x000000L, 0x0000AAL, 0x00AA00L, 0x00AAAAL, 0xAA0000L, 0xAA00AAL, 0xAA5500L, 0xAAAAAAL,
    0x555555L, 0x5555FFL, 0x55FF55L, 0x55FFFFL, 0xFF5555L, 0xFF55FFL, 0xFFFF55L, 0xFFFFFFL
};

VgaTextScreenDump::VgaTextScreenDump(const ArrayList<unsigned char> &inBytes)
    : bytes(), problem()
{
    if (inBytes.size() != SIZE)
    {
        // C++ port note: one String temporary per statement (gcc 2.7.2)
        problem = "VgaTextScreenDump: ";
        problem += String::valueOf((long)inBytes.size());
        problem += " bytes are not a screen of ";
        problem += String::valueOf((long)SIZE);
        return;
    }
    bytes = inBytes;
}

/**
The width of the image of the screen, in pixels
*/
int VgaTextScreenDump::getImageWidth(const VgaFont & /*font*/)
{
    return COLUMNS * VgaFont::GLYPH_WIDTH;
}

/**
The height of the image of the screen, in pixels
*/
int VgaTextScreenDump::getImageHeight(const VgaFont &font)
{
    return (int)(ROWS * font.getGlyphHeight());
}

/**
The image of the screen, its first row the top one
@param font the font of the characters
@param blinkingShown FALSE for the half of the blink in which the
characters that blink are not shown, only their background
@return a new image of getImageWidth(font) x getImageHeight(font) pixels,
owned by the caller (C++ port note: NULL when it does not fit in memory)
*/
RGBImageUncompressed *VgaTextScreenDump::computeImage(const VgaFont &font, BOOLEAN blinkingShown) const
{
    const long glyphHeight = font.getGlyphHeight();
    /// OWN: deleted in this function, returned to the caller.
    RGBImageUncompressed *image = new RGBImageUncompressed();
    long row;
    long column;
    long x;
    long y;

    if (image == NULL)
    {
        return NULL;
    }
    if (!image->init(getImageWidth(font), getImageHeight(font)))
    {
        delete image;
        return NULL;
    }
    for (row = 0; row < ROWS; row++)
    {
        for (column = 0; column < COLUMNS; column++)
        {
            const long character = getCharacter(column, row);
            const long foreground = COLORS[getForeground(column, row)];
            const long background = COLORS[getBackground(column, row)];
            const BOOLEAN shown = blinkingShown || !isBlinking(column, row);
            for (y = 0; y < glyphHeight; y++)
            {
                for (x = 0; x < VgaFont::GLYPH_WIDTH; x++)
                {
                    const long color = shown && font.isSet(character, x, y) ? foreground : background;
                    image->putPixel((int)(column * VgaFont::GLYPH_WIDTH + x), (int)(row * glyphHeight + y),
                                    (char)(color >> 16), (char)(color >> 8), (char)color);
                }
            }
        }
    }
    return image;
}

/**
The largest whole factor by which an image fits in a viewport, and 1 when
not even the image fits
*/
int VgaTextScreenDump::getScale(int imageWidth, int imageHeight, int viewportWidth, int viewportHeight)
{
    const int horizontal = viewportWidth / imageWidth;
    const int vertical = viewportHeight / imageHeight;
    const int scale = horizontal < vertical ? horizontal : vertical;

    return scale > 1 ? scale : 1;
}

/**
The first pixel, along one axis of the viewport, of an image of imageSize
pixels scaled by scale and centered in viewportSize pixels (negative when
the image does not fit)
*/
int VgaTextScreenDump::getOffset(int imageSize, int scale, int viewportSize)
{
    const long room = (long)viewportSize - (long)imageSize * scale;

    // Rounded down as Java's Math.floorDiv, also when it is negative
    if (room >= 0)
    {
        return (int)(room / 2);
    }
    return (int)(-((-room + 1) / 2));
}

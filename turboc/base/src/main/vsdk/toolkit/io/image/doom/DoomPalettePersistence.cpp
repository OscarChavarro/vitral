#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/image/doom/DoomPalettePersistence.h"
#include "vsdk/toolkit/media/palette/RGBColorPalette.h"

const char *const DoomPalettePersistence::PALETTES_TYPE = "vsdk.toolkit.media.palette.RGBColorPalette[]";
const char *const DoomPalettePersistence::PALETTE_TYPE = "vsdk.toolkit.media.palette.RGBColorPalette";
const char *const DoomPalettePersistence::COLOR_TYPE = "vsdk.toolkit.media.image.RGBPixel";

/**
C++ port note: NULL, with the message of the IOException of the cpp port in
`outProblem`, when the lump can not be read (Turbo C++ 3.0 has no exceptions)
*/
RGBColorPalette *DoomPalettePersistence::importPalette(PersistenceElement &in, long length, String *outProblem)
{
    RGBColorPalette *palette;
    PersistenceLabel *label;
    int status;
    long i;

    if (length < PALETTE_SIZE)
    {
        *outProblem = "DoomPalettePersistence: the lump is shorter than a palette";
        return NULL;
    }
    // A new palette has 256 gray levels
    palette = new RGBColorPalette();
    if (palette == NULL)
    {
        *outProblem = "DoomPalettePersistence: out of memory";
        return NULL;
    }
    palette->init(COLORS);
    label = in.startLabel(PALETTE_TYPE, "palette");
    status = PERSISTENCE_OK;
    for (i = 0; i < COLORS && status == PERSISTENCE_OK; i++)
    {
        PersistenceLabel *colorLabel = in.startLabel(COLOR_TYPE, "color");
        int red = 0;
        int green = 0;
        int blue = 0;
        status = in.readUInt8(&red);
        if (status == PERSISTENCE_OK)
        {
            status = in.readUInt8(&green);
        }
        if (status == PERSISTENCE_OK)
        {
            status = in.readUInt8(&blue);
        }
        in.endLabel(colorLabel);
        if (status == PERSISTENCE_OK)
        {
            palette->setColorAt((int)i, red / 255.0, green / 255.0, blue / 255.0);
        }
    }
    in.endLabel(label);
    if (status != PERSISTENCE_OK)
    {
        delete palette;
        *outProblem = "DoomPalettePersistence: can not read the lump";
        return NULL;
    }
    return palette;
}

BOOLEAN DoomPalettePersistence::importPalettes(PersistenceElement &in, long length,
                                               ArrayList<RGBColorPalette *> *outPalettes, String *outProblem)
{
    const long count = length / PALETTE_SIZE;
    ArrayList<RGBColorPalette *> palettes;
    PersistenceLabel *label;
    long k;

    if (count <= 0)
    {
        *outProblem = "DoomPalettePersistence: the lump is shorter than a palette";
        return FALSE;
    }
    label = in.startLabel(PALETTES_TYPE, "palettes");
    for (k = 0; k < count; k++)
    {
        RGBColorPalette *palette = importPalette(in, PALETTE_SIZE, outProblem);
        if (palette == NULL)
        {
            long j;
            in.endLabel(label);
            for (j = 0; j < palettes.size(); j++)
            {
                delete palettes.get(j);
            }
            return FALSE;
        }
        palettes.add(palette);
    }
    in.endLabel(label);
    outPalettes->addAll(palettes);
    return TRUE;
}

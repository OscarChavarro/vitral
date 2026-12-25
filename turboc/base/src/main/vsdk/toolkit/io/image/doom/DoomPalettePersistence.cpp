#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/image/doom/DoomPalettePersistence.h"
#include "vsdk/toolkit/media/palette/RGBColorPalette.h"

const char *const DoomPalettePersistence::PALETTES_TYPE = "vsdk.toolkit.media.palette.RGBColorPalette[]";
const char *const DoomPalettePersistence::PALETTE_TYPE = "vsdk.toolkit.media.palette.RGBColorPalette";
const char *const DoomPalettePersistence::COLOR_TYPE = "vsdk.toolkit.media.image.RGBPixel";

/**
C++ port note: NULL, with the message of the IOException of the cpp port in
`outProblemRef`, when the lump can not be read (Turbo C++ 3.0 has no exceptions)
*/
RGBColorPalette *DoomPalettePersistence::importPalette(PersistenceElement &in, long length, String *outProblemRef)
{
    /// OWN: deleted in this function, returned to the caller.
    RGBColorPalette *palette;
    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *labelRef;
    int status;
    long i;

    if (length < PALETTE_SIZE)
    {
        *outProblemRef = "DoomPalettePersistence: the lump is shorter than a palette";
        return NULL;
    }
    // A new palette has 256 gray levels
    palette = new RGBColorPalette();
    if (palette == NULL)
    {
        *outProblemRef = "DoomPalettePersistence: out of memory";
        return NULL;
    }
    palette->init(COLORS);
    labelRef = in.startLabel(PALETTE_TYPE, "palette");
    status = PERSISTENCE_OK;
    for (i = 0; i < COLORS && status == PERSISTENCE_OK; i++)
    {
        /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
        /// deleted here.
        PersistenceLabel *colorLabelRef = in.startLabel(COLOR_TYPE, "color");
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
        in.endLabel(colorLabelRef);
        if (status == PERSISTENCE_OK)
        {
            palette->setColorAt((int)i, red / 255.0, green / 255.0, blue / 255.0);
        }
    }
    in.endLabel(labelRef);
    if (status != PERSISTENCE_OK)
    {
        delete palette;
        *outProblemRef = "DoomPalettePersistence: can not read the lump";
        return NULL;
    }
    return palette;
}

BOOLEAN DoomPalettePersistence::importPalettes(PersistenceElement &in, long length,
                                               ArrayList<RGBColorPalette *> *outPalettesRef, String *outProblemRef)
{
    const long count = length / PALETTE_SIZE;
    ArrayList<RGBColorPalette *> palettes;
    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *labelRef;
    long k;

    if (count <= 0)
    {
        *outProblemRef = "DoomPalettePersistence: the lump is shorter than a palette";
        return FALSE;
    }
    labelRef = in.startLabel(PALETTES_TYPE, "palettes");
    for (k = 0; k < count; k++)
    {
        /// OWN: handed to list `palettes`.
        RGBColorPalette *palette = importPalette(in, PALETTE_SIZE, outProblemRef);
        if (palette == NULL)
        {
            long j;
            in.endLabel(labelRef);
            for (j = 0; j < palettes.size(); j++)
            {
                delete palettes.get(j);
            }
            return FALSE;
        }
        palettes.add(palette);
    }
    in.endLabel(labelRef);
    outPalettesRef->addAll(palettes);
    return TRUE;
}

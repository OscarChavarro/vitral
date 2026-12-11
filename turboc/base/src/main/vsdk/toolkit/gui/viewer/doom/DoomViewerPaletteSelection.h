#ifndef __DOOM_VIEWER_PALETTE_SEL__
#define __DOOM_VIEWER_PALETTE_SEL__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

/**
A palette of a lump of palettes (PLAYPAL), and the color of it the user
points to, as `DoomViewerElementPath` gives them. It is immutable.

C++ port of Java's `vsdk.toolkit.gui.viewer.doom.DoomViewerPaletteSelection`.
C++ port note: it is a value, copied where Java shares the reference.
*/
class DoomViewerPaletteSelection {
private:
    String lump;
    long palette;
    long color;

public:
    /**
    @param lump the name of the lump, such as `"PLAYPAL"`
    @param palette the index of the palette in the lump
    @param color the index of the selected color, or -1 for none
    */
    DoomViewerPaletteSelection(const String& lump, long palette, long color);

    const String& getLump() const;
    long getPalette() const;
    long getColor() const;
    String getPaletteName() const;
};

inline DoomViewerPaletteSelection::DoomViewerPaletteSelection(
    const String& inLump, long inPalette, long inColor)
    : lump(inLump), palette(inPalette), color(inColor)
{
}

inline const String& DoomViewerPaletteSelection::getLump() const
{
    return lump;
}

inline long DoomViewerPaletteSelection::getPalette() const
{
    return palette;
}

/**
@return the index of the selected color, or -1 for none
*/
inline long DoomViewerPaletteSelection::getColor() const
{
    return color;
}

/**
@return the name of the palette in a HUD, such as `"palette[0]"`
*/
inline String DoomViewerPaletteSelection::getPaletteName() const
{
    String name("palette[");
    name += String::valueOf(palette);
    name += "]";
    return name;
}

#endif

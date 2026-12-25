#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/palette/RGBColorPalette.h"
#include "vsdk/toolkit/media/doom/DoomColorMap.h"

/**
The palette that the map gives: its color i is the color of the palette
at the index that the map gives to i, as the Doom engine draws a texel i
under this light
@param palette a palette of DoomColorMaps::COLORS colors (one of PLAYPAL)
@param outRemappedRef receives the palette, of the same size (C++ port note:
Java gives a new palette; a palette is not copied here)
*/
void DoomColorMap::remap(const RGBColorPalette &palette, RGBColorPalette *outRemappedRef) const
{
    long i;

    outRemappedRef->init((int)indexes.size());
    for (i = 0; i < indexes.size(); i++)
    {
        /// OWN: deleted in this function.
        ColorRgb *color = palette.getColorAt((int)getIndex(i));
        if (color != NULL)
        {
            outRemappedRef->setColorAt((int)i, color->r(), color->g(), color->b());
        }
        delete color;
    }
}

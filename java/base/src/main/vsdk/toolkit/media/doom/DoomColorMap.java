package vsdk.toolkit.media.doom;

// VSDK classes
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.media.palette.RGBColorPalette;

/**
One light map of the Doom engine: the index of the palette that each of the 256 indexes of the palette becomes
under one level of light, or tinted (one of the maps of the COLORMAP lump).
*/
public class DoomColorMap
{
    private final byte[] indexes;

    /**
    indexes has DoomColorMaps.COLORS indexes (unsigned bytes)
    */
    public DoomColorMap(byte[] inIndexes)
    {
        indexes = inIndexes.clone();
    }

    /**
    The index of the palette that the map gives to the index color
    */
    public int getIndex(int color)
    {
        return indexes[color] & 0xFF;
    }

    /**
    The palette that the map gives: its color i is the color of the palette
    at the index that the map gives to i, as the Doom engine draws a texel i
    under this light
    @param palette a palette of DoomColorMaps.COLORS colors (one of PLAYPAL)
    @return a new palette, of the same size
    */
    /// OWN (return): new object; the caller holds it.
    public RGBColorPalette remap(RGBColorPalette palette)
    {
        /// OWN: returned to the caller.
        RGBColorPalette remapped = new RGBColorPalette();
        remapped.init(indexes.length);
        for ( int i = 0; i < indexes.length; i++ ) {
            /// OWN: used only in this method; released at its end.
            ColorRgb color = palette.getColorAt(getIndex(i));
            remapped.setColorAt(i, color.getR(), color.getG(), color.getB());
        }
        return remapped;
    }
}

package vsdk.toolkit.gui.viewer.doom;

/**
A palette of a lump of palettes (PLAYPAL), and the color of it the user
points to, as `DoomViewerElementPath` gives them.
*/
public final class DoomViewerPaletteSelection
{
    private final String lump;
    private final int palette;
    private final int color;

    /**
    @param lump the name of the lump, such as `"PLAYPAL"`
    @param palette the index of the palette in the lump
    @param color the index of the selected color, or -1 for none
    */
    public DoomViewerPaletteSelection(String lump, int palette, int color)
    {
        this.lump = lump;
        this.palette = palette;
        this.color = color;
    }

    public String getLump()
    {
        return lump;
    }

    public int getPalette()
    {
        return palette;
    }

    /** @return the index of the selected color, or -1 for none */
    public int getColor()
    {
        return color;
    }

    /** @return the name of the palette in a HUD, such as `"palette[0]"` */
    public String getPaletteName()
    {
        return "palette[" + palette + "]";
    }
}

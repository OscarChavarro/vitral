package vsdk.toolkit.gui.viewer.doom;

import java.util.regex.Matcher;
import java.util.regex.Pattern;

/**
The element paths a viewer of the WAD files of the Doom engine understands
(see `GuiViewerController`), for the overlay that
`DoomWadPersistence.importWad` describes:

| Path (prefix) | Selection |
|---|---|
| `wad.contents.<lump>`, with type `RGBColorPalette[]` | the first palette of the lump |
| `wad.contents.<lump>.palette[k]` | the palette k of the lump |
| `wad.contents.<lump>.palette[k].color[i]` | the palette k, pointing to its color i |

A path that goes deeper than a color (its `red`, `green` or `blue`) selects
that color; any other path selects nothing.
*/
public final class DoomViewerElementPath
{
    public static final String ROOT = "wad";
    private static final String CONTENTS = "contents";
    private static final String PALETTES_TYPE = "RGBColorPalette[]";
    private static final Pattern PALETTE = Pattern.compile("^palette\\[(\\d{1,9})\\]$");
    private static final Pattern COLOR = Pattern.compile("^color\\[(\\d{1,9})\\]$");

    private DoomViewerElementPath()
    {
    }

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the palette the path names, or null when it names no palette
    */
    public static DoomViewerPaletteSelection paletteOf(String elementName, String type)
    {
        final String[] segments = elementName.split("\\.", -1);
        if ( segments.length < 3 || !segments[0].equals(ROOT) || !segments[1].equals(CONTENTS) ) {
            return null;
        }
        final String lump = segments[2];
        if ( segments.length == 3 ) {
            return type.equals(PALETTES_TYPE) ? new DoomViewerPaletteSelection(lump, 0, -1) : null;
        }
        final Matcher palette = PALETTE.matcher(segments[3]);
        if ( !palette.matches() ) {
            return null;
        }
        final int paletteIndex = Integer.parseInt(palette.group(1));
        if ( segments.length == 4 ) {
            return new DoomViewerPaletteSelection(lump, paletteIndex, -1);
        }
        final Matcher color = COLOR.matcher(segments[4]);
        if ( !color.matches() ) {
            return null;
        }
        return new DoomViewerPaletteSelection(lump, paletteIndex, Integer.parseInt(color.group(1)));
    }
}

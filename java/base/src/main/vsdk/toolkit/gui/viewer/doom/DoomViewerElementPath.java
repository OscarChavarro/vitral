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
| `wad.contents.<lump>`, with type `DoomColorMaps` | the first light map of the lump |
| `wad.contents.<lump>.colorMap[k]` | the light map k of the lump |
| `wad.contents.<lump>`, with type `DoomTextScreen` | the screen of text of the lump (ENDOOM) |

A path that goes deeper than a color (its `red`, `green` or `blue`) selects
that color, and one deeper than a light map selects the map; any other path
selects nothing.
*/
public final class DoomViewerElementPath
{
    public static final String ROOT = "wad";
    private static final String CONTENTS = "contents";
    private static final String PALETTES_TYPE = "RGBColorPalette[]";
    private static final Pattern PALETTE = Pattern.compile("^palette\\[(\\d{1,9})\\]$");
    private static final Pattern COLOR = Pattern.compile("^color\\[(\\d{1,9})\\]$");
    private static final String COLOR_MAPS_TYPE = "DoomColorMaps";
    private static final Pattern COLOR_MAP = Pattern.compile("^colorMap\\[(\\d{1,9})\\]$");
    private static final String TEXT_SCREEN_TYPE = "DoomTextScreen";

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

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the light map the path names, or null when it names no light map
    */
    public static DoomViewerColorMapSelection colorMapOf(String elementName, String type)
    {
        final String[] segments = elementName.split("\\.", -1);
        if ( segments.length < 3 || !segments[0].equals(ROOT) || !segments[1].equals(CONTENTS) ) {
            return null;
        }
        final String lump = segments[2];
        if ( segments.length == 3 ) {
            return type.equals(COLOR_MAPS_TYPE) ? new DoomViewerColorMapSelection(lump, 0) : null;
        }
        final Matcher map = COLOR_MAP.matcher(segments[3]);
        return map.matches() ? new DoomViewerColorMapSelection(lump, Integer.parseInt(map.group(1))) : null;
    }

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the lump of the screen of text the path names, or null when it
    names no screen
    */
    public static String textScreenOf(String elementName, String type)
    {
        final String[] segments = elementName.split("\\.", -1);
        if ( segments.length != 3 || !segments[0].equals(ROOT) || !segments[1].equals(CONTENTS) ||
             !type.equals(TEXT_SCREEN_TYPE) ) {
            return null;
        }
        return segments[2];
    }
}

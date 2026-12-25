package vsdk.toolkit.io.geometry.doom.wad;

import java.util.ArrayList;

/**
What each lump of a WAD of Doom holds, from its name and its place in the directory, so that each one is read by its
reader: the maps (a lump named as the map, then the lumps of the map), the flats, sprites and patches of walls
between their markers (F_START and F_END, S_START and S_END, P_START and P_END, and the ones inside them as F1_START),
and the other lumps by their names: the ones that start with STCFN are the characters of the font of the messages, the
other ones that start with ST the pictures of the HUD (the status bar with its digits, keys and faces), and the ones
that start with M_, WI, END (but ENDOOM, a screen of text), AMMNUM or BRDR those of the GUI (the menus, the screens
between two maps, the ones of the end of the game, the small digits of the ammunition, and the border of the view when
it is smaller than the screen), and so are the title and the other screens of the game (GUI_SCREEN_NAMES). Any other
lump is taken as a picture too, in the format of the patches.
*/
public final class DoomLumpKinds
{
    public static final int MARKER = 0;
    public static final int MAP = 1;
    public static final int MAP_DATA = 2;
    public static final int PALETTE = 3;
    public static final int COLOR_MAPS = 4;
    public static final int TEXT_SCREEN = 5;
    public static final int TEXTURE_DEFINITIONS = 6;
    public static final int PATCH_NAMES = 7;
    public static final int FLAT = 8;
    public static final int SPRITE = 9;
    public static final int WALL_PATCH = 10;
    public static final int PICTURE = 11;
    public static final int SOUND = 12;
    public static final int PC_SPEAKER_SOUND = 13;
    public static final int MUSIC = 14;
    public static final int DEMO = 15;
    public static final int INSTRUMENT_BANK = 16;
    public static final int GUS_PATCHES = 17;
    public static final int HUD_PICTURE = 18;
    public static final int GUI_PICTURE = 19;
    public static final int FONT_PICTURE = 20;
    public static final int KINDS = 21;

    /// The lumps that follow the lump of a map
    private static final int MAP_DATA_COUNT = 10;
    /// BORROW: constant.
    private static final String[] MAP_DATA_NAMES = {
        "THINGS", "LINEDEFS", "SIDEDEFS", "VERTEXES", "SEGS", "SSECTORS", "NODES", "SECTORS", "REJECT", "BLOCKMAP"
    };
    /// The pictures of the whole screen that belong to the GUI
    /// BORROW: constant.
    private static final String[] GUI_SCREEN_NAMES = {
        "TITLEPIC", "CREDIT", "HELP1", "INTERPIC", "VICTORY2", "PFUB1", "PFUB2"
    };
    /// BORROW: constant.
    private static final String[] KIND_NAMES = {
        "marker", "map", "mapData", "palette", "colorMaps", "textScreen", "textureDefinitions", "patchNames", "flat",
        "sprite", "wallPatch", "picture", "sound", "pcSpeakerSound", "music", "demo", "instrumentBank", "gusPatches",
        "hudPicture", "guiPicture", "fontPicture"
    };

    private DoomLumpKinds()
    {
    }

    private static boolean isDigit(char c)
    {
        return c >= '0' && c <= '9';
    }

    /**
    ExMy of Doom and MAPxx of Doom II
    */
    private static boolean isMapName(String name)
    {
        if ( name.length() == 4 && name.charAt(0) == 'E' && name.charAt(2) == 'M' ) {
            return isDigit(name.charAt(1)) && isDigit(name.charAt(3));
        }
        return name.length() == 5 && name.startsWith("MAP") && isDigit(name.charAt(3)) && isDigit(name.charAt(4));
    }

    /**
    The lumps that follow the lump of a map
    */
    private static boolean isMapData(String name)
    {
        for ( int i = 0; i < MAP_DATA_COUNT; i++ ) {
            if ( name.equals(MAP_DATA_NAMES[i]) ) {
                return true;
            }
        }
        return false;
    }

    /**
    The kind of a lump outside the markers and the maps
    */
    private static int kindByName(String name)
    {
        if ( name.equals("PLAYPAL") ) {
            return PALETTE;
        }
        if ( name.equals("COLORMAP") ) {
            return COLOR_MAPS;
        }
        if ( name.equals("ENDOOM") ) {
            return TEXT_SCREEN;
        }
        if ( name.equals("TEXTURE1") || name.equals("TEXTURE2") ) {
            return TEXTURE_DEFINITIONS;
        }
        if ( name.equals("PNAMES") ) {
            return PATCH_NAMES;
        }
        if ( name.equals("GENMIDI") ) {
            return INSTRUMENT_BANK;
        }
        if ( name.equals("DMXGUS") || name.equals("DMXGUSC") ) {
            return GUS_PATCHES;
        }
        if ( name.startsWith("DEMO") ) {
            return DEMO;
        }
        if ( name.startsWith("DS") ) {
            return SOUND;
        }
        if ( name.startsWith("DP") ) {
            return PC_SPEAKER_SOUND;
        }
        if ( name.startsWith("D_") ) {
            return MUSIC;
        }
        if ( name.startsWith("STCFN") ) {
            return FONT_PICTURE;
        }
        if ( name.startsWith("ST") ) {
            return HUD_PICTURE;
        }
        if ( name.startsWith("M_") || name.startsWith("WI") || name.startsWith("END") ||
             name.startsWith("AMMNUM") || name.startsWith("BRDR") ) {
            return GUI_PICTURE;
        }
        for ( int i = 0; i < GUI_SCREEN_NAMES.length; i++ ) {
            if ( name.equals(GUI_SCREEN_NAMES[i]) ) {
                return GUI_PICTURE;
            }
        }
        return PICTURE;
    }

    /**
    The kind of each lump of the directory, in its order
    */
    public static ArrayList<Integer> classify(WadDirectory directory)
    {
        ArrayList<Integer> kinds = new ArrayList<Integer>();
        // The kind of the lumps between markers, and how many markers are open
        int sectionKind = PICTURE;
        int open = 0;
        boolean inMap = false;

        for ( int i = 0; i < directory.getLumpCount(); i++ ) {
            final String name = directory.getLump(i).getName();
            if ( name.endsWith("_START") ) {
                final char section = name.charAt(0);
                if ( open == 0 ) {
                    sectionKind = section == 'F' ? FLAT : section == 'S' ? SPRITE :
                        section == 'P' ? WALL_PATCH : PICTURE;
                }
                open++;
                inMap = false;
                kinds.add(MARKER);
            }
            else if ( name.endsWith("_END") ) {
                open = open > 0 ? open - 1 : 0;
                kinds.add(MARKER);
            }
            else if ( open > 0 ) {
                kinds.add(sectionKind);
            }
            else if ( isMapName(name) ) {
                inMap = true;
                kinds.add(MAP);
            }
            else if ( inMap && isMapData(name) ) {
                kinds.add(MAP_DATA);
            }
            else {
                inMap = false;
                kinds.add(kindByName(name));
            }
        }
        return kinds;
    }

    /**
    The name of a kind, as "flat" or "pcSpeakerSound"
    */
    public static String getName(int kind)
    {
        return kind >= 0 && kind < KINDS ? KIND_NAMES[kind] : "unknown";
    }
}

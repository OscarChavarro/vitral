#include "vsdk/toolkit/io/geometry/doom/wad/DoomLumpKinds.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadDirectory.h"

const char *const DoomLumpKinds::MAP_DATA_NAMES[MAP_DATA_COUNT] = {
    "THINGS", "LINEDEFS", "SIDEDEFS", "VERTEXES", "SEGS", "SSECTORS", "NODES", "SECTORS", "REJECT", "BLOCKMAP"
};
const char *const DoomLumpKinds::GUI_SCREEN_NAMES[GUI_SCREEN_COUNT] = {
    "TITLEPIC", "CREDIT", "HELP1", "INTERPIC", "VICTORY2", "PFUB1", "PFUB2"
};
const char *const DoomLumpKinds::KIND_NAMES[KINDS] = {
    "marker", "map", "mapData", "palette", "colorMaps", "textScreen", "textureDefinitions", "patchNames", "flat",
    "sprite", "wallPatch", "picture", "sound", "pcSpeakerSound", "music", "demo", "instrumentBank", "gusPatches",
    "hudPicture", "guiPicture", "fontPicture"
};

BOOLEAN DoomLumpKinds::isDigit(char c)
{
    return c >= '0' && c <= '9';
}

/**
ExMy of Doom and MAPxx of Doom II
*/
BOOLEAN DoomLumpKinds::isMapName(const String &name)
{
    if (name.length() == 4 && name.charAt(0) == 'E' && name.charAt(2) == 'M')
    {
        return isDigit(name.charAt(1)) && isDigit(name.charAt(3));
    }
    return name.length() == 5 && name.startsWith("MAP") && isDigit(name.charAt(3)) && isDigit(name.charAt(4));
}

/**
The lumps that follow the lump of a map
*/
BOOLEAN DoomLumpKinds::isMapData(const String &name)
{
    for (long i = 0; i < MAP_DATA_COUNT; i++)
    {
        if (name.equals(MAP_DATA_NAMES[i]))
        {
            return TRUE;
        }
    }
    return FALSE;
}

/**
The kind of a lump outside the markers and the maps
*/
long DoomLumpKinds::kindByName(const String &name)
{
    if (name.equals("PLAYPAL"))
    {
        return PALETTE;
    }
    if (name.equals("COLORMAP"))
    {
        return COLOR_MAPS;
    }
    if (name.equals("ENDOOM"))
    {
        return TEXT_SCREEN;
    }
    if (name.equals("TEXTURE1") || name.equals("TEXTURE2"))
    {
        return TEXTURE_DEFINITIONS;
    }
    if (name.equals("PNAMES"))
    {
        return PATCH_NAMES;
    }
    if (name.equals("GENMIDI"))
    {
        return INSTRUMENT_BANK;
    }
    if (name.equals("DMXGUS") || name.equals("DMXGUSC"))
    {
        return GUS_PATCHES;
    }
    if (name.startsWith("DEMO"))
    {
        return DEMO;
    }
    if (name.startsWith("DS"))
    {
        return SOUND;
    }
    if (name.startsWith("DP"))
    {
        return PC_SPEAKER_SOUND;
    }
    if (name.startsWith("D_"))
    {
        return MUSIC;
    }
    if (name.startsWith("STCFN"))
    {
        return FONT_PICTURE;
    }
    if (name.startsWith("ST"))
    {
        return HUD_PICTURE;
    }
    if (name.startsWith("M_") || name.startsWith("WI") || name.startsWith("END") || name.startsWith("AMMNUM") ||
        name.startsWith("BRDR"))
    {
        return GUI_PICTURE;
    }
    for (long i = 0; i < GUI_SCREEN_COUNT; i++)
    {
        if (name.equals(GUI_SCREEN_NAMES[i]))
        {
            return GUI_PICTURE;
        }
    }
    return PICTURE;
}

ArrayList<long> DoomLumpKinds::classify(const WadDirectory &directory)
{
    ArrayList<long> kinds;
    // The kind of the lumps between markers, and how many markers are open
    long sectionKind = PICTURE;
    long open = 0;
    BOOLEAN inMap = FALSE;

    for (long i = 0; i < directory.getLumpCount(); i++)
    {
        const String &name = directory.getLump(i).getName();
        if (name.endsWith("_START"))
        {
            const char section = name.charAt(0);
            if (open == 0)
            {
                // C++ port note: the constants are enumerators of different
                // enumerations, as longs in the conditional
                sectionKind = section == 'F' ? (long)FLAT : section == 'S' ? (long)SPRITE
                                                  : section == 'P'   ? (long)WALL_PATCH
                                                                     : (long)PICTURE;
            }
            open++;
            inMap = FALSE;
            kinds.add(MARKER);
        }
        else if (name.endsWith("_END"))
        {
            open = open > 0 ? open - 1 : 0;
            kinds.add(MARKER);
        }
        else if (open > 0)
        {
            kinds.add(sectionKind);
        }
        else if (isMapName(name))
        {
            inMap = TRUE;
            kinds.add(MAP);
        }
        else if (inMap && isMapData(name))
        {
            kinds.add(MAP_DATA);
        }
        else
        {
            inMap = FALSE;
            kinds.add(kindByName(name));
        }
    }
    return kinds;
}

String DoomLumpKinds::getName(long kind)
{
    if (kind >= 0 && kind < KINDS)
    {
        return String(KIND_NAMES[kind]);
    }
    return String("unknown");
}

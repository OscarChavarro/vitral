#ifndef __VSDK_DOOM_LUMP_KINDS__
#define __VSDK_DOOM_LUMP_KINDS__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"

class WadDirectory;

/**
What each lump of a WAD of Doom holds, from its name and its place in the directory, so that each one is read by its
reader: the maps (a lump named as the map, then the lumps of the map), the flats, sprites and patches of walls
between their markers (F_START and F_END, S_START and S_END, P_START and P_END, and the ones inside them as F1_START),
and the other lumps by their names. The lumps of Doom that none of these names are pictures in the format of the
patches (the screens, the menus, the status bar, the fonts).
*/
class DoomLumpKinds
{
  public:
    static constexpr int MARKER = 0;
    static constexpr int MAP = 1;
    static constexpr int MAP_DATA = 2;
    static constexpr int PALETTE = 3;
    static constexpr int COLOR_MAPS = 4;
    static constexpr int TEXT_SCREEN = 5;
    static constexpr int TEXTURE_DEFINITIONS = 6;
    static constexpr int PATCH_NAMES = 7;
    static constexpr int FLAT = 8;
    static constexpr int SPRITE = 9;
    static constexpr int WALL_PATCH = 10;
    static constexpr int PICTURE = 11;
    static constexpr int SOUND = 12;
    static constexpr int PC_SPEAKER_SOUND = 13;
    static constexpr int MUSIC = 14;
    static constexpr int DEMO = 15;
    static constexpr int INSTRUMENT_BANK = 16;
    static constexpr int GUS_PATCHES = 17;
    static constexpr int KINDS = 18;

  private:
    /// The lumps that follow the lump of a map
    static constexpr int MAP_DATA_COUNT = 10;
    static constexpr const char *MAP_DATA_NAMES[MAP_DATA_COUNT] = {
        "THINGS", "LINEDEFS", "SIDEDEFS", "VERTEXES", "SEGS", "SSECTORS", "NODES", "SECTORS", "REJECT", "BLOCKMAP"
    };
    static constexpr const char *KIND_NAMES[KINDS] = {
        "marker", "map", "mapData", "palette", "colorMaps", "textScreen", "textureDefinitions", "patchNames", "flat",
        "sprite", "wallPatch", "picture", "sound", "pcSpeakerSound", "music", "demo", "instrumentBank", "gusPatches"
    };

    static bool isMapName(const java::String &name);
    static bool isMapData(const java::String &name);
    static bool isDigit(char c);
    static int kindByName(const java::String &name);

  public:
    /**
    The kind of each lump of the directory, in its order
    */
    static java::ArrayList<int> classify(const WadDirectory &directory);

    /**
    The name of a kind, as "flat" or "pcSpeakerSound"
    */
    static java::String getName(int kind);
};

#endif

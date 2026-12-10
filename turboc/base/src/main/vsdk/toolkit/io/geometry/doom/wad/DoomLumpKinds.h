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
    enum { MARKER = 0 };
    enum { MAP = 1 };
    enum { MAP_DATA = 2 };
    enum { PALETTE = 3 };
    enum { COLOR_MAPS = 4 };
    enum { TEXT_SCREEN = 5 };
    enum { TEXTURE_DEFINITIONS = 6 };
    enum { PATCH_NAMES = 7 };
    enum { FLAT = 8 };
    enum { SPRITE = 9 };
    enum { WALL_PATCH = 10 };
    enum { PICTURE = 11 };
    enum { SOUND = 12 };
    enum { PC_SPEAKER_SOUND = 13 };
    enum { MUSIC = 14 };
    enum { DEMO = 15 };
    enum { INSTRUMENT_BANK = 16 };
    enum { GUS_PATCHES = 17 };
    enum { KINDS = 18 };

  private:
    /// The lumps that follow the lump of a map
    enum { MAP_DATA_COUNT = 10 };
    static const char *const MAP_DATA_NAMES[MAP_DATA_COUNT];
    static const char *const KIND_NAMES[KINDS];

    static BOOLEAN isMapName(const String &name);
    static BOOLEAN isMapData(const String &name);
    static BOOLEAN isDigit(char c);
    static long kindByName(const String &name);

  public:
    /**
    The kind of each lump of the directory, in its order
    */
    static ArrayList<long> classify(const WadDirectory &directory);

    /**
    The name of a kind, as "flat" or "pcSpeakerSound"
    */
    static String getName(long kind);
};

#endif

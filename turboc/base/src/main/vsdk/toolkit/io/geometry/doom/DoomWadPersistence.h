#ifndef __VSDK_DOOM_WAD_PERSIST__
#define __VSDK_DOOM_WAD_PERSIST__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/doom/wad/WadDirectory.h"

class DoomPatchNames;
class PersistenceElement;

/**
Reads a whole WAD file of the Doom engine: its header, the contents of every
lump with the reader of its kind (DoomLumpKinds), and its directory, so that
a MonitoredPersistenceElement describes all of its bytes.

Each lump is read inside a label named as the lump, whose type is the class
of what its reader gives (RGBColorPalette[] for PLAYPAL, DoomColorMaps), or
else the name of its kind ("map", "flat"...). A map is its marker and the lumps
that follow it, read with the readers of DoomMapPersistence; inside it,
LINEDEFS, SIDEDEFS, VERTEXES and SECTORS are grouped in a label named
Geometry, and SEGS, SSECTORS and NODES, the 2D BSP of the map (DoomBspTree),
in one named Bsp2D. SECTORS is read with the geometry, before the BSP that
is before it in the file, so the range of Geometry holds that of Bsp2D. PNAMES is read
before the other lumps, since the texture definitions name its patches.

The lumps of contents are put in folders by their kind, which the directory
tells without reading the maps: the maps in a label named Levels, the flats
(between F_START and F_END) in one named FlatTextures, and the patches of the
walls (between P_START and P_END), the pieces that TEXTURE1 and TEXTURE2 put
together into the textures of the walls, in one named WallTextures, the
sprites (between S_START and S_END) in one named Sprites, the pictures of the
HUD (ST*: the status bar, its digits, keys and faces) in one named HUD, the
characters of the font of the messages (STCFN*) in one named FONT, the
pictures of the GUI (the menus, M_*, the screens between two maps, WI*, and
the ones of the end of the game, END*, the digits of the ammunition, AMMNUM*,
the border of the view, BRDR*, the title, TITLEPIC, and the other screens,
CREDIT, HELP1, INTERPIC, VICTORY2, PFUB1 and PFUB2) and the screen of text that
the game leaves at its end (ENDOOM) in one named GUI, the demos in one named
Demos, the sounds, the digitized ones (DS*) and those of the PC speaker (DP*),
in one named Sounds, and the music (D_*), which is read as the events of MIDI,
in one named MIDI, and the tables that make the textures of the walls out of
their patches (TEXTURE1, TEXTURE2 and PNAMES), in one named Patches. The other
lumps are directly in contents.
The lumps of a folder are read one after the other, in the order of the
directory (PNAMES before the others), when the first of them comes, so a folder
need not be contiguous in the file: in DOOM.WAD the music (D_*) lies between runs of sounds, and the
GUI, from ENDOOM to the last WI*, holds the maps, the sounds and the HUD, which
holds the font, as Geometry holds Bsp2D.
Markers are not read, demos are read by DoomDemoPersistence, and a lump that its reader
refuses (a lump named as a picture that is not one, a map of Hexen) stays as
what was read of it. The header and the directory that can not be read
throw java::IOException.

C++ port note: what the readers give is released at once, as only the
reading of the bytes matters here. Without exceptions (Turbo C++ 3.0), each
operation returns FALSE and writes the message of the IOException of the cpp
port in `outProblem` when it fails, and its result in its `out` parameter.
*/
class DoomWadPersistence
{
  private:
    /// BORROW: string constant; never deleted.
    static const char *const CONTENTS_TYPE;
    /// BORROW: string constant; never deleted.
    static const char *const DEMO_TYPE;
    /// BORROW: string constant; never deleted.
    static const char *const PALETTES_TYPE;
    /// BORROW: string constant; never deleted.
    static const char *const COLOR_MAPS_TYPE;
    /// BORROW: string constant; never deleted.
    static const char *const TEXT_SCREEN_TYPE;
    /// BORROW: string constant; never deleted.
    static const char *const GEOMETRY_TYPE;
    /// BORROW: string constant; never deleted.
    static const char *const BSP_2D_TYPE;
    /// BORROW: string constant; never deleted.
    static const char *const LEVELS_TYPE;
    /// BORROW: string constant; never deleted.
    static const char *const FLAT_TEXTURES_TYPE;
    /// BORROW: string constant; never deleted.
    static const char *const WALL_TEXTURES_TYPE;
    /// BORROW: string constant; never deleted.
    static const char *const SPRITES_TYPE;
    /// BORROW: string constant; never deleted.
    static const char *const HUD_TYPE;
    /// BORROW: string constant; never deleted.
    static const char *const GUI_TYPE;
    /// BORROW: string constant; never deleted.
    static const char *const FONT_TYPE;
    /// BORROW: string constant; never deleted.
    static const char *const DEMOS_TYPE;
    /// BORROW: string constant; never deleted.
    static const char *const SOUNDS_TYPE;
    /// BORROW: string constant; never deleted.
    static const char *const MIDI_TYPE;
    /// BORROW: string constant; never deleted.
    static const char *const PATCHES_TYPE;
    /// BORROW: string constant; never deleted.
    static const char *const PATCH_NAMES_TYPE;
    /// BORROW: string constant; never deleted.
    static const char *const TEXTURE_DEFINITIONS_TYPE;
    /// BORROW: string constant; never deleted.
    static const char *const MUSIC_TYPE;
    /// BORROW: string constant; never deleted.
    static const char *const INSTRUMENT_BANK_TYPE;

    DoomWadPersistence();

    /**
    C++ port note: the seek of the element, FALSE with the problem when it fails
    */
    /// BORROW: `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN seek(PersistenceElement &wad, long position, String *outProblemRef);

    /**
    The lumps of the folder of the lump that is at a place of the order, from
    it, each one inside a label named as the lump
    */
    static void importFolder(PersistenceElement &wad, const WadDirectory &directory, const ArrayList<long> &kinds,
                             const ArrayList<long> &order, long first, DoomPatchNames &patchNames);

    /**
    Whether a lump is read: markers, the lumps of a map (read with its marker)
    and empty lumps are not
    */
    static BOOLEAN isRead(const WadDirectory &directory, const ArrayList<long> &kinds, long index);

    /**
    The folder of contents where the lumps of a kind are put, or NULL for the
    lumps that are directly in contents
    */
    /// BORROW (return): attribute `LEVELS`, attribute `FLAT_TEXTURES`, attribute `WALL_TEXTURES`;
    /// never deleted by the caller.
    static const char *folderOf(long kind);

    /**
    The type of the label of the folder of a kind: what its lumps are
    */
    /// BORROW (return): attribute `LEVELS_TYPE`, attribute `FLAT_TEXTURES_TYPE`, attribute
    /// `WALL_TEXTURES_TYPE`; never deleted by the caller.
    static const char *folderType(long kind);

    /**
    The contents of a lump; a lump that its reader refuses stays as what was
    read of it
    */
    static void tryImportLump(PersistenceElement &wad, const WadDirectory &directory, long index, long kind,
                              DoomPatchNames &patchNames);

    /**
    The type of the label of a lump: the class of what its reader gives, or the name of its kind
    */
    static String labelType(long kind);

    /**
    The contents of a lump, with the reader of its kind
    */
    /// BORROW: `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN importLump(PersistenceElement &wad, const WadDirectory &directory, long index, long kind,
                              DoomPatchNames &patchNames, String *outProblemRef);

    /**
    Seeks the lump that is at a distance from the marker of a map, and gives its size
    */
    /// BORROW: `outSizeRef`, `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN seekMapLump(PersistenceElement &wad, const WadDirectory &directory, long marker, long distance,
                               long *outSizeRef, String *outProblemRef);

    /**
    The lumps of the map of a marker, in the order of the file
    */
    /// BORROW: `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN importMapLumps(PersistenceElement &wad, const WadDirectory &directory, long marker,
                                  String *outProblemRef);

  public:
    /// BORROW: string constant; never deleted.
    static const char *const GEOMETRY;
    /// BORROW: string constant; never deleted.
    static const char *const BSP_2D;
    /// BORROW: string constant; never deleted.
    static const char *const LEVELS;
    /// BORROW: string constant; never deleted.
    static const char *const FLAT_TEXTURES;
    /// BORROW: string constant; never deleted.
    static const char *const WALL_TEXTURES;
    /// BORROW: string constant; never deleted.
    static const char *const SPRITES;
    /// BORROW: string constant; never deleted.
    static const char *const HUD;
    /// BORROW: string constant; never deleted.
    static const char *const GUI;
    /// BORROW: string constant; never deleted.
    static const char *const FONT;
    /// BORROW: string constant; never deleted.
    static const char *const DEMOS;
    /// BORROW: string constant; never deleted.
    static const char *const SOUNDS;
    /// BORROW: string constant; never deleted.
    static const char *const MIDI;
    /// BORROW: string constant; never deleted.
    static const char *const PATCHES;

    /**
    Reads the file and gives its directory
    */
    /// BORROW: `outDirectoryRef`, `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN importWad(PersistenceElement &wad, WadDirectory *outDirectoryRef, String *outProblemRef);
};

#endif

#ifndef __DOOM_VIEWER_ELEMENT_PATH__
#define __DOOM_VIEWER_ELEMENT_PATH__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerBlockGridSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerColorMapSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerDemoSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerInstrumentSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerLeafSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerLineSegmentSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerLineSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerLineSideSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerMusicSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerNodeSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerPaletteSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerSectorSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerTextureSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerThingSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerVertexSelection.h"

/**
The element paths a viewer of the WAD files of the Doom engine understands
(see `GuiViewerController`), for the overlay that
`DoomWadPersistence::importWad` describes:

| Path (prefix) | Selection |
|---|---|
| `wad.contents.<lump>`, with type `RGBColorPalette[]` | the first palette of the lump |
| `wad.contents.<lump>.palette[k]` | the palette k of the lump |
| `wad.contents.<lump>.palette[k].color[i]` | the palette k, pointing to its color i |
| `wad.contents.<lump>`, with type `DoomColorMaps` | the first light map of the lump |
| `wad.contents.<lump>.colorMap[k]` | the light map k of the lump |
| `wad.contents.GUI.<lump>`, with type `DoomTextScreen` | the screen of text of the lump (ENDOOM) |
| `wad.contents.Demos.<lump>`, with type `DoomDemo` | the demo of the lump, playing (command -1) |
| `wad.contents.Demos.<lump>.commands`, with type `DoomTicCommand[]` | the demo of the lump, playing (command -1) |
| `wad.contents.Demos.<lump>.commands.command[k]` | the demo of the lump, stopped at its command k |
| `wad.contents.FlatTextures.<lump>` or deeper | the flat of the lump, in the HUD |
| `wad.contents.WallTextures.<lump>` or deeper | the patch of the walls of the lump, in the HUD |
| `wad.contents.Sprites.<lump>` or deeper | the sprite of the lump, in the HUD |
| `wad.contents.HUD.<lump>` or deeper | the picture of the HUD of the game of the lump, in the HUD |
| `wad.contents.GUI.<lump>`, any other type, or deeper | the picture of the GUI of the lump, in the HUD |
| `wad.contents.FONT.<lump>` or deeper | the character of the font of the messages of the lump, in the HUD |
| `wad.contents.Patches.<lump>` of TEXTURE1 or TEXTURE2, and its `offsets` and `textures` | the first wall texture of the lump, with its patches, in the HUD |
| `wad.contents.Patches.<lump>.textures.texture[k]` or deeper, and `wad.contents.Patches.<lump>.offsets.offset[k]` | the wall texture k of the lump, with its patches, in the HUD |
| `wad.contents.Patches.<lump>.textures.texture[k].patches.patch[p]` or deeper | the wall texture k of the lump, with its patch p highlighted |
| `wad.contents.GENMIDI`, and its `header`, `instruments` and `names` | the instruments of the lump (instrument -1) |
| `wad.contents.GENMIDI.instruments.instrument[k]` or deeper, and `wad.contents.GENMIDI.names.instrumentName[k]` | the instrument k of the lump |
| `wad.contents.GENMIDI.instruments.instrument[k].voices.voice[v]` | the voice v of the instrument k |
| `wad.contents.GENMIDI.instruments.instrument[k].voices.voice[v].modulator` (or `carrier`, `feedback`, `noteOffset`), or a register inside it | that part of the voice v of the instrument k |
| `wad.contents.Sounds.<lump>` or deeper | the sound of the lump, digitized (DS*) or of the PC speaker (DP*) |
| `wad.contents.MIDI.<lump>` or deeper | the music of the lump (D_*), no event of it (event -1) |
| `wad.contents.MIDI.<lump>.track.event[k]` or deeper | the event k of the music of the lump |
| `wad.contents.Levels.<map>.things`, with type `DoomMapThing[]` | all the things of the map (thing -1) |
| `wad.contents.Levels.<map>.things.thing[k]` | the thing k of the map |
| `wad.contents.Levels.<map>.Geometry.vertices`, with type `Vector2Di[]` | all the vertices of the map (vertex -1) |
| `wad.contents.Levels.<map>.Geometry.vertices.vertex[k]` | the vertex k of the map |
| `wad.contents.Levels.<map>.Geometry.lineDefs`, with type `DoomLine[]` | all the lines of the map (line -1) |
| `wad.contents.Levels.<map>.Geometry.lineDefs.lineDef[k]` | the line k of the map |
| `wad.contents.Levels.<map>.Geometry.sideDefs`, with type `DoomLineSide[]` | all the sides of the lines of the map (side -1) |
| `wad.contents.Levels.<map>.Geometry.sideDefs.sideDef[k]` | the side k of the lines of the map |
| `wad.contents.Levels.<map>.Geometry.sectors`, with type `DoomSector[]` | all the sectors of the map (sector -1) |
| `wad.contents.Levels.<map>.Geometry.sectors.sector[k]` | the sector k of the map |
| `wad.contents.Levels.<map>.Bsp2D.nodes`, with type `DoomBspNode[]` | all the nodes of the BSP of the map (node -1) |
| `wad.contents.Levels.<map>.Bsp2D.nodes.node[k]` | the node k of the BSP of the map |
| `wad.contents.Levels.<map>.Bsp2D.segs`, with type `DoomBspLineSegment[]` | all the line segments of the BSP of the map (line segment -1) |
| `wad.contents.Levels.<map>.Bsp2D.segs.seg[k]` | the line segment k of the BSP of the map |
| `wad.contents.Levels.<map>.Bsp2D.subSectors`, with type `DoomBspLeaf[]` | all the leaves of the BSP of the map (leaf -1) |
| `wad.contents.Levels.<map>.Bsp2D.subSectors.subSector[k]` | the leaf k of the BSP of the map |
| `wad.contents.Levels.<map>.reject`, with type `DoomSectorReachRejectionTable` | the REJECT matrix of the map, one element alone (its cell is chosen apart) |
| `wad.contents.Levels.<map>.blockMap`, with type `DoomLineBlockGrid`, and its `header`, `offsets` and `lists` | the whole BLOCKMAP of the map |
| `wad.contents.Levels.<map>.blockMap.offsets.offset[k]` | the block k of the BLOCKMAP of the map |
| `wad.contents.Levels.<map>.blockMap.lists.list[j]` | the list j of the BLOCKMAP of the map, with the blocks that point to it |
| `wad.contents.Levels.<map>.blockMap.lists.list[j].line[i]` | the list j, with its word i |

A path that goes deeper than a color (its `red`, `green` or `blue`) selects
that color, one deeper than a light map selects the map, one deeper than a
command of a demo selects the command, and one deeper than a thing, a vertex,
a line, a side, a sector, a node, a line segment or a leaf (its fields)
selects the thing, the vertex, the line, the side, the sector, the node, the
line segment or the leaf; any other path selects nothing.
The maps are in the folder `Levels` of `contents`, the flats and the
patches of the walls in `FlatTextures` and `WallTextures`, the sprites in
`Sprites`, the pictures of the HUD in `HUD` and those of the GUI in `GUI`, with
the screen of text of the end (ENDOOM), the characters of the font of the
messages in `FONT`, the tables of the wall textures and of their patches in
`Patches`, the demos in `Demos`, the sounds in `Sounds`, and the
musics in `MIDI`
(`DoomWadPersistence`). lumpOf gives the lump of any path inside a lump, also
of one in a folder, so that a viewer may keep what it shows while the user
selects other elements of the same lump.

C++ port of Java's `vsdk.toolkit.gui.viewer.doom.DoomViewerElementPath`.
C++ port notes: the segments are matched by hand, not with a regular
expression, as in the cpp port; the lumps that `textScreenOf`,
`textureLumpOf`, `soundOf`, `sectorReachRejectionOf` and `lumpOf` give are empty where
Java gives null, and the segments that Java's helpers return are output
parameters.
*/
class DoomViewerElementPath {
public:
    /// BORROW: string constant; never deleted.
    static const char* const ROOT;
    /// BORROW: string constant; never deleted.
    static const char* const VERTEX_TYPE;
    /// BORROW: string constant; never deleted.
    static const char* const LINE_TYPE;
    /// BORROW: string constant; never deleted.
    static const char* const LINE_SIDE_TYPE;
    /// BORROW: string constant; never deleted.
    static const char* const SECTOR_TYPE;
    /// BORROW: string constant; never deleted.
    static const char* const NODE_TYPE;
    /// BORROW: string constant; never deleted.
    static const char* const LEAF_TYPE;
    /// BORROW: string constant; never deleted.
    static const char* const LINE_SEGMENT_TYPE;
    /// BORROW: string constant; never deleted.
    static const char* const MUSIC_EVENT_TYPE;
    /// BORROW: string constant; never deleted.
    static const char* const INSTRUMENT_TYPE;

private:
    /// BORROW: string constant; never deleted.
    static const char* const CONTENTS;
    /// BORROW: string constant; never deleted.
    static const char* const LEVELS;
    /// BORROW: string constant; never deleted.
    static const char* const FLAT_TEXTURES;
    /// BORROW: string constant; never deleted.
    static const char* const WALL_TEXTURES;
    /// BORROW: string constant; never deleted.
    static const char* const SPRITES;
    /// BORROW: string constant; never deleted.
    static const char* const HUD;
    /// BORROW: string constant; never deleted.
    static const char* const GUI;
    /// BORROW: string constant; never deleted.
    static const char* const FONT;
    /// BORROW: string constant; never deleted.
    static const char* const PATCHES;
    /// BORROW: string constant; never deleted.
    static const char* const TEXTURES;
    /// BORROW: string constant; never deleted.
    static const char* const TEXTURE_OFFSETS;
    /// BORROW: string constant; never deleted.
    static const char* const TEXTURE_PATCHES;
    /// BORROW: string constant; never deleted.
    static const char* const DEMOS;
    /// BORROW: string constant; never deleted.
    static const char* const SOUNDS;
    /// BORROW: string constant; never deleted.
    static const char* const MIDI;
    /// BORROW: string constant; never deleted.
    static const char* const MUSIC_TRACK;
    /// BORROW: string constant; never deleted.
    static const char* const INSTRUMENT_BANK;
    /// BORROW: string constant; never deleted.
    static const char* const INSTRUMENTS;
    /// BORROW: string constant; never deleted.
    static const char* const INSTRUMENT_NAMES;
    /// BORROW: string constant; never deleted.
    static const char* const VOICES;
    /// BORROW: string constant; never deleted.
    static const char* const MODULATOR;
    /// BORROW: string constant; never deleted.
    static const char* const CARRIER;
    /// BORROW: string constant; never deleted.
    static const char* const FEEDBACK;
    /// BORROW: string constant; never deleted.
    static const char* const NOTE_OFFSET;
    /// BORROW: string constant; never deleted.
    static const char* const GEOMETRY;
    /// BORROW: string constant; never deleted.
    static const char* const BSP_2D;
    /// BORROW: string constant; never deleted.
    static const char* const PALETTES_TYPE;
    /// BORROW: string constant; never deleted.
    static const char* const COLOR_MAPS_TYPE;
    /// BORROW: string constant; never deleted.
    static const char* const TEXT_SCREEN_TYPE;
    /// BORROW: string constant; never deleted.
    static const char* const DEMO_TYPE;
    /// BORROW: string constant; never deleted.
    static const char* const COMMANDS;
    /// BORROW: string constant; never deleted.
    static const char* const COMMANDS_TYPE;
    /// BORROW: string constant; never deleted.
    static const char* const THINGS;
    /// BORROW: string constant; never deleted.
    static const char* const THINGS_TYPE;
    /// BORROW: string constant; never deleted.
    static const char* const VERTICES;
    /// BORROW: string constant; never deleted.
    static const char* const VERTICES_TYPE;
    /// BORROW: string constant; never deleted.
    static const char* const LINES;
    /// BORROW: string constant; never deleted.
    static const char* const LINES_TYPE;
    /// BORROW: string constant; never deleted.
    static const char* const LINE_SIDES;
    /// BORROW: string constant; never deleted.
    static const char* const LINE_SIDES_TYPE;
    /// BORROW: string constant; never deleted.
    static const char* const SECTORS;
    /// BORROW: string constant; never deleted.
    static const char* const SECTORS_TYPE;
    /// BORROW: string constant; never deleted.
    static const char* const NODES;
    /// BORROW: string constant; never deleted.
    static const char* const NODES_TYPE;
    /// BORROW: string constant; never deleted.
    static const char* const LINE_SEGMENTS;
    /// BORROW: string constant; never deleted.
    static const char* const LINE_SEGMENTS_TYPE;
    /// BORROW: string constant; never deleted.
    static const char* const LEAVES;
    /// BORROW: string constant; never deleted.
    static const char* const LEAVES_TYPE;
    /// BORROW: string constant; never deleted.
    static const char* const REJECT;
    /// BORROW: string constant; never deleted.
    static const char* const REJECT_TYPE;
    /// BORROW: string constant; never deleted.
    static const char* const BLOCK_MAP;
    /// BORROW: string constant; never deleted.
    static const char* const BLOCK_MAP_TYPE;
    /// BORROW: string constant; never deleted.
    static const char* const BLOCK_MAP_HEADER;
    /// BORROW: string constant; never deleted.
    static const char* const BLOCK_MAP_OFFSETS;
    /// BORROW: string constant; never deleted.
    static const char* const BLOCK_MAP_LISTS;
    enum { MAXIMUM_DIGITS = 9 };

public:
    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the palette the path names, owned by the caller, or NULL when it
    names no palette
    */
    /// OWN (return): new object; the caller deletes it.
    static DoomViewerPaletteSelection* paletteOf(const String& elementName,
                                                 const String& type);

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the light map the path names, owned by the caller, or NULL when
    it names no light map
    */
    /// OWN (return): new object; the caller deletes it.
    static DoomViewerColorMapSelection* colorMapOf(const String& elementName,
                                                   const String& type);

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the lump of the screen of text the path names
    (`wad.contents.GUI.<lump>`), or empty when it names no screen
    */
    static String textScreenOf(const String& elementName, const String& type);

    /**
    @param elementName an element path
    @return the lump of the texture the path names: a flat
    (`wad.contents.FlatTextures.<lump>`), a patch of the walls
    (`wad.contents.WallTextures.<lump>`), a sprite
    (`wad.contents.Sprites.<lump>`), a picture of the HUD or the GUI
    (`wad.contents.HUD.<lump>`, `wad.contents.GUI.<lump>`) or a character of
    the font of the messages (`wad.contents.FONT.<lump>`), or anything inside
    it; empty for any other path. The screen of text of the GUI has a path
    of these too: textScreenOf tells it by its type.
    */
    static String textureLumpOf(const String& elementName);

    /**
    @param elementName an element path
    @return the wall texture the path names, of the lump TEXTURE1 or TEXTURE2
    of the folder `Patches`, with the patch of it when the path names one, and
    the first one of the lump when it names none, owned by the caller; NULL
    for any other path
    */
    /// OWN (return): new object; the caller deletes it.
    static DoomViewerTextureSelection* textureOf(const String& elementName);

    /**
    @param elementName an element path
    @return the lump of the sound the path names
    (`wad.contents.Sounds.<lump>`), digitized or of the PC speaker, or
    anything inside it; empty for any other path. A lump named with its index
    in the folder, as the hosts name the lumps of a folder where two have the
    same name (`wad.contents.Sounds.DSPISTOL[1]`), gives its name.
    */
    static String soundOf(const String& elementName);

    /**
    @param elementName an element path
    @return the music the path names (`wad.contents.MIDI.<lump>` or anything
    inside it), with the event of the lump when the path is inside one, owned
    by the caller; NULL for any other path
    */
    /// OWN (return): new object; the caller deletes it.
    static DoomViewerMusicSelection* musicOf(const String& elementName);

    /**
    The converse of musicOf, for a viewer that asks its host to select the
    event the user picked.
    @param musicPath the element path of the lump
    (DoomViewerMusicSelection::getPath)
    @param event the index of the event among the events of the lump
    @return the element path of the event, whose type is MUSIC_EVENT_TYPE
    */
    static String pathOfMusicEvent(const String& musicPath, long event);

    /**
    @param elementName an element path
    @return the instrument of the FM synthesis the path names
    (`wad.contents.GENMIDI` or anything inside it), with the part of it when
    the path goes into its voices, owned by the caller; null for any other
    path
    */
    /// OWN (return): new object; the caller deletes it.
    static DoomViewerInstrumentSelection* instrumentOf(
        const String& elementName);

    /**
    The converse of instrumentOf, for a viewer that asks its host to select
    what the user picked.
    @param lump the lump of the instruments
    @param instrument the index of the instrument
    @return the element path of the part
    */
    static String pathOfInstrument(const String& lump, long instrument,
                                  const FmInstrumentPart& part);

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the lump of the map whose REJECT matrix the path names, or empty
    when it names none
    */
    static String sectorReachRejectionOf(const String& elementName,
                                         const String& type);

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return what the path names of the BLOCKMAP of a map, owned by the
    caller, or NULL when it names nothing of it: the whole grid for the lump,
    its header (or deeper), its offsets or its lists; a block for an offset;
    a list, and maybe one of its words, for a list or deeper
    */
    /// OWN (return): new object; the caller deletes it.
    static DoomViewerBlockGridSelection* blockGridOf(const String& elementName,
                                                     const String& type);

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the demo the path names, owned by the caller, or NULL when it
    names no demo
    */
    /// OWN (return): new object; the caller deletes it.
    static DoomViewerDemoSelection* demoOf(const String& elementName,
                                           const String& type);

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the things of a map the path names, owned by the caller, or NULL
    when it names no thing
    */
    /// OWN (return): new object; the caller deletes it.
    static DoomViewerThingSelection* thingOf(const String& elementName,
                                             const String& type);

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the vertices of a map the path names, owned by the caller, or NULL
    when it names no vertex
    */
    /// OWN (return): new object; the caller deletes it.
    static DoomViewerVertexSelection* vertexOf(const String& elementName,
                                               const String& type);

    /**
    The converse of vertexOf, for a viewer that asks its host to select the
    vertex the user picked.
    @param lump the name of the lump of the map
    @param vertex the index of the vertex among the vertices of the map
    @return the element path of the vertex, whose type is VERTEX_TYPE
    */
    static String pathOfVertex(const String& lump, long vertex);

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the lines of a map the path names, owned by the caller, or NULL
    when it names no line
    */
    /// OWN (return): new object; the caller deletes it.
    static DoomViewerLineSelection* lineOf(const String& elementName,
                                           const String& type);

    /**
    The converse of lineOf, for a viewer that asks its host to select the line
    the user picked.
    @param lump the name of the lump of the map
    @param line the index of the line among the lines of the map
    @return the element path of the line, whose type is LINE_TYPE
    */
    static String pathOfLine(const String& lump, long line);

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the sides of the lines of a map the path names, owned by the
    caller, or NULL when it names no side
    */
    /// OWN (return): new object; the caller deletes it.
    static DoomViewerLineSideSelection* lineSideOf(const String& elementName,
                                                   const String& type);

    /**
    The converse of lineSideOf, for a viewer that asks its host to select the
    side the user picked.
    @param lump the name of the lump of the map
    @param lineSide the index of the side among the sides of the lines of the
    map
    @return the element path of the side, whose type is LINE_SIDE_TYPE
    */
    static String pathOfLineSide(const String& lump, long lineSide);

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the sectors of a map the path names, owned by the caller, or NULL
    when it names no sector
    */
    /// OWN (return): new object; the caller deletes it.
    static DoomViewerSectorSelection* sectorOf(const String& elementName,
                                               const String& type);

    /**
    The converse of sectorOf, for a viewer that asks its host to select the
    sector the user picked.
    @param lump the name of the lump of the map
    @param sector the index of the sector among the sectors of the map
    @return the element path of the sector, whose type is SECTOR_TYPE
    */
    static String pathOfSector(const String& lump, long sector);

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the nodes of the BSP of a map the path names, owned by the
    caller, or NULL when it names no node
    */
    /// OWN (return): new object; the caller deletes it.
    static DoomViewerNodeSelection* nodeOf(const String& elementName,
                                           const String& type);

    /**
    The converse of nodeOf, for a viewer that asks its host to select the
    node the user picked.
    @param lump the name of the lump of the map
    @param node the index of the node among the nodes of the BSP of the map
    @return the element path of the node, whose type is NODE_TYPE
    */
    static String pathOfNode(const String& lump, long node);

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the line segments of the BSP of a map the path names, owned by
    the caller, or NULL when it names no line segment
    */
    /// OWN (return): new object; the caller deletes it.
    static DoomViewerLineSegmentSelection* lineSegmentOf(
        const String& elementName, const String& type);

    /**
    The converse of lineSegmentOf, for a viewer that asks its host to select
    the line segment the user picked.
    @param lump the name of the lump of the map
    @param lineSegment the index of the line segment among the line segments
    of the BSP of the map
    @return the element path of the line segment, whose type is
    LINE_SEGMENT_TYPE
    */
    static String pathOfLineSegment(const String& lump, long lineSegment);

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the leaves of the BSP of a map the path names, owned by the
    caller, or NULL when it names no leaf
    */
    /// OWN (return): new object; the caller deletes it.
    static DoomViewerLeafSelection* leafOf(const String& elementName,
                                           const String& type);

    /**
    The converse of leafOf, for a viewer that asks its host to select the
    leaf the user picked.
    @param lump the name of the lump of the map
    @param leaf the index of the leaf among the leaves of the BSP of the map
    @return the element path of the leaf, whose type is LEAF_TYPE
    */
    static String pathOfLeaf(const String& lump, long leaf);

    /**
    @param elementName an element path
    @return the lump of a path inside a lump (`wad.contents.<lump>`,
    `wad.contents.<folder>.<lump>` or deeper), or empty for any other path
    */
    static String lumpOf(const String& elementName);

private:
    /**
    The segments of a path, separated by dots (C++ port note: Java's
    `split("\\.", -1)`)
    */
    /// BORROW: `outSegmentsRef`: valid during the call; never deleted here.
    static void split(const String& elementName, ArrayList<String>* outSegmentsRef);

    /**
    @return whether the segments start with `wad.contents.<lump>`
    */
    static BOOLEAN isInsideALump(const ArrayList<String>& segments);

    /**
    The path of the lump of a map, in the folder `Levels`
    */
    static String mapPathOf(const String& lump);

    static BOOLEAN isFolder(const String& segment);

    /**
    The segments of a path without its folder when it is inside a lump of a
    folder (`wad.contents.<folder>.<lump>` or deeper), so that the lump is the
    third one; the path split as it is otherwise
    */
    /// BORROW: `outSegmentsRef`: valid during the call; never deleted here.
    static void segmentsOf(const String& elementName,
                           ArrayList<String>* outSegmentsRef);

    /**
    The segments of a path inside a map (`wad.contents.Levels.<map>` or
    deeper) without the folder, so that the lump is the third one; none for
    any other path
    */
    /// BORROW: `outSegmentsRef`: valid during the call; never deleted here.
    static void mapSegmentsOf(const String& elementName,
                              ArrayList<String>* outSegmentsRef);

    /**
    The segments of a path inside a lump of a folder
    (`wad.contents.<folder>.<lump>` or deeper) without the folder, so that the
    lump is the third one; none for any other path
    */
    /// BORROW: `folderRef`, `outSegmentsRef`: valid during the call; never deleted here.
    static void folderSegmentsOf(const String& elementName, const char* folderRef,
                                 ArrayList<String>* outSegmentsRef);

    /**
    The name of a lump, also when the host names it with its index in its
    folder (`DSPISTOL[1]`)
    */
    static String withoutIndex(const String& segment);

    /// BORROW: `outSegmentsRef`: valid during the call; never deleted here.
    static void withoutSegment(const ArrayList<String>& segments, long index,
                               ArrayList<String>* outSegmentsRef);

    /**
    The segments of the path of an array of a map that DoomWadPersistence
    puts in a group of the map (`wad.contents.Levels.<map>.<group>.<array>`
    or deeper), without the folder and the group, so that the lump is the
    third one and the array the fourth
    @return FALSE, with no segments, for any other path
    */
    /// BORROW: `groupRef`, `arrayRef`, `outSegmentsRef`: valid during the call; never deleted here.
    static BOOLEAN segmentsOfGroupedArray(const String& elementName,
                                          const char* groupRef,
                                          const char* arrayRef,
                                          ArrayList<String>* outSegmentsRef);

    /**
    @return the index of a segment `<name>[<index>]` with 1 to
    MAXIMUM_DIGITS digits, or -1 when the segment is not one
    */
    /// BORROW: `nameRef`: valid during the call; never deleted here.
    static long indexOf(const String& segment, const char* nameRef);

    /**
    The part that the segments after the one of the instrument name
    */
    static FmInstrumentPart instrumentPartOf(
        const ArrayList<String>& segments);
};

#endif

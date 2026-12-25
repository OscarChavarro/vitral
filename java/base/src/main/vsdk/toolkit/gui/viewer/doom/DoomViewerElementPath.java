package vsdk.toolkit.gui.viewer.doom;

import java.util.regex.Matcher;
import java.util.regex.Pattern;

import vsdk.toolkit.media.music.synthesis.FmInstrumentPart;
import vsdk.toolkit.media.music.synthesis.FmInstrumentSection;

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
line segment or the leaf; any other
path selects nothing.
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
*/
public final class DoomViewerElementPath
{
    public static final String ROOT = "wad";
    public static final String VERTEX_TYPE = "Vector2Di";
    public static final String LINE_TYPE = "DoomLine";
    public static final String LINE_SIDE_TYPE = "DoomLineSide";
    public static final String SECTOR_TYPE = "DoomSector";
    public static final String NODE_TYPE = "DoomBspNode";
    public static final String LEAF_TYPE = "DoomBspLeaf";
    public static final String LINE_SEGMENT_TYPE = "DoomBspLineSegment";
    public static final String MUSIC_EVENT_TYPE = "MidiEvent";
    public static final String INSTRUMENT_TYPE = "FmInstrument";
    private static final String CONTENTS = "contents";
    private static final String LEVELS = "Levels";
    private static final String FLAT_TEXTURES = "FlatTextures";
    private static final String WALL_TEXTURES = "WallTextures";
    private static final String SPRITES = "Sprites";
    private static final String HUD = "HUD";
    private static final String GUI = "GUI";
    private static final String FONT = "FONT";
    private static final String PATCHES = "Patches";
    private static final Pattern TEXTURES_LUMP = Pattern.compile("^TEXTURE[12]$");
    private static final String TEXTURES = "textures";
    private static final Pattern TEXTURE = Pattern.compile("^texture\\[(\\d{1,9})\\]$");
    private static final String TEXTURE_OFFSETS = "offsets";
    private static final Pattern TEXTURE_OFFSET = Pattern.compile("^offset\\[(\\d{1,9})\\]$");
    private static final String TEXTURE_PATCHES = "patches";
    private static final Pattern TEXTURE_PATCH = Pattern.compile("^patch\\[(\\d{1,9})\\]$");
    private static final String DEMOS = "Demos";
    private static final String SOUNDS = "Sounds";
    private static final String MIDI = "MIDI";
    private static final String MUSIC_TRACK = "track";
    private static final Pattern MUSIC_EVENT = Pattern.compile("^event\\[(\\d{1,9})\\]$");
    private static final String INSTRUMENT_BANK = "GENMIDI";
    private static final String INSTRUMENTS = "instruments";
    private static final Pattern INSTRUMENT = Pattern.compile("^instrument\\[(\\d{1,9})\\]$");
    private static final String INSTRUMENT_NAMES = "names";
    private static final Pattern INSTRUMENT_NAME = Pattern.compile("^instrumentName\\[(\\d{1,9})\\]$");
    private static final String VOICES = "voices";
    private static final Pattern VOICE = Pattern.compile("^voice\\[([01])\\]$");
    private static final String MODULATOR = "modulator";
    private static final String CARRIER = "carrier";
    private static final String FEEDBACK = "feedback";
    private static final String NOTE_OFFSET = "noteOffset";
    private static final String GEOMETRY = "Geometry";
    private static final String BSP_2D = "Bsp2D";
    private static final String PALETTES_TYPE = "RGBColorPalette[]";
    private static final Pattern INDEXED_LUMP = Pattern.compile("^(.+)\\[\\d{1,9}\\]$");
    private static final Pattern PALETTE = Pattern.compile("^palette\\[(\\d{1,9})\\]$");
    private static final Pattern COLOR = Pattern.compile("^color\\[(\\d{1,9})\\]$");
    private static final String COLOR_MAPS_TYPE = "DoomColorMaps";
    private static final Pattern COLOR_MAP = Pattern.compile("^colorMap\\[(\\d{1,9})\\]$");
    private static final String TEXT_SCREEN_TYPE = "DoomTextScreen";
    private static final String DEMO_TYPE = "DoomDemo";
    private static final String COMMANDS = "commands";
    private static final String COMMANDS_TYPE = "DoomTicCommand[]";
    private static final Pattern COMMAND = Pattern.compile("^command\\[(\\d{1,9})\\]$");
    private static final String THINGS = "things";
    private static final String THINGS_TYPE = "DoomMapThing[]";
    private static final Pattern THING = Pattern.compile("^thing\\[(\\d{1,9})\\]$");
    private static final String VERTICES = "vertices";
    private static final String VERTICES_TYPE = "Vector2Di[]";
    private static final Pattern VERTEX = Pattern.compile("^vertex\\[(\\d{1,9})\\]$");
    private static final String LINES = "lineDefs";
    private static final String LINES_TYPE = "DoomLine[]";
    private static final Pattern LINE = Pattern.compile("^lineDef\\[(\\d{1,9})\\]$");
    private static final String LINE_SIDES = "sideDefs";
    private static final String LINE_SIDES_TYPE = "DoomLineSide[]";
    private static final Pattern LINE_SIDE = Pattern.compile("^sideDef\\[(\\d{1,9})\\]$");
    private static final String SECTORS = "sectors";
    private static final String SECTORS_TYPE = "DoomSector[]";
    private static final Pattern SECTOR = Pattern.compile("^sector\\[(\\d{1,9})\\]$");
    private static final String NODES = "nodes";
    private static final String NODES_TYPE = "DoomBspNode[]";
    private static final Pattern NODE = Pattern.compile("^node\\[(\\d{1,9})\\]$");
    private static final String LINE_SEGMENTS = "segs";
    private static final String LINE_SEGMENTS_TYPE = "DoomBspLineSegment[]";
    private static final Pattern LINE_SEGMENT = Pattern.compile("^seg\\[(\\d{1,9})\\]$");
    private static final String LEAVES = "subSectors";
    private static final String LEAVES_TYPE = "DoomBspLeaf[]";
    private static final Pattern LEAF = Pattern.compile("^subSector\\[(\\d{1,9})\\]$");
    private static final String REJECT = "reject";
    private static final String REJECT_TYPE = "DoomSectorReachRejectionTable";
    private static final String BLOCK_MAP = "blockMap";
    private static final String BLOCK_MAP_TYPE = "DoomLineBlockGrid";
    private static final String BLOCK_MAP_HEADER = "header";
    private static final String BLOCK_MAP_OFFSETS = "offsets";
    private static final String BLOCK_MAP_LISTS = "lists";
    private static final Pattern BLOCK_MAP_OFFSET = Pattern.compile("^offset\\[(\\d{1,9})\\]$");
    private static final Pattern BLOCK_MAP_LIST = Pattern.compile("^list\\[(\\d{1,9})\\]$");
    private static final Pattern BLOCK_MAP_LINE = Pattern.compile("^line\\[(\\d{1,9})\\]$");

    private DoomViewerElementPath()
    {
    }

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the palette the path names, or null when it names no palette
    */
    /// OWN (return): new object; the caller holds it.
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
    /// OWN (return): new object; the caller holds it.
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
    @return the lump of the screen of text the path names
    (`wad.contents.GUI.<lump>`), or null when it names no screen
    */
    public static String textScreenOf(String elementName, String type)
    {
        final String[] segments = elementName.split("\\.", -1);
        if ( segments.length != 4 || !segments[0].equals(ROOT) || !segments[1].equals(CONTENTS) ||
             !segments[2].equals(GUI) || !type.equals(TEXT_SCREEN_TYPE) ) {
            return null;
        }
        return segments[3];
    }

    /**
    @param elementName an element path
    @return the lump of the texture the path names: a flat (`wad.contents.FlatTextures.<lump>`), a patch of the
    walls (`wad.contents.WallTextures.<lump>`), a sprite (`wad.contents.Sprites.<lump>`), a picture of the HUD or
    the GUI (`wad.contents.HUD.<lump>`, `wad.contents.GUI.<lump>`) or a character of the font of the messages
    (`wad.contents.FONT.<lump>`), or anything inside it; null for any other path. The screen of text of the GUI
    has a path of these too: textScreenOf tells it by its type.
    */
    public static String textureLumpOf(String elementName)
    {
        final String[] segments = elementName.split("\\.", -1);
        if ( segments.length < 4 || !segments[0].equals(ROOT) || !segments[1].equals(CONTENTS) ||
             (!segments[2].equals(FLAT_TEXTURES) && !segments[2].equals(WALL_TEXTURES) &&
              !segments[2].equals(SPRITES) && !segments[2].equals(HUD) &&
              !segments[2].equals(GUI) && !segments[2].equals(FONT)) ) {
            return null;
        }
        return segments[3];
    }

    /**
    @param elementName an element path
    @return the wall texture the path names, of the lump TEXTURE1 or TEXTURE2 of the folder `Patches`, with the patch
    of it when the path names one, and the first one of the lump when it names none; null for any other path
    */
    /// OWN (return): new object; the caller holds it.
    public static DoomViewerTextureSelection textureOf(String elementName)
    {
        final String[] segments = folderSegmentsOf(elementName, PATCHES);
        if ( segments.length < 3 || !TEXTURES_LUMP.matcher(segments[2]).matches() ) {
            return null;
        }
        if ( segments.length < 5 ) {
            return new DoomViewerTextureSelection(segments[2], 0, -1);
        }
        final Matcher offset = TEXTURE_OFFSET.matcher(segments[4]);
        if ( segments[3].equals(TEXTURE_OFFSETS) && offset.matches() ) {
            return new DoomViewerTextureSelection(segments[2], Integer.parseInt(offset.group(1)), -1);
        }
        final Matcher texture = TEXTURE.matcher(segments[4]);
        if ( !segments[3].equals(TEXTURES) || !texture.matches() ) {
            return null;
        }
        final Matcher patch = TEXTURE_PATCH.matcher(segments.length > 6 ? segments[6] : "");
        return new DoomViewerTextureSelection(segments[2], Integer.parseInt(texture.group(1)),
            patch.matches() && segments[5].equals(TEXTURE_PATCHES) ? Integer.parseInt(patch.group(1)) : -1);
    }

    /**
    @param elementName an element path
    @return the lump of the sound the path names (`wad.contents.Sounds.<lump>`), digitized or of the PC speaker,
    or anything inside it; null for any other path. A lump named with its index in the folder, as the hosts name
    the lumps of a folder where two have the same name (`wad.contents.Sounds.DSPISTOL[1]`), gives its name.
    */
    public static String soundOf(String elementName)
    {
        final String[] segments = folderSegmentsOf(elementName, SOUNDS);
        if ( segments.length < 3 ) {
            return null;
        }
        final Matcher indexed = INDEXED_LUMP.matcher(segments[2]);
        return indexed.matches() ? indexed.group(1) : segments[2];
    }

    /**
    @param elementName an element path
    @return the music the path names (`wad.contents.MIDI.<lump>` or anything inside it), with the event of the lump when
    the path names one; null for any other path. The lump may have its index in the folder, as in soundOf.
    */
    /// OWN (return): new object; the caller holds it.
    public static DoomViewerMusicSelection musicOf(String elementName)
    {
        final String[] segments = folderSegmentsOf(elementName, MIDI);
        if ( segments.length < 3 ) {
            return null;
        }
        final Matcher indexed = INDEXED_LUMP.matcher(segments[2]);
        final String lump = indexed.matches() ? indexed.group(1) : segments[2];
        final String path = ROOT + "." + CONTENTS + "." + MIDI + "." + segments[2];
        if ( segments.length > 4 && segments[3].equals(MUSIC_TRACK) ) {
            final Matcher event = MUSIC_EVENT.matcher(segments[4]);
            if ( event.matches() ) {
                return new DoomViewerMusicSelection(path, lump, Integer.parseInt(event.group(1)));
            }
        }
        return new DoomViewerMusicSelection(path, lump, -1);
    }

    /**
    The converse of musicOf, for a viewer that asks its host to select the event the user picked.
    @param musicPath the element path of the lump (DoomViewerMusicSelection.getPath)
    @param event the index of the event among the events of the lump
    @return the element path of the event, whose type is MUSIC_EVENT_TYPE
    */
    public static String pathOfMusicEvent(String musicPath, int event)
    {
        return musicPath + "." + MUSIC_TRACK + ".event[" + event + "]";
    }

    /**
    @param elementName an element path
    @return the instrument of the FM synthesis the path names (`wad.contents.GENMIDI` or anything inside it), with the
    part of it when the path goes into its voices; null for any other path
    */
    /// OWN (return): new object; the caller holds it.
    public static DoomViewerInstrumentSelection instrumentOf(String elementName)
    {
        final String[] segments = elementName.split("\\.", -1);
        if ( segments.length < 3 || !segments[0].equals(ROOT) || !segments[1].equals(CONTENTS) ||
             !segments[2].equals(INSTRUMENT_BANK) ) {
            return null;
        }
        if ( segments.length < 5 ) {
            return new DoomViewerInstrumentSelection(segments[2], -1, FmInstrumentPart.ofInstrument());
        }
        final Matcher name = INSTRUMENT_NAME.matcher(segments[4]);
        if ( segments[3].equals(INSTRUMENT_NAMES) && name.matches() ) {
            return new DoomViewerInstrumentSelection(segments[2], Integer.parseInt(name.group(1)),
                FmInstrumentPart.ofInstrument());
        }
        final Matcher instrument = INSTRUMENT.matcher(segments[4]);
        if ( !segments[3].equals(INSTRUMENTS) || !instrument.matches() ) {
            return new DoomViewerInstrumentSelection(segments[2], -1, FmInstrumentPart.ofInstrument());
        }
        return new DoomViewerInstrumentSelection(segments[2], Integer.parseInt(instrument.group(1)),
            instrumentPartOf(segments));
    }

    /**
    The part that the segments after the one of the instrument name
    */
    private static FmInstrumentPart instrumentPartOf(String[] segments)
    {
        final Matcher voice = VOICE.matcher(segments.length > 6 ? segments[6] : "");
        if ( !voice.matches() || !segments[5].equals(VOICES) ) {
            return FmInstrumentPart.ofInstrument();
        }
        final int index = Integer.parseInt(voice.group(1));
        final String section = segments.length > 7 ? segments[7] : "";
        final int field = segments.length > 8 ? FmInstrumentPart.findField(segments[8]) : FmInstrumentPart.NONE;
        if ( section.equals(MODULATOR) ) {
            return new FmInstrumentPart(FmInstrumentSection.MODULATOR, index, field);
        }
        if ( section.equals(CARRIER) ) {
            return new FmInstrumentPart(FmInstrumentSection.CARRIER, index, field);
        }
        if ( section.equals(FEEDBACK) ) {
            return new FmInstrumentPart(FmInstrumentSection.FEEDBACK, index, FmInstrumentPart.NONE);
        }
        return new FmInstrumentPart(section.equals(NOTE_OFFSET) ? FmInstrumentSection.KEY_OFFSET :
            FmInstrumentSection.VOICE, index, FmInstrumentPart.NONE);
    }

    /**
    The converse of instrumentOf, for a viewer that asks its host to select what the user picked.
    @param lump the lump of the instruments
    @param instrument the index of the instrument
    @return the element path of the part
    */
    public static String pathOfInstrument(String lump, int instrument, FmInstrumentPart part)
    {
        final String path = ROOT + "." + CONTENTS + "." + lump + "." + INSTRUMENTS + ".instrument[" + instrument + "]";
        final String voice = path + "." + VOICES + ".voice[" + part.getVoice() + "]";
        final String field = part.getField() == FmInstrumentPart.NONE ? "" :
            "." + FmInstrumentPart.getFieldName(part.getField());
        switch ( part.getSection() ) {
          case VOICE:
            return voice;
          case MODULATOR:
            return voice + "." + MODULATOR + field;
          case CARRIER:
            return voice + "." + CARRIER + field;
          case FEEDBACK:
            return voice + "." + FEEDBACK;
          case KEY_OFFSET:
            return voice + "." + NOTE_OFFSET;
          default:
            return path;
        }
    }

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the lump of the map whose REJECT matrix the path names, or null when it names none
    */
    public static String sectorReachRejectionOf(String elementName, String type)
    {
        final String[] segments = mapSegmentsOf(elementName);
        if ( segments.length != 4 || !segments[0].equals(ROOT) || !segments[1].equals(CONTENTS) ||
             !segments[3].equals(REJECT) || !type.equals(REJECT_TYPE) ) {
            return null;
        }
        return segments[2];
    }

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return what the path names of the BLOCKMAP of a map, or null when it names nothing of it: the whole grid for the
    lump, its header (or deeper), its offsets or its lists; a block for an offset; a list, and maybe one of its words,
    for a list or deeper
    */
    /// OWN (return): new object; the caller holds it.
    public static DoomViewerBlockGridSelection blockGridOf(String elementName, String type)
    {
        final String[] segments = mapSegmentsOf(elementName);
        if ( segments.length < 4 || !segments[0].equals(ROOT) || !segments[1].equals(CONTENTS) ||
             !segments[3].equals(BLOCK_MAP) ) {
            return null;
        }
        final String lump = segments[2];
        if ( segments.length == 4 ) {
            return type.equals(BLOCK_MAP_TYPE) ? new DoomViewerBlockGridSelection(lump, -1, -1, -1) : null;
        }
        if ( segments[4].equals(BLOCK_MAP_HEADER) ||
             (segments.length == 5 && (segments[4].equals(BLOCK_MAP_OFFSETS) || segments[4].equals(BLOCK_MAP_LISTS))) ) {
            return new DoomViewerBlockGridSelection(lump, -1, -1, -1);
        }
        if ( segments[4].equals(BLOCK_MAP_OFFSETS) ) {
            final Matcher offset = BLOCK_MAP_OFFSET.matcher(segments[5]);
            return offset.matches() ?
                new DoomViewerBlockGridSelection(lump, Integer.parseInt(offset.group(1)), -1, -1) : null;
        }
        if ( !segments[4].equals(BLOCK_MAP_LISTS) ) {
            return null;
        }
        final Matcher list = BLOCK_MAP_LIST.matcher(segments[5]);
        if ( !list.matches() ) {
            return null;
        }
        int word = -1;
        if ( segments.length > 6 ) {
            final Matcher line = BLOCK_MAP_LINE.matcher(segments[6]);
            if ( !line.matches() ) {
                return null;
            }
            word = Integer.parseInt(line.group(1));
        }
        return new DoomViewerBlockGridSelection(lump, -1, Integer.parseInt(list.group(1)), word);
    }

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the demo the path names, or null when it names no demo
    */
    /// OWN (return): new object; the caller holds it.
    public static DoomViewerDemoSelection demoOf(String elementName, String type)
    {
        final String[] segments = folderSegmentsOf(elementName, DEMOS);
        if ( segments.length < 3 ) {
            return null;
        }
        final String lump = segments[2];
        if ( segments.length == 3 ) {
            return type.equals(DEMO_TYPE) ? new DoomViewerDemoSelection(lump, -1) : null;
        }
        if ( segments.length == 4 ) {
            return segments[3].equals(COMMANDS) && type.equals(COMMANDS_TYPE) ? new DoomViewerDemoSelection(lump, -1) : null;
        }
        if ( segments.length < 5 || !segments[3].equals(COMMANDS) ) {
            return null;
        }
        final Matcher command = COMMAND.matcher(segments[4]);
        return command.matches() ? new DoomViewerDemoSelection(lump, Integer.parseInt(command.group(1))) : null;
    }

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the things of a map the path names, or null when it names no thing
    */
    /// OWN (return): new object; the caller holds it.
    public static DoomViewerThingSelection thingOf(String elementName, String type)
    {
        final String[] segments = mapSegmentsOf(elementName);
        if ( segments.length < 4 || !segments[0].equals(ROOT) || !segments[1].equals(CONTENTS) ||
             !segments[3].equals(THINGS) ) {
            return null;
        }
        final String lump = segments[2];
        if ( segments.length == 4 ) {
            return type.equals(THINGS_TYPE) ? new DoomViewerThingSelection(lump, -1) : null;
        }
        final Matcher thing = THING.matcher(segments[4]);
        return thing.matches() ? new DoomViewerThingSelection(lump, Integer.parseInt(thing.group(1))) : null;
    }

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the vertices of a map the path names, or null when it names no vertex
    */
    /// OWN (return): new object; the caller holds it.
    public static DoomViewerVertexSelection vertexOf(String elementName, String type)
    {
        final String[] segments = segmentsOfGroupedArray(elementName, GEOMETRY, VERTICES);
        if ( segments == null ) {
            return null;
        }
        final String lump = segments[2];
        if ( segments.length == 4 ) {
            return type.equals(VERTICES_TYPE) ? new DoomViewerVertexSelection(lump, -1) : null;
        }
        final Matcher vertex = VERTEX.matcher(segments[4]);
        return vertex.matches() ? new DoomViewerVertexSelection(lump, Integer.parseInt(vertex.group(1))) : null;
    }

    /**
    The converse of vertexOf, for a viewer that asks its host to select the vertex the user picked.
    @param lump the name of the lump of the map
    @param vertex the index of the vertex among the vertices of the map
    @return the element path of the vertex, whose type is VERTEX_TYPE
    */
    public static String pathOfVertex(String lump, int vertex)
    {
        return mapPathOf(lump) + "." + GEOMETRY + "." + VERTICES + ".vertex[" + vertex + "]";
    }

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the lines of a map the path names, or null when it names no line
    */
    /// OWN (return): new object; the caller holds it.
    public static DoomViewerLineSelection lineOf(String elementName, String type)
    {
        final String[] segments = segmentsOfGroupedArray(elementName, GEOMETRY, LINES);
        if ( segments == null ) {
            return null;
        }
        final String lump = segments[2];
        if ( segments.length == 4 ) {
            return type.equals(LINES_TYPE) ? new DoomViewerLineSelection(lump, -1) : null;
        }
        final Matcher line = LINE.matcher(segments[4]);
        return line.matches() ? new DoomViewerLineSelection(lump, Integer.parseInt(line.group(1))) : null;
    }

    /**
    The converse of lineOf, for a viewer that asks its host to select the line the user picked.
    @param lump the name of the lump of the map
    @param line the index of the line among the lines of the map
    @return the element path of the line, whose type is LINE_TYPE
    */
    public static String pathOfLine(String lump, int line)
    {
        return mapPathOf(lump) + "." + GEOMETRY + "." + LINES + ".lineDef[" + line + "]";
    }

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the sides of the lines of a map the path names, or null when it names no side
    */
    /// OWN (return): new object; the caller holds it.
    public static DoomViewerLineSideSelection lineSideOf(String elementName, String type)
    {
        final String[] segments = segmentsOfGroupedArray(elementName, GEOMETRY, LINE_SIDES);
        if ( segments == null ) {
            return null;
        }
        final String lump = segments[2];
        if ( segments.length == 4 ) {
            return type.equals(LINE_SIDES_TYPE) ? new DoomViewerLineSideSelection(lump, -1) : null;
        }
        final Matcher side = LINE_SIDE.matcher(segments[4]);
        return side.matches() ? new DoomViewerLineSideSelection(lump, Integer.parseInt(side.group(1))) : null;
    }

    /**
    The converse of lineSideOf, for a viewer that asks its host to select the side the user picked.
    @param lump the name of the lump of the map
    @param lineSide the index of the side among the sides of the lines of the map
    @return the element path of the side, whose type is LINE_SIDE_TYPE
    */
    public static String pathOfLineSide(String lump, int lineSide)
    {
        return mapPathOf(lump) + "." + GEOMETRY + "." + LINE_SIDES + ".sideDef[" + lineSide + "]";
    }

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the sectors of a map the path names, or null when it names no sector
    */
    /// OWN (return): new object; the caller holds it.
    public static DoomViewerSectorSelection sectorOf(String elementName, String type)
    {
        final String[] segments = segmentsOfGroupedArray(elementName, GEOMETRY, SECTORS);
        if ( segments == null ) {
            return null;
        }
        final String lump = segments[2];
        if ( segments.length == 4 ) {
            return type.equals(SECTORS_TYPE) ? new DoomViewerSectorSelection(lump, -1) : null;
        }
        final Matcher sector = SECTOR.matcher(segments[4]);
        return sector.matches() ? new DoomViewerSectorSelection(lump, Integer.parseInt(sector.group(1))) : null;
    }

    /**
    The converse of sectorOf, for a viewer that asks its host to select the sector the user picked.
    @param lump the name of the lump of the map
    @param sector the index of the sector among the sectors of the map
    @return the element path of the sector, whose type is SECTOR_TYPE
    */
    public static String pathOfSector(String lump, int sector)
    {
        return mapPathOf(lump) + "." + GEOMETRY + "." + SECTORS + ".sector[" + sector + "]";
    }

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the nodes of the BSP of a map the path names, or null when it names no node
    */
    /// OWN (return): new object; the caller holds it.
    public static DoomViewerNodeSelection nodeOf(String elementName, String type)
    {
        final String[] segments = segmentsOfGroupedArray(elementName, BSP_2D, NODES);
        if ( segments == null ) {
            return null;
        }
        final String lump = segments[2];
        if ( segments.length == 4 ) {
            return type.equals(NODES_TYPE) ? new DoomViewerNodeSelection(lump, -1) : null;
        }
        final Matcher node = NODE.matcher(segments[4]);
        return node.matches() ? new DoomViewerNodeSelection(lump, Integer.parseInt(node.group(1))) : null;
    }

    /**
    The converse of nodeOf, for a viewer that asks its host to select the node the user picked.
    @param lump the name of the lump of the map
    @param node the index of the node among the nodes of the BSP of the map
    @return the element path of the node, whose type is NODE_TYPE
    */
    public static String pathOfNode(String lump, int node)
    {
        return mapPathOf(lump) + "." + BSP_2D + "." + NODES + ".node[" + node + "]";
    }

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the line segments of the BSP of a map the path names, or null when it names no line segment
    */
    /// OWN (return): new object; the caller holds it.
    public static DoomViewerLineSegmentSelection lineSegmentOf(String elementName, String type)
    {
        final String[] segments = segmentsOfGroupedArray(elementName, BSP_2D, LINE_SEGMENTS);
        if ( segments == null ) {
            return null;
        }
        final String lump = segments[2];
        if ( segments.length == 4 ) {
            return type.equals(LINE_SEGMENTS_TYPE) ? new DoomViewerLineSegmentSelection(lump, -1) : null;
        }
        final Matcher lineSegment = LINE_SEGMENT.matcher(segments[4]);
        return lineSegment.matches() ?
            new DoomViewerLineSegmentSelection(lump, Integer.parseInt(lineSegment.group(1))) : null;
    }

    /**
    The converse of lineSegmentOf, for a viewer that asks its host to select the line segment the user picked.
    @param lump the name of the lump of the map
    @param lineSegment the index of the line segment among the line segments of the BSP of the map
    @return the element path of the line segment, whose type is LINE_SEGMENT_TYPE
    */
    public static String pathOfLineSegment(String lump, int lineSegment)
    {
        return mapPathOf(lump) + "." + BSP_2D + "." + LINE_SEGMENTS + ".seg[" + lineSegment + "]";
    }

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the leaves of the BSP of a map the path names, or null when it names no leaf
    */
    /// OWN (return): new object; the caller holds it.
    public static DoomViewerLeafSelection leafOf(String elementName, String type)
    {
        final String[] segments = segmentsOfGroupedArray(elementName, BSP_2D, LEAVES);
        if ( segments == null ) {
            return null;
        }
        final String lump = segments[2];
        if ( segments.length == 4 ) {
            return type.equals(LEAVES_TYPE) ? new DoomViewerLeafSelection(lump, -1) : null;
        }
        final Matcher leaf = LEAF.matcher(segments[4]);
        return leaf.matches() ? new DoomViewerLeafSelection(lump, Integer.parseInt(leaf.group(1))) : null;
    }

    /**
    The converse of leafOf, for a viewer that asks its host to select the leaf the user picked.
    @param lump the name of the lump of the map
    @param leaf the index of the leaf among the leaves of the BSP of the map
    @return the element path of the leaf, whose type is LEAF_TYPE
    */
    public static String pathOfLeaf(String lump, int leaf)
    {
        return mapPathOf(lump) + "." + BSP_2D + "." + LEAVES + ".subSector[" + leaf + "]";
    }

    /**
    @param elementName an element path
    @return the lump of a path inside a lump (`wad.contents.<lump>`,
    `wad.contents.<folder>.<lump>` or deeper), or null for any other path
    */
    public static String lumpOf(String elementName)
    {
        final String[] segments = segmentsOf(elementName);
        if ( segments.length < 3 || !segments[0].equals(ROOT) || !segments[1].equals(CONTENTS) ||
             isFolder(segments[2]) ) {
            return null;
        }
        return segments[2];
    }

    /**
    The path of the lump of a map, in the folder `Levels`
    */
    private static String mapPathOf(String lump)
    {
        return ROOT + "." + CONTENTS + "." + LEVELS + "." + lump;
    }

    private static boolean isFolder(String segment)
    {
        return segment.equals(LEVELS) || segment.equals(FLAT_TEXTURES) || segment.equals(WALL_TEXTURES) ||
            segment.equals(SPRITES) || segment.equals(HUD) || segment.equals(GUI) || segment.equals(FONT) ||
            segment.equals(PATCHES) || segment.equals(DEMOS) || segment.equals(SOUNDS) || segment.equals(MIDI);
    }

    /**
    The segments of a path without its folder when it is inside a lump of a
    folder (`wad.contents.<folder>.<lump>` or deeper), so that the lump is the
    third one; the path split as it is otherwise
    */
    private static String[] segmentsOf(String elementName)
    {
        final String[] segments = elementName.split("\\.", -1);
        if ( segments.length < 4 || !segments[0].equals(ROOT) || !segments[1].equals(CONTENTS) ||
             !isFolder(segments[2]) ) {
            return segments;
        }
        return withoutSegment(segments, 2);
    }

    /**
    The segments of a path inside a map (`wad.contents.Levels.<map>` or
    deeper) without the folder, so that the lump is the third one; none for
    any other path
    */
    private static String[] mapSegmentsOf(String elementName)
    {
        return folderSegmentsOf(elementName, LEVELS);
    }

    /**
    The segments of a path inside a lump of a folder
    (`wad.contents.<folder>.<lump>` or deeper) without the folder, so that the
    lump is the third one; none for any other path
    */
    private static String[] folderSegmentsOf(String elementName, String folder)
    {
        final String[] segments = elementName.split("\\.", -1);
        if ( segments.length < 4 || !segments[0].equals(ROOT) || !segments[1].equals(CONTENTS) ||
             !segments[2].equals(folder) ) {
            return new String[0];
        }
        return withoutSegment(segments, 2);
    }

    private static String[] withoutSegment(String[] segments, int index)
    {
        final String[] without = new String[segments.length - 1];
        System.arraycopy(segments, 0, without, 0, index);
        System.arraycopy(segments, index + 1, without, index, segments.length - index - 1);
        return without;
    }

    /**
    The segments of the path of an array of a map that DoomWadPersistence
    puts in a group of the map (`wad.contents.Levels.<map>.<group>.<array>`
    or deeper), without the folder and the group, so that the lump is the
    third one and the array the fourth; null for any other path
    */
    private static String[] segmentsOfGroupedArray(String elementName, String group, String array)
    {
        final String[] segments = mapSegmentsOf(elementName);
        if ( segments.length < 5 || !segments[3].equals(group) || !segments[4].equals(array) ) {
            return null;
        }
        return withoutSegment(segments, 3);
    }
}

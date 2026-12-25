import { DoomViewerBlockGridSelection } from "./DoomViewerBlockGridSelection.js";
import { DoomViewerColorMapSelection } from "./DoomViewerColorMapSelection.js";
import { DoomViewerDemoSelection } from "./DoomViewerDemoSelection.js";
import { DoomViewerLineSideSelection } from "./DoomViewerLineSideSelection.js";
import { DoomViewerLineSegmentSelection } from "./DoomViewerLineSegmentSelection.js";
import { DoomViewerLineSelection } from "./DoomViewerLineSelection.js";
import { DoomViewerInstrumentSelection } from "./DoomViewerInstrumentSelection.js";
import { DoomViewerLeafSelection } from "./DoomViewerLeafSelection.js";
import { DoomViewerMusicSelection } from "./DoomViewerMusicSelection.js";
import { DoomViewerNodeSelection } from "./DoomViewerNodeSelection.js";
import { DoomViewerPaletteSelection } from "./DoomViewerPaletteSelection.js";
import { DoomViewerSectorSelection } from "./DoomViewerSectorSelection.js";
import { DoomViewerTextureSelection } from "./DoomViewerTextureSelection.js";
import { DoomViewerThingSelection } from "./DoomViewerThingSelection.js";
import { DoomViewerVertexSelection } from "./DoomViewerVertexSelection.js";
import { FmInstrumentPart } from "../../../media/music/synthesis/FmInstrumentPart.js";
import { FmInstrumentSection } from "../../../media/music/synthesis/FmInstrumentSection.js";

/**
Port of `vsdk.toolkit.gui.viewer.doom.DoomViewerElementPath`.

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
export class DoomViewerElementPath {
    public static readonly ROOT = "wad";
    public static readonly VERTEX_TYPE = "Vector2Di";
    public static readonly LINE_TYPE = "DoomLine";
    public static readonly LINE_SIDE_TYPE = "DoomLineSide";
    public static readonly SECTOR_TYPE = "DoomSector";
    public static readonly NODE_TYPE = "DoomBspNode";
    public static readonly LEAF_TYPE = "DoomBspLeaf";
    public static readonly LINE_SEGMENT_TYPE = "DoomBspLineSegment";
    public static readonly MUSIC_EVENT_TYPE = "MidiEvent";
    public static readonly INSTRUMENT_TYPE = "FmInstrument";
    private static readonly CONTENTS = "contents";
    private static readonly LEVELS = "Levels";
    private static readonly FLAT_TEXTURES = "FlatTextures";
    private static readonly WALL_TEXTURES = "WallTextures";
    private static readonly SPRITES = "Sprites";
    private static readonly HUD = "HUD";
    private static readonly GUI = "GUI";
    private static readonly FONT = "FONT";
    private static readonly PATCHES = "Patches";
    private static readonly TEXTURES_LUMP = /^TEXTURE[12]$/;
    private static readonly TEXTURES = "textures";
    private static readonly TEXTURE = /^texture\[(\d{1,9})\]$/;
    private static readonly TEXTURE_OFFSETS = "offsets";
    private static readonly TEXTURE_OFFSET = /^offset\[(\d{1,9})\]$/;
    private static readonly TEXTURE_PATCHES = "patches";
    private static readonly TEXTURE_PATCH = /^patch\[(\d{1,9})\]$/;
    private static readonly DEMOS = "Demos";
    private static readonly SOUNDS = "Sounds";
    private static readonly MIDI = "MIDI";
    private static readonly MUSIC_TRACK = "track";
    private static readonly MUSIC_EVENT = /^event\[(\d{1,9})\]$/;
    private static readonly INSTRUMENT_BANK = "GENMIDI";
    private static readonly INSTRUMENTS = "instruments";
    private static readonly INSTRUMENT = /^instrument\[(\d{1,9})\]$/;
    private static readonly INSTRUMENT_NAMES = "names";
    private static readonly INSTRUMENT_NAME = /^instrumentName\[(\d{1,9})\]$/;
    private static readonly VOICES = "voices";
    private static readonly VOICE = /^voice\[([01])\]$/;
    private static readonly MODULATOR = "modulator";
    private static readonly CARRIER = "carrier";
    private static readonly FEEDBACK = "feedback";
    private static readonly NOTE_OFFSET = "noteOffset";
    private static readonly GEOMETRY = "Geometry";
    private static readonly BSP_2D = "Bsp2D";
    private static readonly PALETTES_TYPE = "RGBColorPalette[]";
    private static readonly INDEXED_LUMP = /^(.+)\[\d{1,9}\]$/;
    private static readonly PALETTE = /^palette\[(\d{1,9})\]$/;
    private static readonly COLOR = /^color\[(\d{1,9})\]$/;
    private static readonly COLOR_MAPS_TYPE = "DoomColorMaps";
    private static readonly COLOR_MAP = /^colorMap\[(\d{1,9})\]$/;
    private static readonly TEXT_SCREEN_TYPE = "DoomTextScreen";
    private static readonly DEMO_TYPE = "DoomDemo";
    private static readonly COMMANDS = "commands";
    private static readonly COMMANDS_TYPE = "DoomTicCommand[]";
    private static readonly COMMAND = /^command\[(\d{1,9})\]$/;
    private static readonly THINGS = "things";
    private static readonly THINGS_TYPE = "DoomMapThing[]";
    private static readonly THING = /^thing\[(\d{1,9})\]$/;
    private static readonly VERTICES = "vertices";
    private static readonly VERTICES_TYPE = "Vector2Di[]";
    private static readonly VERTEX = /^vertex\[(\d{1,9})\]$/;
    private static readonly LINES = "lineDefs";
    private static readonly LINES_TYPE = "DoomLine[]";
    private static readonly LINE = /^lineDef\[(\d{1,9})\]$/;
    private static readonly LINE_SIDES = "sideDefs";
    private static readonly LINE_SIDES_TYPE = "DoomLineSide[]";
    private static readonly LINE_SIDE = /^sideDef\[(\d{1,9})\]$/;
    private static readonly SECTORS = "sectors";
    private static readonly SECTORS_TYPE = "DoomSector[]";
    private static readonly SECTOR = /^sector\[(\d{1,9})\]$/;
    private static readonly NODES = "nodes";
    private static readonly NODES_TYPE = "DoomBspNode[]";
    private static readonly NODE = /^node\[(\d{1,9})\]$/;
    private static readonly LINE_SEGMENTS = "segs";
    private static readonly LINE_SEGMENTS_TYPE = "DoomBspLineSegment[]";
    private static readonly LINE_SEGMENT = /^seg\[(\d{1,9})\]$/;
    private static readonly LEAVES = "subSectors";
    private static readonly LEAVES_TYPE = "DoomBspLeaf[]";
    private static readonly LEAF = /^subSector\[(\d{1,9})\]$/;
    private static readonly REJECT = "reject";
    private static readonly REJECT_TYPE = "DoomSectorReachRejectionTable";
    private static readonly BLOCK_MAP = "blockMap";
    private static readonly BLOCK_MAP_TYPE = "DoomLineBlockGrid";
    private static readonly BLOCK_MAP_HEADER = "header";
    private static readonly BLOCK_MAP_OFFSETS = "offsets";
    private static readonly BLOCK_MAP_LISTS = "lists";
    private static readonly BLOCK_MAP_OFFSET = /^offset\[(\d{1,9})\]$/;
    private static readonly BLOCK_MAP_LIST = /^list\[(\d{1,9})\]$/;
    private static readonly BLOCK_MAP_LINE = /^line\[(\d{1,9})\]$/;

    private constructor() {}

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the palette the path names, or null when it names no palette
    */
    /// OWN (return): new object; the caller owns it
    public static paletteOf(elementName: string, type: string): DoomViewerPaletteSelection | null {
        const self = DoomViewerElementPath;
        const segments = elementName.split(".");
        if (segments.length < 3 || segments[0] !== self.ROOT || segments[1] !== self.CONTENTS) {
            return null;
        }
        const lump = segments[2]!;
        if (segments.length === 3) {
            return type === self.PALETTES_TYPE ? new DoomViewerPaletteSelection(lump, 0, -1) : null;
        }
        const palette = self.PALETTE.exec(segments[3]!);
        if (palette === null) {
            return null;
        }
        const paletteIndex = Number(palette[1]);
        if (segments.length === 4) {
            return new DoomViewerPaletteSelection(lump, paletteIndex, -1);
        }
        const color = self.COLOR.exec(segments[4]!);
        if (color === null) {
            return null;
        }
        return new DoomViewerPaletteSelection(lump, paletteIndex, Number(color[1]));
    }

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the light map the path names, or null when it names no light map
    */
    /// OWN (return): new object; the caller owns it
    public static colorMapOf(elementName: string, type: string): DoomViewerColorMapSelection | null {
        const self = DoomViewerElementPath;
        const segments = elementName.split(".");
        if (segments.length < 3 || segments[0] !== self.ROOT || segments[1] !== self.CONTENTS) {
            return null;
        }
        const lump = segments[2]!;
        if (segments.length === 3) {
            return type === self.COLOR_MAPS_TYPE ? new DoomViewerColorMapSelection(lump, 0) : null;
        }
        const map = self.COLOR_MAP.exec(segments[3]!);
        return map === null ? null : new DoomViewerColorMapSelection(lump, Number(map[1]));
    }

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the lump of the screen of text the path names
    (`wad.contents.GUI.<lump>`), or null when it names no screen
    */
    public static textScreenOf(elementName: string, type: string): string | null {
        const self = DoomViewerElementPath;
        const segments = elementName.split(".");
        if (
            segments.length !== 4 ||
            segments[0] !== self.ROOT ||
            segments[1] !== self.CONTENTS ||
            segments[2] !== self.GUI ||
            type !== self.TEXT_SCREEN_TYPE
        ) {
            return null;
        }
        return segments[3]!;
    }

    /**
    @param elementName an element path
    @return the lump of the texture the path names: a flat (`wad.contents.FlatTextures.<lump>`), a patch of the
    walls (`wad.contents.WallTextures.<lump>`), a sprite (`wad.contents.Sprites.<lump>`), a picture of the HUD or
    the GUI (`wad.contents.HUD.<lump>`, `wad.contents.GUI.<lump>`) or a character of the font of the messages
    (`wad.contents.FONT.<lump>`), or anything inside it; null for any other path. The screen of text of the GUI
    has a path of these too: textScreenOf tells it by its type.
    */
    public static textureLumpOf(elementName: string): string | null {
        const self = DoomViewerElementPath;
        const segments = elementName.split(".");
        if (
            segments.length < 4 ||
            segments[0] !== self.ROOT ||
            segments[1] !== self.CONTENTS ||
            (segments[2] !== self.FLAT_TEXTURES &&
                segments[2] !== self.WALL_TEXTURES &&
                segments[2] !== self.SPRITES &&
                segments[2] !== self.HUD &&
                segments[2] !== self.GUI &&
                segments[2] !== self.FONT)
        ) {
            return null;
        }
        return segments[3]!;
    }

    /**
    @param elementName an element path
    @return the wall texture the path names, of the lump TEXTURE1 or TEXTURE2 of the folder `Patches`, with the patch
    of it when the path names one, and the first one of the lump when it names none; null for any other path
    */
    /// OWN (return): new object; the caller owns it
    public static textureOf(elementName: string): DoomViewerTextureSelection | null {
        const self = DoomViewerElementPath;
        const segments = self.folderSegmentsOf(elementName, self.PATCHES);
        if (segments.length < 3 || !self.TEXTURES_LUMP.test(segments[2]!)) {
            return null;
        }
        const lump = segments[2]!;
        if (segments.length < 5) {
            return new DoomViewerTextureSelection(lump, 0, -1);
        }
        const offset = self.TEXTURE_OFFSET.exec(segments[4]!);
        if (segments[3] === self.TEXTURE_OFFSETS && offset !== null) {
            return new DoomViewerTextureSelection(lump, Number(offset[1]), -1);
        }
        const texture = self.TEXTURE.exec(segments[4]!);
        if (segments[3] !== self.TEXTURES || texture === null) {
            return null;
        }
        const patch = self.TEXTURE_PATCH.exec(segments[6] ?? "");
        return new DoomViewerTextureSelection(
            lump,
            Number(texture[1]),
            patch !== null && segments[5] === self.TEXTURE_PATCHES ? Number(patch[1]) : -1,
        );
    }

    /**
    @param elementName an element path
    @return the lump of the sound the path names (`wad.contents.Sounds.<lump>`), digitized or of the PC speaker,
    or anything inside it; null for any other path. A lump named with its index in the folder, as the hosts name
    the lumps of a folder where two have the same name (`wad.contents.Sounds.DSPISTOL[1]`), gives its name.
    */
    public static soundOf(elementName: string): string | null {
        const self = DoomViewerElementPath;
        const segments = self.folderSegmentsOf(elementName, self.SOUNDS);
        if (segments.length < 3) {
            return null;
        }
        const indexed = self.INDEXED_LUMP.exec(segments[2]!);
        return indexed !== null ? indexed[1]! : segments[2]!;
    }

    /**
    @param elementName an element path
    @return the music the path names (`wad.contents.MIDI.<lump>` or anything inside it), with the event of the lump when
    the path names one; null for any other path. The lump may have its index in the folder, as in soundOf.
    */
    /// OWN (return): new object; the caller owns it
    public static musicOf(elementName: string): DoomViewerMusicSelection | null {
        const self = DoomViewerElementPath;
        const segments = self.folderSegmentsOf(elementName, self.MIDI);
        if (segments.length < 3) {
            return null;
        }
        const indexed = self.INDEXED_LUMP.exec(segments[2]!);
        const lump = indexed !== null ? indexed[1]! : segments[2]!;
        const path = self.ROOT + "." + self.CONTENTS + "." + self.MIDI + "." + segments[2]!;
        if (segments.length > 4 && segments[3] === self.MUSIC_TRACK) {
            const event = self.MUSIC_EVENT.exec(segments[4]!);
            if (event !== null) {
                return new DoomViewerMusicSelection(path, lump, parseInt(event[1]!, 10));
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
    public static pathOfMusicEvent(musicPath: string, event: number): string {
        return musicPath + "." + DoomViewerElementPath.MUSIC_TRACK + ".event[" + event + "]";
    }

    /**
    @param elementName an element path
    @return the instrument of the FM synthesis the path names (`wad.contents.GENMIDI` or anything inside it), with the
    part of it when the path goes into its voices; null for any other path
    */
    /// OWN (return): new object; the caller owns it
    public static instrumentOf(elementName: string): DoomViewerInstrumentSelection | null {
        const self = DoomViewerElementPath;
        const segments = elementName.split(".");
        if (
            segments.length < 3 ||
            segments[0] !== self.ROOT ||
            segments[1] !== self.CONTENTS ||
            segments[2] !== self.INSTRUMENT_BANK
        ) {
            return null;
        }
        if (segments.length < 5) {
            return new DoomViewerInstrumentSelection(segments[2], -1, FmInstrumentPart.ofInstrument());
        }
        const name = self.INSTRUMENT_NAME.exec(segments[4]!);
        if (segments[3] === self.INSTRUMENT_NAMES && name !== null) {
            return new DoomViewerInstrumentSelection(
                segments[2],
                parseInt(name[1]!, 10),
                FmInstrumentPart.ofInstrument(),
            );
        }
        const instrument = self.INSTRUMENT.exec(segments[4]!);
        if (segments[3] !== self.INSTRUMENTS || instrument === null) {
            return new DoomViewerInstrumentSelection(segments[2], -1, FmInstrumentPart.ofInstrument());
        }
        return new DoomViewerInstrumentSelection(
            segments[2],
            parseInt(instrument[1]!, 10),
            self.instrumentPartOf(segments),
        );
    }

    /**
    The part that the segments after the one of the instrument name
    */
    private static instrumentPartOf(segments: string[]): FmInstrumentPart {
        const self = DoomViewerElementPath;
        const voice = self.VOICE.exec(segments[6] ?? "");
        if (voice === null || segments[5] !== self.VOICES) {
            return FmInstrumentPart.ofInstrument();
        }
        const index = parseInt(voice[1]!, 10);
        const section = segments[7] ?? "";
        const field = segments.length > 8 ? FmInstrumentPart.findField(segments[8]!) : FmInstrumentPart.NONE;
        if (section === self.MODULATOR) {
            return new FmInstrumentPart(FmInstrumentSection.MODULATOR, index, field);
        }
        if (section === self.CARRIER) {
            return new FmInstrumentPart(FmInstrumentSection.CARRIER, index, field);
        }
        if (section === self.FEEDBACK) {
            return new FmInstrumentPart(FmInstrumentSection.FEEDBACK, index, FmInstrumentPart.NONE);
        }
        return new FmInstrumentPart(
            section === self.NOTE_OFFSET ? FmInstrumentSection.KEY_OFFSET : FmInstrumentSection.VOICE,
            index,
            FmInstrumentPart.NONE,
        );
    }

    /**
    The converse of instrumentOf, for a viewer that asks its host to select what the user picked.
    @param lump the lump of the instruments
    @param instrument the index of the instrument
    @return the element path of the part
    */
    public static pathOfInstrument(lump: string, instrument: number, part: FmInstrumentPart): string {
        const self = DoomViewerElementPath;
        const path = `${self.ROOT}.${self.CONTENTS}.${lump}.${self.INSTRUMENTS}.instrument[${instrument}]`;
        const voice = `${path}.${self.VOICES}.voice[${part.getVoice()}]`;
        const field =
            part.getField() === FmInstrumentPart.NONE ? "" : "." + FmInstrumentPart.getFieldName(part.getField());
        switch (part.getSection()) {
            case FmInstrumentSection.VOICE:
                return voice;
            case FmInstrumentSection.MODULATOR:
                return voice + "." + self.MODULATOR + field;
            case FmInstrumentSection.CARRIER:
                return voice + "." + self.CARRIER + field;
            case FmInstrumentSection.FEEDBACK:
                return voice + "." + self.FEEDBACK;
            case FmInstrumentSection.KEY_OFFSET:
                return voice + "." + self.NOTE_OFFSET;
            default:
                return path;
        }
    }

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the lump of the map whose REJECT matrix the path names, or null when it names none
    */
    public static sectorReachRejectionOf(elementName: string, type: string): string | null {
        const self = DoomViewerElementPath;
        const segments = self.mapSegmentsOf(elementName);
        if (
            segments.length !== 4 ||
            segments[0] !== self.ROOT ||
            segments[1] !== self.CONTENTS ||
            segments[3] !== self.REJECT ||
            type !== self.REJECT_TYPE
        ) {
            return null;
        }
        return segments[2]!;
    }

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return what the path names of the BLOCKMAP of a map, or null when it names nothing of it: the whole grid for the
    lump, its header (or deeper), its offsets or its lists; a block for an offset; a list, and maybe one of its words,
    for a list or deeper
    */
    /// OWN (return): new object; the caller owns it
    public static blockGridOf(elementName: string, type: string): DoomViewerBlockGridSelection | null {
        const self = DoomViewerElementPath;
        const segments = self.mapSegmentsOf(elementName);
        if (
            segments.length < 4 ||
            segments[0] !== self.ROOT ||
            segments[1] !== self.CONTENTS ||
            segments[3] !== self.BLOCK_MAP
        ) {
            return null;
        }
        const lump = segments[2]!;
        if (segments.length === 4) {
            return type === self.BLOCK_MAP_TYPE ? new DoomViewerBlockGridSelection(lump, -1, -1, -1) : null;
        }
        if (
            segments[4] === self.BLOCK_MAP_HEADER ||
            (segments.length === 5 && (segments[4] === self.BLOCK_MAP_OFFSETS || segments[4] === self.BLOCK_MAP_LISTS))
        ) {
            return new DoomViewerBlockGridSelection(lump, -1, -1, -1);
        }
        if (segments[4] === self.BLOCK_MAP_OFFSETS) {
            const offset = self.BLOCK_MAP_OFFSET.exec(segments[5]!);
            return offset === null ? null : new DoomViewerBlockGridSelection(lump, Number(offset[1]), -1, -1);
        }
        if (segments[4] !== self.BLOCK_MAP_LISTS) {
            return null;
        }
        const list = self.BLOCK_MAP_LIST.exec(segments[5]!);
        if (list === null) {
            return null;
        }
        let word = -1;
        if (segments.length > 6) {
            const line = self.BLOCK_MAP_LINE.exec(segments[6]!);
            if (line === null) {
                return null;
            }
            word = Number(line[1]);
        }
        return new DoomViewerBlockGridSelection(lump, -1, Number(list[1]), word);
    }

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the demo the path names, or null when it names no demo
    */
    /// OWN (return): new object; the caller owns it
    public static demoOf(elementName: string, type: string): DoomViewerDemoSelection | null {
        const self = DoomViewerElementPath;
        const segments = self.folderSegmentsOf(elementName, self.DEMOS);
        if (segments.length < 3) {
            return null;
        }
        const lump = segments[2]!;
        if (segments.length === 3) {
            return type === self.DEMO_TYPE ? new DoomViewerDemoSelection(lump, -1) : null;
        }
        if (segments.length === 4) {
            return segments[3] === self.COMMANDS && type === self.COMMANDS_TYPE
                ? new DoomViewerDemoSelection(lump, -1)
                : null;
        }
        if (segments.length < 5 || segments[3] !== self.COMMANDS) {
            return null;
        }
        const command = self.COMMAND.exec(segments[4]!);
        return command === null ? null : new DoomViewerDemoSelection(lump, Number(command[1]));
    }

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the things of a map the path names, or null when it names no thing
    */
    /// OWN (return): new object; the caller owns it
    public static thingOf(elementName: string, type: string): DoomViewerThingSelection | null {
        const self = DoomViewerElementPath;
        const segments = self.mapSegmentsOf(elementName);
        if (
            segments.length < 4 ||
            segments[0] !== self.ROOT ||
            segments[1] !== self.CONTENTS ||
            segments[3] !== self.THINGS
        ) {
            return null;
        }
        const lump = segments[2]!;
        if (segments.length === 4) {
            return type === self.THINGS_TYPE ? new DoomViewerThingSelection(lump, -1) : null;
        }
        const thing = self.THING.exec(segments[4]!);
        return thing === null ? null : new DoomViewerThingSelection(lump, Number(thing[1]));
    }

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the vertices of a map the path names, or null when it names no vertex
    */
    /// OWN (return): new object; the caller owns it
    public static vertexOf(elementName: string, type: string): DoomViewerVertexSelection | null {
        const self = DoomViewerElementPath;
        const segments = self.segmentsOfGroupedArray(elementName, self.GEOMETRY, self.VERTICES);
        if (segments === null) {
            return null;
        }
        const lump = segments[2]!;
        if (segments.length === 4) {
            return type === self.VERTICES_TYPE ? new DoomViewerVertexSelection(lump, -1) : null;
        }
        const vertex = self.VERTEX.exec(segments[4]!);
        return vertex === null ? null : new DoomViewerVertexSelection(lump, Number(vertex[1]));
    }

    /**
    The converse of vertexOf, for a viewer that asks its host to select the vertex the user picked.
    @param lump the name of the lump of the map
    @param vertex the index of the vertex among the vertices of the map
    @return the element path of the vertex, whose type is VERTEX_TYPE
    */
    public static pathOfVertex(lump: string, vertex: number): string {
        const self = DoomViewerElementPath;
        return self.mapPathOf(lump) + "." + self.GEOMETRY + "." + self.VERTICES + ".vertex[" + String(vertex) + "]";
    }

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the lines of a map the path names, or null when it names no line
    */
    /// OWN (return): new object; the caller owns it
    public static lineOf(elementName: string, type: string): DoomViewerLineSelection | null {
        const self = DoomViewerElementPath;
        const segments = self.segmentsOfGroupedArray(elementName, self.GEOMETRY, self.LINES);
        if (segments === null) {
            return null;
        }
        const lump = segments[2]!;
        if (segments.length === 4) {
            return type === self.LINES_TYPE ? new DoomViewerLineSelection(lump, -1) : null;
        }
        const line = self.LINE.exec(segments[4]!);
        return line === null ? null : new DoomViewerLineSelection(lump, Number(line[1]));
    }

    /**
    The converse of lineOf, for a viewer that asks its host to select the line the user picked.
    @param lump the name of the lump of the map
    @param line the index of the line among the lines of the map
    @return the element path of the line, whose type is LINE_TYPE
    */
    public static pathOfLine(lump: string, line: number): string {
        const self = DoomViewerElementPath;
        return self.mapPathOf(lump) + "." + self.GEOMETRY + "." + self.LINES + ".lineDef[" + String(line) + "]";
    }

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the sides of the lines of a map the path names, or null when it names no side
    */
    /// OWN (return): new object; the caller owns it
    public static lineSideOf(elementName: string, type: string): DoomViewerLineSideSelection | null {
        const self = DoomViewerElementPath;
        const segments = self.segmentsOfGroupedArray(elementName, self.GEOMETRY, self.LINE_SIDES);
        if (segments === null) {
            return null;
        }
        const lump = segments[2]!;
        if (segments.length === 4) {
            return type === self.LINE_SIDES_TYPE ? new DoomViewerLineSideSelection(lump, -1) : null;
        }
        const side = self.LINE_SIDE.exec(segments[4]!);
        return side === null ? null : new DoomViewerLineSideSelection(lump, Number(side[1]));
    }

    /**
    The converse of lineSideOf, for a viewer that asks its host to select the side the user picked.
    @param lump the name of the lump of the map
    @param lineSide the index of the side among the sides of the lines of the map
    @return the element path of the side, whose type is LINE_SIDE_TYPE
    */
    public static pathOfLineSide(lump: string, lineSide: number): string {
        const self = DoomViewerElementPath;
        return (
            self.mapPathOf(lump) + "." + self.GEOMETRY + "." + self.LINE_SIDES + ".sideDef[" + String(lineSide) + "]"
        );
    }

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the sectors of a map the path names, or null when it names no sector
    */
    /// OWN (return): new object; the caller owns it
    public static sectorOf(elementName: string, type: string): DoomViewerSectorSelection | null {
        const self = DoomViewerElementPath;
        const segments = self.segmentsOfGroupedArray(elementName, self.GEOMETRY, self.SECTORS);
        if (segments === null) {
            return null;
        }
        const lump = segments[2]!;
        if (segments.length === 4) {
            return type === self.SECTORS_TYPE ? new DoomViewerSectorSelection(lump, -1) : null;
        }
        const sector = self.SECTOR.exec(segments[4]!);
        return sector === null ? null : new DoomViewerSectorSelection(lump, Number(sector[1]));
    }

    /**
    The converse of sectorOf, for a viewer that asks its host to select the sector the user picked.
    @param lump the name of the lump of the map
    @param sector the index of the sector among the sectors of the map
    @return the element path of the sector, whose type is SECTOR_TYPE
    */
    public static pathOfSector(lump: string, sector: number): string {
        const self = DoomViewerElementPath;
        return self.mapPathOf(lump) + "." + self.GEOMETRY + "." + self.SECTORS + ".sector[" + String(sector) + "]";
    }

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the nodes of the BSP of a map the path names, or null when it names no node
    */
    /// OWN (return): new object; the caller owns it
    public static nodeOf(elementName: string, type: string): DoomViewerNodeSelection | null {
        const self = DoomViewerElementPath;
        const segments = self.segmentsOfGroupedArray(elementName, self.BSP_2D, self.NODES);
        if (segments === null) {
            return null;
        }
        const lump = segments[2]!;
        if (segments.length === 4) {
            return type === self.NODES_TYPE ? new DoomViewerNodeSelection(lump, -1) : null;
        }
        const node = self.NODE.exec(segments[4]!);
        return node === null ? null : new DoomViewerNodeSelection(lump, Number(node[1]));
    }

    /**
    The converse of nodeOf, for a viewer that asks its host to select the node the user picked.
    @param lump the name of the lump of the map
    @param node the index of the node among the nodes of the BSP of the map
    @return the element path of the node, whose type is NODE_TYPE
    */
    public static pathOfNode(lump: string, node: number): string {
        const self = DoomViewerElementPath;
        return self.mapPathOf(lump) + "." + self.BSP_2D + "." + self.NODES + ".node[" + String(node) + "]";
    }

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the line segments of the BSP of a map the path names, or null when it names no line segment
    */
    /// OWN (return): new object; the caller owns it
    public static lineSegmentOf(elementName: string, type: string): DoomViewerLineSegmentSelection | null {
        const self = DoomViewerElementPath;
        const segments = self.segmentsOfGroupedArray(elementName, self.BSP_2D, self.LINE_SEGMENTS);
        if (segments === null) {
            return null;
        }
        const lump = segments[2]!;
        if (segments.length === 4) {
            return type === self.LINE_SEGMENTS_TYPE ? new DoomViewerLineSegmentSelection(lump, -1) : null;
        }
        const lineSegment = self.LINE_SEGMENT.exec(segments[4]!);
        return lineSegment === null ? null : new DoomViewerLineSegmentSelection(lump, Number(lineSegment[1]));
    }

    /**
    The converse of lineSegmentOf, for a viewer that asks its host to select the line segment the user picked.
    @param lump the name of the lump of the map
    @param lineSegment the index of the line segment among the line segments of the BSP of the map
    @return the element path of the line segment, whose type is LINE_SEGMENT_TYPE
    */
    public static pathOfLineSegment(lump: string, lineSegment: number): string {
        const self = DoomViewerElementPath;
        return (
            self.mapPathOf(lump) + "." + self.BSP_2D + "." + self.LINE_SEGMENTS + ".seg[" + String(lineSegment) + "]"
        );
    }

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the leaves of the BSP of a map the path names, or null when it names no leaf
    */
    /// OWN (return): new object; the caller owns it
    public static leafOf(elementName: string, type: string): DoomViewerLeafSelection | null {
        const self = DoomViewerElementPath;
        const segments = self.segmentsOfGroupedArray(elementName, self.BSP_2D, self.LEAVES);
        if (segments === null) {
            return null;
        }
        const lump = segments[2]!;
        if (segments.length === 4) {
            return type === self.LEAVES_TYPE ? new DoomViewerLeafSelection(lump, -1) : null;
        }
        const leaf = self.LEAF.exec(segments[4]!);
        return leaf === null ? null : new DoomViewerLeafSelection(lump, Number(leaf[1]));
    }

    /**
    The converse of leafOf, for a viewer that asks its host to select the leaf the user picked.
    @param lump the name of the lump of the map
    @param leaf the index of the leaf among the leaves of the BSP of the map
    @return the element path of the leaf, whose type is LEAF_TYPE
    */
    public static pathOfLeaf(lump: string, leaf: number): string {
        const self = DoomViewerElementPath;
        return self.mapPathOf(lump) + "." + self.BSP_2D + "." + self.LEAVES + ".subSector[" + String(leaf) + "]";
    }

    /**
    @param elementName an element path
    @return the lump of a path inside a lump (`wad.contents.<lump>`,
    `wad.contents.<folder>.<lump>` or deeper), or null for any other path
    */
    public static lumpOf(elementName: string): string | null {
        const self = DoomViewerElementPath;
        const segments = self.segmentsOf(elementName);
        if (
            segments.length < 3 ||
            segments[0] !== self.ROOT ||
            segments[1] !== self.CONTENTS ||
            self.isFolder(segments[2]!)
        ) {
            return null;
        }
        return segments[2]!;
    }

    /**
    The path of the lump of a map, in the folder `Levels`
    */
    private static mapPathOf(lump: string): string {
        const self = DoomViewerElementPath;
        return self.ROOT + "." + self.CONTENTS + "." + self.LEVELS + "." + lump;
    }

    private static isFolder(segment: string): boolean {
        const self = DoomViewerElementPath;
        return (
            segment === self.LEVELS ||
            segment === self.FLAT_TEXTURES ||
            segment === self.WALL_TEXTURES ||
            segment === self.SPRITES ||
            segment === self.HUD ||
            segment === self.GUI ||
            segment === self.FONT ||
            segment === self.PATCHES ||
            segment === self.DEMOS ||
            segment === self.SOUNDS ||
            segment === self.MIDI
        );
    }

    /**
    The segments of a path without its folder when it is inside a lump of a
    folder (`wad.contents.<folder>.<lump>` or deeper), so that the lump is the
    third one; the path split as it is otherwise
    */
    private static segmentsOf(elementName: string): string[] {
        const self = DoomViewerElementPath;
        const segments = elementName.split(".");
        if (
            segments.length < 4 ||
            segments[0] !== self.ROOT ||
            segments[1] !== self.CONTENTS ||
            !self.isFolder(segments[2]!)
        ) {
            return segments;
        }
        return [...segments.slice(0, 2), ...segments.slice(3)];
    }

    /**
    The segments of a path inside a map (`wad.contents.Levels.<map>` or
    deeper) without the folder, so that the lump is the third one; none for
    any other path
    */
    private static mapSegmentsOf(elementName: string): string[] {
        return DoomViewerElementPath.folderSegmentsOf(elementName, DoomViewerElementPath.LEVELS);
    }

    /**
    The segments of a path inside a lump of a folder
    (`wad.contents.<folder>.<lump>` or deeper) without the folder, so that the
    lump is the third one; none for any other path
    */
    private static folderSegmentsOf(elementName: string, folder: string): string[] {
        const self = DoomViewerElementPath;
        const segments = elementName.split(".");
        if (
            segments.length < 4 ||
            segments[0] !== self.ROOT ||
            segments[1] !== self.CONTENTS ||
            segments[2] !== folder
        ) {
            return [];
        }
        return [...segments.slice(0, 2), ...segments.slice(3)];
    }

    /**
    The segments of the path of an array of a map that DoomWadPersistence
    puts in a group of the map (`wad.contents.Levels.<map>.<group>.<array>`
    or deeper), without the folder and the group, so that the lump is the
    third one and the array the fourth; null for any other path
    */
    private static segmentsOfGroupedArray(elementName: string, group: string, array: string): string[] | null {
        const segments = DoomViewerElementPath.mapSegmentsOf(elementName);
        if (segments.length < 5 || segments[3] !== group || segments[4] !== array) {
            return null;
        }
        return [...segments.slice(0, 3), ...segments.slice(4)];
    }
}

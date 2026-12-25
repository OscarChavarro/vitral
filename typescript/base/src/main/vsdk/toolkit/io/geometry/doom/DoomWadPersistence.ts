import { IOException } from "../../../../../java/io/IOException.js";
import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { DoomPatchNames } from "../../../media/doom/DoomPatchNames.js";
import type { PersistenceElement } from "../../PersistenceElement.js";
import { DoomColorMapPersistence } from "../../image/doom/DoomColorMapPersistence.js";
import { DoomPalettePersistence } from "../../image/doom/DoomPalettePersistence.js";
import { DoomPicturePersistence } from "../../image/doom/DoomPicturePersistence.js";
import { DoomTextScreenPersistence } from "../../image/doom/DoomTextScreenPersistence.js";
import { DoomTextureDefinitionPersistence } from "../../image/doom/DoomTextureDefinitionPersistence.js";
import { DmxGusPatchMapPersistence } from "../../music/doom/DmxGusPatchMapPersistence.js";
import { DmxInstrumentBankPersistence } from "../../music/doom/DmxInstrumentBankPersistence.js";
import { MusPersistence } from "../../music/doom/MusPersistence.js";
import { DmxPcSpeakerPersistence } from "../../sound/DmxPcSpeakerPersistence.js";
import { DmxSoundPersistence } from "../../sound/DmxSoundPersistence.js";
import { DoomDemoPersistence } from "./DoomDemoPersistence.js";
import { DoomMapPersistence } from "./DoomMapPersistence.js";
import { DoomLumpKinds } from "./wad/DoomLumpKinds.js";
import { WadArchivePersistence } from "./wad/WadArchivePersistence.js";
import type { WadDirectory } from "./wad/WadDirectory.js";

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
directory (PNAMES before the others), when the first of them comes, so a folder need not be contiguous in
the file: in DOOM.WAD the music (D_*) lies between runs of sounds, and the
GUI, from ENDOOM to the last WI*, holds the maps, the sounds and the HUD, which
holds the font, as Geometry holds Bsp2D.
Markers are not read, demos are read by DoomDemoPersistence, and a lump that its reader
refuses (a lump named as a picture that is not one, a map of Hexen) stays as
what was read of it. The header and the directory that can not be read
throw IOException.
*/
export class DoomWadPersistence {
    private static readonly CONTENTS_TYPE = "vsdk.toolkit.io.geometry.doom.wad.WadLump[]";
    private static readonly DEMO_TYPE = "vsdk.toolkit.physics.doom.DoomDemo";
    private static readonly PALETTES_TYPE = "vsdk.toolkit.media.palette.RGBColorPalette[]";
    private static readonly COLOR_MAPS_TYPE = "vsdk.toolkit.media.doom.DoomColorMaps";
    private static readonly TEXT_SCREEN_TYPE = "vsdk.toolkit.media.doom.DoomTextScreen";
    private static readonly GEOMETRY_TYPE = "mapGeometry";
    private static readonly BSP_2D_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomBspTree";
    public static readonly GEOMETRY = "Geometry";
    public static readonly BSP_2D = "Bsp2D";
    private static readonly LEVELS_TYPE = "maps";
    private static readonly FLAT_TEXTURES_TYPE = "flats";
    private static readonly WALL_TEXTURES_TYPE = "wallPatches";
    private static readonly SPRITES_TYPE = "sprites";
    private static readonly HUD_TYPE = "hudPictures";
    private static readonly GUI_TYPE = "guiPictures";
    private static readonly FONT_TYPE = "fontPictures";
    private static readonly DEMOS_TYPE = "demos";
    private static readonly SOUNDS_TYPE = "sounds";
    private static readonly MIDI_TYPE = "songs";
    private static readonly PATCHES_TYPE = "patchTables";
    private static readonly PATCH_NAMES_TYPE = "vsdk.toolkit.media.doom.DoomPatchNames";
    private static readonly TEXTURE_DEFINITIONS_TYPE = "vsdk.toolkit.media.doom.DoomTextureDefinition[]";
    private static readonly MUSIC_TYPE = "vsdk.toolkit.media.music.MidiSequence";
    private static readonly INSTRUMENT_BANK_TYPE = "vsdk.toolkit.media.music.synthesis.FmInstrumentBank";
    public static readonly LEVELS = "Levels";
    public static readonly FLAT_TEXTURES = "FlatTextures";
    public static readonly WALL_TEXTURES = "WallTextures";
    public static readonly SPRITES = "Sprites";
    public static readonly HUD = "HUD";
    public static readonly GUI = "GUI";
    public static readonly FONT = "FONT";
    public static readonly DEMOS = "Demos";
    public static readonly SOUNDS = "Sounds";
    public static readonly MIDI = "MIDI";
    public static readonly PATCHES = "Patches";

    private constructor() {}

    /**
    Reads the file and returns its directory
    */
    public static importWad(wad: PersistenceElement): WadDirectory {
        const header = WadArchivePersistence.importHeader(wad);
        wad.seek(header.getDirectoryPosition());
        const directory = WadArchivePersistence.importEntries(wad, header);
        const kinds = DoomLumpKinds.classify(directory);

        const order = new ArrayList<number>();
        const patchNamesLump = directory.findLump("PNAMES");
        if (patchNamesLump >= 0) {
            order.add(patchNamesLump);
        }
        for (let i = 0; i < directory.getLumpCount(); i++) {
            if (i !== patchNamesLump) {
                order.add(i);
            }
        }

        const patchNames = new DoomPatchNames();
        const foldersRead = new ArrayList<string>();
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it
        const contentsLabelRef = wad.startLabel(DoomWadPersistence.CONTENTS_TYPE, "contents");
        for (let k = 0; k < order.size(); k++) {
            const index = order.get(k);
            const kind = kinds.get(index);
            const folder = DoomWadPersistence.folderOf(kind);
            if (
                !DoomWadPersistence.isRead(directory, kinds, index) ||
                (folder !== null && foldersRead.contains(folder))
            ) {
                continue;
            }
            // One label per entry of contents, opened here, so that each entry is an iteration of this loop
            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it
            const labelRef = wad.startLabel(
                folder === null ? DoomWadPersistence.labelType(kind) : DoomWadPersistence.folderType(kind),
                folder === null ? directory.getLump(index).getName() : folder,
            );
            if (folder === null) {
                DoomWadPersistence.tryImportLump(wad, directory, index, kind, patchNames);
            } else {
                foldersRead.add(folder);
                DoomWadPersistence.importFolder(wad, directory, kinds, order, k, patchNames);
            }
            wad.endLabel(labelRef);
        }
        wad.endLabel(contentsLabelRef);
        return directory;
    }

    /**
    The lumps of the folder of the lump that is at a place of the order, from it, each one inside a label named
    as the lump
    */
    private static importFolder(
        wad: PersistenceElement,
        directory: WadDirectory,
        kinds: ArrayList<number>,
        order: ArrayList<number>,
        first: number,
        patchNames: DoomPatchNames,
    ): void {
        const folder = DoomWadPersistence.folderOf(kinds.get(order.get(first)));
        for (let k = first; k < order.size(); k++) {
            const i = order.get(k);
            if (
                DoomWadPersistence.isRead(directory, kinds, i) &&
                folder === DoomWadPersistence.folderOf(kinds.get(i))
            ) {
                /// BORROW: label of the persistence element; valid until `endLabel`, which releases it
                const labelRef = wad.startLabel(
                    DoomWadPersistence.labelType(kinds.get(i)),
                    directory.getLump(i).getName(),
                );
                DoomWadPersistence.tryImportLump(wad, directory, i, kinds.get(i), patchNames);
                wad.endLabel(labelRef);
            }
        }
    }

    /**
    Whether a lump is read: markers, the lumps of a map (read with its marker)
    and empty lumps are not
    */
    private static isRead(directory: WadDirectory, kinds: ArrayList<number>, index: number): boolean {
        const kind = kinds.get(index);
        return (
            kind !== DoomLumpKinds.MARKER &&
            kind !== DoomLumpKinds.MAP_DATA &&
            (kind === DoomLumpKinds.MAP || directory.getLump(index).getSize() > 0)
        );
    }

    /**
    The folder of contents where the lumps of a kind are put, or null for the
    lumps that are directly in contents
    */
    private static folderOf(kind: number): string | null {
        switch (kind) {
            case DoomLumpKinds.MAP:
                return DoomWadPersistence.LEVELS;
            case DoomLumpKinds.FLAT:
                return DoomWadPersistence.FLAT_TEXTURES;
            case DoomLumpKinds.WALL_PATCH:
                return DoomWadPersistence.WALL_TEXTURES;
            case DoomLumpKinds.SPRITE:
                return DoomWadPersistence.SPRITES;
            case DoomLumpKinds.HUD_PICTURE:
                return DoomWadPersistence.HUD;
            case DoomLumpKinds.TEXT_SCREEN:
            case DoomLumpKinds.GUI_PICTURE:
                return DoomWadPersistence.GUI;
            case DoomLumpKinds.FONT_PICTURE:
                return DoomWadPersistence.FONT;
            case DoomLumpKinds.DEMO:
                return DoomWadPersistence.DEMOS;
            case DoomLumpKinds.SOUND:
            case DoomLumpKinds.PC_SPEAKER_SOUND:
                return DoomWadPersistence.SOUNDS;
            case DoomLumpKinds.MUSIC:
                return DoomWadPersistence.MIDI;
            case DoomLumpKinds.TEXTURE_DEFINITIONS:
            case DoomLumpKinds.PATCH_NAMES:
                return DoomWadPersistence.PATCHES;
            default:
                return null;
        }
    }

    /**
    The type of the label of the folder of a kind: what its lumps are
    */
    private static folderType(kind: number): string {
        switch (kind) {
            case DoomLumpKinds.MAP:
                return DoomWadPersistence.LEVELS_TYPE;
            case DoomLumpKinds.FLAT:
                return DoomWadPersistence.FLAT_TEXTURES_TYPE;
            case DoomLumpKinds.SPRITE:
                return DoomWadPersistence.SPRITES_TYPE;
            case DoomLumpKinds.HUD_PICTURE:
                return DoomWadPersistence.HUD_TYPE;
            case DoomLumpKinds.TEXT_SCREEN:
            case DoomLumpKinds.GUI_PICTURE:
                return DoomWadPersistence.GUI_TYPE;
            case DoomLumpKinds.FONT_PICTURE:
                return DoomWadPersistence.FONT_TYPE;
            case DoomLumpKinds.DEMO:
                return DoomWadPersistence.DEMOS_TYPE;
            case DoomLumpKinds.SOUND:
            case DoomLumpKinds.PC_SPEAKER_SOUND:
                return DoomWadPersistence.SOUNDS_TYPE;
            case DoomLumpKinds.MUSIC:
                return DoomWadPersistence.MIDI_TYPE;
            case DoomLumpKinds.TEXTURE_DEFINITIONS:
            case DoomLumpKinds.PATCH_NAMES:
                return DoomWadPersistence.PATCHES_TYPE;
            default:
                return DoomWadPersistence.WALL_TEXTURES_TYPE;
        }
    }

    /**
    The contents of a lump; a lump that its reader refuses stays as what was
    read of it
    */
    private static tryImportLump(
        wad: PersistenceElement,
        directory: WadDirectory,
        index: number,
        kind: number,
        patchNames: DoomPatchNames,
    ): void {
        try {
            DoomWadPersistence.importLump(wad, directory, index, kind, patchNames);
        } catch (e) {
            if (!(e instanceof IOException)) {
                throw e;
            }
            // The lump stays as what was read of it
        }
    }

    /**
    The type of the label of a lump: the class of what its reader gives, or the name of its kind
    */
    private static labelType(kind: number): string {
        switch (kind) {
            case DoomLumpKinds.PALETTE:
                return DoomWadPersistence.PALETTES_TYPE;
            case DoomLumpKinds.COLOR_MAPS:
                return DoomWadPersistence.COLOR_MAPS_TYPE;
            case DoomLumpKinds.TEXT_SCREEN:
                return DoomWadPersistence.TEXT_SCREEN_TYPE;
            case DoomLumpKinds.DEMO:
                return DoomWadPersistence.DEMO_TYPE;
            case DoomLumpKinds.MUSIC:
                return DoomWadPersistence.MUSIC_TYPE;
            case DoomLumpKinds.INSTRUMENT_BANK:
                return DoomWadPersistence.INSTRUMENT_BANK_TYPE;
            case DoomLumpKinds.PATCH_NAMES:
                return DoomWadPersistence.PATCH_NAMES_TYPE;
            case DoomLumpKinds.TEXTURE_DEFINITIONS:
                return DoomWadPersistence.TEXTURE_DEFINITIONS_TYPE;
            default:
                return DoomLumpKinds.getName(kind);
        }
    }

    /**
    The contents of a lump, with the reader of its kind
    */
    private static importLump(
        wad: PersistenceElement,
        directory: WadDirectory,
        index: number,
        kind: number,
        patchNames: DoomPatchNames,
    ): void {
        const lump = directory.getLump(index);
        const size = lump.getSize();
        if (kind === DoomLumpKinds.MAP) {
            DoomWadPersistence.importMapLumps(wad, directory, index);
            return;
        }
        wad.seek(lump.getPosition());
        switch (kind) {
            case DoomLumpKinds.PALETTE:
                DoomPalettePersistence.importPalettes(wad, size);
                break;
            case DoomLumpKinds.COLOR_MAPS:
                DoomColorMapPersistence.importColorMaps(wad, size);
                break;
            case DoomLumpKinds.TEXT_SCREEN:
                DoomTextScreenPersistence.importTextScreen(wad, size);
                break;
            case DoomLumpKinds.TEXTURE_DEFINITIONS:
                DoomTextureDefinitionPersistence.importTextureDefinitions(wad, size, patchNames);
                break;
            case DoomLumpKinds.PATCH_NAMES:
                patchNames.addAll(DoomTextureDefinitionPersistence.importPatchNames(wad, size));
                break;
            case DoomLumpKinds.FLAT:
                DoomPicturePersistence.importFlat(wad, size);
                break;
            case DoomLumpKinds.SOUND:
                DmxSoundPersistence.importSound(wad, size);
                break;
            case DoomLumpKinds.PC_SPEAKER_SOUND:
                DmxPcSpeakerPersistence.importSound(wad, size);
                break;
            case DoomLumpKinds.MUSIC:
                new MusPersistence().importMus(wad, size);
                break;
            case DoomLumpKinds.DEMO:
                DoomDemoPersistence.importDemo(wad, size);
                break;
            case DoomLumpKinds.INSTRUMENT_BANK:
                DmxInstrumentBankPersistence.importInstrumentBank(wad, size);
                break;
            case DoomLumpKinds.GUS_PATCHES:
                DmxGusPatchMapPersistence.importPatchMap(wad, size, DmxGusPatchMapPersistence.WHOLE_MEMORY);
                break;
            default:
                DoomPicturePersistence.importPicture(wad, size);
                break;
        }
    }

    /**
    Seeks the lump that is at a distance from the marker of a map, and gives its size
    */
    private static seekMapLump(
        wad: PersistenceElement,
        directory: WadDirectory,
        marker: number,
        distance: number,
    ): number {
        const lump = directory.getLump(marker + distance);
        wad.seek(lump.getPosition());
        return lump.getSize();
    }

    /**
    The lumps of the map of a marker, in the order of the file
    */
    private static importMapLumps(wad: PersistenceElement, directory: WadDirectory, marker: number): void {
        if (!DoomMapPersistence.isMapMarker(directory, marker)) {
            throw new IOException("DoomWadPersistence: no map at lump " + String(marker));
        }
        const behavior = marker + DoomMapPersistence.BEHAVIOR_LUMP;
        if (behavior < directory.getLumpCount() && directory.getLump(behavior).getName().toUpperCase() === "BEHAVIOR") {
            throw new IOException("DoomWadPersistence: " + directory.getLump(marker).getName() + " is a map of Hexen");
        }
        DoomMapPersistence.importThings(
            wad,
            DoomWadPersistence.seekMapLump(wad, directory, marker, DoomMapPersistence.THINGS_LUMP),
        );
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it
        const geometryLabelRef = wad.startLabel(DoomWadPersistence.GEOMETRY_TYPE, DoomWadPersistence.GEOMETRY);
        DoomMapPersistence.importLineDefs(
            wad,
            DoomWadPersistence.seekMapLump(wad, directory, marker, DoomMapPersistence.LINE_DEFS_LUMP),
        );
        DoomMapPersistence.importSideDefs(
            wad,
            DoomWadPersistence.seekMapLump(wad, directory, marker, DoomMapPersistence.SIDE_DEFS_LUMP),
        );
        DoomMapPersistence.importVertices(
            wad,
            DoomWadPersistence.seekMapLump(wad, directory, marker, DoomMapPersistence.VERTEXES_LUMP),
        );
        const sectors = DoomMapPersistence.importSectors(
            wad,
            DoomWadPersistence.seekMapLump(wad, directory, marker, DoomMapPersistence.SECTORS_LUMP),
        );
        wad.endLabel(geometryLabelRef);
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it
        const bspLabelRef = wad.startLabel(DoomWadPersistence.BSP_2D_TYPE, DoomWadPersistence.BSP_2D);
        DoomMapPersistence.importSegs(
            wad,
            DoomWadPersistence.seekMapLump(wad, directory, marker, DoomMapPersistence.SEGS_LUMP),
        );
        DoomMapPersistence.importSubSectors(
            wad,
            DoomWadPersistence.seekMapLump(wad, directory, marker, DoomMapPersistence.SUB_SECTORS_LUMP),
        );
        DoomMapPersistence.importNodes(
            wad,
            DoomWadPersistence.seekMapLump(wad, directory, marker, DoomMapPersistence.NODES_LUMP),
        );
        wad.endLabel(bspLabelRef);
        DoomMapPersistence.importReject(
            wad,
            DoomWadPersistence.seekMapLump(wad, directory, marker, DoomMapPersistence.REJECT_LUMP),
            sectors.size(),
        );
        DoomMapPersistence.importBlockMap(
            wad,
            DoomWadPersistence.seekMapLump(wad, directory, marker, DoomMapPersistence.BLOCK_MAP_LUMP),
        );
    }
}

import { IOException } from "../../../../../java/io/IOException.js";
import { ArrayList } from "../../../../../java/util/ArrayList.js";
import type { PersistenceElement } from "../../PersistenceElement.js";
import { DoomColorMapPersistence } from "../../image/doom/DoomColorMapPersistence.js";
import { DoomPalettePersistence } from "../../image/doom/DoomPalettePersistence.js";
import { DoomPicturePersistence } from "../../image/doom/DoomPicturePersistence.js";
import { DoomTextScreenPersistence } from "../../image/doom/DoomTextScreenPersistence.js";
import { DoomTextureDefinitionPersistence } from "../../image/doom/DoomTextureDefinitionPersistence.js";
import { DmxGusPatchTablePersistence } from "../../music/DmxGusPatchTablePersistence.js";
import { DmxInstrumentBankPersistence } from "../../music/DmxInstrumentBankPersistence.js";
import { MusPersistence } from "../../music/MusPersistence.js";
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
GEOMETRY, and SEGS, SSECTORS and NODES, the 2D BSP of the map (DoomBspTree),
in one named BSP_2D. SECTORS is read with the geometry, before the BSP that
is before it in the file, so the range of GEOMETRY holds that of BSP_2D. PNAMES is read
before the other lumps, since the texture definitions name its patches.
Markers are not read, demos are read by DoomDemoPersistence, and a lump that its reader
refuses (a lump named as a picture that is not one, a map of Hexen) stays as
what was read of it. The header and the directory that can not be read
throw IOException.
*/
export class DoomWadPersistence {
    private static readonly CONTENTS_TYPE = "vsdk.toolkit.io.geometry.doom.wad.WadLump[]";
    private static readonly DEMO_TYPE = "vsdk.toolkit.physics.doom.DoomDemo";
    private static readonly PALETTES_TYPE = "vsdk.toolkit.media.RGBColorPalette[]";
    private static readonly COLOR_MAPS_TYPE = "vsdk.toolkit.media.doom.DoomColorMaps";
    private static readonly TEXT_SCREEN_TYPE = "vsdk.toolkit.media.doom.DoomTextScreen";
    private static readonly GEOMETRY_TYPE = "mapGeometry";
    private static readonly BSP_2D_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomBspTree";
    public static readonly GEOMETRY = "Geometry";
    public static readonly BSP_2D = "Bsp2D";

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

        const patchNames = new ArrayList<string>();
        const contentsLabel = wad.startLabel(DoomWadPersistence.CONTENTS_TYPE, "contents");
        for (let k = 0; k < order.size(); k++) {
            const index = order.get(k);
            const kind = kinds.get(index);
            const lump = directory.getLump(index);
            if (
                kind === DoomLumpKinds.MARKER ||
                kind === DoomLumpKinds.MAP_DATA ||
                (kind !== DoomLumpKinds.MAP && lump.getSize() <= 0)
            ) {
                continue;
            }
            const label = wad.startLabel(DoomWadPersistence.labelType(kind), lump.getName());
            try {
                DoomWadPersistence.importLump(wad, directory, index, kind, patchNames);
            } catch (e) {
                if (!(e instanceof IOException)) {
                    throw e;
                }
                // The lump stays as what was read of it
            }
            wad.endLabel(label);
        }
        wad.endLabel(contentsLabel);
        return directory;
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
        patchNames: ArrayList<string>,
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
                DmxGusPatchTablePersistence.importPatchTable(wad, size);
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
        const geometryLabel = wad.startLabel(DoomWadPersistence.GEOMETRY_TYPE, DoomWadPersistence.GEOMETRY);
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
        wad.endLabel(geometryLabel);
        const bspLabel = wad.startLabel(DoomWadPersistence.BSP_2D_TYPE, DoomWadPersistence.BSP_2D);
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
        wad.endLabel(bspLabel);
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

// Translation of cpp/base/src/test/vsdk/toolkit/io/geometry/doom/wad/DoomLumpKindsTest.cpp
import { describe, it, type TestContext } from "vitest";
import { IOException } from "@vitral/base/java/io/IOException";
import { ArrayList } from "@vitral/base/java/util/ArrayList";
import { DoomSkyBackground } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomSkyBackground";
import type { PersistenceElement } from "@vitral/base/vsdk/toolkit/io/PersistenceElement";
import { DoomMapPersistence } from "@vitral/base/vsdk/toolkit/io/geometry/doom/DoomMapPersistence";
import { DoomLumpKinds } from "@vitral/base/vsdk/toolkit/io/geometry/doom/wad/DoomLumpKinds";
import { WadArchivePersistence } from "@vitral/base/vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence";
import { WadDirectory } from "@vitral/base/vsdk/toolkit/io/geometry/doom/wad/WadDirectory";
import { WadLump } from "@vitral/base/vsdk/toolkit/io/geometry/doom/wad/WadLump";
import { DoomColorMapPersistence } from "@vitral/base/vsdk/toolkit/io/image/doom/DoomColorMapPersistence";
import { DoomPalettePersistence } from "@vitral/base/vsdk/toolkit/io/image/doom/DoomPalettePersistence";
import { DoomPicturePersistence } from "@vitral/base/vsdk/toolkit/io/image/doom/DoomPicturePersistence";
import { DoomTextScreenPersistence } from "@vitral/base/vsdk/toolkit/io/image/doom/DoomTextScreenPersistence";
import { DoomTextureDefinitionPersistence } from "@vitral/base/vsdk/toolkit/io/image/doom/DoomTextureDefinitionPersistence";
import { DmxGusPatchMapPersistence } from "@vitral/base/vsdk/toolkit/io/music/doom/DmxGusPatchMapPersistence";
import { DmxInstrumentBankPersistence } from "@vitral/base/vsdk/toolkit/io/music/doom/DmxInstrumentBankPersistence";
import { MusPersistence } from "@vitral/base/vsdk/toolkit/io/music/doom/MusPersistence";
import { DmxPcSpeakerPersistence } from "@vitral/base/vsdk/toolkit/io/sound/DmxPcSpeakerPersistence";
import { DmxSoundPersistence } from "@vitral/base/vsdk/toolkit/io/sound/DmxSoundPersistence";
import type { DoomPatchNames } from "@vitral/base/vsdk/toolkit/media/doom/DoomPatchNames";
import {
    expectEq,
    expectGt,
    expectTrue,
} from "../../../../../../../../../base/src/test/vsdk/toolkit/GTestAssertions.js";
import { DoomTestWads } from "./DoomTestWads.js";

/**
The tests of DoomLumpKinds, with their helpers. They live in `@vitral/fs`
because one of them reads the WAD files of the tests.
*/
describe("DoomLumpKindsTest", () => {
    const directoryOf = (names: string[], count: number): WadDirectory => {
        const lumps = new ArrayList<WadLump>();
        for (let i = 0; i < count; i++) {
            lumps.add(new WadLump(names[i], 0, 0));
        }
        return new WadDirectory("IWAD", lumps);
    };

    /**
    Says whether there was an object (the C++ helper also deletes it)
    */
    const exists = (object: unknown): boolean => {
        const found = object !== null && object !== undefined;
        return found;
    };

    /**
    Whether the reader of the kind reads the lump: the maps with the lumps that follow them, the textures with the
    names of the patches. The markers and the lumps of the maps are read by nothing.
    */
    const readLump = (
        wad: PersistenceElement,
        directory: WadDirectory,
        index: number,
        kind: number,
        patchNames: DoomPatchNames,
    ): boolean => {
        const lump = directory.getLump(index);
        if (kind === DoomLumpKinds.MAP) {
            const map = DoomMapPersistence.importMap(wad, directory, index, new DoomSkyBackground("F_SKY1", "SKY1"));
            return map.getName() === lump.getName();
        }
        if (kind === DoomLumpKinds.MARKER || kind === DoomLumpKinds.MAP_DATA) {
            return true;
        }
        wad.seek(lump.getPosition());
        const size = lump.getSize();
        switch (kind) {
            case DoomLumpKinds.PALETTE:
                return exists(DoomPalettePersistence.importPalette(wad, size));
            case DoomLumpKinds.COLOR_MAPS:
                return exists(DoomColorMapPersistence.importColorMaps(wad, size));
            case DoomLumpKinds.TEXT_SCREEN:
                return exists(DoomTextScreenPersistence.importTextScreen(wad, size));
            case DoomLumpKinds.TEXTURE_DEFINITIONS:
                return DoomTextureDefinitionPersistence.importTextureDefinitions(wad, size, patchNames).size() > 0;
            case DoomLumpKinds.PATCH_NAMES:
                return DoomTextureDefinitionPersistence.importPatchNames(wad, size).getCount() > 0;
            case DoomLumpKinds.FLAT:
                return !DoomPicturePersistence.importFlat(wad, size).isEmpty();
            case DoomLumpKinds.SPRITE:
            case DoomLumpKinds.WALL_PATCH:
            case DoomLumpKinds.PICTURE:
            case DoomLumpKinds.HUD_PICTURE:
            case DoomLumpKinds.GUI_PICTURE:
            case DoomLumpKinds.FONT_PICTURE:
                return !DoomPicturePersistence.importPicture(wad, size).isEmpty();
            case DoomLumpKinds.SOUND:
                return exists(DmxSoundPersistence.importSound(wad, size));
            case DoomLumpKinds.PC_SPEAKER_SOUND:
                return exists(DmxPcSpeakerPersistence.importSound(wad, size));
            case DoomLumpKinds.MUSIC: {
                const reader = new MusPersistence();
                return exists(reader.importMus(wad, size));
            }
            case DoomLumpKinds.DEMO:
                // The demos are the commands of a game, whose reader is not in VITRAL
                return size > 0;
            case DoomLumpKinds.INSTRUMENT_BANK:
                return exists(DmxInstrumentBankPersistence.importInstrumentBank(wad, size));
            case DoomLumpKinds.GUS_PATCHES:
                return exists(
                    DmxGusPatchMapPersistence.importPatchMap(wad, size, DmxGusPatchMapPersistence.WHOLE_MEMORY),
                );
            default:
                return false;
        }
    };

    it("ClassifiesTheLumpsByTheirNamesAndTheirPlaces", () => {
        // Arrange: a map, the flats with a section inside, the sprites, and lumps with names
        const names = [
            "PLAYPAL",
            "E1M1",
            "THINGS",
            "BLOCKMAP",
            "DEMO1",
            "F_START",
            "F1_START",
            "FLOOR0_1",
            "F1_END",
            "F_END",
            "S_START",
            "TROOA1",
            "S_END",
            "DSPISTOL",
            "DPPISTOL",
            "D_E1M1",
            "THINGS",
            "TITLEPIC",
            "MAP01",
            "SEGS",
            "GENMIDI",
            "DMXGUS",
            "ENDOOM",
            "COLORMAP",
            "TEXTURE2",
            "PNAMES",
            "STBAR",
            "M_DOOM",
            "WIMAP0",
            "END0",
            "ENDPIC",
            "STCFN065",
            "CREDIT",
            "HELP1",
            "INTERPIC",
            "VICTORY2",
            "PFUB1",
            "PFUB2",
            "AMMNUM0",
            "BRDR_TL",
        ];
        const count = names.length;
        const directory = directoryOf(names, count);

        // Action
        const kinds = DoomLumpKinds.classify(directory);

        // Assert: a THINGS after other lumps than a map is a picture
        const expected = [
            DoomLumpKinds.PALETTE,
            DoomLumpKinds.MAP,
            DoomLumpKinds.MAP_DATA,
            DoomLumpKinds.MAP_DATA,
            DoomLumpKinds.DEMO,
            DoomLumpKinds.MARKER,
            DoomLumpKinds.MARKER,
            DoomLumpKinds.FLAT,
            DoomLumpKinds.MARKER,
            DoomLumpKinds.MARKER,
            DoomLumpKinds.MARKER,
            DoomLumpKinds.SPRITE,
            DoomLumpKinds.MARKER,
            DoomLumpKinds.SOUND,
            DoomLumpKinds.PC_SPEAKER_SOUND,
            DoomLumpKinds.MUSIC,
            DoomLumpKinds.PICTURE,
            DoomLumpKinds.GUI_PICTURE,
            DoomLumpKinds.MAP,
            DoomLumpKinds.MAP_DATA,
            DoomLumpKinds.INSTRUMENT_BANK,
            DoomLumpKinds.GUS_PATCHES,
            DoomLumpKinds.TEXT_SCREEN,
            DoomLumpKinds.COLOR_MAPS,
            DoomLumpKinds.TEXTURE_DEFINITIONS,
            DoomLumpKinds.PATCH_NAMES,
            DoomLumpKinds.HUD_PICTURE,
            DoomLumpKinds.GUI_PICTURE,
            DoomLumpKinds.GUI_PICTURE,
            DoomLumpKinds.GUI_PICTURE,
            DoomLumpKinds.GUI_PICTURE,
            DoomLumpKinds.FONT_PICTURE,
            DoomLumpKinds.GUI_PICTURE,
            DoomLumpKinds.GUI_PICTURE,
            DoomLumpKinds.GUI_PICTURE,
            DoomLumpKinds.GUI_PICTURE,
            DoomLumpKinds.GUI_PICTURE,
            DoomLumpKinds.GUI_PICTURE,
            DoomLumpKinds.GUI_PICTURE,
            DoomLumpKinds.GUI_PICTURE,
        ];
        expectEq(count, kinds.size());
        for (let i = 0; i < count; i++) {
            expectEq(expected[i], kinds.get(i), names[i] + " is " + DoomLumpKinds.getName(kinds.get(i)));
        }
        expectTrue(DoomLumpKinds.getName(DoomLumpKinds.PC_SPEAKER_SOUND) === "pcSpeakerSound");
    });

    it("EveryLumpOfTheIwadOfDoomIsReadByTheReaderOfItsKind", (context: TestContext) => {
        // Arrange
        const path = DoomTestWads.pathOf("doom.wad");
        const input = DoomTestWads.open(path);
        if (input === null) {
            context.skip(DoomTestWads.notFound("doom.wad"));
        }
        const directory = WadArchivePersistence.importDirectory(input);
        const pnames = directory.getLump(directory.findLump("PNAMES"));
        input.seek(pnames.getPosition());
        const patchNames = DoomTextureDefinitionPersistence.importPatchNames(input, pnames.getSize());

        // Action
        const kinds = DoomLumpKinds.classify(directory);
        const counts: number[] = new Array<number>(DoomLumpKinds.KINDS).fill(0);
        let notRead = "";
        for (let i = 0; i < directory.getLumpCount(); i++) {
            let read = false;
            try {
                read = readLump(input, directory, i, kinds.get(i), patchNames);
            } catch (e) {
                if (!(e instanceof IOException)) {
                    throw e;
                }
                read = false;
            }
            if (read) {
                counts[kinds.get(i)]!++;
            } else {
                notRead += directory.getLump(i).getName() + " (" + DoomLumpKinds.getName(kinds.get(i)) + ") ";
            }
        }
        input.close();

        // Assert: the IWAD of Doom has lumps of every kind but pictures without a kind of their own, all of them read
        expectTrue(notRead.length === 0, notRead);
        for (let kind = 0; kind < DoomLumpKinds.KINDS; kind++) {
            if (kind !== DoomLumpKinds.PICTURE) {
                expectGt(counts[kind]!, 0, DoomLumpKinds.getName(kind));
            }
        }
        expectEq(0, counts[DoomLumpKinds.PICTURE]);
        expectEq(1, counts[DoomLumpKinds.PALETTE]);
        expectEq(10 * counts[DoomLumpKinds.MAP]!, counts[DoomLumpKinds.MAP_DATA]);
    }, 60_000);
});

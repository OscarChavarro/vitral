// Translation of cpp/base/src/test/vsdk/toolkit/io/image/doom/DoomMapMediaPersistenceTest.cpp
import { describe, it, type TestContext } from "vitest";
import { DoomSkyBackground } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomSkyBackground";
import { DoomMapPersistence } from "@vitral/base/vsdk/toolkit/io/geometry/doom/DoomMapPersistence";
import { WadArchivePersistence } from "@vitral/base/vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence";
import { DoomMapMediaPersistence } from "@vitral/base/vsdk/toolkit/io/image/doom/DoomMapMediaPersistence";
import type { DoomMapMedia } from "@vitral/base/vsdk/toolkit/media/doom/DoomMapMedia";
import {
    expectEq,
    expectFalse,
    expectTrue,
} from "../../../../../../../../base/src/test/vsdk/toolkit/GTestAssertions.js";
import { DoomTestWads } from "../../geometry/doom/wad/DoomTestWads.js";

/**
The tests of DoomMapMediaPersistence, with their helpers. They live in
`@vitral/fs` because they read the WAD files of the tests.
*/
describe("DoomMapMediaPersistenceTest", () => {
    /**
    The media of a map of a WAD file of the tests, or null when the file is not there
    */
    const importMedia = (fileName: string, mapName: string, sky: DoomSkyBackground): DoomMapMedia | null => {
        const path = DoomTestWads.pathOf(fileName);
        const input = DoomTestWads.open(path);
        if (input === null) {
            return null;
        }
        const directory = WadArchivePersistence.importDirectory(input);
        const map = DoomMapPersistence.importMap(input, directory, directory.findLump(mapName), sky);
        const media = DoomMapMediaPersistence.importMedia(input, directory, map);
        input.close();
        return media;
    };

    /**
    The count of names whose picture is empty
    */
    const countEmpty = (media: DoomMapMedia, textures: boolean): number => {
        const names = textures ? media.getTextureNames() : media.getFlatNames();
        let count = 0;
        for (let i = 0; i < names.size(); i++) {
            if ((textures ? media.getTexture(names.get(i)) : media.getFlat(names.get(i))).isEmpty()) {
                count++;
            }
        }
        return count;
    };

    it("ReadsTheTexturesTheFlatsAndTheSkyOfAMap", (context: TestContext) => {
        // Arrange and action
        const media = importMedia("doom.wad", "E1M1", new DoomSkyBackground("F_SKY1", "SKY1"));
        if (media === null) {
            context.skip(DoomTestWads.notFound("doom.wad"));
        }

        // Assert: every texture and flat is there, without the flat of the sky;
        // the bars of BRNBIGL show what is behind them; names are found without case
        expectEq(34, media.getTextureNames().size());
        expectEq(0, countEmpty(media, true));
        expectEq(0, countEmpty(media, false));
        expectTrue(media.getFlat("F_SKY1").isEmpty());
        expectEq(64, media.getFlat("nukage3").getWidth());
        expectEq(128, media.getTexture("STARTAN3").getWidth());
        expectFalse(media.getTexture("STARTAN3").hasTransparency());
        expectTrue(media.getTexture("BRNBIGL").hasTransparency());
        expectTrue(media.getTexture("-").isEmpty());
        expectEq(256, media.getSky().getWidth());
        expectEq(128, media.getSky().getHeight());
        expectEq(256, media.getPalette().size());
    });

    it("ReadsAllTheFramesOfTheAnimationsOfAMap", (context: TestContext) => {
        // Arrange and action: E1M1 names only NUKAGE3, and E1M2 only SLADRIP2
        const first = importMedia("doom.wad", "E1M1", new DoomSkyBackground("F_SKY1", "SKY1"));
        const second = importMedia("doom.wad", "E1M2", new DoomSkyBackground("F_SKY1", "SKY1"));
        if (first === null || second === null) {
            context.skip(DoomTestWads.notFound("doom.wad"));
        }

        // Assert
        expectEq(1, first.getAnimations().size());
        expectEq(3, first.findAnimation("NUKAGE3", true)!.getNames().size());
        expectEq("NUKAGE1", first.findAnimation("NUKAGE3", true)!.getNameAt("NUKAGE3", 8));
        expectFalse(first.getFlat("NUKAGE1").isEmpty());
        expectFalse(first.getFlat("NUKAGE2").isEmpty());
        expectTrue(first.findAnimation("NUKAGE3", false) === null);
        expectTrue(first.findAnimation("STARTAN3", false) === null);
        expectEq("SLADRIP3", second.findAnimation("SLADRIP2", false)!.getNameAt("SLADRIP2", 8));
        expectFalse(second.getTexture("SLADRIP1").isEmpty());
    });
});

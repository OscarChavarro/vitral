// Translation of cpp/base/src/test/vsdk/toolkit/io/image/doom/DoomSpriteFramesPersistenceTest.cpp
import { describe, it, type TestContext } from "vitest";
import { ArrayList } from "@vitral/base/java/util/ArrayList";
import { WadArchivePersistence } from "@vitral/base/vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence";
import { DoomSpriteFramesPersistence } from "@vitral/base/vsdk/toolkit/io/image/doom/DoomSpriteFramesPersistence";
import type { DoomSpriteFrames } from "@vitral/base/vsdk/toolkit/media/doom/DoomSpriteFrames";
import {
    expectEq,
    expectFalse,
    expectGe,
    expectLt,
} from "../../../../../../../../base/src/test/vsdk/toolkit/GTestAssertions.js";
import { DoomTestWads } from "../../geometry/doom/wad/DoomTestWads.js";

/**
The tests of DoomSpriteFramesPersistence, with their helpers. They live in
`@vitral/fs` because they read the WAD files of the tests.
*/
describe("DoomSpriteFramesPersistenceTest", () => {
    /**
    The frames of the sprites of a WAD file of the tests, or null when the file is not there
    */
    const importFrames = (fileName: string, sprites: ArrayList<string>): DoomSpriteFrames | null => {
        const path = DoomTestWads.pathOf(fileName);
        const input = DoomTestWads.open(path);
        if (input === null) {
            return null;
        }
        const directory = WadArchivePersistence.importDirectory(input);
        const frames = DoomSpriteFramesPersistence.importSpriteFrames(input, directory, sprites);
        input.close();
        return frames;
    };

    it("ReadsTheFramesOfTheSpritesOfTheWeapons", (context: TestContext) => {
        // Arrange
        const sprites = new ArrayList<string>();
        sprites.add("PISG");
        sprites.add("PISF");
        sprites.add("SHT2");

        // Action
        const frames = importFrames("doom.wad", sprites);
        if (frames === null) {
            context.skip(DoomTestWads.notFound("doom.wad"));
        }

        // Assert: the 5 frames of the pistol and its flash, and no super shotgun in Doom; found without case; the
        // weapons hang under their position (a negative top offset)
        expectEq(6, frames.getCount());
        const ready = frames.find("pisga0");
        expectGe(ready, 0);
        expectFalse(frames.getPicture(ready).isEmpty());
        expectLt(frames.getPicture(ready).getTopOffset(), 0);
        expectGe(frames.find("PISFA0"), 0);
        expectLt(frames.find("SHT2A0"), 0);
    });
});

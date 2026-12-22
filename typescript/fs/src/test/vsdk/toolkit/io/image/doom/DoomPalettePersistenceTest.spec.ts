// Translation of cpp/base/src/test/vsdk/toolkit/io/image/doom/DoomPalettePersistenceTest.cpp
import { describe, it, type TestContext } from "vitest";
import { IOException } from "@vitral/base/java/io/IOException";
import { ArrayList } from "@vitral/base/java/util/ArrayList";
import { FilePersistenceElement } from "@vitral/base/vsdk/toolkit/io/FilePersistenceElement";
import { WadArchivePersistence } from "@vitral/base/vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence";
import { DoomPalettePersistence } from "@vitral/base/vsdk/toolkit/io/image/doom/DoomPalettePersistence";
import type { RGBColorPalette } from "@vitral/base/vsdk/toolkit/media/palette/RGBColorPalette";
import { expectEq, expectNe } from "../../../../../../../../base/src/test/vsdk/toolkit/GTestAssertions.js";
import { DoomTestWads } from "../../geometry/doom/wad/DoomTestWads.js";

/**
The tests of DoomPalettePersistence, with their helpers. They live in
`@vitral/fs` because one of them reads the WAD files of the tests.
*/
describe("DoomPalettePersistenceTest", () => {
    /**
    The color of the palette in bytes
    */
    const expectColor = (palette: RGBColorPalette, index: number, red: number, green: number, blue: number): void => {
        const color = palette.getColorAt(index);
        expectNe(null, color);
        expectEq(red, Math.trunc(color!.r() * 255.0 + 0.5), "color " + index);
        expectEq(green, Math.trunc(color!.g() * 255.0 + 0.5), "color " + index);
        expectEq(blue, Math.trunc(color!.b() * 255.0 + 0.5), "color " + index);
    };

    it("ReadsTheFirstPaletteOfPlaypal", (context: TestContext) => {
        // Arrange
        const path = DoomTestWads.pathOf("doom.wad");
        const input = DoomTestWads.open(path);
        if (input === null) {
            context.skip(DoomTestWads.notFound("doom.wad"));
        }
        const directory = WadArchivePersistence.importDirectory(input);
        const playpal = directory.getLump(directory.findLump("PLAYPAL"));
        input.seek(playpal.getPosition());

        // Action
        const palette = DoomPalettePersistence.importPalette(input, playpal.getSize());
        input.close();

        // Assert
        expectEq(256, palette.size());
        expectColor(palette, 0, 0, 0, 0);
        expectColor(palette, 1, 31, 23, 11);
        expectColor(palette, 4, 255, 255, 255);
    });

    it("ALumpShorterThanAPaletteIsNotRead", () => {
        // Arrange
        const bytes = new ArrayList<number>();
        for (let i = 0; i < 100; i++) {
            bytes.add(0);
        }
        const input = FilePersistenceElement.ofBytes(Uint8Array.from(bytes));

        // Action
        let message = "";
        try {
            DoomPalettePersistence.importPalette(input, bytes.size());
        } catch (e) {
            if (!(e instanceof IOException)) {
                throw e;
            }
            message = e.getMessage() ?? "";
        }

        // Assert
        expectEq("DoomPalettePersistence: the lump is shorter than a palette", message);
    });
});

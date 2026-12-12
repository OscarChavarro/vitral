// Port of java/base/src/test/vsdk/toolkit/gui/viewer/doom/DoomViewerElementPathTest.java
import { describe, expect, it } from "vitest";
import { DoomViewerElementPath } from "vsdk/toolkit/gui/viewer/doom/DoomViewerElementPath.js";

/** The lump, palette and color of the selection of a path, or "null". */
function parse(elementName: string, type: string): string {
    const selection = DoomViewerElementPath.paletteOf(elementName, type);
    if (selection === null) {
        return "null";
    }
    return selection.getLump() + " " + String(selection.getPalette()) + " " + String(selection.getColor());
}

/**
The element paths of the palettes of a WAD (`doc/assetViewerContract.md`).
*/
describe("DoomViewerElementPathTest", () => {
    it("given_lumpOfPalettes_when_parsed_then_itsFirstPalette", () => {
        // 1. Arrange
        const elementName = "wad.contents.PLAYPAL";

        // Action
        const selection = parse(elementName, "RGBColorPalette[]");
        const otherLump = parse("wad.contents.COLORMAP", "DoomColorMaps");

        // Assert
        expect(selection).toBe("PLAYPAL 0 -1");
        expect(otherLump).toBe("null");
    });

    it("given_paletteAndColor_when_parsed_then_theirIndexes", () => {
        // 1. Arrange
        const palette = "wad.contents.PLAYPAL.palette[3]";
        const color = "wad.contents.PLAYPAL.palette[3].color[12]";
        const component = "wad.contents.PLAYPAL.palette[3].color[12].red";

        // Action
        const selection = DoomViewerElementPath.paletteOf(palette, "RGBColorPalette");

        // Assert
        expect(selection!.getPaletteName()).toBe("palette[3]");
        expect(parse(palette, "RGBColorPalette")).toBe("PLAYPAL 3 -1");
        expect(parse(color, "RGBPixel")).toBe("PLAYPAL 3 12");
        expect(parse(component, "UINT8")).toBe("PLAYPAL 3 12");
    });

    it("given_otherPaths_when_parsed_then_nothing", () => {
        // 1. Arrange
        const paths = [
            "wad",
            "wad.header",
            "md2.contents.PLAYPAL.palette[0]",
            "wad.contents.E1M1.things[3]",
            "wad.contents.PLAYPAL.palette[x]",
            "wad.contents.PLAYPAL.palette[0].pixel[1]",
            "wad.contents.PLAYPAL.palette[99999999999]",
        ];

        // Action and assert
        for (const path of paths) {
            expect(parse(path, "RGBColorPalette"), path).toBe("null");
        }
    });

    it("given_lumpOfLightMapsAndMap_when_parsed_then_theirMaps", () => {
        // 1. Arrange
        const lump = "wad.contents.COLORMAP";
        const map = "wad.contents.COLORMAP.colorMap[32]";

        // Action
        const first = DoomViewerElementPath.colorMapOf(lump, "DoomColorMaps")!;
        const selected = DoomViewerElementPath.colorMapOf(map, "DoomColorMap")!;

        // Assert
        expect(first.getLump()).toBe("COLORMAP");
        expect(first.getMap()).toBe(0);
        expect(selected.getMap()).toBe(32);
        expect(selected.getMapName()).toBe("colorMap[32]");
        expect(DoomViewerElementPath.colorMapOf(lump, "RGBColorPalette[]")).toBeNull();
        expect(DoomViewerElementPath.colorMapOf("wad.contents.PLAYPAL.palette[0]", "RGBColorPalette")).toBeNull();
        expect(DoomViewerElementPath.colorMapOf("wad.contents.COLORMAP.colorMap[x]", "DoomColorMap")).toBeNull();
        expect(DoomViewerElementPath.paletteOf(map, "DoomColorMap")).toBeNull();
    });

    it("given_lumpOfTextScreen_when_parsed_then_itsLump", () => {
        // Arrange
        const lump = "wad.contents.ENDOOM";

        // Action
        const screen = DoomViewerElementPath.textScreenOf(lump, "DoomTextScreen");

        // Assert
        expect(screen).toBe("ENDOOM");
        expect(DoomViewerElementPath.textScreenOf(lump, "textScreen")).toBeNull();
        expect(DoomViewerElementPath.textScreenOf("wad.contents.ENDOOM.cell[0]", "DoomTextScreen")).toBeNull();
        expect(DoomViewerElementPath.textScreenOf("map.contents.ENDOOM", "DoomTextScreen")).toBeNull();
        expect(DoomViewerElementPath.colorMapOf(lump, "DoomTextScreen")).toBeNull();
    });
});

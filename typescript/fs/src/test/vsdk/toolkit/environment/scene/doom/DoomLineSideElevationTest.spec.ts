// Translation of java/base/src/test/vsdk/toolkit/environment/scene/doom/DoomLineSideElevationTest.java and of
// java/base/src/test/vsdk/toolkit/render/doom/DoomLineSideElevationPainterTest.java
import { describe, it, type TestContext } from "vitest";
import { DoomMapDynamicState } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomMapDynamicState";
import { DoomLineFlag } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomLineFlag";
import { DoomSkyBackground } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomSkyBackground";
import { DoomLineSideElevation } from "@vitral/base/vsdk/toolkit/environment/scene/doom/DoomLineSideElevation";
import { DoomLineSideElevationPart } from "@vitral/base/vsdk/toolkit/environment/scene/doom/DoomLineSideElevationPart";
import { DoomMapPersistence } from "@vitral/base/vsdk/toolkit/io/geometry/doom/DoomMapPersistence";
import { WadArchivePersistence } from "@vitral/base/vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence";
import { DoomMapMediaPersistence } from "@vitral/base/vsdk/toolkit/io/image/doom/DoomMapMediaPersistence";
import type { DoomMap } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomMap";
import type { DoomMapMedia } from "@vitral/base/vsdk/toolkit/media/doom/DoomMapMedia";
import { DoomLineSideElevationPainter } from "@vitral/base/vsdk/toolkit/render/doom/DoomLineSideElevationPainter";
import {
    expectDoubleEq,
    expectEq,
    expectFalse,
    expectNear,
    expectTrue,
} from "../../../../../../../../base/src/test/vsdk/toolkit/GTestAssertions.js";
import { media, rooms } from "./DoomMapTestScene.js";
import { DoomTestWads } from "../../../io/geometry/doom/wad/DoomTestWads.js";

describe("DoomLineSideElevationTest", () => {
    const firstMap = (): { map: DoomMap; media: DoomMapMedia } | null => {
        const input = DoomTestWads.open(DoomTestWads.pathOf("doom.wad"));
        if (input === null) {
            return null;
        }
        const directory = WadArchivePersistence.importDirectory(input);
        const sky = new DoomSkyBackground("F_SKY1", "SKY1");
        const map = DoomMapPersistence.importMap(input, directory, directory.findLump("E1M1"), sky);
        const media = DoomMapMediaPersistence.importMedia(input, directory, map);
        input.close();
        return { map, media };
    };

    const expectPlace = (
        part: DoomLineSideElevationPart,
        start: number,
        end: number,
        bottom: number,
        top: number,
    ): void => {
        expectDoubleEq(start, part.getStart());
        expectDoubleEq(end, part.getEnd());
        expectDoubleEq(bottom, part.getBottom());
        expectDoubleEq(top, part.getTop());
    };

    it("ASideOfALineOfTwoSidesHasItsUpperAndItsLowerParts", () => {
        // Action
        const elevation = DoomLineSideElevation.ofLineSide(rooms(0, "-", 4, false), media(), 0)!;

        // Assert: as long as the line and as high as the room in front, with the opening from 16 to 96
        expectDoubleEq(128.0, elevation.getLength());
        expectDoubleEq(0.0, elevation.getFloor());
        expectDoubleEq(128.0, elevation.getHeight());
        expectEq(2, elevation.getParts().size());
        const upper = elevation.getParts().get(0);
        expectEq("UP", upper.getImage());
        expectPlace(upper, 0.0, 128.0, 96.0, 128.0);
        expectDoubleEq(8.0, upper.getFirstColumn());
        expectDoubleEq(136.0, upper.getLastColumn());
        expectDoubleEq(68.0, upper.getBottomRow());
        expectDoubleEq(36.0, upper.getTopRow());
        expectFalse(upper.isScrolling());
        expectEq("LOW", elevation.getParts().get(1).getImage());
        expectPlace(elevation.getParts().get(1), 0.0, 128.0, 0.0, 16.0);
    });

    it("TheNamesOfTheTexturesAreAtTheMiddleOfTheirParts", () => {
        // Arrange: the upper part goes from 96 to 128 and the lower one from 0 to 16; the middle has no texture
        const elevation = DoomLineSideElevation.ofLineSide(rooms(0, "-", 4, false), media(), 0)!;
        const top = DoomLineSideElevationPainter.MARGIN + DoomLineSideElevationPainter.NAME_HEIGHT;

        // Action: with 2 pixels for each map unit, and so small that both names would overlap
        const large = DoomLineSideElevationPainter.calculateTextureNameHeights(elevation, 2.0);
        const small = DoomLineSideElevationPainter.calculateTextureNameHeights(elevation, 0.125);

        // Assert
        expectEq("UP", elevation.getTextureName(DoomMapDynamicState.UPPER));
        expectEq("-", elevation.getTextureName(DoomMapDynamicState.MIDDLE));
        expectEq("LOW", elevation.getTextureName(DoomMapDynamicState.LOWER));
        expectDoubleEq(top + 32.0, large[0]);
        expectTrue(Number.isNaN(large[1]));
        expectDoubleEq(top + 240.0, large[2]);
        expectDoubleEq(small[0] + DoomLineSideElevationPainter.NAME_STEP, small[2]);
    });

    it("TheBackSideOfTheStepHasNoParts", () => {
        // Action: the room behind is higher and deeper, so nothing hides it
        const elevation = DoomLineSideElevation.ofLineSide(rooms(0, "-", 4, false), media(), 1)!;

        // Assert
        expectDoubleEq(80.0, elevation.getHeight());
        expectEq(0, elevation.getParts().size());
    });

    it("AMaskedPartIsInItsPlace", () => {
        // Action: MASK (4 x 8) stands on the higher floor (16)
        const map = rooms(DoomLineFlag.LOWER_TEXTURE_UNPEGGED.getMask(), "MASK", 0, false);
        const elevation = DoomLineSideElevation.ofLineSide(map, media(), 0)!;

        // Assert: after the upper and the lower parts, its first column from 16 to 24
        const first = elevation.getParts().get(2);
        expectEq("MASK", first.getImage());
        expectPlace(first, 0.0, 1.0, 16.0, 24.0);
        expectDoubleEq(0.0, first.getTopRow());
        expectDoubleEq(8.0, first.getBottomRow());
    });

    it("TheSideThatNoLineHasGivesNone", () => {
        // Action and assert
        expectTrue(DoomLineSideElevation.ofLineSide(rooms(0, "-", 4, false), media(), 7) === null);
    });

    const partOfWall = (scrolling: boolean): DoomLineSideElevationPart =>
        new DoomLineSideElevationPart(
            "WALL",
            0.0,
            64.0,
            0.0,
            32.0,
            8.0,
            72.0,
            48.0,
            16.0,
            scrolling,
            DoomMapDynamicState.MIDDLE,
        );

    it("TheRowsOfTheTextureGoUp", () => {
        // Action
        const uv = DoomLineSideElevationPainter.calculateTextureCoordinates(partOfWall(false), 64, 128, 40);

        // Assert: a part that does not scroll ignores the tic
        expectDoubleEq(8.0 / 64.0, uv[0]);
        expectDoubleEq(1.0 - 16.0 / 128.0, uv[1]);
        expectDoubleEq(72.0 / 64.0, uv[2]);
        expectDoubleEq(1.0 - 48.0 / 128.0, uv[3]);
    });

    it("AScrollingPartIsOneColumnFurtherAtEachTic", () => {
        // Action
        const part = partOfWall(true);
        const early = DoomLineSideElevationPainter.calculateTextureCoordinates(part, 64, 128, 10);
        const late = DoomLineSideElevationPainter.calculateTextureCoordinates(part, 64, 128, 74);

        // Assert: it starts again with the width of the texture
        expectDoubleEq(18.0 / 64.0, early[0]);
        expectDoubleEq(18.0 / 64.0, late[0]);
    });

    it("TheComputersOfE1M1ScrollInTheirFrontSide", (context: TestContext) => {
        // Arrange
        const first = firstMap();
        if (first === null) {
            context.skip(DoomTestWads.notFound("doom.wad"));
        }

        // Action: the line 348 has the special 48 and the sides 483 and 484
        const front = DoomLineSideElevation.ofLineSide(first.map, first.media, 483)!;
        const still = DoomLineSideElevation.ofLineSide(first.map, first.media, 0)!;

        // Assert
        const part = front.getParts().get(0);
        expectEq("TEKWALL1", part.getImage());
        expectTrue(part.isScrolling());
        expectFalse(still.getParts().get(0).isScrolling());
        expectTrue(DoomLineSideElevation.ofLineSide(first.map, first.media, 100000) === null);
        const width = first.media.getTexture("TEKWALL1").getWidth();
        const before = DoomLineSideElevationPainter.calculateTextureCoordinates(part, width, 128, 0);
        const after = DoomLineSideElevationPainter.calculateTextureCoordinates(part, width, 128, 10);
        expectNear(10.0 / width, after[0] - before[0], 1.0e-9);
        expectNear(before[1], after[1], 1.0e-9);
    });

    it("TheNamesOfTheTexturesOfE1M1AreAtTheMiddleOfTheirParts", (context: TestContext) => {
        // Arrange: the side 161 has STARTAN3 over and under its opening
        const first = firstMap();
        if (first === null) {
            context.skip(DoomTestWads.notFound("doom.wad"));
        }
        const elevation = DoomLineSideElevation.ofLineSide(first.map, first.media, 161)!;
        const [upperPart, lowerPart] = [elevation.getParts().get(0), elevation.getParts().get(1)];
        const top = DoomLineSideElevationPainter.MARGIN + DoomLineSideElevationPainter.NAME_HEIGHT;

        // Action
        const [upper, middle, lower] = DoomLineSideElevationPainter.calculateTextureNameHeights(elevation, 2.0);

        // Assert
        expectEq("STARTAN3", elevation.getTextureName(DoomMapDynamicState.UPPER));
        expectEq("-", elevation.getTextureName(DoomMapDynamicState.MIDDLE));
        expectTrue(Number.isNaN(middle));
        const centerOf = (bottom: number, high: number): number => top + 2 * elevation.getCeiling() - (bottom + high);
        expectNear(centerOf(upperPart.getBottom(), upperPart.getTop()), upper, 1.0e-9);
        expectNear(centerOf(lowerPart.getBottom(), lowerPart.getTop()), lower, 1.0e-9);
    });

    it("ThePartsOfEverySideOfE1M1AreInsideItsWall", (context: TestContext) => {
        // Arrange
        const first = firstMap();
        if (first === null) {
            context.skip(DoomTestWads.notFound("doom.wad"));
        }

        // Action and assert
        for (let i = 0; i < first.map.getLineSides().size(); i++) {
            const elevation = DoomLineSideElevation.ofLineSide(first.map, first.media, i)!;
            for (let p = 0; p < elevation.getParts().size(); p++) {
                const part = elevation.getParts().get(p);
                expectTrue(part.getStart() >= -1.0e-6 && part.getEnd() <= elevation.getLength() + 1.0e-6);
                expectTrue(part.getBottom() >= elevation.getFloor() && part.getTop() <= elevation.getCeiling());
                const r = DoomLineSideElevationPainter.calculateRectangle(elevation, part, 1000, 800);
                expectTrue(r[0] >= 1000 * 0.7 - DoomLineSideElevationPainter.MARGIN - 1.0e-6);
                expectTrue(r[2] <= 1000 - DoomLineSideElevationPainter.MARGIN + 1.0e-6 && r[3] <= 800);
            }
        }
    });
});

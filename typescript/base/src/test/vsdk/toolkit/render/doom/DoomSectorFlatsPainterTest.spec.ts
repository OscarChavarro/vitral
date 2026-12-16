// Port of java/base/src/test/vsdk/toolkit/render/doom/DoomSectorFlatsPainterTest.java
import { describe, expect, it } from "vitest";
import { DoomSector } from "vsdk/toolkit/environment/geometry/doom/DoomSector.js";
import { DoomSkyBackground } from "vsdk/toolkit/environment/geometry/doom/DoomSkyBackground.js";
import { DoomSectorFlatsPainter } from "vsdk/toolkit/render/doom/DoomSectorFlatsPainter.js";
import { Gizmo2DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.js";

const EPS = 1.0e-9;

describe("DoomSectorFlatsPainterTest", () => {
    it("TheCeilingIsOverTheFloorInTheUpperLeftCorner", () => {
        // Action
        const ceiling = DoomSectorFlatsPainter.calculateRectangle(DoomSectorFlatsPainter.CEILING, 1000, 500);
        const floor = DoomSectorFlatsPainter.calculateRectangle(DoomSectorFlatsPainter.FLOOR, 1000, 500);

        // Assert: squares of 0.22 of the height, each one under its name
        expect(ceiling[0]).toBeCloseTo(24.0, 9);
        expect(Math.abs(ceiling[1] - (24.0 + 32.0))).toBeLessThan(EPS);
        expect(Math.abs(ceiling[2] - (24.0 + 110.0))).toBeLessThan(EPS);
        expect(Math.abs(ceiling[3] - (24.0 + 32.0 + 110.0))).toBeLessThan(EPS);
        expect(Math.abs(floor[1] - (ceiling[3] + 32.0))).toBeLessThan(EPS);
        expect(Math.abs(floor[3] - (floor[1] + 110.0))).toBeLessThan(EPS);
    });

    it("TheNamesSayWhichFlatTheyAre", () => {
        // Arrange
        const sector = new DoomSector(0, 128, "FLOOR4_8", "", 160, 0, 0);
        const sky = new DoomSkyBackground("F_SKY1", "SKY1");

        // Action and assert
        expect(DoomSectorFlatsPainter.getLabel(sector, DoomSectorFlatsPainter.CEILING, sky)).toBe("Ceiling: -");
        expect(DoomSectorFlatsPainter.getLabel(sector, DoomSectorFlatsPainter.FLOOR, sky)).toBe("Floor: FLOOR4_8");
    });

    it("TheFlatOfTheSkyShowsTheTextureOfTheSky", () => {
        // Arrange
        const sector = new DoomSector(0, 128, "FLOOR4_8", "f_sky1", 160, 0, 0);
        const sky = new DoomSkyBackground("F_SKY1", "SKY1");

        // Action and assert
        expect(DoomSectorFlatsPainter.getLabel(sector, DoomSectorFlatsPainter.CEILING, sky)).toBe(
            "Ceiling: f_sky1 (sky SKY1)",
        );
        expect(DoomSectorFlatsPainter.getImageName(sector, DoomSectorFlatsPainter.CEILING, sky)).toBe("SKY1");
        expect(DoomSectorFlatsPainter.getImageName(sector, DoomSectorFlatsPainter.FLOOR, sky)).toBe("FLOOR4_8");
    });

    it("AWideImageShowsTheSquareOfItsLeft", () => {
        // Action
        const flat = DoomSectorFlatsPainter.calculateTextureCoordinates(64, 64);
        const sky = DoomSectorFlatsPainter.calculateTextureCoordinates(256, 128);

        // Assert
        expect(flat[2]).toBe(1.0);
        expect(flat[3]).toBe(0.0);
        expect(sky[2]).toBe(0.5);
        expect(sky[3]).toBe(0.0);
    });

    it("EachFlatHasItsFrameAndItsName", () => {
        // Arrange
        const list = new Gizmo2DDrawList();

        // Action
        DoomSectorFlatsPainter.paintFrame(
            list,
            new DoomSector(0, 128, "FLOOR4_8", "CEIL3_5", 160, 0, 0),
            new DoomSkyBackground("F_SKY1", "SKY1"),
            1000,
            500,
            {
                getTextWidth: (text: string) => 10.0 * text.length,
                getTextHeight: (fontSize: number) => fontSize,
            },
        );

        // Assert: four lines, a black box and a label for each flat
        const primitives = list.getPrimitivesInDrawingOrder();
        expect(primitives.filter((p) => p.getKind() === Gizmo2DDrawList.Kind.LINE).length).toBe(8);
        expect(primitives.filter((p) => p.getKind() === Gizmo2DDrawList.Kind.LABEL).length).toBe(2);
    });
});

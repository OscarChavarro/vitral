// Port of java/base/src/test/vsdk/toolkit/render/doom/DoomMapThingPainterTest.java
import { describe, expect, it } from "vitest";
import type { ArrayList } from "java/util/ArrayList.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { DoomMapThingCategory } from "vsdk/toolkit/environment/geometry/doom/DoomMapThingCategory.js";
import { DoomMapThingPainter } from "vsdk/toolkit/render/doom/DoomMapThingPainter.js";
import { DoomMapThingShape } from "vsdk/toolkit/render/doom/DoomMapThingShape.js";

// The blocks of the things for a size of 192 map units: the arrow is the arrow of the player, 192 long, 48 wide at
// its shaft, 128 at its head and 32 high.
const EPS = 1.0e-9;
const SIZE = 192.0;

function signedArea(outline: ArrayList<Vector3Dd>): number {
    let area = 0.0;
    for (let i = 0; i < outline.size(); i++) {
        const a = outline.get(i);
        const b = outline.get((i + 1) % outline.size());
        area += a.x() * b.y() - b.x() * a.y();
    }
    return area / 2.0;
}

describe("DoomMapThingPainterTest", () => {
    it("given_arrow_when_outlined_then_sevenCornersPointingToX", () => {
        // Arrange
        const shape = DoomMapThingShape.ARROW;

        // Action
        const outline = DoomMapThingPainter.createOutline(shape, SIZE);

        // Assert
        expect(outline.size()).toBe(7);
        expect(outline.get(0).x()).toBeCloseTo(-96.0, 9);
        expect(outline.get(0).y()).toBeCloseTo(-24.0, 9);
        expect(outline.get(1).x()).toBeCloseTo(16.0, 9);
        expect(outline.get(2).y()).toBeCloseTo(-64.0, 9);
        expect(outline.get(3).x()).toBeCloseTo(96.0, 9);
        expect(outline.get(3).y()).toBeCloseTo(0.0, 9);
    });

    it("given_eachShape_when_outlined_then_counterclockwiseAndOfItsCorners", () => {
        // Arrange
        const shapes = Object.values(DoomMapThingShape);
        const corners = [7, 12, 12, 4, 4, 8, 3];

        shapes.forEach((shape, i) => {
            // Action
            const outline = DoomMapThingPainter.createOutline(shape, SIZE);

            // Assert
            expect(outline.size()).toBe(corners[i]);
            expect(signedArea(outline)).toBeGreaterThan(0.0);
        });
    });

    it("given_eachShape_when_built_then_aValidPrism", () => {
        // Arrange
        const painter = new DoomMapThingPainter(SIZE);

        for (const shape of Object.values(DoomMapThingShape)) {
            // Action
            const solid = painter.getSolid(shape);

            // Assert
            const corners = DoomMapThingPainter.createOutline(shape, SIZE).size();
            expect(solid.getVerticesList().size()).toBe(2 * corners);
            expect(solid.getPolygonsList().size()).toBe(corners + 2);
            const minMax = solid.getMinMax();
            expect(Math.abs(minMax[2]! - 0.0)).toBeLessThan(EPS);
            expect(Math.abs(minMax[5]! - 32.0)).toBeLessThan(EPS);
            expect(painter.getSolid(shape)).toBe(solid);
        }
    });

    it("given_categories_when_shaped_then_arrowsForPlayersAndMonstersAndAStarForTeleports", () => {
        // Arrange
        const painter = new DoomMapThingPainter(SIZE);

        // Action
        const player = painter.getSolid(DoomMapThingCategory.PLAYER_START);
        const monster = painter.getSolid(DoomMapThingCategory.MONSTER);

        // Assert
        expect(monster).toBe(player);
        expect(DoomMapThingPainter.getShape(DoomMapThingCategory.TELEPORT_DESTINATION)).toBe(DoomMapThingShape.STAR);
        expect(DoomMapThingPainter.getColor(DoomMapThingCategory.PLAYER_START).getB()).toBeCloseTo(0.0, 9);
        expect(DoomMapThingPainter.getColor(DoomMapThingCategory.MONSTER).getR()).toBeGreaterThan(0.8);
        expect(DoomMapThingPainter.getMaterial(DoomMapThingCategory.PLAYER_START).getAmbient().getG()).toBeCloseTo(
            0.3825,
            9,
        );
    });

    it("given_thingFacingNorth_when_placed_then_itsTipPointsToY", () => {
        // Arrange
        const model = DoomMapThingPainter.getModelMatrix(100.0, 200.0, 8.0, Math.PI / 2.0);

        // Action
        const tip = model.multiply(new Vector3Dd(96.0, 0.0, 0.0));

        // Assert
        expect(tip.x()).toBeCloseTo(100.0, 6);
        expect(tip.y()).toBeCloseTo(296.0, 6);
        expect(tip.z()).toBeCloseTo(10.0, 6);
    });
});

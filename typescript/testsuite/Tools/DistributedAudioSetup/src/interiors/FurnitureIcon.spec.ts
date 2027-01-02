import { describe, expect, it } from "vitest";
import { FurnitureIcon } from "./FurnitureIcon";
import { FURNITURE } from "./testBuilding";

describe("FurnitureIcon", () => {
    it("draws the piece with its colors, and nothing around it", () => {
        const image = FurnitureIcon.draw(FURNITURE[0]);
        const size = FurnitureIcon.SIZE;
        const at = (x: number, y: number): number[] => {
            const pixel = image.getPixel(x, y);
            return [pixel.getR(), pixel.getG(), pixel.getB(), pixel.getA()].map((value) => value & 255);
        };
        expect(at(0, 0)[3]).toBe(0);
        const top = at(Math.round(size / 2), Math.round(size * 0.3));
        const front = at(Math.round(size * 0.6), Math.round(size * 0.65));
        expect(top[3]).toBe(255);
        expect(front[3]).toBe(255);
        // The wood is red, and the plaster is gray
        expect(top[0]).toBeGreaterThan(top[2] + 20);
        expect(Math.abs(front[0] - front[2])).toBeLessThan(5);
    });
});

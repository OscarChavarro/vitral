import { Vector3Dd } from "@vitral/base";
import { describe, expect, it } from "vitest";
import { DividedSpace } from "./DividedSpace";
import { DIVISION } from "./testBuilding";

const areaOf = (points: readonly Vector3Dd[]): number =>
    points
        .slice(2)
        .reduce(
            (sum, point, i) => sum.add(points[i + 1].subtract(points[0]).crossProduct(point.subtract(points[0]))),
            new Vector3Dd(),
        )
        .length() / 2.0;

describe("DividedSpace", () => {
    const space = new DividedSpace(DIVISION);

    it("finds the cell of a point", () => {
        expect(space.findLeaf(new Vector3Dd(5.0, 1.0, 1.0))).toBe(0);
        expect(space.findLeaf(new Vector3Dd(1.0, 4.0, 1.0))).toBe(1);
        expect(space.findLeaf(new Vector3Dd(1.0, 1.0, 1.0))).toBe(2);
        expect(space.findLeaf(new Vector3Dd(7.0, 1.0, 1.0))).toBeNull();
    });

    it("has the walls and the volume of each cell", () => {
        expect(space.listWalls(0)).toHaveLength(6);
        expect(space.getVolume(0)).toBeCloseTo(4 * 5 * 4);
        expect(space.getVolume(1)).toBeCloseTo(2 * 2 * 4);
        expect(space.getKind(1)).toBe("outside");
    });

    it("gives to each cell the part of the surfaces that it has", () => {
        const areas = [0, 1, 2].map((leaf) => space.listSurfaces(leaf).map(({ points }) => areaOf(points)));
        expect(areas[0][0]).toBeCloseTo(6);
        expect(areas[1][0]).toBeCloseTo(2);
        expect(areas[2][0]).toBeCloseTo(4);
        expect(space.listElements(1)).toEqual(["room-1"]);
    });

    it("cuts the plane of a node with the space that it divides", () => {
        expect(areaOf(space.getSection(0).points)).toBeCloseTo(5 * 4);
        expect(areaOf(space.getSection(1).points)).toBeCloseTo(2 * 4);
        expect(space.listWallsOfSide(0, 1)).toHaveLength(6);
    });
});

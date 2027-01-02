import { Vector3Dd } from "@vitral/base";
import { describe, expect, it } from "vitest";
import { BuildingScene, type ScenePolygon } from "./BuildingScene";
import { LampShading } from "./LampShading";
import { LightColor } from "./LightColor";
import { INTERIOR, LIT_INTERIOR, LIT_MESH, MESH } from "./testBuilding";

const areaOf = (points: readonly Vector3Dd[]): number =>
    points
        .slice(1, -1)
        .map((point, i) => point.subtract(points[0]).crossProduct(points[i + 2].subtract(points[0])))
        .reduce((sum, part) => sum.add(part), new Vector3Dd())
        .length() / 2.0;

describe("LampShading", () => {
    const lit = new BuildingScene(LIT_INTERIOR, LIT_MESH);
    const shading = new LampShading(lit);
    const floor = lit.listPolygons("room-1", "floor")[0];
    const lightAt = (polygon: ScenePolygon, x: number, y: number): readonly number[] => {
        for (const { points, lights } of shading.getPieces(polygon)) {
            const corner = points.findIndex((point) => Math.hypot(point.x() - x, point.y() - y) < 1.0e-6);
            if (corner >= 0) {
                return lights[corner];
            }
        }
        throw new Error("There is no corner there");
    };

    it("has the lamps and the windows with daylight, with their colors", () => {
        expect(new LampShading(new BuildingScene(INTERIOR, MESH)).hasLamps()).toBe(false);
        expect(shading.hasLamps()).toBe(true);
        expect(lit.listGlowing().map(({ light, element }) => [light, element])).toEqual([
            ["light-4", "light-4"],
            ["light-5", "opening-3"],
        ]);
        expect(lit.listGlowing()[1].emittance).toEqual([10.0, 10.0, 20.0]);
        expect(lit.findDaylight("opening-2")).toBeNull();
    });

    it("divides a surface without changing its area", () => {
        const pieces = shading.getPieces(floor);
        expect(pieces).toHaveLength(8 * 10);
        expect(pieces.reduce((sum, { points }) => sum + areaOf(points), 0.0)).toBeCloseTo(20.0, 9);
        expect(shading.getPieces(floor)).toBe(pieces);
    });

    it("is stronger under the lamp, and does not go through the walls", () => {
        expect(lightAt(floor, 2.0, 2.5)[0]).toBeGreaterThan(lightAt(floor, 0.5, 4.5)[0]);
        expect(lightAt(floor, 2.0, 0.5)[2]).toBeGreaterThan(lightAt(floor, 2.0, 0.5)[0]);
        const outside = { ...floor, points: floor.points.map((point) => point.add(new Vector3Dd(10.0, 0.0, 0.0))) };
        for (const { lights } of shading.getPieces(outside)) {
            lights.forEach((light) => expect(light[0]).toBe(0.5));
        }
    });

    it("changes the colors to the ones of the page and back", () => {
        expect(LightColor.toHex({ red: 1.0, green: 0.0, blue: 0.5 })).toBe("#ff00ba");
        expect(LightColor.toHex(LightColor.fromHex("#12ab7f"))).toBe("#12ab7f");
    });
});

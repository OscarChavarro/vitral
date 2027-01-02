import { Ray, Vector3Dd } from "@vitral/base";
import { describe, expect, it } from "vitest";
import { BuildingScene } from "./BuildingScene";
import { FURNISHED_INTERIOR, FURNISHED_MESH, INTERIOR, MESH } from "./testBuilding";

const scene = new BuildingScene(INTERIOR, MESH);
const ray = (from: [number, number, number], to: [number, number, number]): Ray =>
    new Ray(new Vector3Dd(...from), new Vector3Dd(...to).subtract(new Vector3Dd(...from)).normalized());

describe("BuildingScene", () => {
    it("finds the floor from above, because the ceiling is not drawn", () => {
        const picked = scene.pick(ray([2, 3, 20], [2, 3, 0]), "up")!;
        expect([picked.element, picked.surface]).toEqual(["room-1", "floor"]);
        expect(picked.point.z()).toBeCloseTo(0.0, 9);
    });

    it("finds the far walls, and not the near ones that are cut", () => {
        const through = ray([2, -6, 6], [2, 5, 1.5]);
        expect(scene.pick(through, "cutaway")!.surface).toBe("wall-3");
        // Entire, the near wall is seen by its outside, which is of nobody
        expect(scene.pick(ray([2, -6, 2], [2, 5, 1.5]), "up")).toBeNull();
        expect(scene.pick(ray([2, -6, 2], [2, 5, 1.5]), "down")).toBeNull();
    });

    it("finds a door in its hole, from a side and in a plan", () => {
        expect(scene.pick(ray([1.5, 3, 1.5], [1.5, 0, 1.0]), "inside")).toMatchObject({
            element: "opening-2",
            surface: "opening",
        });
        expect(scene.pick(ray([1.5, -0.07, 20], [1.5, -0.07, 0]), "cutaway")?.element).toBe("opening-2");
        expect(scene.pick(ray([1.5, 0.5, 20], [1.5, 0.5, 0]), "cutaway")?.surface).toBe("floor");
    });

    it("finds the nearest wall only inside its reach", () => {
        expect(scene.findNearestWall({ x: 3.8, y: 2.0 }, 0.5)?.surface).toBe("wall-2");
        expect(scene.findNearestWall({ x: 2.0, y: 2.5 }, 0.5)).toBeNull();
        expect(scene.findNearestWall({ x: 3.8, y: 2.0 }, 0.5, "room-9")).toBeNull();
    });

    it("cuts the walls at the same height", () => {
        for (const { points } of scene.getView("down").cut) {
            expect(Math.max(...points.map((point) => point.z()))).toBeLessThanOrEqual(BuildingScene.CUT_HEIGHT + 1e-9);
        }
    });

    it("knows where there is floor, and the bounds of the rooms", () => {
        expect(scene.hasFloorAt({ x: 1.0, y: 1.0 })).toBe(true);
        expect(scene.hasFloorAt({ x: 5.0, y: 1.0 })).toBe(false);
        const { lowest, highest } = scene.getBounds()!;
        expect(highest.x - lowest.x).toBeCloseTo(4.0, 9);
        expect(highest.y - lowest.y).toBeCloseTo(5.0, 9);
    });

    it("does not cut the furniture with the walls, nor counts it among them for the lamps", () => {
        const scene = new BuildingScene(FURNISHED_INTERIOR, FURNISHED_MESH);
        for (const walls of ["cutaway", "up", "down"] as const) {
            const { shown, cut } = scene.getView(walls);
            const isOfThePiece = ({ element }: { element: string | null }): boolean => element === "furniture-6";
            expect(shown.filter(isOfThePiece)).toHaveLength(2);
            expect(cut.filter(isOfThePiece)).toHaveLength(0);
        }
        expect(scene.listObstacles()).toHaveLength(scene.listObstacles(false).length + 1);
        const [box] = scene.listFurnitureBoxes();
        expect([box.lowest.x(), box.lowest.z(), box.highest.y(), box.highest.z()]).toEqual([1.8, 0.0, 2.7, 0.5]);
    });
});

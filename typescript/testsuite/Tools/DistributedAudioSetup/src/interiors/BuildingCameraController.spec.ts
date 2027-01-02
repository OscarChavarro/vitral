import { Camera, CameraRaySampler, Vector3Dd } from "@vitral/base";
import { beforeEach, describe, expect, it } from "vitest";
import { BuildingCameraController } from "./BuildingCameraController";
import { BuildingScene } from "./BuildingScene";
import { BuildingWalker } from "./BuildingWalker";
import { Planar } from "./Planar";
import { INTERIOR, MESH } from "./testBuilding";

const WIDTH = 800;
const HEIGHT = 600;

describe("BuildingCameraController", () => {
    let camera: Camera;
    let controller: BuildingCameraController;
    const scene = new BuildingScene(INTERIOR, MESH);
    const middle = (): { x: number; y: number } =>
        Planar.crossPlane(new CameraRaySampler(camera).generateRayThroughPosition(WIDTH / 2.0, HEIGHT / 2.0), 0.0)!;

    beforeEach(() => {
        camera = new Camera();
        camera.updateViewportResize(WIDTH, HEIGHT);
        controller = new BuildingCameraController(camera);
        controller.setScene(scene);
    });

    it("puts the building in the middle", () => {
        controller.fit();
        expect(middle().x).toBeCloseTo(2.0, 1);
        expect(middle().y).toBeCloseTo(2.5, 1);
        controller.setMode("plan");
        expect(camera.getFront().z()).toBeCloseTo(-1.0, 9);
        expect(middle().x).toBeCloseTo(2.0, 1);
    });

    it("has three steps of zoom", () => {
        const heights = new Set<number>();
        [-1, -1, -1, 1, 1, 1, 1].forEach((count) => {
            controller.zoom(count);
            heights.add(controller.getHalfHeight());
        });
        expect([...heights].sort((first, second) => first - second)).toEqual([3.5, 7.0, 14.0]);
    });

    it("is the same after four turns", () => {
        const before = camera.getFront();
        controller.turn(1);
        expect(camera.getFront().dotProduct(before)).toBeLessThan(0.9);
        [1, 1, 1].forEach((count) => controller.turn(count));
        expect(camera.getFront().subtract(before).length()).toBeCloseTo(0.0, 9);
    });

    it("looks at the same place with perspective", () => {
        controller.fit();
        controller.setMode("orbit");
        const toCenter = new Vector3Dd(2.0, 2.5, 1.0).subtract(camera.getPosition()).normalized();
        expect(toCenter.dotProduct(camera.getFront())).toBeCloseTo(1.0, 4);
    });

    it("walks with the eyes of a person, inside", () => {
        controller.fit();
        controller.setMode("walk");
        expect(controller.isAnimated()).toBe(true);
        const eye = camera.getPosition();
        controller.tick(0.0);
        controller.tick(0.1);
        expect(scene.hasFloorAt({ x: eye.x(), y: eye.y() })).toBe(true);
        expect(camera.getPosition().z()).toBeGreaterThan(1.4);
        expect(camera.getPosition().z()).toBeLessThan(1.9);
    });
});

describe("BuildingWalker", () => {
    it("begins where it is told", () => {
        const walker = new BuildingWalker({ x: 2.0, y: 2.5 }, 0.0, scene());
        expect(walker.getPlace()).toEqual({ x: 2.0, y: 2.5 });
    });

    function scene(): ConstructorParameters<typeof BuildingWalker>[2] {
        return new BuildingScene(INTERIOR, MESH).listObstacles();
    }
});

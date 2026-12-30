// Port of java/base/src/test/vsdk/toolkit/gui/viewer/doom/DoomMapVertexPickerTest.java
import { describe, expect, it } from "vitest";
import { ArrayList } from "java/util/ArrayList.js";
import type { Vector2Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.js";
import { Vector2Di } from "vsdk/toolkit/mathCore/linealAlgebra/Vector2Di.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";
import { DoomMapVertexColumn } from "vsdk/toolkit/environment/geometry/doom/DoomMapVertexColumn.js";
import { DoomSurface } from "vsdk/toolkit/environment/scene/doom/DoomSurface.js";
import { DoomMapVertexPick } from "vsdk/toolkit/gui/viewer/doom/DoomMapVertexPick.js";
import { DoomMapVertexPicker } from "vsdk/toolkit/gui/viewer/doom/DoomMapVertexPicker.js";
import { DoomViewerPlanView } from "vsdk/toolkit/gui/viewer/doom/DoomViewerPlanView.js";

// Vertices at (0, 0) and (100, 0) and a surface with another one at (50, 0), in a plan view where a map unit is a
// pixel and (0, 0) is the pixel (200, 100)
function picker(surfaceKind: number): DoomMapVertexPicker {
    const columns = new ArrayList<DoomMapVertexColumn>();
    for (let i = 0; i < 2; i++) {
        const heights = new ArrayList<number>();
        heights.add(0);
        heights.add(128);
        columns.add(new DoomMapVertexColumn(i, new Vector2Di(100 * i, 0), heights));
    }
    const vertices = new ArrayList<Vector3Dd>();
    vertices.add(new Vector3Dd(0.1, 0, 0));
    vertices.add(new Vector3Dd(50, 0, 0));
    const result = new DoomMapVertexPicker(columns);
    result.addSurface(new DoomSurface(surfaceKind, "", 0, vertices, new ArrayList<Vector2Dd>()));
    return result;
}

function planCamera(): Camera {
    const camera = new Camera();
    camera.updateViewportResize(400, 200);
    const half = 100.0 * DoomViewerPlanView.FILL;
    DoomViewerPlanView.frame(camera, new Vector3Dd(-half, -half, 0), new Vector3Dd(half, half, 128));
    return camera;
}

describe("DoomMapVertexPickerTest", () => {
    it("given_pointerNearAVertexOfTheMap_when_picked_then_itsIndex", () => {
        // Action
        const pick = picker(DoomSurface.FLOOR).pick(planCamera(), 293.0, 106.0)!;

        // Assert
        expect(pick.getKind()).toBe(DoomMapVertexPick.MAP_VERTEX);
        expect(pick.getVertex()).toBe(1);
        expect(pick.getNote()).toBe("");
    });

    it("given_vertexOfTheModelOnAVertexOfTheMap_when_picked_then_theOneOfTheMap", () => {
        // Action
        const pick = picker(DoomSurface.FLOOR).pick(planCamera(), 202.0, 100.0)!;

        // Assert
        expect(pick.getKind()).toBe(DoomMapVertexPick.MAP_VERTEX);
        expect(pick.getVertex()).toBe(0);
    });

    it("given_vertexThatOnlyTheModelHas_when_picked_then_itsKindAndNoIndex", () => {
        // Action
        const floor = picker(DoomSurface.FLOOR).pick(planCamera(), 252.0, 97.0)!;
        const wall = picker(DoomSurface.WALL).pick(planCamera(), 252.0, 97.0)!;

        // Assert
        expect(floor.getKind()).toBe(DoomMapVertexPick.BSP_VERTEX);
        expect(floor.getVertex()).toBe(-1);
        expect(floor.getNote()).toBe("BSP only, not in vertices[]");
        expect(wall.getKind()).toBe(DoomMapVertexPick.TEXTURE_VERTEX);
        expect(wall.getNote()).toBe("Texture only, not in vertices[]");
    });

    it("given_pointerFarFromEveryVertex_when_picked_then_null", () => {
        // Action / Assert
        expect(picker(DoomSurface.FLOOR).pick(planCamera(), 225.0, 100.0)).toBeNull();
        expect(picker(DoomSurface.FLOOR).pick(planCamera(), 200.0, 126.0)).toBeNull();
    });
});

// Port of java/base/src/test/vsdk/toolkit/gui/viewer/doom/DoomMapLinePickerTest.java
import { describe, expect, it } from "vitest";
import { ArrayList } from "java/util/ArrayList.js";
import type { Vector2Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.js";
import { Vector2Di } from "vsdk/toolkit/mathCore/linealAlgebra/Vector2Di.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";
import { DoomMapLineFrame } from "vsdk/toolkit/environment/geometry/doom/DoomMapLineFrame.js";
import { DoomMapVertexColumn } from "vsdk/toolkit/environment/geometry/doom/DoomMapVertexColumn.js";
import { DoomSurface } from "vsdk/toolkit/environment/scene/doom/DoomSurface.js";
import { DoomMapLinePick } from "vsdk/toolkit/gui/viewer/doom/DoomMapLinePick.js";
import { DoomMapLinePicker } from "vsdk/toolkit/gui/viewer/doom/DoomMapLinePicker.js";
import { DoomViewerPlanView } from "vsdk/toolkit/gui/viewer/doom/DoomViewerPlanView.js";

// The line 0 from (0, 0) to (100, 0) and the line 1 from (100, 0) to (100, 60), from 0 to 128, and a floor with the corners
// (0, 0), (100, 0), (100, 60) and (0, 60), in a plan view where a map unit is a pixel and (0, 0) is the pixel (200, 100).
function column(index: number, x: number, y: number): DoomMapVertexColumn {
    const heights = new ArrayList<number>();
    heights.add(0);
    heights.add(128);
    return new DoomMapVertexColumn(index, new Vector2Di(x, y), heights);
}

function picker(surfaceKind: number): DoomMapLinePicker {
    const frames = new ArrayList<DoomMapLineFrame>();
    frames.add(new DoomMapLineFrame(0, column(0, 0, 0), column(1, 100, 0)));
    frames.add(new DoomMapLineFrame(1, column(1, 100, 0), column(2, 100, 60)));
    const vertices = new ArrayList<Vector3Dd>();
    vertices.add(new Vector3Dd(0, 0, 0));
    vertices.add(new Vector3Dd(100, 0, 0));
    vertices.add(new Vector3Dd(100, 60, 0));
    vertices.add(new Vector3Dd(0, 60, 0));
    const picker = new DoomMapLinePicker(frames);
    picker.addSurface(new DoomSurface(surfaceKind, "", 0, vertices, new ArrayList<Vector2Dd>()));
    return picker;
}

function planCamera(): Camera {
    const camera = new Camera();
    camera.updateViewportResize(400, 200);
    const half = 100.0 * DoomViewerPlanView.FILL;
    DoomViewerPlanView.frame(camera, new Vector3Dd(-half, -half, 0), new Vector3Dd(half, half, 128));
    return camera;
}

describe("DoomMapLinePickerTest", () => {
    it("given_pointerNearALineOfTheMap_when_picked_then_itsIndex", () => {
        // Action
        const bottom = picker(DoomSurface.FLOOR).pick(planCamera(), 270.0, 107.0)!;
        const right = picker(DoomSurface.FLOOR).pick(planCamera(), 305.0, 70.0)!;

        // Assert
        expect(bottom.getKind()).toBe(DoomMapLinePick.MAP_LINE);
        expect(bottom.getLine()).toBe(0);
        expect(bottom.getPosition().x()).toBeCloseTo(70.0, 6);
        expect(bottom.getPosition().y()).toBeCloseTo(0.0, 6);
        expect(bottom.getNote("lineDefs")).toBe("");
        expect(right.getLine()).toBe(1);
    });

    it("given_pointerBeyondAnEnd_when_picked_then_onlyInsideTheRoundEnd", () => {
        // Action / Assert
        expect(picker(DoomSurface.WALL).pick(planCamera(), 192.0, 106.0)!.getLine()).toBe(0);
        expect(picker(DoomSurface.WALL).pick(planCamera(), 190.0, 109.0)).toBeNull();
    });

    it("given_edgeThatOnlyTheModelHas_when_picked_then_itsKindAndNoIndex", () => {
        // Action: the upper side of the floor, and the middle of its diagonal from (0, 0)
        const side = picker(DoomSurface.FLOOR).pick(planCamera(), 230.0, 38.0)!;
        const diagonal = picker(DoomSurface.FLOOR).pick(planCamera(), 250.0, 70.0)!;

        // Assert
        expect(side.getKind()).toBe(DoomMapLinePick.BSP_EDGE);
        expect(side.getLine()).toBe(-1);
        expect(side.getNote("lineDefs")).toBe("BSP only, not in lineDefs[]");
        expect(diagonal.getKind()).toBe(DoomMapLinePick.TRIANGULATION_EDGE);
        expect(diagonal.getNote("sideDefs")).toBe("Triangulation only, not in sideDefs[]");
    });

    it("given_edgeAsNearAsALineOfTheMap_when_picked_then_theLineOfTheMap", () => {
        // Action: beside the corner where the line 0 and the diagonal start, and near the corner, on the diagonal
        const corner = picker(DoomSurface.FLOOR).pick(planCamera(), 199.0, 100.0)!;
        const diagonal = picker(DoomSurface.FLOOR).pick(planCamera(), 208.0, 95.2)!;

        // Assert
        expect(corner.getKind()).toBe(DoomMapLinePick.MAP_LINE);
        expect(corner.getLine()).toBe(0);
        expect(diagonal.getKind()).toBe(DoomMapLinePick.MAP_LINE);
        expect(diagonal.getLine()).toBe(0);
    });

    it("given_perspective_when_picked_then_theRadiusInPixelsAtTheDepthOfTheLine", () => {
        // Arrange: 100 units up and down at the distance 100, so a map unit is a pixel at the height 128
        const camera = new Camera();
        camera.updateViewportResize(400, 200);
        camera.setPosition(new Vector3Dd(0, 0, 228));
        camera.setUpDirect(new Vector3Dd(0, 1, 0));
        camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(0, 0, 0));
        camera.setFov(90.0);

        // Action / Assert
        expect(picker(DoomSurface.WALL).pick(camera, 270.0, 111.0)!.getLine()).toBe(0);
        expect(picker(DoomSurface.WALL).pick(camera, 270.0, 113.0)).toBeNull();
    });

    it("given_linesBehindThePerspectiveCamera_when_picked_then_null", () => {
        // Arrange
        const camera = new Camera();
        camera.updateViewportResize(400, 200);
        camera.setPosition(new Vector3Dd(0, 0, 228));
        camera.setUpDirect(new Vector3Dd(0, 1, 0));
        camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(0, 0, 500));

        // Action / Assert
        expect(picker(DoomSurface.WALL).pick(camera, 200.0, 100.0)).toBeNull();
    });

    it("given_pointerAtEachSideOfALine_when_picked_then_theFrontAtItsRightAndTheBackAtItsLeft", () => {
        // Action: the line 0 goes to the right of the view, so its right is below it
        const below = picker(DoomSurface.WALL).pick(planCamera(), 250.0, 104.0)!;
        const above = picker(DoomSurface.WALL).pick(planCamera(), 250.0, 96.0)!;
        const edge = picker(DoomSurface.FLOOR).pick(planCamera(), 230.0, 38.0)!;

        // Assert
        expect(below.getSide()).toBe(0);
        expect(above.getLine()).toBe(0);
        expect(above.getSide()).toBe(1);
        expect(edge.getSide()).toBe(-1);
    });

    it("given_tiltedView_when_picked_then_theSideOnThePlaneOfTheLine", () => {
        // Arrange: the eye at the south of the line 0, over it, looks at its middle at the height 128
        const camera = new Camera();
        camera.updateViewportResize(400, 200);
        camera.setPosition(new Vector3Dd(50, -100, 158));
        camera.setUpDirect(new Vector3Dd(0, 0, 1));
        camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(50, 0, 128));

        // Action
        const nearer = picker(DoomSurface.WALL).pick(camera, 200.0, 103.0)!;
        const farther = picker(DoomSurface.WALL).pick(camera, 200.0, 97.0)!;

        // Assert
        expect(nearer.getLine()).toBe(0);
        expect(nearer.getSide()).toBe(0);
        expect(farther.getLine()).toBe(0);
        expect(farther.getSide()).toBe(1);
    });

    it("given_pointerBesideALineAndOnAnEdge_when_sidePicked_then_theSideOfTheLine", () => {
        // Action: on the diagonal from (0, 0), 11 units over the line 0
        const line = picker(DoomSurface.FLOOR).pick(planCamera(), 218.0, 89.0)!;
        const side = picker(DoomSurface.FLOOR).pickSide(planCamera(), 218.0, 89.0)!;
        const far = picker(DoomSurface.FLOOR).pickSide(planCamera(), 250.0, 70.0)!;

        // Assert
        expect(line.getKind()).toBe(DoomMapLinePick.TRIANGULATION_EDGE);
        expect(side.getKind()).toBe(DoomMapLinePick.MAP_LINE);
        expect(side.getLine()).toBe(0);
        expect(side.getSide()).toBe(1);
        expect(far.getKind()).toBe(DoomMapLinePick.TRIANGULATION_EDGE);
    });
});

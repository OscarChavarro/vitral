// Port of java/base/src/test/vsdk/toolkit/render/doom/DoomMapLinePainterTest.java
import { describe, expect, it } from "vitest";
import { ArrayList } from "java/util/ArrayList.js";
import { Vector2Di } from "vsdk/toolkit/mathCore/linealAlgebra/Vector2Di.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";
import { DoomMapLineFrame } from "vsdk/toolkit/environment/geometry/doom/DoomMapLineFrame.js";
import { DoomMapLineSideFrame } from "vsdk/toolkit/environment/geometry/doom/DoomMapLineSideFrame.js";
import { DoomMapVertexColumn } from "vsdk/toolkit/environment/geometry/doom/DoomMapVertexColumn.js";
import { DoomViewerPlanView } from "vsdk/toolkit/gui/viewer/doom/DoomViewerPlanView.js";
import { DoomMapLinePainter } from "vsdk/toolkit/render/doom/DoomMapLinePainter.js";
import { Gizmo2DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.js";
import { Gizmo3DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.js";

// A line from the vertex 17 at (-50, 0) to the vertex 18 at (50, 0) with the heights 0, 72 and 128, seen in a view of
// 400 x 200 pixels.

/** A text of 40 x 20 pixels */
const MEASURER = {
    getTextWidth: (): number => 40,
    getTextHeight: (): number => 20,
};

function column(index: number, x: number): DoomMapVertexColumn {
    const heights = new ArrayList<number>();
    heights.add(0);
    heights.add(72);
    heights.add(128);
    return new DoomMapVertexColumn(index, new Vector2Di(x, 0), heights);
}

function frames(): ArrayList<DoomMapLineFrame> {
    const frames = new ArrayList<DoomMapLineFrame>();
    frames.add(new DoomMapLineFrame(3, column(17, -50), column(18, 50)));
    return frames;
}

function sides(startX: number, endX: number): ArrayList<DoomMapLineSideFrame> {
    const sides = new ArrayList<DoomMapLineSideFrame>();
    sides.add(new DoomMapLineSideFrame(5, 2, new DoomMapLineFrame(3, column(17, startX), column(18, endX))));
    return sides;
}

/** The least (0) and the greatest (1) y of the mark of the lowest height, after the lines of the three heights */
function extentOfTheMark(sides: ArrayList<DoomMapLineSideFrame>, width: number, markLength: number): [number, number] {
    const list = new Gizmo3DDrawList();
    DoomMapLinePainter.paintSides(list, sides, planCamera(), width, markLength);
    const triangles = list.getPrimitives()[0]!;
    expect(triangles.getNumberOfVertices()).toBe(6 * 6);
    const extent: [number, number] = [1000.0, -1000.0];
    for (let i = 18; i < 24; i++) {
        expect(Math.abs(triangles.getVertex(i).x())).toBeCloseTo(width / 2.0, 6);
        extent[0] = Math.min(extent[0], triangles.getVertex(i).y());
        extent[1] = Math.max(extent[1], triangles.getVertex(i).y());
    }
    return extent;
}

/** A plan view where a map unit is a pixel */
function planCamera(): Camera {
    const camera = new Camera();
    camera.updateViewportResize(400, 200);
    const half = 100.0 * DoomViewerPlanView.FILL;
    DoomViewerPlanView.frame(camera, new Vector3Dd(-half, -half, 0), new Vector3Dd(half, half, 128));
    camera.updateVectors();
    return camera;
}

/** The eyes of a player at a distance of the line, looking at it */
function eyes(distance: number): Camera {
    const camera = new Camera();
    camera.updateViewportResize(400, 200);
    camera.setPosition(new Vector3Dd(0, -distance, 72));
    camera.setUpDirect(new Vector3Dd(0, 0, 1));
    camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(0, 1000, 72));
    camera.setFov(90.0);
    camera.setNearPlaneDistance(1.0);
    camera.updateVectors();
    return camera;
}

describe("DoomMapLinePainterTest", () => {
    it("given_planView_when_framesPainted_then_aYellowQuadrilateralAtEachHeight", () => {
        // Arrange
        const list = new Gizmo3DDrawList();

        // Action
        DoomMapLinePainter.paintFrames(list, frames(), planCamera(), true);

        // Assert: the vertical lines are points from above, without quadrilaterals
        const triangles = list.getPrimitives()[0]!;
        expect(list.getPrimitives().length).toBe(1);
        expect(triangles.getKind()).toBe(Gizmo3DDrawList.Kind.TRIANGLES);
        expect(triangles.getNumberOfVertices()).toBe(3 * 6);
        for (let i = 0; i < 18; i++) {
            expect(Math.abs(triangles.getVertex(i).x())).toBeCloseTo(50.0, 6);
            expect(Math.abs(triangles.getVertex(i).y())).toBeCloseTo(DoomMapLinePainter.EMPHASIZED_WIDTH / 2.0, 6);
        }
        expect(triangles.getColor(0).r()).toBeCloseTo(1.0, 6);
        expect(triangles.getColor(0).g()).toBeCloseTo(1.0, 6);
        expect(triangles.getColor(0).b()).toBeCloseTo(0.0, 6);
    });

    it("given_eyesOfThePlayer_when_framesPainted_then_theSameWidthInPixelsAtAnyDistance", () => {
        for (let distance = 100.0; distance < 1000.0; distance *= 3.0) {
            // Arrange
            const list = new Gizmo3DDrawList();
            const camera = eyes(distance);

            // Action
            DoomMapLinePainter.paintFrames(list, frames(), camera, false);

            // Assert: the line at the height 72 goes through the center of the view
            const triangles = list.getPrimitives()[0]!;
            expect(triangles.getNumberOfVertices()).toBe(5 * 6);
            const one = camera.projectPoint(triangles.getVertex(6))!;
            const other = camera.projectPoint(triangles.getVertex(11))!;
            expect(one.x()).toBeCloseTo(other.x(), 3);
            expect(Math.abs(one.y() - other.y())).toBeCloseTo(DoomMapLinePainter.WIDTH, 3);
        }
    });

    it("given_lineThatGoesBehindThePlayer_when_framesPainted_then_onlyItsPartInFront", () => {
        // Arrange: the player on the line looks along it, from its middle and a little to its side
        const list = new Gizmo3DDrawList();
        const camera = new Camera();
        camera.updateViewportResize(400, 200);
        camera.setPosition(new Vector3Dd(0, 5, 40));
        camera.setUpDirect(new Vector3Dd(0, 0, 1));
        camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(1000, 5, 40));
        camera.setNearPlaneDistance(1.0);
        camera.updateVectors();

        // Action
        DoomMapLinePainter.paintFrames(list, frames(), camera, false);

        // Assert: the vertical line behind is not there
        const triangles = list.getPrimitives()[0]!;
        expect(triangles.getNumberOfVertices()).toBe(4 * 6);
        for (let i = 0; i < triangles.getNumberOfVertices(); i++) {
            expect(triangles.getVertex(i).x()).toBeGreaterThan(0.9);
        }
    });

    it("given_planView_when_labelsPainted_then_theNumbersBeyondTheEnds", () => {
        // Arrange
        const list = new Gizmo2DDrawList();

        // Action
        DoomMapLinePainter.paintLabels(list, frames().get(0), planCamera(), MEASURER);

        // Assert
        const distance = DoomMapLinePainter.LABEL_GAP + 20.0;
        const start = list.getPrimitivesInDrawingOrder()[0]!;
        const end = list.getPrimitivesInDrawingOrder()[1]!;
        expect(start.getText()).toBe("17");
        expect(start.getX(0)).toBeCloseTo(150.0 - distance, 6);
        expect(start.getY(0)).toBeCloseTo(100.0, 6);
        expect(end.getText()).toBe("18");
        expect(end.getX(0)).toBeCloseTo(250.0 + distance, 6);
        expect(end.getColor().b()).toBeCloseTo(0.0, 6);
    });

    it("given_endOutOfTheView_when_labelsPainted_then_onlyTheOther", () => {
        // Arrange
        const list = new Gizmo2DDrawList();
        const camera = planCamera();
        camera.setPosition(camera.getPosition().add(new Vector3Dd(200, 0, 0)));
        camera.updateVectors();

        // Action
        DoomMapLinePainter.paintLabels(list, frames().get(0), camera, MEASURER);

        // Assert: over the end, as there is no direction
        expect(list.getPrimitivesInDrawingOrder().length).toBe(1);
        const end = list.getPrimitivesInDrawingOrder()[0]!;
        expect(end.getText()).toBe("18");
        expect(end.getX(0)).toBeCloseTo(50.0, 6);
        expect(end.getY(0)).toBeCloseTo(90.0 - DoomMapLinePainter.LABEL_GAP, 6);
    });

    it("given_edgesInBothDirections_when_sidesPainted_then_theMarkFromTheMiddleToTheRight", () => {
        // Action: to the east the right is the south, and to the west it is the north
        const east = extentOfTheMark(
            sides(-50, 50),
            DoomMapLinePainter.RING_SIDE_WIDTH,
            DoomMapLinePainter.MARK_LENGTH,
        );
        const west = extentOfTheMark(
            sides(50, -50),
            DoomMapLinePainter.SELECTED_SIDE_WIDTH,
            DoomMapLinePainter.EMPHASIZED_MARK_LENGTH,
        );

        // Assert
        expect(east[0]).toBeCloseTo(-DoomMapLinePainter.MARK_LENGTH, 6);
        expect(east[1]).toBeCloseTo(0.0, 6);
        expect(west[0]).toBeCloseTo(0.0, 6);
        expect(west[1]).toBeCloseTo(DoomMapLinePainter.EMPHASIZED_MARK_LENGTH, 6);
    });

    it("given_shortEdge_when_sidesPainted_then_theMarkInProportionToIt", () => {
        // Action
        const extent = extentOfTheMark(
            sides(-5, 5),
            DoomMapLinePainter.RING_SIDE_WIDTH,
            DoomMapLinePainter.MARK_LENGTH,
        );

        // Assert
        expect(extent[0]).toBeCloseTo(-10.0 * DoomMapLinePainter.MARK_PROPORTION, 6);
    });

    it("given_eyesOfThePlayer_when_sidesPainted_then_aMarkAtEachHeight", () => {
        // Arrange
        const list = new Gizmo3DDrawList();

        // Action
        DoomMapLinePainter.paintSides(
            list,
            sides(-50, 50),
            eyes(100.0),
            DoomMapLinePainter.WIDTH,
            DoomMapLinePainter.MARK_LENGTH,
        );

        // Assert: the mark at the height of the eyes is seen along its direction, without quadrilateral
        expect(list.getPrimitives()[0]!.getNumberOfVertices()).toBe((5 + 2) * 6);
    });
});

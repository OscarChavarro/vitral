// Port of java/base/src/test/vsdk/toolkit/render/doom/DoomMapVertexPainterTest.java
import { describe, expect, it } from "vitest";
import { ArrayList } from "java/util/ArrayList.js";
import { Vector2Di } from "vsdk/toolkit/mathCore/linealAlgebra/Vector2Di.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";
import { DoomMapVertexColumn } from "vsdk/toolkit/environment/geometry/doom/DoomMapVertexColumn.js";
import { DoomViewerPlanView } from "vsdk/toolkit/gui/viewer/doom/DoomViewerPlanView.js";
import { DoomMapVertexPainter } from "vsdk/toolkit/render/doom/DoomMapVertexPainter.js";
import { Gizmo2DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.js";
import { Gizmo3DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.js";

// A vertex at (100, 200) with the heights 0, 72 and 128, seen in a view of 400 x 200 pixels
function column(): DoomMapVertexColumn {
    const heights = new ArrayList<number>();
    heights.add(0);
    heights.add(72);
    heights.add(128);
    return new DoomMapVertexColumn(17, new Vector2Di(100, 200), heights);
}

/** A plan view that shows 100 map units around the vertex up and down. */
function planCamera(halfHeight: number): Camera {
    const camera = new Camera();
    camera.updateViewportResize(400, 200);
    const half = halfHeight * DoomViewerPlanView.FILL;
    DoomViewerPlanView.frame(
        camera,
        new Vector3Dd(100 - half, 200 - half, 0),
        new Vector3Dd(100 + half, 200 + half, 128),
    );
    camera.updateVectors();
    return camera;
}

describe("DoomMapVertexPainterTest", () => {
    it("given_column_when_boxPainted_then_twelveEdgesFromTheLowestToTheHighest", () => {
        // Arrange
        const list = new Gizmo3DDrawList();

        // Action
        DoomMapVertexPainter.paintBox(list, column(), 8.0, false);

        // Assert
        const edges = list.getPrimitives()[0]!;
        expect(list.getPrimitives().length).toBe(1);
        expect(edges.getKind()).toBe(Gizmo3DDrawList.Kind.LINES);
        expect(edges.getNumberOfVertices()).toBe(24);
        for (let i = 0; i < 24; i++) {
            expect(Math.abs(edges.getVertex(i).x() - 100.0)).toBeCloseTo(4.0, 6);
            expect(Math.abs(edges.getVertex(i).y() - 200.0)).toBeCloseTo(4.0, 6);
            expect([0.0, 128.0]).toContain(edges.getVertex(i).z());
        }
    });

    it("given_column_when_pointsPainted_then_aRedPointAtEachHeight", () => {
        // Arrange
        const list = new Gizmo3DDrawList();

        // Action
        DoomMapVertexPainter.paintPoints(list, column(), true);

        // Assert
        const points = list.getPrimitives()[0]!;
        expect(points.getKind()).toBe(Gizmo3DDrawList.Kind.POINTS);
        expect(points.getNumberOfVertices()).toBe(3);
        expect(points.getVertex(1).z()).toBeCloseTo(72.0, 6);
        expect(points.getColor(0).r()).toBeCloseTo(1.0, 6);
        expect(points.getColor(0).g()).toBeCloseTo(0.0, 6);
        expect(points.getPointSize()).toBeCloseTo(DoomMapVertexPainter.EMPHASIZED_POINT_SIZE, 6);
    });

    it("given_planView_when_labelPainted_then_theIndexBesideTheSquare", () => {
        // Arrange
        const list = new Gizmo2DDrawList();
        const camera = planCamera(100.0);

        // Action
        DoomMapVertexPainter.paintLabel(list, column(), camera, 8.0, false);

        // Assert: a map unit is a pixel, and the vertex is at the center of the view
        const label = list.getPrimitivesInDrawingOrder()[0]!;
        expect(label.getText()).toBe("17");
        expect(label.getX(0)).toBeCloseTo(200.0 + 4.0 + DoomMapVertexPainter.LABEL_GAP, 6);
        expect(label.getY(0)).toBeCloseTo(100.0, 6);
    });

    it("given_vertexOutOfTheView_when_labelPainted_then_nothing", () => {
        // Arrange
        const list = new Gizmo2DDrawList();
        const camera = planCamera(100.0);
        camera.setPosition(camera.getPosition().add(new Vector3Dd(1000, 0, 0)));
        camera.updateVectors();

        // Action
        DoomMapVertexPainter.paintLabel(list, column(), camera, 8.0, false);

        // Assert
        expect(list.getPrimitivesInDrawingOrder().length).toBe(0);
    });

    it("given_camera_when_boxSized_then_neverLostInThePlanView", () => {
        // Arrange
        const near = planCamera(100.0);
        const far = planCamera(2000.0);
        const perspective = new Camera();

        // Action / Assert: 20 map units per pixel in the far view
        expect(DoomMapVertexPainter.getBoxSize(near)).toBeCloseTo(10.0, 6);
        expect(DoomMapVertexPainter.getBoxSize(far)).toBeCloseTo(200.0, 6);
        expect(DoomMapVertexPainter.getBoxSize(perspective)).toBeCloseTo(DoomMapVertexPainter.BOX_SIZE, 6);
    });

    it("given_vertexNearTheRightSide_when_notePainted_then_wholeInsideTheView", () => {
        // Arrange: a text of 100 x 20 pixels
        const measurer = { getTextWidth: () => 100, getTextHeight: () => 20 };
        const list = new Gizmo2DDrawList();

        // Action: the vertex is at the pixel (390, 100)
        DoomMapVertexPainter.paintNote(list, new Vector3Dd(290, 200, 0), "note", planCamera(100.0), measurer);

        // Assert
        const label = list.getPrimitivesInDrawingOrder()[0]!;
        expect(label.getText()).toBe("note");
        expect(label.getX(0)).toBeCloseTo(350.0 - DoomMapVertexPainter.NOTE_GAP, 6);
        expect(label.getY(0)).toBeCloseTo(90.0 - DoomMapVertexPainter.NOTE_GAP, 6);
    });
});

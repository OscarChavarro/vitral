// Port of java/base/src/test/vsdk/toolkit/render/Polygon2DPainterTest.java
import { describe, expect, it } from "vitest";
import { ColorRgb } from "vsdk/toolkit/common/color/ColorRgb.js";
import { Polygon2D } from "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.js";
import { RendererConfiguration } from "vsdk/toolkit/environment/material/RendererConfiguration.js";
import { Polygon2DPainter } from "vsdk/toolkit/render/Polygon2DPainter.js";
import { Gizmo3DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.js";

const EPS = 1.0e-9;
const RED = new ColorRgb(1, 0, 0);

function createPolygon(): Polygon2D {
    const polygon = new Polygon2D();

    polygon.addVertex(0, 0);
    polygon.addVertex(4, 0);
    polygon.addVertex(4, 4);
    polygon.addVertex(0, 4);
    polygon.nextLoop();
    polygon.addVertex(1, 1);
    polygon.addVertex(2, 1);
    polygon.addVertex(1, 2);
    return polygon;
}

function expectNear(actual: number, expected: number): void {
    expect(Math.abs(actual - expected)).toBeLessThanOrEqual(EPS);
}

/**
Exercises the line and point presentations of a 2D polygon: a square with
a triangular hole.
*/
describe("Polygon2DPainterTest", () => {
    it("given_polygon_when_contoursPainted_then_closedOutlinesOnThePlaneYZero", () => {
        // 1. Arrange
        const polygon = createPolygon();
        const list = new Gizmo3DDrawList();

        // Action
        Polygon2DPainter.paintContours(list, polygon, RED);

        // Assert
        expect(list.getPrimitives()).toHaveLength(1);
        const lines = list.getPrimitives()[0]!;
        expect(lines.getKind()).toBe(Gizmo3DDrawList.Kind.LINES);
        expect(lines.getNumberOfVertices()).toBe((4 + 3) * 2);
        expect(lines.getLineWidth()).toBe(Polygon2DPainter.CONTOUR_LINE_WIDTH);
        expect(lines.getColor(0).equals(RED)).toBe(true);
        // The last segment of the square closes it, and (x, y) is (x, 0, y)
        expectNear(lines.getVertex(6).x(), 0);
        expectNear(lines.getVertex(6).z(), 4);
        expectNear(lines.getVertex(7).x(), 0);
        expectNear(lines.getVertex(7).y(), 0);
        expectNear(lines.getVertex(7).z(), 0);
    });

    it("given_polygon_when_verticesPainted_then_onePointPerVertex", () => {
        // 1. Arrange
        const polygon = createPolygon();
        const list = new Gizmo3DDrawList();

        // Action
        Polygon2DPainter.paintVertices(list, polygon, RED);

        // Assert
        expect(list.getPrimitives()).toHaveLength(1);
        const points = list.getPrimitives()[0]!;
        expect(points.getKind()).toBe(Gizmo3DDrawList.Kind.POINTS);
        expect(points.getNumberOfVertices()).toBe(7);
        expect(points.getPointSize()).toBe(Polygon2DPainter.VERTEX_POINT_SIZE);
        expectNear(points.getVertex(4).z(), 1);
    });

    it("given_configurationWithoutPoints_when_painted_then_onlyTheContours", () => {
        // 1. Arrange
        const polygon = createPolygon();
        const list = new Gizmo3DDrawList();
        const quality = new RendererConfiguration();

        quality.setWires(true);
        quality.setPoints(false);

        // Action
        Polygon2DPainter.paint(list, polygon, quality, RED);

        // Assert
        expect(list.getPrimitives()).toHaveLength(1);
        expect(list.getPrimitives()[0]!.getKind()).toBe(Gizmo3DDrawList.Kind.LINES);
    });
});

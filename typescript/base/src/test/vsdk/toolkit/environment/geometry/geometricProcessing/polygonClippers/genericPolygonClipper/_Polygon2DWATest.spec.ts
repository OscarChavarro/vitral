import { describe, expect, it } from "vitest";
import { Polygon2D } from "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.js";
import { _Polygon2DContourWA } from "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/genericPolygonClipper/_Polygon2DContourWA.js";
import { _Polygon2DWA } from "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/genericPolygonClipper/_Polygon2DWA.js";

function addVertices(polygon: Polygon2D, v: number[], n: number): void {
    for (let i = 0; i < n; i++) {
        polygon.addVertex(v[2 * i]!, v[2 * i + 1]!, 0.25 * i, 0.5, 1);
    }
}

function expectContour(v: number[], n: number, contour: _Polygon2DContourWA): void {
    expect(contour.getVertices().size()).toBe(n);
    let node = contour.getVertices().getHead();
    for (let i = 0; i < n; i++, node = node!.getNext()) {
        expect(node!.getData().getX()).toBe(v[2 * i]);
        expect(node!.getData().getY()).toBe(v[2 * i + 1]);
    }
}

describe("_Polygon2DWATest", () => {
    it("given_repeatedAndCollinearVertices_when_copiedClean_then_onlyTheCornersRemain", () => {
        // 1. Arrange
        // The rectangle starts at a corner, and then in the middle of a side
        const rectangle = [0, 0, 2, 0, 4, 0, 4, 0, 4, 3, 0, 3];
        const corners = [0, 0, 4, 0, 4, 3, 0, 3];
        const shifted = [2, 0, 4, 0, 4, 3, 0, 3, 0, 0];
        const polygon = new Polygon2D();
        addVertices(polygon, rectangle, 6);
        polygon.nextLoop();
        addVertices(polygon, shifted, 5);

        // Action
        const clean = new _Polygon2DWA(polygon, true);
        const all = new _Polygon2DWA(polygon, false);

        // Assert
        expect(clean.getLoops()).toHaveLength(2);
        expectContour(corners, 4, clean.getLoops()[0]!);
        expect(clean.getLoops()[1]!.getVertices().size()).toBe(4);
        let area = 0;
        let node = clean.getLoops()[1]!.getVertices().getHead();
        for (let i = 0; i < 4; i++, node = node!.getNext()) {
            area +=
                0.5 *
                (node!.getData().getX() * node!.getNext().getData().getY() -
                    node!.getData().getY() * node!.getNext().getData().getX());
            expect([0.0, 4.0]).toContain(node!.getData().getX());
            expect([0.0, 3.0]).toContain(node!.getData().getY());
        }
        expect(Math.abs(area - 12)).toBeLessThanOrEqual(1e-12);
        expect(all.getLoops()).toHaveLength(2);
        expectContour(rectangle, 6, all.getLoops()[0]!);
        expectContour(shifted, 5, all.getLoops()[1]!);
        expect(all.getLoops()[0]!.getVertices().getHead()!.getNext().getData().getColor().r()).toBe(0.25);
    });

    it("given_contoursWithoutArea_when_copiedClean_then_theyAreNotCopied", () => {
        // 1. Arrange
        const square = [0, 0, 1, 0, 1, 1, 0, 1];
        const segment = [5, 0, 6, 0, 7, 0];
        const repeated = [5, 5, 5, 5, 5, 5];
        const polygon = new Polygon2D();
        // The first contour is empty
        polygon.nextLoop();
        addVertices(polygon, square, 4);
        polygon.nextLoop();
        addVertices(polygon, segment, 3);
        polygon.nextLoop();
        addVertices(polygon, repeated, 3);
        polygon.nextLoop();
        addVertices(polygon, square, 1);

        // Action
        const clean = new _Polygon2DWA(polygon, true);
        const all = new _Polygon2DWA(polygon, false);

        // Assert
        expect(clean.getLoops()).toHaveLength(1);
        expectContour(square, 4, clean.getLoops()[0]!);
        expect(all.getLoops()).toHaveLength(5);
        expect(all.getLoops()[0]!.getVertices().size()).toBe(0);
        expectContour(segment, 3, all.getLoops()[2]!);
        expectContour(repeated, 3, all.getLoops()[3]!);
        expectContour(square, 1, all.getLoops()[4]!);
    });

    /** The distance to merge two vertices is a fraction of the scale. */
    it("given_aLargeScale_when_copiedClean_then_theNearVerticesAreMerged", () => {
        // 1. Arrange
        const pentagon = [0, 0, 4, 0, 4.05, 0.05, 4, 4, 0, 4];
        const merged = [0, 0, 4, 0, 4, 4, 0, 4];
        const polygon = new Polygon2D();
        addVertices(polygon, pentagon, 5);

        // Action
        const unitScale = new _Polygon2DWA(polygon, true);
        const largeScale = new _Polygon2DWA(polygon, true, 1000);

        // Assert
        expectContour(pentagon, 5, unitScale.getLoops()[0]!);
        expectContour(merged, 4, largeScale.getLoops()[0]!);
    });
});

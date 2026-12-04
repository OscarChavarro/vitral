import { describe, expect, it } from "vitest";
import { EarClippingTriangulator } from "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/earClipping/EarClippingTriangulator.js";
import { VSDKFatalException } from "vsdk/toolkit/common/VSDKFatalException.js";
import { Polygon2D } from "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.js";

// Polygons with many holes: each hole is joined to the outer contour by a
// bridge, and a vertex may have several bridges.
describe("EarClippingTriangulatorTest", () => {
    it.each([1, 2, 3, 4, 6, 9])(
        "given a square with a grid of %i triangular holes per side when it is triangulated then it is covered without them",
        (cells) => {
            for (let example = 1; example <= 20; example++) {
                // 1. Arrange
                let seed = 100 * cells + example;
                // Pseudorandom number from 0 to 1, the same in every port
                const next = (): number => {
                    seed = (seed * 16807) % 65521;
                    return seed / 65521;
                };
                const polygon = new Polygon2D();
                polygon.addVertex(0, 0);
                polygon.addVertex(cells, 0);
                polygon.addVertex(cells, cells);
                polygon.addVertex(0, cells);
                let expectedArea = cells * cells;
                for (let i = 0; i < cells; i++) {
                    for (let j = 0; j < cells; j++) {
                        const x0 = i + 0.1 + 0.2 * next();
                        const y0 = j + 0.1 + 0.2 * next();
                        const x1 = i + 0.7 + 0.2 * next();
                        const y1 = j + 0.1 + 0.8 * next();
                        const x2 = i + 0.1 + 0.8 * next();
                        const y2 = j + 0.91 + 0.05 * next();
                        polygon.nextLoop();
                        polygon.addVertex(x0, y0);
                        polygon.addVertex(x1, y1);
                        polygon.addVertex(x2, y2);
                        expectedArea -= Math.abs((x1 - x0) * (y2 - y0) - (y1 - y0) * (x2 - x0)) / 2;
                    }
                }

                // Action
                const result = new EarClippingTriangulator().triangulate(polygon);

                // Assert
                let area = 0;
                let smallest = Infinity;
                for (let i = 0; i < result.getTriangleCount(); i++) {
                    area += result.computeSignedArea(i);
                    smallest = Math.min(smallest, result.computeSignedArea(i));
                }
                expect(smallest).toBeGreaterThan(0);
                expect(area).toBeCloseTo(expectedArea, 9);
                expect(result.getTriangleCount()).toBe(5 * cells * cells + 2);
            }
        },
        60000,
    );

    it("given holes with vertices in the same line when triangulated then bridges through them are avoided", () => {
        // 1. Arrange
        const polygon = new Polygon2D();
        polygon.addVertex(0, 0);
        polygon.addVertex(8, 0);
        polygon.addVertex(8, 2);
        polygon.addVertex(0, 2);
        for (let i = 0; i < 4; i++) {
            polygon.nextLoop();
            polygon.addVertex(2 * i + 0.5, 1);
            polygon.addVertex(2 * i + 1, 0.5);
            polygon.addVertex(2 * i + 1.5, 1);
            polygon.addVertex(2 * i + 1, 1.5);
        }

        // Action
        const result = new EarClippingTriangulator().triangulate(polygon);

        // Assert
        let area = 0;
        for (let i = 0; i < result.getTriangleCount(); i++) {
            expect(result.computeSignedArea(i)).toBeGreaterThan(0);
            area += result.computeSignedArea(i);
        }
        expect(area).toBeCloseTo(14, 9);
        expect(result.getTriangleCount()).toBe(20 + 8 - 2);
    });

    it("given a hole that crosses the outer contour when triangulated then it is rejected", () => {
        // 1. Arrange
        const polygon = new Polygon2D();
        polygon.addVertex(0, 0);
        polygon.addVertex(4, 0);
        polygon.addVertex(4, 4);
        polygon.addVertex(0, 4);
        polygon.nextLoop();
        polygon.addVertex(3, 1);
        polygon.addVertex(5, 1);
        polygon.addVertex(5, 3);
        polygon.addVertex(3, 3);

        // Action / Assert
        expect(() => new EarClippingTriangulator().triangulate(polygon)).toThrow(VSDKFatalException);
    });
});

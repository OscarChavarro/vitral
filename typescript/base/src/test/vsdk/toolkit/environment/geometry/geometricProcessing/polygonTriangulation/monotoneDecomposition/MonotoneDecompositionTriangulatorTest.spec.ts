import { describe, expect, it } from "vitest";
import { MonotoneDecompositionTriangulator } from "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/MonotoneDecompositionTriangulator.js";
import { VSDKFatalException } from "vsdk/toolkit/common/VSDKFatalException.js";
import { Polygon2D } from "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.js";

// Star with a hole of the same shape
function checkStarWithHole(contourSize: number, size: number, isOuterClockwise: boolean, isHoleClockwise: boolean) {
    // 1. Arrange
    const polygon = new Polygon2D();
    const step = (2 * Math.PI) / contourSize;
    let expectedArea = 0;
    for (let contour = 0; contour < 2; contour++) {
        const factor = contour === 0 ? 1 : 0.5;
        const isClockwise = contour === 0 ? isOuterClockwise : isHoleClockwise;
        const radius = (k: number): number => factor * size * (0.6 + (0.4 * ((k * 37) % 101)) / 101);
        if (contour > 0) {
            polygon.nextLoop();
        }
        for (let i = 0; i < contourSize; i++) {
            const k = isClockwise ? contourSize - 1 - i : i;
            polygon.addVertex(radius(k) * Math.cos(step * k), radius(k) * Math.sin(step * k));
            expectedArea += (contour === 0 ? 0.5 : -0.5) * radius(k) * radius((k + 1) % contourSize) * Math.sin(step);
        }
    }

    // Action
    const result = new MonotoneDecompositionTriangulator().triangulate(polygon);

    // Assert
    let area = 0;
    let smallest = Infinity;
    for (let i = 0; i < result.getTriangleCount(); i++) {
        area += result.computeSignedArea(i);
        smallest = Math.min(smallest, result.computeSignedArea(i));
    }
    expect(smallest).toBeGreaterThan(0);
    expect(area / expectedArea).toBeCloseTo(1, 9);
    expect(result.getTriangleCount()).toBe(2 * contourSize);
}

// Polygons with many holes, with many vertices, of any size and with their
// contours in any direction.
describe("MonotoneDecompositionTriangulatorTest", () => {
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
                const result = new MonotoneDecompositionTriangulator().triangulate(polygon);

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
    );

    it.each([50, 100, 101, 300, 1000])(
        "given contours of %i vertices in any direction when triangulated then they are covered",
        (contourSize) => {
            checkStarWithHole(contourSize, 10, false, false);
            checkStarWithHole(contourSize, 10, false, true);
            checkStarWithHole(contourSize, 10, true, false);
            checkStarWithHole(contourSize, 10, true, true);
        },
    );

    it.each([1e-9, 1e-4, 1, 1e4, 1e12])("given a polygon of size %f when triangulated then it is covered", (size) => {
        checkStarWithHole(20, size, false, true);
    });

    it("given an island in a hole when triangulated then both regions are covered", () => {
        // 1. Arrange
        const polygon = new Polygon2D();
        for (let i = 0; i < 3; i++) {
            if (i > 0) {
                polygon.nextLoop();
            }
            polygon.addVertex(i, i);
            polygon.addVertex(10 - i, i);
            polygon.addVertex(10 - i, 10 - i);
            polygon.addVertex(i, 10 - i);
        }

        // Action
        const result = new MonotoneDecompositionTriangulator().triangulate(polygon);

        // Assert
        let area = 0;
        for (let i = 0; i < result.getTriangleCount(); i++) {
            expect(result.computeSignedArea(i)).toBeGreaterThan(0);
            area += result.computeSignedArea(i);
        }
        expect(area).toBeCloseTo(100 - 64 + 36, 9);
        expect(result.getTriangleCount()).toBe(8 + 2);
    });

    it("given a contour that crosses itself when triangulated then it is rejected", () => {
        // 1. Arrange
        const polygon = new Polygon2D();
        polygon.addVertex(0, 0);
        polygon.addVertex(4, 4);
        polygon.addVertex(4, 0);
        polygon.addVertex(0, 3);

        // Action / Assert
        expect(() => new MonotoneDecompositionTriangulator().triangulate(polygon)).toThrow(VSDKFatalException);
    });

    // A contour of this size is too much for a recursive visit of the trapezoids
    it("given many vertices when triangulated then the polygon is covered", () => {
        // 1. Arrange
        const n = 100000;
        const polygon = new Polygon2D();
        for (let i = 0; i < n; i++) {
            polygon.addVertex(10 * Math.cos((i * 2 * Math.PI) / n), 10 * Math.sin((i * 2 * Math.PI) / n));
        }
        const expectedArea = 50 * n * Math.sin((2 * Math.PI) / n);

        // Action
        const result = new MonotoneDecompositionTriangulator().triangulate(polygon);

        // Assert
        let area = 0;
        for (let i = 0; i < result.getTriangleCount(); i++) {
            area += result.computeSignedArea(i);
        }
        expect(area / expectedArea).toBeCloseTo(1, 9);
        expect(result.getTriangleCount()).toBe(n - 2);
    }, 60000);

    // The order of the vertices is exact, without a tolerance in y
    it.each([1, 1e-9, 1e-10, 1e-11])(
        "given a very flat polygon of height %f when triangulated then it is covered",
        (height) => {
            // 1. Arrange
            const n = 12;
            const polygon = new Polygon2D();
            for (let i = 0; i < n; i++) {
                polygon.addVertex(i, (i % 2) * 5 * height);
            }
            for (let i = n - 1; i >= 0; i--) {
                polygon.addVertex(i, ((i % 2) * 5 + 1) * height);
            }

            // Action
            const result = new MonotoneDecompositionTriangulator().triangulate(polygon);

            // Assert
            let area = 0;
            for (let i = 0; i < result.getTriangleCount(); i++) {
                expect(result.computeSignedArea(i)).toBeGreaterThan(0);
                area += result.computeSignedArea(i);
            }
            expect(area / height).toBeCloseTo(n - 1, 9);
            expect(result.getTriangleCount()).toBe(2 * n - 2);
        },
    );
});

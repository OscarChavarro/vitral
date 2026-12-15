import { describe, expect, it } from "vitest";
import { Vertex2D } from "vsdk/toolkit/environment/geometry/element/Vertex2D.js";
import { WeilerAthertonPolygonClipper } from "vsdk/toolkit/environment/geometry/geometricProcessing/genericPolygonClipper/WeilerAthertonPolygonClipper.js";
import { Polygon2D } from "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.js";

const MARGIN = 2e-4;

class TestRandom {
    private state: number;

    public constructor(seed: number) {
        this.state = seed;
    }

    public next(): number {
        this.state = (Math.imul(this.state, 1103515245) + 12345) & 0x7fffffff;
        return (this.state >> 8) / (0x7fffffff >> 8);
    }

    public nextInt(limit: number): number {
        return Math.min(limit - 1, Math.floor(this.next() * limit));
    }
}

type Kind = "convex" | "star" | "star with a hole" | "stairs";

// Contour around a center, with the radius of each vertex between two limits
function addStar(
    polygon: Polygon2D,
    random: TestRandom,
    cx: number,
    cy: number,
    low: number,
    high: number,
    hole: boolean,
): void {
    // With less vertices the contour could go through its hole
    const n = 8 + random.nextInt(6);
    const vertexes: Vertex2D[] = [];
    for (let i = 0; i < n; i++) {
        const angle = ((i + 0.7 * random.next()) * 2 * Math.PI) / n;
        const radius = low + (high - low) * random.next();
        vertexes.push(new Vertex2D(cx + radius * Math.cos(angle), cy + radius * Math.sin(angle)));
    }
    if (hole) vertexes.reverse();
    for (const v of vertexes) polygon.addVertex(v.x, v.y);
}

// Columns with integer coordinates: two of them have many edges in common
function addStairs(polygon: Polygon2D, random: TestRandom): void {
    const x = random.nextInt(4);
    const y = random.nextInt(3);
    const n = 1 + random.nextInt(4);
    let last = 0;
    polygon.addVertex(x, y);
    polygon.addVertex(x + n, y);
    for (let i = n - 1; i >= 0; i--) {
        let height = 1 + random.nextInt(4);
        if (height === last) height++;
        polygon.addVertex(x + i + 1, y + height);
        polygon.addVertex(x + i, y + height);
        last = height;
    }
}

function buildOperand(kind: Kind, random: TestRandom): Polygon2D {
    const polygon = new Polygon2D();
    const cx = 2 * random.next();
    const cy = 2 * random.next();
    if (kind === "stairs") {
        addStairs(polygon, random);
    } else if (kind === "convex") {
        addStar(polygon, random, cx, cy, 1.5, 1.5, false);
    } else {
        addStar(polygon, random, cx, cy, 1, 2, false);
        if (kind === "star with a hole") {
            polygon.nextLoop();
            addStar(polygon, random, cx, cy, 0.2, 0.6, true);
        }
    }
    return polygon;
}

function buildRectangle(x0: number, y0: number, x1: number, y1: number): Polygon2D {
    const polygon = new Polygon2D();
    polygon.addVertex(x0, y0);
    polygon.addVertex(x1, y0);
    polygon.addVertex(x1, y1);
    polygon.addVertex(x0, y1);
    return polygon;
}

function buildPolygon(...coordinates: number[]): Polygon2D {
    const polygon = new Polygon2D();
    for (let i = 0; i < coordinates.length; i += 2) polygon.addVertex(coordinates[i]!, coordinates[i + 1]!);
    return polygon;
}

function edgesOf(polygon: Polygon2D): [Vertex2D, Vertex2D][] {
    return polygon.loops.flatMap((loop) =>
        loop.vertices.map((v, i): [Vertex2D, Vertex2D] => [v, loop.vertices[(i + 1) % loop.vertices.length]!]),
    );
}

function areaOf(polygon: Polygon2D): number {
    return edgesOf(polygon).reduce((area, [a, b]) => area + (a.x * b.y - b.x * a.y) / 2, 0);
}

function contains(polygon: Polygon2D, x: number, y: number): boolean {
    let inside = false;
    for (const [a, b] of edgesOf(polygon)) {
        if (a.y > y !== b.y > y && x < ((b.x - a.x) * (y - a.y)) / (b.y - a.y) + a.x) inside = !inside;
    }
    return inside;
}

function isNearBorder(polygon: Polygon2D, x: number, y: number): boolean {
    return edgesOf(polygon).some(([a, b]) => {
        const dx = b.x - a.x;
        const dy = b.y - a.y;
        const t = Math.max(0, Math.min(1, ((x - a.x) * dx + (y - a.y) * dy) / (dx * dx + dy * dy)));
        return Math.hypot(a.x + t * dx - x, a.y + t * dy - y) < MARGIN;
    });
}

// The regions given by the clipper are compared, by sampling points, with the
// point in polygon test of the operands.
describe("WeilerAthertonPolygonClipperTest", () => {
    it.each<Kind>(["convex", "star", "star with a hole", "stairs"])(
        "given random polygons (%s) when clipped and joined then the regions are right",
        (kind) => {
            const random = new TestRandom(17);
            for (let k = 0; k < 150; k++) {
                // 1. Arrange
                const a = buildOperand(kind, random);
                const b = buildOperand(kind, random);
                const inner = new Polygon2D();
                const outer = new Polygon2D();
                const union = new Polygon2D();
                const clipper = new WeilerAthertonPolygonClipper();

                // Action
                clipper.clipPolygons(b, a, inner, outer);
                const abandoned = clipper.isLastClipAbandoned();
                clipper.unionPolygons(a, b, union);

                // Assert
                let errors = 0;
                for (let i = 0; i < 30 * 30; i++) {
                    const x = -2.03 + (i % 30) * 0.34;
                    const y = -2.04 + Math.floor(i / 30) * 0.34;
                    if (isNearBorder(a, x, y) || isNearBorder(b, x, y)) continue;
                    const inA = contains(a, x, y);
                    const inB = contains(b, x, y);
                    if (
                        contains(inner, x, y) !== (inA && inB) ||
                        contains(outer, x, y) !== (inA && !inB) ||
                        contains(union, x, y) !== (inA || inB)
                    ) {
                        errors++;
                    }
                }
                expect(abandoned).toBe(false);
                expect(errors).toBe(0);
            }
        },
        120_000,
    );

    it.each([
        // Subject, clip, and area of the intersection
        [[0, 0, 4, 4], [1, 1, 2, 2], 1],
        [[1, 1, 2, 2], [0, 0, 4, 4], 1],
        [[0, 0, 1, 1], [2, 2, 3, 3], 0],
        [[0, 0, 1, 1], [0, 0, 1, 1], 1],
        // With edges in common: one, two or three, and from outside
        [[0, 1, 1, 2], [0, 0, 4, 4], 1],
        [[0, 0, 1, 1], [0, 0, 4, 4], 1],
        [[0, 0, 1, 4], [0, 0, 4, 4], 4],
        [[0, 0, 4, 4], [0, 0, 1, 4], 4],
        [[0, 0, 1, 1], [1, 0, 2, 1], 0],
        [[0, 0, 1, 1], [1, 1, 2, 2], 0],
    ] as [[number, number, number, number], [number, number, number, number], number][])(
        "given the rectangles %j and %j when clipped and joined then the common area is %d",
        (subjectCorners, clipCorners, expected) => {
            // 1. Arrange
            const subject = buildRectangle(...subjectCorners);
            const clip = buildRectangle(...clipCorners);
            const inner = new Polygon2D();
            const outer = new Polygon2D();
            const union = new Polygon2D();
            const clipper = new WeilerAthertonPolygonClipper();

            // Action
            clipper.clipPolygons(clip, subject, inner, outer);
            clipper.unionPolygons(subject, clip, union);

            // Assert
            expect(areaOf(inner)).toBeCloseTo(expected, 9);
            expect(areaOf(outer)).toBeCloseTo(areaOf(subject) - expected, 9);
            expect(areaOf(union)).toBeCloseTo(areaOf(subject) + areaOf(clip) - expected, 9);
        },
    );

    // The vertices used to be removed, as the angles between the edges are small
    it.each([12, 500, 720])("given a circle of %d sides when clipped by its diameter then it is halved", (sides) => {
        // 1. Arrange
        const circle = new Polygon2D();
        for (let i = 0; i < sides; i++) {
            const angle = ((i + 0.5) * 2 * Math.PI) / sides;
            circle.addVertex(Math.cos(angle), Math.sin(angle));
        }
        const inner = new Polygon2D();
        const outer = new Polygon2D();

        // Action
        new WeilerAthertonPolygonClipper().clipPolygons(buildRectangle(0, -2, 2, 2), circle, inner, outer);

        // Assert
        expect(areaOf(inner)).toBeCloseTo(areaOf(circle) / 2, 6);
        expect(areaOf(outer)).toBeCloseTo(areaOf(circle) / 2, 6);
    });

    // The vertex (5, 0.4995) is under the edge, at less than the tolerance.
    it("given a contour touching an edge with a vertex when clipped then it is outside", () => {
        // 1. Arrange
        const subject = buildPolygon(0, 0, 10, 0, 10, 1);
        const clip = buildPolygon(5, 0.4995, 6, 3, 4, 3);
        const inner = new Polygon2D();
        const outer = new Polygon2D();

        // Action
        new WeilerAthertonPolygonClipper().clipPolygons(clip, subject, inner, outer);

        // Assert
        expect(areaOf(inner)).toBe(0);
        expect(areaOf(outer)).toBeCloseTo(5, 9);
    });

    // The edge to (5, 0.0003) crosses the one of the square with an angle of 0.4 degrees.
    it("given a contour crossing at a vertex with a small angle when clipped then the cut is found", () => {
        // 1. Arrange
        const subject = buildRectangle(0, 0, 10, 10);
        const clip = buildPolygon(0.5, -0.03, 5, 0.0003, 9, 5, 2, 8);
        const inner = new Polygon2D();
        const outer = new Polygon2D();

        // Action
        new WeilerAthertonPolygonClipper().clipPolygons(clip, subject, inner, outer);

        // Assert
        expect(Math.abs(areaOf(inner) - areaOf(clip))).toBeLessThan(0.1);
        expect(Math.abs(areaOf(inner) + areaOf(outer) - 100)).toBeLessThan(0.01);
    });
});

import { describe, expect, it } from "vitest";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { Vertex2D } from "vsdk/toolkit/environment/geometry/element/Vertex2D.js";
import { WeilerAthertonPolygonClipper } from "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/genericPolygonClipper/WeilerAthertonPolygonClipper.js";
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
    for (const v of vertexes) polygon.addVertex(v.getX(), v.getY());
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
    return polygon
        .getLoops()
        .flatMap((loop) =>
            loop
                .getVertices()
                .map((v, i): [Vertex2D, Vertex2D] => [v, loop.getVertices()[(i + 1) % loop.getVertices().length]!]),
        );
}

function areaOf(polygon: Polygon2D): number {
    return edgesOf(polygon).reduce((area, [a, b]) => area + (a.getX() * b.getY() - b.getX() * a.getY()) / 2, 0);
}

function contains(polygon: Polygon2D, x: number, y: number): boolean {
    let inside = false;
    for (const [a, b] of edgesOf(polygon)) {
        if (
            a.getY() > y !== b.getY() > y &&
            x < ((b.getX() - a.getX()) * (y - a.getY())) / (b.getY() - a.getY()) + a.getX()
        )
            inside = !inside;
    }
    return inside;
}

function isNearBorder(polygon: Polygon2D, x: number, y: number): boolean {
    return edgesOf(polygon).some(([a, b]) => {
        const dx = b.getX() - a.getX();
        const dy = b.getY() - a.getY();
        const t = Math.max(0, Math.min(1, ((x - a.getX()) * dx + (y - a.getY()) * dy) / (dx * dx + dy * dy)));
        return Math.hypot(a.getX() + t * dx - x, a.getY() + t * dy - y) < MARGIN;
    });
}

// Helpers of the tests of degenerate operands: a margin relative to the size
// of the operands, and the crossings between the edges of a result

function diagonalOf(a: Polygon2D, b: Polygon2D): number {
    let minX = 1e300;
    let maxX = -1e300;
    let minY = 1e300;
    let maxY = -1e300;
    for (const polygon of [a, b]) {
        for (const contour of polygon.getLoops()) {
            for (const v of contour.getVertices()) {
                minX = v.getX() < minX ? v.getX() : minX;
                maxX = v.getX() > maxX ? v.getX() : maxX;
                minY = v.getY() < minY ? v.getY() : minY;
                maxY = v.getY() > maxY ? v.getY() : maxY;
            }
        }
    }
    return Math.sqrt((maxX - minX) * (maxX - minX) + (maxY - minY) * (maxY - minY));
}

function distanceToBorder(polygon: Polygon2D, x: number, y: number): number {
    let best = 1e300;
    for (const contour of polygon.getLoops()) {
        const n = contour.getVertices().length;
        for (let j = 0; j < n; j++) {
            const a = contour.getVertices()[j]!;
            const b = contour.getVertices()[(j + 1) % n]!;
            const dx = b.getX() - a.getX();
            const dy = b.getY() - a.getY();
            const length2 = dx * dx + dy * dy;
            let t = length2 > 0 ? ((x - a.getX()) * dx + (y - a.getY()) * dy) / length2 : 0;
            t = t < 0 ? 0 : t > 1 ? 1 : t;
            const ex = a.getX() + t * dx - x;
            const ey = a.getY() + t * dy - y;
            const d = Math.sqrt(ex * ex + ey * ey);
            best = d < best ? d : best;
        }
    }
    return best;
}

function sideOf(a: Vertex2D, b: Vertex2D, c: Vertex2D): number {
    return (b.getX() - a.getX()) * (c.getY() - a.getY()) - (b.getY() - a.getY()) * (c.getX() - a.getX());
}

// Edges that cross at a point inside both; collinear ones do not count
function countCrossings(polygon: Polygon2D): number {
    const starts: Vertex2D[] = [];
    const ends: Vertex2D[] = [];
    for (const contour of polygon.getLoops()) {
        const n = contour.getVertices().length;
        for (let j = 0; j < n; j++) {
            starts.push(contour.getVertices()[j]!);
            ends.push(contour.getVertices()[(j + 1) % n]!);
        }
    }
    let crossings = 0;
    for (let i = 0; i < starts.length; i++) {
        for (let j = i + 1; j < starts.length; j++) {
            const a = starts[i]!;
            const b = ends[i]!;
            const c = starts[j]!;
            const d = ends[j]!;
            const tolerance =
                1.0e-12 *
                Math.sqrt(
                    (b.getX() - a.getX()) * (b.getX() - a.getX()) + (b.getY() - a.getY()) * (b.getY() - a.getY()),
                ) *
                Math.sqrt(
                    (d.getX() - c.getX()) * (d.getX() - c.getX()) + (d.getY() - c.getY()) * (d.getY() - c.getY()),
                );
            const s1 = sideOf(c, d, a);
            const s2 = sideOf(c, d, b);
            const s3 = sideOf(a, b, c);
            const s4 = sideOf(a, b, d);
            if (
                Math.abs(s1) <= tolerance ||
                Math.abs(s2) <= tolerance ||
                Math.abs(s3) <= tolerance ||
                Math.abs(s4) <= tolerance
            ) {
                continue;
            }
            if (s1 < 0 !== s2 < 0 && s3 < 0 !== s4 < 0) {
                crossings++;
            }
        }
    }
    return crossings;
}

/**
 * Clips and joins two operands, and compares the results with the operands at
 * points of a grid over them, away from their borders (at three times the
 * contact distance of the clipper). Also checks that no traversal was
 * abandoned and that the edges of the results do not cross.
 * @return the number of points with a wrong result
 */
function checkOperations(clip: Polygon2D, subject: Polygon2D, samples: number, label: string): number {
    const inner = new Polygon2D();
    const outer = new Polygon2D();
    const both = new Polygon2D();
    const clipper = new WeilerAthertonPolygonClipper();
    clipper.clipPolygons(clip, subject, inner, outer);
    expect(clipper.isLastClipAbandoned(), label).toBe(false);
    clipper.unionPolygons(clip, subject, both);
    expect(clipper.isLastClipAbandoned(), label).toBe(false);
    expect(countCrossings(inner), label).toBe(0);
    expect(countCrossings(outer), label).toBe(0);
    expect(countCrossings(both), label).toBe(0);

    let minX = 1e300;
    let maxX = -1e300;
    let minY = 1e300;
    let maxY = -1e300;
    for (const polygon of [clip, subject]) {
        for (const contour of polygon.getLoops()) {
            for (const v of contour.getVertices()) {
                minX = v.getX() < minX ? v.getX() : minX;
                maxX = v.getX() > maxX ? v.getX() : maxX;
                minY = v.getY() < minY ? v.getY() : minY;
                maxY = v.getY() > maxY ? v.getY() : maxY;
            }
        }
    }
    const margin = 3.0e-4 * diagonalOf(clip, subject);
    let errors = 0;
    for (let i = 0; i < samples * samples; i++) {
        const x = minX + ((maxX - minX) * ((i % samples) + 0.37)) / samples;
        const y = minY + ((maxY - minY) * (Math.floor(i / samples) + 0.41)) / samples;
        if (distanceToBorder(clip, x, y) < margin || distanceToBorder(subject, x, y) < margin) {
            continue;
        }
        const inClip = contains(clip, x, y);
        const inSubject = contains(subject, x, y);
        if (
            contains(inner, x, y) !== (inClip && inSubject) ||
            contains(outer, x, y) !== (inSubject && !inClip) ||
            contains(both, x, y) !== (inClip || inSubject)
        ) {
            errors++;
        }
    }
    return errors;
}

function addContours(polygon: Polygon2D, values: number[]): void {
    // Number of contours, then for each one its number of vertices and them
    const contours = values[0]!;
    let k = 1;
    for (let c = 0; c < contours; c++) {
        if (c > 0) {
            polygon.nextLoop();
        }
        const n = values[k++]!;
        for (let i = 0; i < n; i++, k += 2) {
            polygon.addVertex(values[k]!, values[k + 1]!);
        }
    }
}

// Vertices of a grid, with noise from none to the contact distance of the
// clipper: collinear edges over each other, shared vertices, contours that
// cross themselves and each other, at three scales
function addGridOperand(polygon: Polygon2D, random: TestRandom, kind: number, scale: number, noise: number): void {
    const contours = kind === 1 ? 1 + random.nextInt(3) : 1;
    for (let c = 0; c < contours; c++) {
        if (c > 0) {
            polygon.nextLoop();
        }
        if (kind === 2) {
            const x0 = random.nextInt(4);
            const y0 = random.nextInt(4);
            const x1 = x0 + 1 + random.nextInt(3);
            const y1 = y0 + 1 + random.nextInt(3);
            const nx = noise * (random.next() - 0.5);
            const ny = noise * (random.next() - 0.5);
            polygon.addVertex(scale * (x0 + nx), scale * (y0 + ny));
            polygon.addVertex(scale * (x1 + nx), scale * y0);
            polygon.addVertex(scale * x1, scale * (y1 + ny));
            polygon.addVertex(scale * x0, scale * y1);
            continue;
        }
        const n = 3 + random.nextInt(6);
        for (let i = 0; i < n; i++) {
            const x = random.nextInt(5) + noise * (random.next() - 0.5);
            const y = random.nextInt(5) + noise * (random.next() - 0.5);
            polygon.addVertex(scale * x, scale * y);
        }
    }
}

// The regions given by the clipper are compared, by sampling points, with the
// point in polygon test of the operands.
function addRectangle(polygon: Polygon2D, x0: number, y0: number, x1: number, y1: number): void {
    polygon.addVertex(x0, y0);
    polygon.addVertex(x1, y0);
    polygon.addVertex(x1, y1);
    polygon.addVertex(x0, y1);
}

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

    // The vertices are kept, although the angles between the edges are small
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

    // Operands of discontinuity meshing in RenderPark (scene 02, corridor) that
    // the previous traversal abandoned: shadow pieces clipped to the same thin
    // receiver, with collinear edges over each other and vertices at 1e-10
    it("GivesTheRegionsOfShadowPiecesOverAReceiver", () => {
        // A union: a contour of the first operand and the second one are almost
        // the same thin quadrilateral
        const union1A = [
            2, 4, 13.23529411764706, 6.6176470588235299, 19.565217391304351, 0, 20, -8.0401842229833529e-17, 20, 10, 4,
            11.274999999999999, 5.6375000000000002, 15.462857142857143, 0, 16.60481045691995, 0, 11.850701008533974,
            5.9253505042669872,
        ];
        const union1B = [
            1, 4, 11.849303907179213, 5.9246519535896063, 16.601979240245075, 0, 16.606205029733246, 0,
            11.851389124902715, 5.9256945624513566,
        ];
        // A penumbra: two pieces that share a vertex, clipped by the receiver
        const penumbraClip = [
            2, 5, 5.0997893132930967, 0.026171632396127898, 5.0621900819361976, 0.026171632396128075,
            5.0516543854003322, 0.0056749455833029153, 5.0275790533050895, 0, 5.086767760052207, 0, 5,
            4.9111456795362756, -2.3283064365386963e-10, 5.0275790533050895, 0, 5.0409751804716398,
            0.026171632396128075, 4.9670771575390766, 0.026171632396128075, 4.9148238300230469, 0.0076580450345596828,
        ];
        const penumbraSubject = [
            1, 4, 5.4063120032422374, 0, 5.4207213055786676, 0.026171632396127898, 4.5627573418771092,
            0.026171632396127898, 4.5511124186450616, 0,
        ];
        // A union with an operand whose contours touch themselves
        const union2A = [
            2, 10, 4.901870291472294, 0, 4.8912032572703446, 0.023248075305974666, 4.9020162654764583,
            8.8817841970012523e-16, 5.0359059195921985, 0, 5.0344799226633699, 0.0030291741003480128,
            5.0360926106325401, 8.8817841970012523e-16, 5.3280472185684209, 0, 5.3148121591368414, 0.026171632387076739,
            4.8002613793853168, 0.026171632387076649, 4.8122102534063664, 0, 9, 4.507670302356221, 0.026171632387076649,
            4.5102685401482692, 0.01985899723513276, 4.7917836216883973, 3.0814879110195774e-33, 4.8121419033451893, 0,
            4.8002613793853168, 0.026171632387076649, 4.5110052024449292, 0.026171632387076649, 4.5126102193714139,
            0.022275005745202872, 4.7917836216883973, 0, 4.7798856793327307, 0.026171632387076739,
        ];
        const union2B = [
            1, 4, 4.50629110040627, 0.026171632387076649, 4.5099382592829285, 0.017307831959653273, 4.7890963851751174,
            0, 4.7772051431620621, 0.026171632387076739,
        ];
        // A union where a vertex of the second operand, moved onto an edge of the
        // first one, would be next to the end of that edge
        const union3A = [
            2, 3, 13.492063492063492, 6.746031746031746, 20, 0.68181818181818343, 20, 10, 4, 17.425152250914834, 0,
            12.05270701943032, 6.0263535097151593, 11.311252087548819, 5.6556260437744097, 15.869906097789734, 0,
        ];
        const union3B = [
            1, 4, 11.310486944371176, 5.6552434721855889, 15.868348642683014, 1.7763568394002505e-15,
            15.872467031818815, 0, 11.312510116230175, 5.6562550581150877,
        ];
        const cases = [
            [union1A, union1B],
            [penumbraClip, penumbraSubject],
            [union2A, union2B],
            [union3A, union3B],
        ];
        for (let i = 0; i < 4; i++) {
            const clip = new Polygon2D();
            const subject = new Polygon2D();
            addContours(clip, cases[i]![0]!);
            addContours(subject, cases[i]![1]!);
            expect(checkOperations(clip, subject, 200, "case " + i), "case " + i).toBe(0);
        }
    });

    it("GivesTheRegionsOfDegeneratePolygons", () => {
        const scales = [1.0e-6, 1.0, 1.0e6];
        const noises = [0, 1.0e-12, 1.0e-6, 5.0e-5, 3.0e-4];
        const random = new TestRandom(41);
        for (let k = 0; k < 900; k++) {
            const clip = new Polygon2D();
            const subject = new Polygon2D();
            const scale = scales[k % 3]!;
            const noise = noises[Math.floor(k / 3) % 5]!;
            addGridOperand(clip, random, Math.floor(k / 15) % 3, scale, noise);
            addGridOperand(subject, random, Math.floor(k / 45) % 3, scale, noise);
            expect(checkOperations(clip, subject, 40, "case " + k), "case " + k).toBe(0);
        }
    }, 120_000);

    // As discontinuity meshing: trapezoids over a thin strip, some with vertices
    // off its sides by 1e-10, joined one by one
    it("JoinsPiecesOverAThinStrip", () => {
        const random = new TestRandom(7);
        const width = 20;
        const height = 0.026;
        const pieces: Polygon2D[] = [];
        const accumulated = new Polygon2D();
        const clipper = new WeilerAthertonPolygonClipper();
        for (let p = 0; p < 30; p++) {
            const xa = (width * random.nextInt(40)) / 40.0;
            const xb = xa + (width * (1 + random.nextInt(6))) / 40.0;
            const shift = (width * (random.nextInt(3) - 1)) / 80.0;
            const piece = new Polygon2D();
            const low = p % 2 === 0 ? 0 : -2.3e-10;
            piece.addVertex(xa, low);
            piece.addVertex(xb, 0);
            piece.addVertex(xb + shift, height);
            piece.addVertex(xa + shift, p % 3 === 0 ? height * (1 - 1.0e-12) : height);
            pieces.push(piece);
            const joined = new Polygon2D();
            clipper.unionPolygons(accumulated, piece, joined);
            expect(clipper.isLastClipAbandoned()).toBe(false);
            expect(countCrossings(joined)).toBe(0);
            accumulated.getLoops().length = 0;
            for (const contour of joined.getLoops()) {
                accumulated.nextLoop();
                for (const v of contour.getVertices()) {
                    accumulated.addVertex(v.getX(), v.getY());
                }
            }
        }
        let errors = 0;
        for (let i = 0; i < 2000; i++) {
            for (let j = 0; j < 7; j++) {
                const x = -1 + (23 * (i + 0.37)) / 2000;
                const y = (height * (j + 0.5)) / 7;
                let near = false;
                let covered = false;
                for (const piece of pieces) {
                    near = near || distanceToBorder(piece, x, y) < 3.0e-4 * width;
                    covered = covered || contains(piece, x, y);
                }
                if (!near && contains(accumulated, x, y) !== covered) {
                    errors++;
                }
            }
        }
        expect(errors).toBe(0);
    }, 120_000);

    // The traversal has no limit of vertices
    it("ClipsContoursOfMoreThanFiveThousandVertices", () => {
        // 1. Arrange
        const n = 20000;
        const first = new Polygon2D();
        const second = new Polygon2D();
        const inner = new Polygon2D();
        const outer = new Polygon2D();
        const both = new Polygon2D();
        const clipper = new WeilerAthertonPolygonClipper();
        for (let i = 0; i < n; i++) {
            first.addVertex(Math.cos(((i + 0.5) * 2 * Math.PI) / n), Math.sin(((i + 0.5) * 2 * Math.PI) / n));
            second.addVertex(1 + Math.cos(((i + 0.25) * 2 * Math.PI) / n), Math.sin(((i + 0.25) * 2 * Math.PI) / n));
        }
        const half = buildRectangle(0, -2, 2, 2);

        // Action and assert
        clipper.clipPolygons(half, first, inner, outer);
        expect(clipper.isLastClipAbandoned()).toBe(false);
        expect(Math.abs(Math.PI / 2 - areaOf(inner))).toBeLessThanOrEqual(1.0e-6);
        expect(Math.abs(Math.PI / 2 - areaOf(outer))).toBeLessThanOrEqual(1.0e-6);
        // Two circles of radius 1 at a distance 1: lens of 2 pi/3 - sqrt(3)/2
        const lens = (2 * Math.PI) / 3 - Math.sqrt(3.0) / 2;
        clipper.clipPolygons(second, first, inner, outer);
        expect(clipper.isLastClipAbandoned()).toBe(false);
        expect(Math.abs(lens - areaOf(inner))).toBeLessThanOrEqual(1.0e-6);
        expect(Math.abs(Math.PI - lens - areaOf(outer))).toBeLessThanOrEqual(1.0e-6);
        clipper.unionPolygons(first, second, both);
        expect(clipper.isLastClipAbandoned()).toBe(false);
        expect(Math.abs(2 * Math.PI - lens - areaOf(both))).toBeLessThanOrEqual(1.0e-6);
    }, 120_000);

    // The contours of the result do not cross where they touch
    it("SeparatesContoursTouchingAtAVertex", () => {
        // 1. Arrange
        const a = buildRectangle(0, 0, 1, 1);
        const b = buildRectangle(1, 1, 2, 2);
        const both = new Polygon2D();
        const clipper = new WeilerAthertonPolygonClipper();

        // Action
        clipper.unionPolygons(a, b, both);

        // Assert
        expect(both.getLoops().length).toBe(2);
        expect(both.getLoops()[0]!.getVertices().length).toBe(4);
        expect(both.getLoops()[1]!.getVertices().length).toBe(4);
        expect(Math.abs(2.0 - areaOf(both))).toBeLessThanOrEqual(1.0e-12);
    });

    // A point is inside an operand when it is inside an odd number of contours
    it("ClipsAContourThatCrossesItself", () => {
        // 1. Arrange: a bow tie, clipped by its left half
        const bowTie = buildPolygon(0, 0, 2, 2, 2, 0, 0, 2);
        const left = buildRectangle(-1, -1, 1, 3);
        const inner = new Polygon2D();
        const outer = new Polygon2D();
        const clipper = new WeilerAthertonPolygonClipper();

        // Action
        clipper.clipPolygons(left, bowTie, inner, outer);

        // Assert: each half is a triangle, counterclockwise
        expect(clipper.isLastClipAbandoned()).toBe(false);
        expect(Math.abs(1.0 - areaOf(inner))).toBeLessThanOrEqual(1.0e-12);
        expect(Math.abs(1.0 - areaOf(outer))).toBeLessThanOrEqual(1.0e-12);
        expect(contains(inner, 0.3, 1.0)).toBe(true);
        expect(contains(outer, 1.7, 1.0)).toBe(true);
        expect(contains(inner, 1.0, 0.3)).toBe(false);
    });

    it("keeps a narrow strip only with a small contact fraction", () => {
        // Arrange: a strip of 0.00005 over a square of side 1
        const square = new Polygon2D();
        const strip = new Polygon2D();
        const innerByDefault = new Polygon2D();
        const outerByDefault = new Polygon2D();
        const inner = new Polygon2D();
        const outer = new Polygon2D();
        addRectangle(square, 0, 0, 1, 1);
        addRectangle(strip, 0.5, 0.25, 0.50005, 0.75);
        const defaultClipper = new WeilerAthertonPolygonClipper();
        const fineClipper = new WeilerAthertonPolygonClipper(1.0e-7);

        // Action
        defaultClipper.clipPolygons(strip, square, innerByDefault, outerByDefault);
        fineClipper.clipPolygons(strip, square, inner, outer);

        // Assert
        expect(Math.abs(0.0 - areaOf(innerByDefault))).toBeLessThanOrEqual(1.0e-12);
        expect(Math.abs(1.0 - areaOf(outerByDefault))).toBeLessThanOrEqual(1.0e-12);
        expect(Math.abs(0.000025 - areaOf(inner))).toBeLessThanOrEqual(1.0e-12);
        expect(Math.abs(0.999975 - areaOf(outer))).toBeLessThanOrEqual(1.0e-12);
    });

    it.each([0.0, 1.0e-10, 1.0, Number.NaN])("rejects the contact fraction %d", (contactFraction) => {
        expect(() => new WeilerAthertonPolygonClipper(contactFraction)).toThrow(IllegalArgumentException);
    });
});

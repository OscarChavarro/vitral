// Triangulates the example polygons with every algorithm, and checks the results against properties
// of the polygons that are computed without triangulating.
import { setImmediate as yieldToEventLoop } from "node:timers/promises";
import { describe, expect, it } from "vitest";
import {
    ConformingTriangulator,
    DelaunayTriangulator,
    GabrielTriangulator,
    JavaMath,
    EarClippingTriangulator,
    MonotoneDecompositionTriangulator,
    OptimizedTriangulator,
    Polygon2D,
    type PolygonTriangulation,
    type PolygonTriangulator,
    RefinedTriangulator,
    type Vector2Dd,
} from "@vitral/base";
import { TreeSet } from "@vitral/base/java/util/TreeSet";
import { PolygonMeasurer } from "./PolygonMeasurer.js";
import { PolygonTestFiles } from "./PolygonTestFiles.js";

const AREA_TOLERANCE = 1e-9;

// Guarantees of the refinement: see RefinedTriangulator.ts.
const REFINED_MINIMUM_ANGLE = 20.7;

const REFINED_SAFE_INPUT_ANGLE = 60.0;

const REFINED_MAXIMUM_EDGE = 1.4;

// Lowest mean regularity accepted in the optimized triangulations.
const OPTIMIZED_MINIMUM_REGULARITY = 0.7;

const MINIMUM_NUMBER_OF_EXAMPLES = 86;

const TIMEOUT_IN_MILLISECONDS = 600000;

class TriangulationEdge {
    public constructor(
        public readonly start: number,
        public readonly end: number,
    ) {}

    public compareTo(other: TriangulationEdge): number {
        return this.start !== other.start ? this.start - other.start : this.end - other.end;
    }
}

// Edges of the triangles, in counterclockwise order.
class EdgeSet {
    private readonly edges: TreeSet<TriangulationEdge> = new TreeSet<TriangulationEdge>();
    private readonly list: TriangulationEdge[] = [];
    private hasDuplicates = false;

    public constructor(triangulation: PolygonTriangulation) {
        for (let triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle) {
            for (let i = 0; i < 3; ++i) {
                const edge = new TriangulationEdge(
                    triangulation.getTriangleVertexIndex(triangle, i),
                    triangulation.getTriangleVertexIndex(triangle, (i + 1) % 3),
                );
                if (this.edges.add(edge)) {
                    this.list.push(edge);
                } else {
                    this.hasDuplicates = true;
                }
            }
        }
    }

    // An edge is repeated only when there are overlapping triangles.
    public hasRepeatedEdges(): boolean {
        return this.hasDuplicates;
    }

    public size(): number {
        return this.list.length;
    }

    public get(i: number): TriangulationEdge {
        return this.list[i]!;
    }

    public isBoundary(edge: TriangulationEdge): boolean {
        return !this.edges.contains(new TriangulationEdge(edge.end, edge.start));
    }
}

// Smallest angle, in degrees, between boundary edges that share a vertex.
function smallestBoundaryAngle(triangulation: PolygonTriangulation, edges: EdgeSet): number {
    const pi = Math.PI;
    const directions: number[][] = [];
    for (let i = 0; i < triangulation.getVertexCount(); ++i) {
        directions.push([]);
    }
    for (let i = 0; i < edges.size(); ++i) {
        const edge = edges.get(i);
        if (edges.isBoundary(edge)) {
            const vector = triangulation.getVertex(edge.end).subtract(triangulation.getVertex(edge.start));
            const direction = Math.atan2(vector.y, vector.x);
            directions[edge.start]!.push(direction);
            directions[edge.end]!.push(direction > 0.0 ? direction - pi : direction + pi);
        }
    }

    let smallest = 2.0 * pi;
    for (const angles of directions) {
        angles.sort((a, b) => a - b);
        for (let j = 0; j < angles.length; ++j) {
            const next = j + 1 < angles.length ? angles[j + 1]! : angles[0]! + 2.0 * pi;
            smallest = JavaMath.min(smallest, next - angles[j]!);
        }
    }
    return JavaMath.toDegrees(smallest);
}

function checkCoverage(polygon: Polygon2D, triangulation: PolygonTriangulation, edges: EdgeSet, example: string): void {
    const box = PolygonMeasurer.boundingBox(polygon);
    const tolerance = AREA_TOLERANCE * box.width() * box.height();
    const expectedArea = PolygonMeasurer.area(polygon);
    let totalArea = 0.0;
    let areCounterclockwise = true;
    let areInside = true;
    for (let triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle) {
        const area = triangulation.computeSignedArea(triangle);
        const a = triangulation.getTriangleVertex(triangle, 0);
        const b = triangulation.getTriangleVertex(triangle, 1);
        const c = triangulation.getTriangleVertex(triangle, 2);
        totalArea += area;
        areCounterclockwise = areCounterclockwise && area > 0.0;
        // The centroid of a sliver may be rounded to the other side of an edge.
        areInside =
            areInside &&
            (area < tolerance || PolygonMeasurer.contains(polygon, (a.x + b.x + c.x) / 3.0, (a.y + b.y + c.y) / 3.0));
    }
    expect
        .soft(Math.abs(expectedArea - totalArea), example + ": the triangles do not cover the polygon area")
        .toBeLessThanOrEqual(tolerance);
    expect.soft(areCounterclockwise, example + ": there is a degenerate or inverted triangle").toBe(true);
    expect.soft(areInside, example + ": there is a triangle outside of the polygon").toBe(true);
    expect
        .soft(expectedArea <= tolerance || triangulation.getTriangleCount() > 0, example + ": there are no triangles")
        .toBe(true);
    expect.soft(edges.hasRepeatedEdges(), example + ": there are overlapping triangles").toBe(false);
}

function preservesInputVertices(polygon: Polygon2D, triangulation: PolygonTriangulation): boolean {
    let index = 0;
    for (const contour of polygon.loops) {
        for (const vertex of contour.vertices) {
            if (
                index >= triangulation.getVertexCount() ||
                triangulation.getVertex(index).x !== vertex.x ||
                triangulation.getVertex(index).y !== vertex.y
            ) {
                return false;
            }
            ++index;
        }
    }
    return index === triangulation.getInputVertexCount();
}

function checkTriangulation(polygon: Polygon2D, triangulation: PolygonTriangulation, example: string): void {
    expect
        .soft(preservesInputVertices(polygon, triangulation), example + ": the input vertices are not preserved")
        .toBe(true);
    checkCoverage(polygon, triangulation, new EdgeSet(triangulation), example);
}

// Angle at `a`, in degrees.
function angleAt(a: Vector2Dd, b: Vector2Dd, c: Vector2Dd): number {
    const u = b.subtract(a);
    const v = c.subtract(a);
    return JavaMath.toDegrees(Math.atan2(JavaMath.abs(u.x * v.y - u.y * v.x), u.x * v.x + u.y * v.y));
}

function smallestAngle(triangulation: PolygonTriangulation): number {
    let smallest = 180.0;
    for (let triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle) {
        for (let i = 0; i < 3; ++i) {
            smallest = JavaMath.min(
                smallest,
                angleAt(
                    triangulation.getTriangleVertex(triangle, i),
                    triangulation.getTriangleVertex(triangle, (i + 1) % 3),
                    triangulation.getTriangleVertex(triangle, (i + 2) % 3),
                ),
            );
        }
    }
    return smallest;
}

// The regularity of a triangle, 4 sqrt(3) area / (sum of squared edges), is 1 if it is equilateral,
// and 0 if it is degenerate.
function meanRegularity(triangulation: PolygonTriangulation): number {
    let sum = 0.0;
    for (let triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle) {
        let sumOfSquaredEdges = 0.0;
        for (let i = 0; i < 3; ++i) {
            const edge = triangulation
                .getTriangleVertex(triangle, (i + 1) % 3)
                .subtract(triangulation.getTriangleVertex(triangle, i));
            sumOfSquaredEdges += edge.x * edge.x + edge.y * edge.y;
        }
        sum += (4.0 * JavaMath.sqrt(3.0) * triangulation.computeSignedArea(triangle)) / sumOfSquaredEdges;
    }
    return sum / triangulation.getTriangleCount();
}

type TriangulationCheck = (polygon: Polygon2D, triangulation: PolygonTriangulation, example: string) => void;

function checkRefinement(polygon: Polygon2D, triangulation: PolygonTriangulation, example: string): void {
    const triangleArea = PolygonMeasurer.area(polygon) / RefinedTriangulator.DEFAULT_TRIANGLE_COUNT;
    const desiredEdgeLength = JavaMath.sqrt((4.0 * triangleArea) / JavaMath.sqrt(3.0));
    const edges = new EdgeSet(triangulation);
    let longestEdge = 0.0;
    for (let i = 0; i < edges.size(); ++i) {
        const start = triangulation.getVertex(edges.get(i).start);
        const end = triangulation.getVertex(edges.get(i).end);
        longestEdge = JavaMath.max(longestEdge, end.subtract(start).length());
    }
    expect
        .soft(longestEdge, example + ": there is an edge longer than requested")
        .toBeLessThanOrEqual(REFINED_MAXIMUM_EDGE * desiredEdgeLength * (1.0 + 1e-9));
    if (smallestBoundaryAngle(triangulation, edges) >= REFINED_SAFE_INPUT_ANGLE) {
        expect
            .soft(smallestAngle(triangulation), example + ": there is an angle below the guaranteed minimum")
            .toBeGreaterThanOrEqual(REFINED_MINIMUM_ANGLE);
    }
}

// Contour that crosses itself many times.
function addCrossings(polygon: Polygon2D): void {
    const vertices: readonly (readonly [number, number])[] = [
        [16.0, 13.0],
        [7.0, 6.0],
        [20.0, 16.0],
        [1.0, 20.0],
        [6.0, 19.0],
        [7.0, 15.0],
        [6.0, 19.0],
        [1.0, 1.0],
        [14.0, 7.0],
    ];
    for (const vertex of vertices) {
        polygon.addVertex(vertex[0], vertex[1]);
    }
}

// `check` is null if the algorithm does not have guarantees of its own.
async function checkExamples(
    triangulator: PolygonTriangulator,
    exclusions: readonly string[],
    check: TriangulationCheck | null,
): Promise<void> {
    const names = PolygonTestFiles.names();
    expect(names.length).toBeGreaterThanOrEqual(MINIMUM_NUMBER_OF_EXAMPLES);
    for (const name of names) {
        if (exclusions.includes(name)) {
            continue;
        }
        // The test runner needs an answer of this process at least once per minute
        await yieldToEventLoop();
        const polygon = new Polygon2D();
        expect(PolygonTestFiles.read(name, polygon), name).toBe(true);
        const triangulation = triangulator.triangulate(polygon);
        checkTriangulation(polygon, triangulation, name);
        if (check !== null && triangulation.getTriangleCount() > 0) {
            check(polygon, triangulation, name);
        }
    }
}

// For the algorithms that support any polygon.
async function checkAllPolygons(
    triangulator: PolygonTriangulator,
    check: TriangulationCheck | null = null,
): Promise<void> {
    await checkExamples(triangulator, [], check);

    const polygon = new Polygon2D();
    addCrossings(polygon);
    const triangulation = triangulator.triangulate(polygon);
    expect(triangulation.getTriangleCount(), "crossings").toBeGreaterThan(0);
    checkTriangulation(polygon, triangulation, "crossings");
    if (check !== null) {
        check(polygon, triangulation, "crossings");
    }
}

describe("PolygonTriangulatorTest", () => {
    it(
        "monotoneDecomposition",
        async () => {
            // 1. Arrange
            const exclusions = PolygonTestFiles.monotoneExclusions();

            // Assert
            expect(exclusions.length).toBeGreaterThan(0);

            // Action / Assert
            await checkExamples(
                new MonotoneDecompositionTriangulator(),
                exclusions,
                (_polygon, triangulation, example) => {
                    expect
                        .soft(triangulation.getVertexCount(), example + ": there are added vertices")
                        .toBe(triangulation.getInputVertexCount());
                },
            );
        },
        TIMEOUT_IN_MILLISECONDS,
    );

    it(
        "earClipping",
        async () => {
            // 1. Arrange
            const exclusions = PolygonTestFiles.monotoneExclusions();

            // Assert
            expect(exclusions.length).toBeGreaterThan(0);

            // Action / Assert
            await checkExamples(new EarClippingTriangulator(), exclusions, (_polygon, triangulation, example) => {
                expect
                    .soft(triangulation.getVertexCount(), example + ": there are added vertices")
                    .toBe(triangulation.getInputVertexCount());
            });
        },
        TIMEOUT_IN_MILLISECONDS,
    );

    it(
        "delaunay",
        async () => {
            // Action / Assert
            await checkAllPolygons(new DelaunayTriangulator());
        },
        TIMEOUT_IN_MILLISECONDS,
    );

    it(
        "conforming",
        async () => {
            // Action / Assert
            await checkAllPolygons(new ConformingTriangulator());
        },
        TIMEOUT_IN_MILLISECONDS,
    );

    it(
        "gabriel",
        async () => {
            // Action / Assert
            await checkAllPolygons(new GabrielTriangulator());
        },
        TIMEOUT_IN_MILLISECONDS,
    );

    it(
        "delaunayRefinement",
        async () => {
            // Action / Assert
            await checkAllPolygons(new RefinedTriangulator(), checkRefinement);
        },
        TIMEOUT_IN_MILLISECONDS,
    );

    it(
        "centroidalVoronoi",
        async () => {
            // Action / Assert
            await checkAllPolygons(new OptimizedTriangulator(), (_polygon, triangulation, example) => {
                expect
                    .soft(meanRegularity(triangulation), example + ": the triangles are not regular enough")
                    .toBeGreaterThanOrEqual(OPTIMIZED_MINIMUM_REGULARITY);
            });
        },
        TIMEOUT_IN_MILLISECONDS,
    );
});

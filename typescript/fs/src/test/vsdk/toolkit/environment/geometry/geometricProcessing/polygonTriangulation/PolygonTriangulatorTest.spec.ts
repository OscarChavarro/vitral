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
    TriangulationConstraints,
    Vector2Dd,
} from "@vitral/base";
import { TreeMap } from "@vitral/base/java/util/TreeMap";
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

const MINIMUM_NUMBER_OF_EXAMPLES = 99;

// Examples with constraints, from the example 87 on.
const MINIMUM_NUMBER_OF_CONSTRAINT_EXAMPLES = 13;

// Distance, relative to the size of the polygon, under which a point is on a segment.
const ON_SEGMENT_TOLERANCE = 1e-11;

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
            const direction = Math.atan2(vector.y(), vector.x());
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
            (area < tolerance ||
                PolygonMeasurer.contains(polygon, (a.x() + b.x() + c.x()) / 3.0, (a.y() + b.y() + c.y()) / 3.0));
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
    for (const contour of polygon.getLoops()) {
        for (const vertex of contour.getVertices()) {
            if (
                index >= triangulation.getVertexCount() ||
                triangulation.getVertex(index).x() !== vertex.getX() ||
                triangulation.getVertex(index).y() !== vertex.getY()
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
    return JavaMath.toDegrees(Math.atan2(JavaMath.abs(u.x() * v.y() - u.y() * v.x()), u.x() * v.x() + u.y() * v.y()));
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
            sumOfSquaredEdges += edge.x() * edge.x() + edge.y() * edge.y();
        }
        sum += (4.0 * JavaMath.sqrt(3.0) * triangulation.computeSignedArea(triangle)) / sumOfSquaredEdges;
    }
    return sum / triangulation.getTriangleCount();
}

type TriangulationCheck = (polygon: Polygon2D, triangulation: PolygonTriangulation, example: string) => void;

function checkLongestEdge(
    polygon: Polygon2D,
    triangulation: PolygonTriangulation,
    edges: EdgeSet,
    example: string,
): void {
    const triangleArea = PolygonMeasurer.area(polygon) / RefinedTriangulator.DEFAULT_TRIANGLE_COUNT;
    const desiredEdgeLength = JavaMath.sqrt((4.0 * triangleArea) / JavaMath.sqrt(3.0));
    let longestEdge = 0.0;
    for (let i = 0; i < edges.size(); ++i) {
        const start = triangulation.getVertex(edges.get(i).start);
        const end = triangulation.getVertex(edges.get(i).end);
        longestEdge = JavaMath.max(longestEdge, end.subtract(start).length());
    }
    expect
        .soft(longestEdge, example + ": there is an edge longer than requested")
        .toBeLessThanOrEqual(REFINED_MAXIMUM_EDGE * desiredEdgeLength * (1.0 + 1e-9));
}

function checkRefinement(polygon: Polygon2D, triangulation: PolygonTriangulation, example: string): void {
    const edges = new EdgeSet(triangulation);
    checkLongestEdge(polygon, triangulation, edges, example);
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

// Signed area of the parallelogram of a, b and c.
function cross(a: Vector2Dd, b: Vector2Dd, c: Vector2Dd): number {
    return (b.x() - a.x()) * (c.y() - a.y()) - (b.y() - a.y()) * (c.x() - a.x());
}

function isOnSegment(point: Vector2Dd, start: Vector2Dd, end: Vector2Dd, tolerance: number): boolean {
    const direction = end.subtract(start);
    const length = direction.length();
    if (length === 0.0) {
        return point.subtract(start).length() <= tolerance;
    }
    const offset = point.subtract(start);
    const along = (offset.x() * direction.x() + offset.y() * direction.y()) / length;
    return (
        JavaMath.abs(cross(start, end, point)) / length <= tolerance &&
        along >= -tolerance &&
        along <= length + tolerance
    );
}

function isOnBoundary(polygon: Polygon2D, point: Vector2Dd, tolerance: number): boolean {
    for (const contour of polygon.getLoops()) {
        const loop = contour.getVertices();
        for (let j = 0; j < loop.length; ++j) {
            const a = loop[j]!;
            const b = loop[(j + 1) % loop.length]!;
            if (isOnSegment(point, new Vector2Dd(a.getX(), a.getY()), new Vector2Dd(b.getX(), b.getY()), tolerance)) {
                return true;
            }
        }
    }
    return false;
}

function isInClosedDomain(polygon: Polygon2D, point: Vector2Dd, tolerance: number): boolean {
    return PolygonMeasurer.contains(polygon, point.x(), point.y()) || isOnBoundary(polygon, point, tolerance);
}

// Length of the parts of the segment in the polygon or on its boundary: the segment is cut where
// it crosses the edges of the polygon, and the middle of each part is tested.
function lengthInDomain(polygon: Polygon2D, start: Vector2Dd, end: Vector2Dd, tolerance: number): number {
    const cuts: number[] = [];
    cuts.push(0.0);
    cuts.push(1.0);
    for (const contour of polygon.getLoops()) {
        const loop = contour.getVertices();
        for (let j = 0; j < loop.length; ++j) {
            const a = new Vector2Dd(loop[j]!.getX(), loop[j]!.getY());
            const b = new Vector2Dd(loop[(j + 1) % loop.length]!.getX(), loop[(j + 1) % loop.length]!.getY());
            const denominator = cross(new Vector2Dd(), end.subtract(start), b.subtract(a));
            if (denominator !== 0.0) {
                const t = cross(new Vector2Dd(), a.subtract(start), b.subtract(a)) / denominator;
                if (t > 0.0 && t < 1.0) {
                    cuts.push(t);
                }
            }
        }
    }
    cuts.sort((a, b) => a - b);
    const length = end.subtract(start).length();
    let inside = 0.0;
    for (let i = 0; i + 1 < cuts.length; ++i) {
        const middle = (cuts[i]! + cuts[i + 1]!) / 2.0;
        const point = new Vector2Dd(
            start.x() + middle * (end.x() - start.x()),
            start.y() + middle * (end.y() - start.y()),
        );
        if (isInClosedDomain(polygon, point, tolerance)) {
            inside += (cuts[i + 1]! - cuts[i]!) * length;
        }
    }
    return inside;
}

// Whether the interiors of the segments cross at one point, clearly.
function doCross(a: Vector2Dd, b: Vector2Dd, p: Vector2Dd, q: Vector2Dd, tolerance: number): boolean {
    const abLength = b.subtract(a).length();
    const pqLength = q.subtract(p).length();
    const ap = cross(a, b, p) / abLength;
    const aq = cross(a, b, q) / abLength;
    const pa = cross(p, q, a) / pqLength;
    const pb = cross(p, q, b) / pqLength;
    return (
        ((ap > tolerance && aq < -tolerance) || (ap < -tolerance && aq > tolerance)) &&
        ((pa > tolerance && pb < -tolerance) || (pa < -tolerance && pb > tolerance))
    );
}

function checkConstraintVertex(
    polygon: Polygon2D,
    triangulation: PolygonTriangulation,
    position: Vector2Dd,
    vertex: number,
    tolerance: number,
    example: string,
): void {
    if (isInClosedDomain(polygon, position, tolerance)) {
        expect(vertex, example + ": a constraint vertex in the polygon has no index").toBeGreaterThanOrEqual(0);
        expect
            .soft(
                triangulation.getVertex(vertex).x() === position.x() &&
                    triangulation.getVertex(vertex).y() === position.y(),
                example + ": a constraint vertex has moved",
            )
            .toBe(true);
        let isUsed = false;
        for (let triangle = 0; triangle < triangulation.getTriangleCount() && !isUsed; ++triangle) {
            for (let corner = 0; corner < 3; ++corner) {
                isUsed = isUsed || triangulation.getTriangleVertexIndex(triangle, corner) === vertex;
            }
        }
        expect.soft(isUsed, example + ": a constraint vertex is not a vertex of the triangles").toBe(true);
    } else if (!isOnBoundary(polygon, position, 1e3 * tolerance)) {
        expect.soft(vertex, example + ": a constraint vertex outside of the polygon has an index").toBe(-1);
    }
}

function checkConstraints(
    polygon: Polygon2D,
    constraints: TriangulationConstraints,
    triangulation: PolygonTriangulation,
    example: string,
): void {
    const box = PolygonMeasurer.boundingBox(polygon);
    const tolerance = ON_SEGMENT_TOLERANCE * JavaMath.max(box.width(), box.height());

    for (let i = 0; i < constraints.getPointCount(); ++i) {
        checkConstraintVertex(
            polygon,
            triangulation,
            constraints.getPoint(i),
            triangulation.getPointVertexIndex(i),
            tolerance,
            example,
        );
    }
    for (let i = 0; i < constraints.getSegmentCount(); ++i) {
        for (let end = 0; end < 2; ++end) {
            checkConstraintVertex(
                polygon,
                triangulation,
                constraints.getSegmentVertex(i, end),
                triangulation.getSegmentVertexIndex(i, end),
                tolerance,
                example,
            );
        }
    }

    // Each edge, once, with the segment that it reports
    const edges = new TreeMap<TriangulationEdge, number>();
    for (let triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle) {
        for (let corner = 0; corner < 3; ++corner) {
            const a = triangulation.getTriangleVertexIndex(triangle, corner);
            const b = triangulation.getTriangleVertexIndex(triangle, (corner + 1) % 3);
            const segment = triangulation.getTriangleEdgeSegment(triangle, corner);
            edges.put(new TriangulationEdge(JavaMath.min(a, b), JavaMath.max(a, b)), segment);
            if (segment >= 0) {
                expect
                    .soft(
                        isOnSegment(
                            triangulation.getVertex(a),
                            constraints.getSegmentStart(segment),
                            constraints.getSegmentEnd(segment),
                            tolerance,
                        ) &&
                            isOnSegment(
                                triangulation.getVertex(b),
                                constraints.getSegmentStart(segment),
                                constraints.getSegmentEnd(segment),
                                tolerance,
                            ),
                        example + ": an edge is not on the segment that it reports",
                    )
                    .toBe(true);
            }
        }
    }

    for (let i = 0; i < constraints.getSegmentCount(); ++i) {
        const start = constraints.getSegmentStart(i);
        const end = constraints.getSegmentEnd(i);
        let covered = 0.0;
        const segments = edges.values();
        let k = 0;
        for (const edge of edges.keySet()) {
            const a = triangulation.getVertex(edge.start);
            const b = triangulation.getVertex(edge.end);
            const segment = segments[k++]!;
            if (segment >= 0 && isOnSegment(a, start, end, tolerance) && isOnSegment(b, start, end, tolerance)) {
                covered += b.subtract(a).length();
            }
        }
        expect
            .soft(
                Math.abs(lengthInDomain(polygon, start, end, tolerance) - covered),
                example + ": segment " + i + " is not covered by constrained edges",
            )
            .toBeLessThanOrEqual(1e3 * tolerance);

        if (start.x() === end.x() && start.y() === end.y()) {
            continue;
        }
        for (let triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle) {
            for (let corner = 0; corner < 3; ++corner) {
                expect
                    .soft(
                        doCross(
                            triangulation.getTriangleVertex(triangle, corner),
                            triangulation.getTriangleVertex(triangle, (corner + 1) % 3),
                            start,
                            end,
                            tolerance,
                        ),
                        example + ": triangle " + triangle + " crosses segment " + i,
                    )
                    .toBe(false);
            }
        }
    }
}

// The circle of each triangle does not have inside the opposite vertex of a neighbor, unless
// the edge between them is on the boundary or on a constraint.
function checkLocallyDelaunay(
    _polygon: Polygon2D,
    _constraints: TriangulationConstraints,
    triangulation: PolygonTriangulation,
    example: string,
): void {
    const opposite = new TreeMap<TriangulationEdge, number>();
    for (let triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle) {
        for (let corner = 0; corner < 3; ++corner) {
            opposite.put(
                new TriangulationEdge(
                    triangulation.getTriangleVertexIndex(triangle, corner),
                    triangulation.getTriangleVertexIndex(triangle, (corner + 1) % 3),
                ),
                triangulation.getTriangleVertexIndex(triangle, (corner + 2) % 3),
            );
        }
    }
    for (let triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle) {
        for (let corner = 0; corner < 3; ++corner) {
            if (
                triangulation.isTriangleEdgeOnBoundary(triangle, corner) ||
                triangulation.getTriangleEdgeSegment(triangle, corner) >= 0
            ) {
                continue;
            }
            const a = triangulation.getTriangleVertexIndex(triangle, corner);
            const b = triangulation.getTriangleVertexIndex(triangle, (corner + 1) % 3);
            const pa = triangulation.getVertex(a);
            const pb = triangulation.getVertex(b);
            const pc = triangulation.getVertex(triangulation.getTriangleVertexIndex(triangle, (corner + 2) % 3));
            const pd = triangulation.getVertex(opposite.get(new TriangulationEdge(b, a))!);
            // In-circle determinant, relative to the size of the triangles
            const adx = pa.x() - pd.x();
            const ady = pa.y() - pd.y();
            const bdx = pb.x() - pd.x();
            const bdy = pb.y() - pd.y();
            const cdx = pc.x() - pd.x();
            const cdy = pc.y() - pd.y();
            const determinant =
                (adx * adx + ady * ady) * (bdx * cdy - cdx * bdy) -
                (bdx * bdx + bdy * bdy) * (adx * cdy - cdx * ady) +
                (cdx * cdx + cdy * cdy) * (adx * bdy - bdx * ady);
            const scale = JavaMath.max(
                adx * adx + ady * ady,
                JavaMath.max(bdx * bdx + bdy * bdy, cdx * cdx + cdy * cdy),
            );
            expect
                .soft(determinant, example + ": edge of triangle " + triangle + " is not locally Delaunay")
                .toBeLessThanOrEqual(1e-9 * scale * scale);
        }
    }
}

// Smallest angle, in degrees, between edges on the boundary or on a constraint that share a vertex.
function smallestInputAngle(triangulation: PolygonTriangulation): number {
    const pi = Math.PI;
    const directions: number[][] = [];
    for (let i = 0; i < triangulation.getVertexCount(); ++i) {
        directions.push([]);
    }
    const edges = new TreeSet<TriangulationEdge>();
    for (let triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle) {
        for (let corner = 0; corner < 3; ++corner) {
            const a = triangulation.getTriangleVertexIndex(triangle, corner);
            const b = triangulation.getTriangleVertexIndex(triangle, (corner + 1) % 3);
            if (
                (triangulation.isTriangleEdgeOnBoundary(triangle, corner) ||
                    triangulation.getTriangleEdgeSegment(triangle, corner) >= 0) &&
                edges.add(new TriangulationEdge(JavaMath.min(a, b), JavaMath.max(a, b)))
            ) {
                const vector = triangulation.getVertex(b).subtract(triangulation.getVertex(a));
                const direction = Math.atan2(vector.y(), vector.x());
                directions[a]!.push(direction);
                directions[b]!.push(direction > 0.0 ? direction - pi : direction + pi);
            }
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

// The guarantees of the refinement, with the constraints as part of the input.
function checkConstrainedRefinement(
    polygon: Polygon2D,
    _constraints: TriangulationConstraints,
    triangulation: PolygonTriangulation,
    example: string,
): void {
    checkLongestEdge(polygon, triangulation, new EdgeSet(triangulation), example);
    if (smallestInputAngle(triangulation) >= REFINED_SAFE_INPUT_ANGLE) {
        expect
            .soft(smallestAngle(triangulation), example + ": there is an angle below the guaranteed minimum")
            .toBeGreaterThanOrEqual(REFINED_MINIMUM_ANGLE);
    }
}

// The constraint points are vertices of the result at their positions, that checkConstraints
// verifies: there is nothing else that may have moved.
type ConstrainedTriangulationCheck = (
    polygon: Polygon2D,
    constraints: TriangulationConstraints,
    triangulation: PolygonTriangulation,
    example: string,
) => void;

async function checkConstraintExamples(
    triangulator: PolygonTriangulator,
    method: string,
    check: ConstrainedTriangulationCheck | null = null,
): Promise<void> {
    const names = PolygonTestFiles.names();
    const exclusions = PolygonTestFiles.constraintExclusions(method);
    let constrained = 0;
    for (const name of names) {
        const polygon = new Polygon2D();
        const constraints = new TriangulationConstraints();
        expect(PolygonTestFiles.read(name, polygon, constraints), name).toBe(true);
        if (constraints.isEmpty()) {
            continue;
        }
        ++constrained;
        if (exclusions.includes(name)) {
            continue;
        }
        // The test runner needs an answer of this process at least once per minute
        await yieldToEventLoop();
        const triangulation = triangulator.triangulate(polygon, constraints);
        checkCoverage(polygon, triangulation, new EdgeSet(triangulation), name);
        checkConstraints(polygon, constraints, triangulation, name);
        if (check !== null) {
            check(polygon, constraints, triangulation, name);
        }
    }
    expect(constrained).toBeGreaterThanOrEqual(MINIMUM_NUMBER_OF_CONSTRAINT_EXAMPLES);
}

// Without constraints, both entry points give the same vertices and triangles.
async function checkEmptyConstraints(triangulator: PolygonTriangulator, exclusions: readonly string[]): Promise<void> {
    const names = PolygonTestFiles.names();
    for (const name of names) {
        if (exclusions.includes(name)) {
            continue;
        }
        // The test runner needs an answer of this process at least once per minute
        await yieldToEventLoop();
        const polygon = new Polygon2D();
        expect(PolygonTestFiles.read(name, polygon), name).toBe(true);
        const expected = triangulator.triangulate(polygon);
        const result = triangulator.triangulate(polygon, new TriangulationConstraints());
        expect(result.getVertexCount(), name).toBe(expected.getVertexCount());
        expect(result.getTriangleCount(), name).toBe(expected.getTriangleCount());
        for (let j = 0; j < expected.getVertexCount(); ++j) {
            expect
                .soft(
                    expected.getVertex(j).x() === result.getVertex(j).x() &&
                        expected.getVertex(j).y() === result.getVertex(j).y(),
                    name,
                )
                .toBe(true);
        }
        for (let j = 0; j < expected.getTriangleCount(); ++j) {
            for (let corner = 0; corner < 3; ++corner) {
                expect
                    .soft(result.getTriangleVertexIndex(j, corner), name)
                    .toBe(expected.getTriangleVertexIndex(j, corner));
            }
        }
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

    it(
        "monotoneDecompositionWithConstraints",
        async () => {
            // Action / Assert
            await checkConstraintExamples(new MonotoneDecompositionTriangulator(), "monotone");
            await checkEmptyConstraints(new MonotoneDecompositionTriangulator(), PolygonTestFiles.monotoneExclusions());
        },
        TIMEOUT_IN_MILLISECONDS,
    );

    it(
        "earClippingWithConstraints",
        async () => {
            // Action / Assert
            await checkConstraintExamples(new EarClippingTriangulator(), "earclipping");
            await checkEmptyConstraints(new EarClippingTriangulator(), PolygonTestFiles.monotoneExclusions());
        },
        TIMEOUT_IN_MILLISECONDS,
    );

    it(
        "delaunayWithConstraints",
        async () => {
            // Action / Assert
            await checkConstraintExamples(new DelaunayTriangulator(), "delaunay", checkLocallyDelaunay);
            await checkEmptyConstraints(new DelaunayTriangulator(), []);
        },
        TIMEOUT_IN_MILLISECONDS,
    );

    it(
        "conformingWithConstraints",
        async () => {
            // Action / Assert
            await checkConstraintExamples(new ConformingTriangulator(), "conforming");
            await checkEmptyConstraints(new ConformingTriangulator(), []);
        },
        TIMEOUT_IN_MILLISECONDS,
    );

    it(
        "gabrielWithConstraints",
        async () => {
            // Action / Assert
            await checkConstraintExamples(new GabrielTriangulator(), "gabriel");
            await checkEmptyConstraints(new GabrielTriangulator(), []);
        },
        TIMEOUT_IN_MILLISECONDS,
    );

    it(
        "delaunayRefinementWithConstraints",
        async () => {
            // Action / Assert
            await checkConstraintExamples(new RefinedTriangulator(), "refined", checkConstrainedRefinement);
            await checkEmptyConstraints(new RefinedTriangulator(), []);
        },
        TIMEOUT_IN_MILLISECONDS,
    );

    it(
        "centroidalVoronoiWithConstraints",
        async () => {
            // Action / Assert
            await checkConstraintExamples(new OptimizedTriangulator(), "optimized");
            await checkEmptyConstraints(new OptimizedTriangulator(), []);
        },
        TIMEOUT_IN_MILLISECONDS,
    );
});

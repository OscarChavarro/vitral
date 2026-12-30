import { Vector2Dd } from "../../../../mathCore/linealAlgebra/Vector2Dd.js";

/**
Segments and points that must be edges and vertices of a triangulation, in the
coordinates of the polygon. They do not change its interior: the parts of a
segment, and the points, that lie outside of the polygon are ignored, and a
closed loop of segments does not make a hole. Segments that cross each other,
or cross the boundary, get a vertex where they do. A zero-length segment is a
point.
*/
export class TriangulationConstraints {
    private readonly segmentStarts: Vector2Dd[] = [];
    private readonly segmentEnds: Vector2Dd[] = [];
    private readonly points: Vector2Dd[] = [];

    /** Returns the index of the new segment. */
    public addSegment(x0: number, y0: number, x1: number, y1: number): number {
        this.segmentStarts.push(new Vector2Dd(x0, y0));
        this.segmentEnds.push(new Vector2Dd(x1, y1));
        return this.segmentStarts.length - 1;
    }

    /** Returns the index of the new point. */
    public addPoint(x: number, y: number): number {
        this.points.push(new Vector2Dd(x, y));
        return this.points.length - 1;
    }

    /** Whether there are no segments and no points. */
    public isEmpty(): boolean {
        return this.segmentStarts.length === 0 && this.points.length === 0;
    }

    public getSegmentCount(): number {
        return this.segmentStarts.length;
    }

    public getSegmentStart(segmentIndex: number): Vector2Dd {
        return this.segmentStarts[segmentIndex]!;
    }

    public getSegmentEnd(segmentIndex: number): Vector2Dd {
        return this.segmentEnds[segmentIndex]!;
    }

    /** The end is 0 for the start of the segment, and 1 for its end. */
    public getSegmentVertex(segmentIndex: number, end: number): Vector2Dd {
        return end === 0 ? this.segmentStarts[segmentIndex]! : this.segmentEnds[segmentIndex]!;
    }

    public getPointCount(): number {
        return this.points.length;
    }

    public getPoint(pointIndex: number): Vector2Dd {
        return this.points[pointIndex]!;
    }
}

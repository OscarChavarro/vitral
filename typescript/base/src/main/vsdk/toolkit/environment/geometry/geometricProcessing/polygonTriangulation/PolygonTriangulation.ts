import { Vector2Dd } from "../../../../mathCore/linealAlgebra/Vector2Dd.js";
import type { Polygon2D } from "../../surface/polygon/Polygon2D.js";

/**
Triangles that cover the interior of a polygon. The vertices of the polygon
come first, loop by loop, so that their indices are the ones of the polygon.
When there are constraints (see `TriangulationConstraints`), the ends of their
segments and their points that lie in the polygon, or on its boundary, follow
them, in that order. The vertices that the triangulation method adds, if any,
come last. A vertex at the position of an earlier one takes its index.
*/
export class PolygonTriangulation {
    private readonly vertices: Vector2Dd[] = [];
    private readonly inputVertexCount: number;
    private constraintVertexCount: number = 0;

    /** Three vertices per triangle. */
    private readonly triangleIndices: number[] = [];

    /** Two per segment, and one per point: -1 for the ones outside of the polygon. */
    private readonly segmentVertexIndices: number[] = [];
    private readonly pointVertexIndices: number[] = [];

    /** One per corner of each triangle, for the edge that starts at it. */
    private readonly triangleEdgeSegments: number[] = [];
    private readonly triangleEdgeBoundaries: boolean[] = [];

    /** It has the vertices of the polygon, and no triangles. */
    public constructor(polygon: Polygon2D) {
        for (const loop of polygon.getLoops()) {
            for (const vertex of loop.getVertices()) {
                this.vertices.push(new Vector2Dd(vertex.getX(), vertex.getY()));
            }
        }
        this.inputVertexCount = this.vertices.length;
    }

    /** Returns the index of the new vertex. */
    public addVertex(vertex: Vector2Dd): number {
        this.vertices.push(new Vector2Dd(vertex));
        return this.vertices.length - 1;
    }

    /** The vertices must be counterclockwise in a y-up coordinate system. */
    public addTriangle(vertexIndex0: number, vertexIndex1: number, vertexIndex2: number): void {
        this.triangleIndices.push(vertexIndex0);
        this.triangleIndices.push(vertexIndex1);
        this.triangleIndices.push(vertexIndex2);
        for (let i = 0; i < 3; ++i) {
            this.triangleEdgeSegments.push(-1);
            this.triangleEdgeBoundaries.push(false);
        }
    }

    /** Gives room for the vertex indices of the constraints, all -1. */
    public setConstraintCounts(segmentCount: number, pointCount: number): void {
        this.segmentVertexIndices.length = 0;
        this.pointVertexIndices.length = 0;
        for (let i = 0; i < 2 * segmentCount; ++i) {
            this.segmentVertexIndices.push(-1);
        }
        for (let i = 0; i < pointCount; ++i) {
            this.pointVertexIndices.push(-1);
        }
    }

    /** The vertices of the constraints are the last ones added before calling it. */
    public setConstraintVertexCount(count: number): void {
        this.constraintVertexCount = count;
    }

    public setSegmentVertexIndex(segmentIndex: number, end: number, vertexIndex: number): void {
        this.segmentVertexIndices[2 * segmentIndex + end] = vertexIndex;
    }

    public setPointVertexIndex(pointIndex: number, vertexIndex: number): void {
        this.pointVertexIndices[pointIndex] = vertexIndex;
    }

    public setTriangleEdgeSegment(triangleIndex: number, corner: number, segmentIndex: number): void {
        this.triangleEdgeSegments[3 * triangleIndex + corner] = segmentIndex;
    }

    public setTriangleEdgeOnBoundary(triangleIndex: number, corner: number, isOnBoundary: boolean): void {
        this.triangleEdgeBoundaries[3 * triangleIndex + corner] = isOnBoundary;
    }

    /** Number of vertices of the polygon. */
    public getInputVertexCount(): number {
        return this.inputVertexCount;
    }

    /** Number of vertices of the constraints, that follow the ones of the polygon. */
    public getConstraintVertexCount(): number {
        return this.constraintVertexCount;
    }

    public getVertexCount(): number {
        return this.vertices.length;
    }

    public getTriangleCount(): number {
        return this.triangleIndices.length / 3;
    }

    public getVertex(vertexIndex: number): Vector2Dd {
        return this.vertices[vertexIndex]!;
    }

    /** The corner is 0, 1 or 2. */
    public getTriangleVertexIndex(triangleIndex: number, corner: number): number {
        return this.triangleIndices[3 * triangleIndex + corner]!;
    }

    public getTriangleVertex(triangleIndex: number, corner: number): Vector2Dd {
        return this.vertices[this.getTriangleVertexIndex(triangleIndex, corner)]!;
    }

    /** Positive for counterclockwise triangles. */
    public computeSignedArea(triangleIndex: number): number {
        const a = this.getTriangleVertex(triangleIndex, 0);
        const b = this.getTriangleVertex(triangleIndex, 1);
        const c = this.getTriangleVertex(triangleIndex, 2);
        return ((b.x() - a.x()) * (c.y() - a.y()) - (b.y() - a.y()) * (c.x() - a.x())) / 2.0;
    }

    /**
    Vertex at an end (0 for the start, 1 for the end) of a constraint segment,
    or -1 if it lies outside of the polygon.
    */
    public getSegmentVertexIndex(segmentIndex: number, end: number): number {
        return this.segmentVertexIndices[2 * segmentIndex + end]!;
    }

    /** Vertex of a constraint point, or -1 if it lies outside of the polygon. */
    public getPointVertexIndex(pointIndex: number): number {
        return this.pointVertexIndices[pointIndex]!;
    }

    /**
    Whether the edge from the corner to the next one (corner + 1, modulo 3) is
    on the boundary of the triangulated region: it is the side of only one
    triangle.
    */
    public isTriangleEdgeOnBoundary(triangleIndex: number, corner: number): boolean {
        return this.triangleEdgeBoundaries[3 * triangleIndex + corner]!;
    }

    /**
    Constraint segment on which the edge from the corner to the next one lies,
    the lowest one when several overlap there, or -1.
    */
    public getTriangleEdgeSegment(triangleIndex: number, corner: number): number {
        return this.triangleEdgeSegments[3 * triangleIndex + corner]!;
    }
}

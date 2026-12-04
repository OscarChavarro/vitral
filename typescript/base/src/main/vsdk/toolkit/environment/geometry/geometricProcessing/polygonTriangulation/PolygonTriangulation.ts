import { Vector2Dd } from "../../../../common/linealAlgebra/Vector2Dd.js";
import type { Polygon2D } from "../../surface/polygon/Polygon2D.js";

/**
Triangles that cover the interior of a polygon. The vertices of the polygon
come first, loop by loop, so that their indices are the ones of the polygon. The
vertices that the triangulation method adds, if any, follow them.
*/
export class PolygonTriangulation {
    private readonly vertices: Vector2Dd[] = [];
    private readonly inputVertexCount: number;

    /** Three vertices per triangle. */
    private readonly triangleIndices: number[] = [];

    /** It has the vertices of the polygon, and no triangles. */
    public constructor(polygon: Polygon2D) {
        for (const loop of polygon.loops) {
            for (const vertex of loop.vertices) {
                this.vertices.push(new Vector2Dd(vertex.x, vertex.y));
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
    }

    public getInputVertexCount(): number {
        return this.inputVertexCount;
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
        return ((b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x)) / 2.0;
    }
}

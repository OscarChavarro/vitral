import { Polygon2D } from "../../../surface/polygon/Polygon2D.js";
import { PolygonTriangulation } from "../PolygonTriangulation.js";
import type { PolygonTriangulator } from "../PolygonTriangulator.js";
import { _Construct } from "./_Construct.js";
import { _ContourAwarePolygonTriangulator } from "./_ContourAwarePolygonTriangulator.js";
import { _Monotone } from "./_Monotone.js";
import { _RandomSegmentOrder } from "./_RandomSegmentOrder.js";
import { _SegmentTableBuilder } from "./_SegmentTableBuilder.js";

/**
Seidel's monotone decomposition. It does not add vertices. The contours of the
polygon must not cross, overlap or touch each other, or themselves.
*/
export class MonotoneDecompositionTriangulator implements PolygonTriangulator {
    private triangulatePolygon(input: Polygon2D): PolygonTriangulation {
        const triangles: MonotoneDecompositionTriangulator.Triangle[] = [];
        const triangleCount = this.triangulate(input, triangles);

        const triangulation = new PolygonTriangulation(input);
        for (let i = 0; i < triangleCount; ++i) {
            const triangle = triangles[i]!;
            triangulation.addTriangle(triangle.point0, triangle.point1, triangle.point2);
        }
        return triangulation;
    }

    private stage1PrepareAndOrder(input: Polygon2D, numVertices: number[]): void {
        if (input.loops.length <= 0) {
            throw new Error("Polygon input must contain at least one contour");
        }

        const contourSizes: number[] = [];
        const vertices: number[] = [];
        for (const contour of input.loops) {
            const pointCount = contour.vertices.length;
            if (pointCount <= 0) continue;
            contourSizes.push(pointCount);
            for (const vertex of contour.vertices) {
                vertices.push(vertex.x);
                vertices.push(vertex.y);
            }
        }

        if (contourSizes.length === 0 || vertices.length === 0) {
            throw new Error("Polygon input must contain at least one vertex");
        }

        const pointPairs = vertices.length / 2;
        const vertexArray = new Float64Array(vertices);
        const contourArray = new Int32Array(contourSizes);
        numVertices[0] = _SegmentTableBuilder.prepareSegments(
            vertexArray,
            pointPairs,
            contourArray,
            contourArray.length,
        );
    }

    private stage2BootStrap(numVertices: number): void {
        for (let i = 1; i <= numVertices; ++i) {
            _Construct.setSegmentInserted(i, false);
        }
        _RandomSegmentOrder.generateRandomOrdering(numVertices);
    }

    private stage3IncrementalBatchedInsertion(numVertices: number): void {
        _Construct.constructTrapezoids(numVertices);
    }

    private stage4FinalizeAndExtractTriangles(
        numVertices: number,
        out: MonotoneDecompositionTriangulator.Triangle[],
    ): number {
        const op = Array.from({ length: _Construct.SEGMENT_SIZE }, () => [0, 0, 0]);
        const nmonpoly = _Monotone.monotonateTrapezoids(numVertices);
        const ntriangles = _Monotone.triangulateMonotonePolygons(numVertices, nmonpoly, op);

        out.length = 0;
        for (let i = 0; i < ntriangles; ++i) {
            out.push(new MonotoneDecompositionTriangulator.Triangle(op[i]![0]! - 1, op[i]![1]! - 1, op[i]![2]! - 1));
        }

        return ntriangles;
    }

    public triangulate(input: Polygon2D): PolygonTriangulation;
    public triangulate(input: Polygon2D, triangles: MonotoneDecompositionTriangulator.Triangle[]): number;
    public triangulate(
        input: Polygon2D,
        triangles?: MonotoneDecompositionTriangulator.Triangle[],
    ): PolygonTriangulation | number {
        if (triangles === undefined) {
            return this.triangulatePolygon(input);
        }

        const contourAwareTriangles = _ContourAwarePolygonTriangulator.triangulate(input, triangles);
        if (contourAwareTriangles >= 0) {
            return contourAwareTriangles;
        }

        const numVertices = [0];
        this.stage1PrepareAndOrder(input, numVertices);
        this.stage2BootStrap(numVertices[0]!);
        this.stage3IncrementalBatchedInsertion(numVertices[0]!);
        return this.stage4FinalizeAndExtractTriangles(numVertices[0]!, triangles);
    }
}

export namespace MonotoneDecompositionTriangulator {
    export class Triangle {
        public constructor(
            public readonly point0: number,
            public readonly point1: number,
            public readonly point2: number,
        ) {}
    }
}

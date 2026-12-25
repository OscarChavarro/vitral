import { VSDKFatalException } from "../../../../../common/VSDKFatalException.js";
import { Polygon2D } from "../../../surface/polygon/Polygon2D.js";
import { PolygonTriangulation } from "../PolygonTriangulation.js";
import type { PolygonTriangulator } from "../PolygonTriangulator.js";
import { TriangulationConstraints } from "../TriangulationConstraints.js";
import { _ConstrainedFaceTriangulator } from "../basicTriangulationRoutines/_ConstrainedFaceTriangulator.js";
import { _TriangulationBuilder } from "../basicTriangulationRoutines/_TriangulationBuilder.js";
import type { _FilledRegion } from "../basicTriangulationRoutines/contourHierarchy/_FilledRegion.js";
import { _FilledRegionFinder } from "../basicTriangulationRoutines/contourHierarchy/_FilledRegionFinder.js";
import { _Construct } from "./_Construct.js";
import { _Monotone } from "./_Monotone.js";
import { _RandomSegmentOrder } from "./_RandomSegmentOrder.js";
import { _SegmentTableBuilder } from "./_SegmentTableBuilder.js";

/**
Seidel's algorithm [SEID1991]: divides the polygon in trapezoids, joins them in
monotone polygons, and triangulates each one of them. It does not add vertices.
The contours of the polygon must not cross, overlap or touch each other, or
themselves: a VSDKFatalException is thrown if that does not allow to finish, but
not all the invalid polygons are detected.

With n vertices and k contours the expected time is O(n log* n + k log n), the one of
the theorem 3 of [SEID1991].3. The order of the vertices and the decisions on points
and segments are exact.
*/
export class MonotoneDecompositionTriangulator implements PolygonTriangulator {
    /// BORROW: `inputRef`: valid during the call
    private triangulatePolygon(inputRef: Polygon2D): PolygonTriangulation {
        const triangles: MonotoneDecompositionTriangulator.Triangle[] = [];
        const triangleCount = this.triangulate(inputRef, triangles);

        const triangulation = new PolygonTriangulation(inputRef);
        for (let i = 0; i < triangleCount; ++i) {
            const triangle = triangles[i]!;
            triangulation.addTriangle(triangle.getPoint0(), triangle.getPoint1(), triangle.getPoint2());
        }
        _TriangulationBuilder.markEdges(triangulation, []);
        return triangulation;
    }

    /**
    @param originalIndices receives the index in the input polygon of each
    vertex of the region
    @returns number of vertices of the region
    */
    private stage1PrepareAndOrder(region: _FilledRegion, originalIndices: number[]): number {
        const contourSizes: number[] = [];
        const vertices: number[] = [];
        for (const contour of [region.getOuter(), ...region.getHoles()]) {
            contourSizes.push(contour.length);
            for (const vertex of contour) {
                originalIndices.push(vertex.getOriginalIndex());
                vertices.push(vertex.getX());
                vertices.push(vertex.getY());
            }
        }

        return _SegmentTableBuilder.prepareSegments(
            new Float64Array(vertices),
            originalIndices.length,
            new Int32Array(contourSizes),
            contourSizes.length,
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
        originalIndices: number[],
        out: MonotoneDecompositionTriangulator.Triangle[],
    ): void {
        const regionTriangles: number[][] = [];
        const nmonpoly = _Monotone.monotonateTrapezoids(numVertices);
        _Monotone.triangulateMonotonePolygons(numVertices, nmonpoly, regionTriangles);

        for (const triangle of regionTriangles) {
            // The Seidel decomposition numbers the vertices of the region from 1
            out.push(
                new MonotoneDecompositionTriangulator.Triangle(
                    originalIndices[triangle[0]! - 1]!,
                    originalIndices[triangle[1]! - 1]!,
                    originalIndices[triangle[2]! - 1]!,
                ),
            );
        }
    }

    public triangulate(input: Polygon2D): PolygonTriangulation;
    /**
    The interior is divided in faces along the segments, and each face is
    triangulated. Parts of segments that do not separate two faces, and points
    inside of a face, are ignored.
    */
    public triangulate(input: Polygon2D, constraints: TriangulationConstraints): PolygonTriangulation;
    /**
    @param triangles receives the result, instead of its previous content
    @returns number of triangles
    */
    public triangulate(input: Polygon2D, triangles: MonotoneDecompositionTriangulator.Triangle[]): number;
    public triangulate(
        input: Polygon2D,
        triangles?: MonotoneDecompositionTriangulator.Triangle[] | TriangulationConstraints,
    ): PolygonTriangulation | number {
        if (triangles === undefined) {
            return this.triangulatePolygon(input);
        }
        if (triangles instanceof TriangulationConstraints) {
            if (triangles.isEmpty()) {
                return this.triangulatePolygon(input);
            }
            return _ConstrainedFaceTriangulator.triangulate(this, input, triangles);
        }

        triangles.length = 0;
        for (const region of _FilledRegionFinder.find(input)) {
            const originalIndices: number[] = [];
            const previousCount = triangles.length;
            const numVertices = this.stage1PrepareAndOrder(region, originalIndices);
            this.stage2BootStrap(numVertices);
            this.stage3IncrementalBatchedInsertion(numVertices);
            this.stage4FinalizeAndExtractTriangles(numVertices, originalIndices, triangles);
            if (triangles.length - previousCount !== numVertices + 2 * region.getHoles().length - 2) {
                throw new VSDKFatalException(_Construct.INVALID_CONTOURS);
            }
        }
        return triangles.length;
    }
}

export namespace MonotoneDecompositionTriangulator {
    export class Triangle {
        public constructor(
            private readonly point0: number,
            private readonly point1: number,
            private readonly point2: number,
        ) {}

        public getPoint0(): number {
            return this.point0;
        }

        public getPoint1(): number {
            return this.point1;
        }

        public getPoint2(): number {
            return this.point2;
        }
    }
}

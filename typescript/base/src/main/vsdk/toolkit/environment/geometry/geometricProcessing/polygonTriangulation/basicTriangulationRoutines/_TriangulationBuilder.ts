import { Math } from "../../../../../../../java/lang/Math.js";
import { TreeMap } from "../../../../../../../java/util/TreeMap.js";
import type { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import type { Polygon2D } from "../../../surface/polygon/Polygon2D.js";
import { PolygonTriangulation } from "../PolygonTriangulation.js";
import type { TriangulationConstraints } from "../TriangulationConstraints.js";
import type { _ConstraintArrangement } from "./_ConstraintArrangement.js";
import type { _ConstraintPiece } from "./_ConstraintPiece.js";
import { _PlanarPointKey } from "./_PlanarPointKey.js";

/**
Builds a `PolygonTriangulation` from triangles given by the positions of their vertices: the
vertices of the polygon and the ones of the constraints come first, and a vertex at the position
of an earlier one takes its index.
*/
export class _TriangulationBuilder {
    private readonly result: PolygonTriangulation;
    private readonly indices: TreeMap<_PlanarPointKey, number> = new TreeMap();

    /** For each triangle, the edges that may be on a segment: bit i for the edge from corner i. */
    private readonly candidateEdges: number[] = [];

    /** Relative distance from a point to a piece under which the point is on it. */
    private static readonly PIECE_TOLERANCE: number = 1.0e-12;

    public constructor(polygon: Polygon2D, constraints: TriangulationConstraints, arrangement: _ConstraintArrangement) {
        this.result = new PolygonTriangulation(polygon);
        for (let i = 0; i < this.result.getVertexCount(); ++i) {
            const vertex = this.result.getVertex(i);
            this.indices.putIfAbsent(new _PlanarPointKey(vertex.x(), vertex.y()), i);
        }
        const firstConstraintVertex = this.result.getVertexCount();
        this.result.setConstraintCounts(constraints.getSegmentCount(), constraints.getPointCount());
        for (let i = 0; i < constraints.getSegmentCount(); ++i) {
            for (let end = 0; end < 2; ++end) {
                if (arrangement.isSegmentVertexInDomain(i, end)) {
                    this.result.setSegmentVertexIndex(i, end, this.indexOf(constraints.getSegmentVertex(i, end)));
                }
            }
        }
        for (let i = 0; i < constraints.getPointCount(); ++i) {
            if (arrangement.isPointInDomain(i)) {
                this.result.setPointVertexIndex(i, this.indexOf(constraints.getPoint(i)));
            }
        }
        this.result.setConstraintVertexCount(this.result.getVertexCount() - firstConstraintVertex);
    }

    /** Index of the vertex at the position, which is added if there is not one yet. */
    public indexOf(position: Vector2Dd): number {
        const nextIndex = this.result.getVertexCount();
        const index = this.indices.putIfAbsent(new _PlanarPointKey(position.x(), position.y()), nextIndex) ?? nextIndex;
        if (index === nextIndex) {
            this.result.addVertex(position);
        }
        return index;
    }

    /**
    The vertices must be counterclockwise. Only the edges of the mask may be on a segment: bit i
    for the edge from corner i. Without a mask, any of its edges may be on a segment.
    */
    public addTriangle(a: Vector2Dd, b: Vector2Dd, c: Vector2Dd, candidateEdgeMask = 7): void {
        const indexA = this.indexOf(a);
        const indexB = this.indexOf(b);
        const indexC = this.indexOf(c);
        this.result.addTriangle(indexA, indexB, indexC);
        this.candidateEdges.push(candidateEdgeMask);
    }

    /** The result, with the edges on the boundary and on the pieces marked. */
    public build(pieces: readonly _ConstraintPiece[]): PolygonTriangulation {
        _TriangulationBuilder.markEdges(this.result, pieces, this.candidateEdges);
        return this.result;
    }

    private static isOnPiece(point: Vector2Dd, piece: _ConstraintPiece): boolean {
        const start = piece.getStart();
        const end = piece.getEnd();
        if ((point.x() === start.x() && point.y() === start.y()) || (point.x() === end.x() && point.y() === end.y())) {
            return true;
        }
        const dx = end.x() - start.x();
        const dy = end.y() - start.y();
        const length = Math.sqrt(dx * dx + dy * dy);
        if (length === 0.0) {
            return false;
        }
        const magnitude = Math.max(
            Math.max(Math.abs(start.x()), Math.abs(start.y())),
            Math.max(Math.abs(end.x()), Math.abs(end.y())),
        );
        const tolerance = _TriangulationBuilder.PIECE_TOLERANCE * (length + magnitude);
        const px = point.x() - start.x();
        const py = point.y() - start.y();
        const along = (px * dx + py * dy) / length;
        const across = (dx * py - dy * px) / length;
        return Math.abs(across) <= tolerance && along >= -tolerance && along <= length + tolerance;
    }

    /**
    Marks the triangle edges on the boundary (the ones of only one triangle), and the ones whose
    vertices are on a piece, with its segment. Without candidate edges, all the edges are
    candidates: bit i of each triangle for the edge from corner i.
    */
    public static markEdges(
        triangulation: PolygonTriangulation,
        pieces: readonly _ConstraintPiece[],
        candidateEdges: readonly number[] | null = null,
    ): void {
        // Directed edges, as start * vertexCount + end. Only their presence matters: a hash set
        // instead of the TreeSet of the other ports, whose emulation inserts in linear time.
        const vertexCount = triangulation.getVertexCount();
        const edges = new Set<number>();
        for (let triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle) {
            for (let corner = 0; corner < 3; ++corner) {
                edges.add(
                    triangulation.getTriangleVertexIndex(triangle, corner) * vertexCount +
                        triangulation.getTriangleVertexIndex(triangle, (corner + 1) % 3),
                );
            }
        }
        for (let triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle) {
            for (let corner = 0; corner < 3; ++corner) {
                const start = triangulation.getTriangleVertexIndex(triangle, corner);
                const end = triangulation.getTriangleVertexIndex(triangle, (corner + 1) % 3);
                triangulation.setTriangleEdgeOnBoundary(triangle, corner, !edges.has(end * vertexCount + start));
                let segment = -1;
                const isCandidate = ((candidateEdges === null ? 7 : candidateEdges[triangle]!) & (1 << corner)) !== 0;
                for (let i = 0; isCandidate && i < pieces.length; ++i) {
                    const piece = pieces[i]!;
                    if (
                        (segment < 0 || piece.getSegment() < segment) &&
                        _TriangulationBuilder.isOnPiece(triangulation.getVertex(start), piece) &&
                        _TriangulationBuilder.isOnPiece(triangulation.getVertex(end), piece)
                    ) {
                        segment = piece.getSegment();
                    }
                }
                triangulation.setTriangleEdgeSegment(triangle, corner, segment);
            }
        }
    }
}

import { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import type { Polygon2D } from "../../../surface/polygon/Polygon2D.js";
import type { TriangulationConstraints } from "../TriangulationConstraints.js";
import { _BoundaryEdge } from "./_BoundaryEdge.js";
import { _ConstraintPiece } from "./_ConstraintPiece.js";
import { _InteriorConstraints } from "./_InteriorConstraints.js";
import { _ConstrainedTriangulationPlus2 } from "./constrainedDelaunay/_ConstrainedTriangulationPlus2.js";
import type { _DelaunayMeshFaceBase2 } from "./constrainedDelaunay/_DelaunayMeshFaceBase2.js";
import type { _DelaunayMeshVertexBase2 } from "./constrainedDelaunay/_DelaunayMeshVertexBase2.js";
import { _MarkDomainInTriangulation } from "./constrainedDelaunay/_MarkDomainInTriangulation.js";
import { _HandleMap } from "./triangulationDataStructure/_HandleMap.js";
import { _HandlePair } from "./triangulationDataStructure/_HandlePair.js";
import { _TriangulationCwCcw2 } from "./triangulationDataStructure/_TriangulationCwCcw2.js";

/** Keeps, for every edge, the number of contour edges that overlap on it, and the lowest segment. */
type Arrangement = _ConstrainedTriangulationPlus2;
type Face = _DelaunayMeshFaceBase2;
type Vertex = _DelaunayMeshVertexBase2;
type Edge = _HandlePair<Face, number>;

const ccw = _TriangulationCwCcw2.ccw;
const cw = _TriangulationCwCcw2.cw;

/** An edge covered by an odd number of contour edges separates the interior from the exterior. */
class OddCoverBorder {
    private readonly arrangement: Arrangement;

    public constructor(arrangement: Arrangement) {
        this.arrangement = arrangement;
    }

    public isBorder(edge: Edge): boolean {
        if (!this.arrangement.isConstrained(edge)) {
            return false;
        }
        const a = edge.getFirst()!.vertex(ccw(edge.getSecond()!));
        const b = edge.getFirst()!.vertex(cw(edge.getSecond()!));
        return this.arrangement.numberOfEnclosingConstraints(a, b) % 2 === 1;
    }

    public segmentOf(edge: Edge): number {
        if (!this.arrangement.isConstrained(edge)) {
            return -1;
        }
        const a = edge.getFirst()!.vertex(ccw(edge.getSecond()!));
        const b = edge.getFirst()!.vertex(cw(edge.getSecond()!));
        return this.arrangement.lowestEnclosingSegment(a, b);
    }

    /** Borders and segments divide the interior in faces. */
    public isSeparator(edge: Edge): boolean {
        return this.isBorder(edge) || this.segmentOf(edge) >= 0;
    }
}

/**
Arrangement of the contours of a polygon and of its constraints: the boundary of the interior
(even-odd rule), the parts of the segments that lie in it, and the faces in which they divide
it. It is what `_BoundaryExtractor` does without constraints, which are not counted: they do
not change the interior.
*/
export class _ConstraintArrangement {
    private readonly boundary: _BoundaryEdge[] = [];
    private readonly pieces: _ConstraintPiece[] = [];
    private readonly interiorEdges: _BoundaryEdge[] = [];
    private readonly interiorPoints: Vector2Dd[] = [];
    private readonly segmentVerticesInDomain: boolean[] = [];
    private readonly pointsInDomain: boolean[] = [];

    // Faces, as their loops one after the other: the vertices of a loop end at its entry of
    // loopEnds, and the loops of a face at its entry of faceEnds.
    private readonly loopVertices: Vector2Dd[] = [];
    private readonly loopEnds: number[] = [];
    private readonly faceEnds: number[] = [];

    private static insertContours(polygon: Polygon2D, arrangement: Arrangement): void {
        /// BORROW: element of `polygon.getLoops()`; valid in this function
        for (const contourRef of polygon.getLoops()) {
            const loop = contourRef.getVertices();
            const handles: Vertex[] = [];
            for (const vertex of loop) {
                handles.push(arrangement.insert(new Vector2Dd(vertex.getX(), vertex.getY())));
            }
            for (let j = 0; j < handles.length; ++j) {
                const next = handles[(j + 1) % handles.length]!;
                if (handles[j] !== next) {
                    arrangement.insertConstraint(handles[j]!, next);
                }
            }
        }
    }

    /** Every vertex of a face in the domain is in the interior or on the boundary. */
    private static markVerticesInDomain(arrangement: Arrangement, inDomain: _HandleMap<Vertex, boolean>): void {
        for (const face of arrangement.finiteFaceHandles()) {
            if (face.isInDomain()) {
                for (let i = 0; i < 3; ++i) {
                    inDomain.set(face.vertex(i), true);
                }
            }
        }
    }

    public constructor(polygon: Polygon2D, constraints: TriangulationConstraints) {
        const arrangement = new _ConstrainedTriangulationPlus2();
        _ConstraintArrangement.insertContours(polygon, arrangement);
        const segmentVertices: Vertex[] = [];
        for (let i = 0; i < constraints.getSegmentCount(); ++i) {
            const start = arrangement.insert(constraints.getSegmentStart(i));
            const end = arrangement.insert(constraints.getSegmentEnd(i));
            arrangement.insertSegmentConstraint(start, end, i);
            segmentVertices.push(start);
            segmentVertices.push(end);
        }
        const pointVertices: Vertex[] = [];
        for (let i = 0; i < constraints.getPointCount(); ++i) {
            pointVertices.push(arrangement.insert(constraints.getPoint(i)));
        }

        const borders = new OddCoverBorder(arrangement);
        if (arrangement.dimension() === 2) {
            _MarkDomainInTriangulation.markDomainInTriangulation(arrangement, borders);
        } else {
            for (const face of arrangement.allFaceHandles()) {
                face.setInDomain(false);
            }
        }

        const verticesInDomain = new _HandleMap<Vertex, boolean>(() => false);
        _ConstraintArrangement.markVerticesInDomain(arrangement, verticesInDomain);
        for (const vertex of segmentVertices) {
            this.segmentVerticesInDomain.push(verticesInDomain.get(vertex));
        }
        // A segment of zero length is a point
        for (let i = 0; i < segmentVertices.length; i += 2) {
            if (segmentVertices[i] === segmentVertices[i + 1] && verticesInDomain.get(segmentVertices[i]!)) {
                this.interiorPoints.push(segmentVertices[i]!.point());
            }
        }
        for (const vertex of pointVertices) {
            const isInDomain = verticesInDomain.get(vertex);
            this.pointsInDomain.push(isInDomain);
            if (isInDomain) {
                this.interiorPoints.push(vertex.point());
            }
        }
        if (arrangement.dimension() < 2) {
            return;
        }

        for (const edge of arrangement.finiteEdges()) {
            const a = edge.getFirst()!.vertex(ccw(edge.getSecond()!)).point();
            const b = edge.getFirst()!.vertex(cw(edge.getSecond()!)).point();
            const isBorder = borders.isBorder(edge);
            if (isBorder) {
                this.boundary.push(new _BoundaryEdge(a, b));
            }
            const segment = borders.segmentOf(edge);
            const neighbor = edge.getFirst()!.neighbor(edge.getSecond()!);
            if (segment >= 0 && (edge.getFirst()!.isInDomain() || neighbor.isInDomain())) {
                this.pieces.push(new _ConstraintPiece(a, b, segment, isBorder));
                if (!isBorder) {
                    this.interiorEdges.push(new _BoundaryEdge(a, b));
                }
            }
        }

        // Faces: the regions of the domain that the separators enclose
        const regions = new _HandleMap<Face, number>(() => -1);
        const regionFaces: Face[] = [];
        const regionEnds: number[] = [];
        for (const start of arrangement.finiteFaceHandles()) {
            if (!start.isInDomain() || regions.get(start) >= 0) {
                continue;
            }
            const region = regionEnds.length;
            regions.set(start, region);
            const pending: Face[] = [];
            pending.push(start);
            while (pending.length > 0) {
                const face = pending.pop()!;
                regionFaces.push(face);
                for (let i = 0; i < 3; ++i) {
                    const neighbor = face.neighbor(i);
                    if (!borders.isSeparator(new _HandlePair(face, i)) && regions.get(neighbor) < 0) {
                        regions.set(neighbor, region);
                        pending.push(neighbor);
                    }
                }
            }
            regionEnds.push(regionFaces.length);
        }

        // The loops of a region follow the separators that have another region at their right.
        // At each vertex, the next separator is the first one found turning clockwise.
        const visitedEdges = new _HandleMap<Face, number>(() => 0);
        let first = 0;
        for (let region = 0; region < regionEnds.length; ++region) {
            for (let k = first; k < regionEnds[region]!; ++k) {
                const face = regionFaces[k]!;
                for (let i = 0; i < 3; ++i) {
                    const isLoopEdge =
                        borders.isSeparator(new _HandlePair(face, i)) && regions.get(face.neighbor(i)) !== region;
                    if (!isLoopEdge || (visitedEdges.get(face) & (1 << i)) !== 0) {
                        continue;
                    }
                    let current = face;
                    let edgeIndex = i;
                    do {
                        visitedEdges.set(current, visitedEdges.get(current) | (1 << edgeIndex));
                        this.loopVertices.push(current.vertex(ccw(edgeIndex)).point());
                        const vertex = current.vertex(cw(edgeIndex));
                        let vertexIndex = current.index(vertex);
                        for (;;) {
                            const next = cw(vertexIndex);
                            if (
                                borders.isSeparator(new _HandlePair(current, next)) &&
                                regions.get(current.neighbor(next)) !== region
                            ) {
                                edgeIndex = next;
                                break;
                            }
                            current = current.neighbor(next);
                            vertexIndex = current.index(vertex);
                        }
                    } while (current !== face || edgeIndex !== i);
                    this.loopEnds.push(this.loopVertices.length);
                }
            }
            this.faceEnds.push(this.loopEnds.length);
            first = regionEnds[region]!;
        }
    }

    /** Empty if the polygon has no interior. */
    public getBoundary(): readonly _BoundaryEdge[] {
        return this.boundary;
    }

    /** Parts of segments in the interior or on the boundary. */
    public getPieces(): readonly _ConstraintPiece[] {
        return this.pieces;
    }

    /** The pieces that are not on the boundary, and the points in the interior or on the boundary. */
    public getInteriorConstraints(): _InteriorConstraints {
        return new _InteriorConstraints(this.interiorEdges, this.interiorPoints);
    }

    public isSegmentVertexInDomain(segmentIndex: number, end: number): boolean {
        return this.segmentVerticesInDomain[2 * segmentIndex + end]!;
    }

    public isPointInDomain(pointIndex: number): boolean {
        return this.pointsInDomain[pointIndex]!;
    }

    /**
    Faces of the interior divided by the segments. A part of a segment that does not separate
    two faces, and a point inside of a face, do not change them.
    */
    public getFaceCount(): number {
        return this.faceEnds.length;
    }

    /**
    Adds the loops of the face to the polygon, which must be new. The region is at the left of
    each loop: the outer one is counterclockwise and the ones of the holes are clockwise.
    */
    public buildFacePolygon(faceIndex: number, polygon: Polygon2D): void {
        const firstLoop = faceIndex === 0 ? 0 : this.faceEnds[faceIndex - 1]!;
        for (let loop = firstLoop; loop < this.faceEnds[faceIndex]!; ++loop) {
            if (loop > firstLoop) {
                polygon.nextLoop();
            }
            const firstVertex = loop === 0 ? 0 : this.loopEnds[loop - 1]!;
            for (let i = firstVertex; i < this.loopEnds[loop]!; ++i) {
                polygon.addVertex(this.loopVertices[i]!.x(), this.loopVertices[i]!.y());
            }
        }
    }
}

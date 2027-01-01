import { ColorRgb } from "../../../../../common/color/ColorRgb.js";
import { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import type { PolygonTriangulator } from "../../../../../environment/geometry/geometricProcessing/polygonTriangulation/PolygonTriangulator.js";
import { TriangulationConstraints } from "../../../../../environment/geometry/geometricProcessing/polygonTriangulation/TriangulationConstraints.js";
import { Polygon2D } from "../../../../../environment/geometry/surface/polygon/Polygon2D.js";
import type { GalerkinVisibilityQuery } from "../../shaftCulling/GalerkinVisibilityQuery.js";
import { DiscontinuitySegment } from "../discontinuities/DiscontinuitySegment.js";
import { PlanarPolygonClipper } from "../../../../../environment/geometry/geometricProcessing/polygonClippers/planarPolygonClipper/PlanarPolygonClipper.js";
import type { PatchMesh } from "../hierarchy/PatchMesh.js";
import type { TriangleElement } from "../hierarchy/TriangleElement.js";
import type { WorkerScratch } from "../solver/WorkerScratch.js";
import { LinkShader } from "./LinkShader.js";
import { QuadraticTriangle } from "./QuadraticTriangle.js";

/**
The local pass of one patch ([LISC1993] section 6): the patch polygon
triangulated in its frame with the discontinuity segments as constraint
segments and the corners of the leaf elements as constraint points, and a
quadratic radiance on every triangle. The node values (LinkShader) are shared
by the neighbor triangles, except across a contact (D0) segment, where each
side takes the values of its own leaves. A uniform grid over the triangles
finds the one of a point.
It is built in three steps, so that the solver can spread the costly node
values of all the patches over its workers: the constructor triangulates and
places the nodes; shadeNodes computes the values of a range of nodes (ranges
that do not overlap can be shaded at the same time); finish builds the
triangles and the grid. Immutable once finished.
*/
export class LocalMesh {
    // A node off a D0 edge is looked up this fraction of the way to the centroid of its triangle
    private static readonly SIDE_OFFSET = 1.0e-3;

    /// BORROW: patch mesh that owns this local mesh; outlives it
    private readonly meshRef: PatchMesh;
    /// OWN: elements are part of this object; released with it
    private readonly triangles: QuadraticTriangle[];
    private minimumX: number;
    private minimumY: number;
    private cellWidth: number;
    private cellHeight: number;
    private columns: number;
    private rows: number;
    private readonly cellStart: number[]; // rows * columns + 1 offsets into cellTriangles
    private readonly cellTriangles: number[];
    // Between the constructor and finish
    private nodePoint: Vector2Dd[];
    /// ARENA: leaves of the element trees of the patch mesh; released with it
    private nodeLeaf: TriangleElement[];
    private nodeShared: boolean[];
    private nodeValue: ColorRgb[];
    private triangleNodes: number[]; // 6 per triangle
    private triangleCorners: Vector2Dd[]; // 3 per triangle

    /** The corners of the leaves of an element tree, in tree order */
    /// BORROW: `elementRef`, `cornersRef`: valid during the call
    private static collectCorners(elementRef: TriangleElement, cornersRef: Vector2Dd[]): void {
        if (elementRef.isLeaf()) {
            for (let k = 0; k < 3; k++) {
                cornersRef.push(elementRef.getPlaneVertex(k));
            }
            return;
        }
        for (let i = 0; i < elementRef.getNumberOfChildren(); i++) {
            LocalMesh.collectCorners(elementRef.getChild(i), cornersRef);
        }
    }

    /** Triangulates the patch and places the nodes, without values yet */
    /// BORROW: `inMeshRef`: kept in attribute `meshRef`
    public constructor(inMeshRef: PatchMesh, triangulator: PolygonTriangulator) {
        this.meshRef = inMeshRef;
        this.triangles = [];
        this.minimumX = 0.0;
        this.minimumY = 0.0;
        this.cellWidth = 1.0;
        this.cellHeight = 1.0;
        this.columns = 0;
        this.rows = 0;
        this.cellStart = [];
        this.cellTriangles = [];
        this.nodePoint = [];
        this.nodeLeaf = [];
        this.nodeShared = [];
        this.nodeValue = [];
        this.triangleNodes = [];
        this.triangleCorners = [];

        /// BORROW: attribute `meshRef`; valid in this function
        const meshRef = this.meshRef;
        const polygon = new Polygon2D();
        PlanarPolygonClipper.setPolygon(meshRef.getOutline(), polygon);
        const constraints = new TriangulationConstraints();
        const table = meshRef.getDiscontinuities();
        for (let i = 0; i < table.getNumberOfSegments(); i++) {
            const segment = table.getSegment(i);
            constraints.addSegment(
                segment.getStart().x(),
                segment.getStart().y(),
                segment.getEnd().x(),
                segment.getEnd().y(),
            );
        }
        const corners: Vector2Dd[] = [];
        for (let i = 0; i < meshRef.getNumberOfRoots(); i++) {
            LocalMesh.collectCorners(meshRef.getRoot(i), corners);
        }
        for (let i = 0; i < corners.length; i++) {
            constraints.addPoint(corners[i]!.x(), corners[i]!.y());
        }
        const triangulation = triangulator.triangulate(polygon, constraints);
        const numberOfTriangles = triangulation.getTriangleCount();
        const numberOfVertices = triangulation.getVertexCount();

        // Nodes: one per vertex and one per edge, but per triangle when on a D0 segment
        const vertexOnContact: boolean[] = [];
        const vertexNode: number[] = [];
        // Edges from a vertex to a higher one: the other vertex and the node of the midpoint
        const edgeOther: number[][] = [];
        const edgeNode: number[][] = [];
        for (let v = 0; v < numberOfVertices; v++) {
            vertexOnContact.push(false);
            vertexNode.push(-1);
            edgeOther.push([]);
            edgeNode.push([]);
        }
        for (let t = 0; t < numberOfTriangles; t++) {
            for (let k = 0; k < 3; k++) {
                const segment = triangulation.getTriangleEdgeSegment(t, k);
                if (segment >= 0 && table.getSegment(segment).getType() === DiscontinuitySegment.Type.D0) {
                    vertexOnContact[triangulation.getTriangleVertexIndex(t, k)] = true;
                    vertexOnContact[triangulation.getTriangleVertexIndex(t, (k + 1) % 3)] = true;
                }
            }
        }
        const tolerance = meshRef.getLengthTolerance();
        for (let t = 0; t < numberOfTriangles; t++) {
            let centroid = new Vector2Dd(0.0, 0.0);
            for (let k = 0; k < 3; k++) {
                centroid = centroid.add(triangulation.getTriangleVertex(t, k));
                this.triangleCorners.push(triangulation.getTriangleVertex(t, k));
            }
            centroid = centroid.multiply(1.0 / 3.0);
            for (let k = 0; k < 6; k++) {
                const a = triangulation.getTriangleVertexIndex(t, k % 3);
                const b = triangulation.getTriangleVertexIndex(t, (k + 1) % 3);
                let point = triangulation.getVertex(a);
                let shared: boolean;
                let found = -1;
                if (k < 3) {
                    shared = !vertexOnContact[a]!;
                    if (shared) {
                        found = vertexNode[a]!;
                    }
                } else {
                    point = point.add(triangulation.getVertex(b)).multiply(0.5);
                    const segment = triangulation.getTriangleEdgeSegment(t, k - 3);
                    shared = segment < 0 || table.getSegment(segment).getType() !== DiscontinuitySegment.Type.D0;
                    if (shared) {
                        const low = a < b ? a : b;
                        const high = a < b ? b : a;
                        for (let e = 0; e < edgeOther[low]!.length; e++) {
                            if (edgeOther[low]![e] === high) {
                                found = edgeNode[low]![e]!;
                            }
                        }
                    }
                }
                if (found < 0) {
                    found = this.nodePoint.length;
                    this.nodePoint.push(point);
                    this.nodeShared.push(shared);
                    const lookup = shared ? point : point.add(centroid.subtract(point).multiply(LocalMesh.SIDE_OFFSET));
                    /// BORROW: result of `TriangleElement.leafAt`, result of `PatchMesh.leafAt`; valid in this function
                    let leafRef: TriangleElement | null = null;
                    for (let r = 0; r < meshRef.getNumberOfRoots() && leafRef === null; r++) {
                        leafRef = meshRef.getRoot(r).leafAt(lookup, tolerance);
                    }
                    if (leafRef === null) {
                        leafRef = meshRef.leafAt(lookup);
                    }
                    this.nodeLeaf.push(leafRef);
                    if (shared) {
                        if (k < 3) {
                            vertexNode[a] = found;
                        } else {
                            const low = a < b ? a : b;
                            edgeOther[low]!.push(a < b ? b : a);
                            edgeNode[low]!.push(found);
                        }
                    }
                }
                this.triangleNodes.push(found);
            }
        }
        for (let n = 0; n < this.nodePoint.length; n++) {
            this.nodeValue.push(new ColorRgb());
        }
    }

    public getNumberOfNodes(): number {
        return this.nodePoint.length;
    }

    /**
    Computes the values of the nodes first to last - 1
    @param recomputeVisibility for shading method D, see LinkShader
    */
    /// BORROW: `visibilityQueryRef`, `scratchRef`: valid during the call
    public shadeNodes(
        first: number,
        last: number,
        method: LinkShader.Method,
        recomputeVisibility: boolean,
        visibilityQueryRef: GalerkinVisibilityQuery,
        scratchRef: WorkerScratch,
        epsilon: number,
    ): void {
        for (let n = first; n < last; n++) {
            if (method === LinkShader.Method.METHOD_A && !this.nodeShared[n]!) {
                this.nodeValue[n] = this.nodeLeaf[n]!.getRadiance();
            } else {
                this.nodeValue[n] = LinkShader.radianceAt(
                    method,
                    this.meshRef,
                    this.nodeLeaf[n]!,
                    this.nodePoint[n]!,
                    recomputeVisibility,
                    visibilityQueryRef,
                    scratchRef,
                    epsilon,
                );
            }
        }
    }

    /** Builds the quadratic triangles from the node values and the grid; releases the nodes */
    public finish(): void {
        const numberOfTriangles = Math.trunc(this.triangleNodes.length / 6);
        for (let t = 0; t < numberOfTriangles; t++) {
            const values: ColorRgb[] = [];
            for (let k = 0; k < 6; k++) {
                values.push(this.nodeValue[this.triangleNodes[6 * t + k]!]!);
            }
            this.triangles.push(
                new QuadraticTriangle(
                    this.triangleCorners[3 * t]!,
                    this.triangleCorners[3 * t + 1]!,
                    this.triangleCorners[3 * t + 2]!,
                    values,
                ),
            );
        }
        this.buildGrid();
        this.nodePoint = [];
        this.nodeLeaf = [];
        this.nodeShared = [];
        this.nodeValue = [];
        this.triangleNodes = [];
        this.triangleCorners = [];
    }

    public getNumberOfTriangles(): number {
        return this.triangles.length;
    }

    /** C++ static_cast<int>(floor(x)) on x86-64: out of range and NaN give INT_MIN */
    private static floorToInt(x: number): number {
        const floor = Math.floor(x);
        return floor >= -2147483648 && floor < 2147483648 ? floor : -2147483648;
    }

    /** cellRange[0..3]: c0, c1, r0, r1 */
    private cellRange(x0: number, x1: number, y0: number, y1: number, range: number[]): void {
        let c0 = LocalMesh.floorToInt((x0 - this.minimumX) / this.cellWidth);
        let c1 = LocalMesh.floorToInt((x1 - this.minimumX) / this.cellWidth);
        let r0 = LocalMesh.floorToInt((y0 - this.minimumY) / this.cellHeight);
        let r1 = LocalMesh.floorToInt((y1 - this.minimumY) / this.cellHeight);
        c0 = c0 < 0 ? 0 : c0 >= this.columns ? this.columns - 1 : c0;
        c1 = c1 < 0 ? 0 : c1 >= this.columns ? this.columns - 1 : c1;
        r0 = r0 < 0 ? 0 : r0 >= this.rows ? this.rows - 1 : r0;
        r1 = r1 < 0 ? 0 : r1 >= this.rows ? this.rows - 1 : r1;
        range[0] = c0;
        range[1] = c1;
        range[2] = r0;
        range[3] = r1;
    }

    private buildGrid(): void {
        if (this.triangles.length === 0) {
            return;
        }
        let maximumX = this.triangles[0]!.getVertex(0).x();
        let maximumY = this.triangles[0]!.getVertex(0).y();
        this.minimumX = maximumX;
        this.minimumY = maximumY;
        for (let t = 0; t < this.triangles.length; t++) {
            for (let k = 0; k < 3; k++) {
                const p = this.triangles[t]!.getVertex(k);
                this.minimumX = p.x() < this.minimumX ? p.x() : this.minimumX;
                this.minimumY = p.y() < this.minimumY ? p.y() : this.minimumY;
                maximumX = p.x() > maximumX ? p.x() : maximumX;
                maximumY = p.y() > maximumY ? p.y() : maximumY;
            }
        }
        const side = Math.trunc(Math.ceil(Math.sqrt(this.triangles.length)));
        this.columns = side;
        this.rows = side;
        this.cellWidth = (maximumX - this.minimumX) / this.columns;
        this.cellHeight = (maximumY - this.minimumY) / this.rows;
        this.cellWidth = this.cellWidth > 0.0 ? this.cellWidth : 1.0;
        this.cellHeight = this.cellHeight > 0.0 ? this.cellHeight : 1.0;
        const counts: number[] = [];
        for (let c = 0; c <= this.rows * this.columns; c++) {
            counts.push(0);
        }
        const range = [0, 0, 0, 0];
        // Two passes: count, then fill
        for (let pass = 0; pass < 2; pass++) {
            for (let t = 0; t < this.triangles.length; t++) {
                /// BORROW: element of `triangles`; valid in this function
                const triangleRef = this.triangles[t]!;
                let x0 = triangleRef.getVertex(0).x();
                let x1 = x0;
                let y0 = triangleRef.getVertex(0).y();
                let y1 = y0;
                for (let k = 1; k < 3; k++) {
                    const p = triangleRef.getVertex(k);
                    x0 = p.x() < x0 ? p.x() : x0;
                    x1 = p.x() > x1 ? p.x() : x1;
                    y0 = p.y() < y0 ? p.y() : y0;
                    y1 = p.y() > y1 ? p.y() : y1;
                }
                this.cellRange(x0, x1, y0, y1, range);
                for (let r = range[2]!; r <= range[3]!; r++) {
                    for (let c = range[0]!; c <= range[1]!; c++) {
                        const cell = r * this.columns + c;
                        if (pass === 0) {
                            counts[cell] = counts[cell]! + 1;
                        } else {
                            this.cellTriangles[counts[cell]!] = t;
                            counts[cell] = counts[cell]! + 1;
                        }
                    }
                }
            }
            if (pass === 0) {
                let offset = 0;
                for (let c = 0; c < this.rows * this.columns; c++) {
                    this.cellStart.push(offset);
                    offset += counts[c]!;
                    counts[c] = this.cellStart[c]!;
                }
                this.cellStart.push(offset);
                for (let i = 0; i < offset; i++) {
                    this.cellTriangles.push(-1);
                }
            }
        }
    }

    /** The interpolated radiance at a point of the patch, in its frame */
    public radianceAt(point: Vector2Dd): ColorRgb {
        if (this.triangles.length === 0) {
            return this.meshRef.leafAt(point).getRadiance();
        }
        const range = [0, 0, 0, 0];
        this.cellRange(point.x(), point.x(), point.y(), point.y(), range);
        const cell = range[2]! * this.columns + range[0]!;
        let best = -1;
        let bestSmallest = 0.0;
        const lambda = [0.0, 0.0, 0.0];
        for (let i = this.cellStart[cell]!; i < this.cellStart[cell + 1]!; i++) {
            const smallest = this.triangles[this.cellTriangles[i]!]!.barycentric(point, lambda);
            if (best < 0 || smallest > bestSmallest) {
                best = this.cellTriangles[i]!;
                bestSmallest = smallest;
                if (smallest >= 0.0) {
                    break;
                }
            }
        }
        if (best < 0) {
            return this.meshRef.leafAt(point).getRadiance();
        }
        this.triangles[best]!.barycentric(point, lambda);
        // A point just outside, by round off: the nearest point of the triangle
        let sum = 0.0;
        for (let k = 0; k < 3; k++) {
            lambda[k] = lambda[k]! > 0.0 ? lambda[k]! : 0.0;
            sum += lambda[k]!;
        }
        for (let k = 0; k < 3; k++) {
            lambda[k] = sum > 0.0 ? lambda[k]! / sum : 1.0 / 3.0;
        }
        return this.triangles[best]!.valueAt(lambda);
    }
}

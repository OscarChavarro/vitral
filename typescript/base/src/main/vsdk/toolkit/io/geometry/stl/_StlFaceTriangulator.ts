import { IllegalStateException } from "../../../../../java/lang/IllegalStateException.js";
import { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";
import { MonotoneDecompositionTriangulator } from "../../../environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/MonotoneDecompositionTriangulator.js";
import type { InfinitePlane } from "../../../environment/geometry/surface/InfinitePlane.js";
import { Polygon2D } from "../../../environment/geometry/surface/polygon/Polygon2D.js";
import type { PolyhedralBoundedSolid } from "../../../environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import {
    PolyhedralBoundedSolidNumericPolicy,
    type ToleranceContext,
} from "../../../environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.js";
import type { _PolyhedralBoundedSolidFace } from "../../../environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.js";
import type { _PolyhedralBoundedSolidHalfEdge } from "../../../environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.js";
import type { _PolyhedralBoundedSolidLoop } from "../../../environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.js";
import { _StlFacetEmitter } from "./_StlFacetEmitter.js";

class ProjectedVertex {
    public constructor(
        private readonly original: Vector3Dd,
        private readonly x: number,
        private readonly y: number,
    ) {}

    public getOriginal(): Vector3Dd {
        return this.original;
    }

    public getX(): number {
        return this.x;
    }

    public getY(): number {
        return this.y;
    }
}

class FaceBasis {
    public constructor(
        private readonly origin: Vector3Dd,
        private readonly u: Vector3Dd,
        private readonly v: Vector3Dd,
        private readonly normal: Vector3Dd,
    ) {}

    public getOrigin(): Vector3Dd {
        return this.origin;
    }

    public getU(): Vector3Dd {
        return this.u;
    }

    public getV(): Vector3Dd {
        return this.v;
    }

    public getNormal(): Vector3Dd {
        return this.normal;
    }
}

/**
Port of `vsdk.toolkit.io.geometry.stl._StlFaceTriangulator`, a package-private
class of the Java module, with its two private nested classes `ProjectedVertex`
and `FaceBasis` as module-private classes: each face is projected onto an
orthonormal basis of its containing plane, triangulated by the ported
`MonotoneDecompositionTriangulator`, and every triangle is lifted back to the
original vertices, flipped when it disagrees with the face normal.
*/
export class _StlFaceTriangulator {
    private constructor() {}

    /// BORROW: `solidRef`: valid during the call
    public static triangulateSolid(solidRef: PolyhedralBoundedSolid): _StlFacetEmitter.Facet[] {
        const facets: _StlFacetEmitter.Facet[] = [];
        let i: number;
        for (i = 0; i < solidRef.getPolygonsList().size(); i++) {
            facets.push(..._StlFaceTriangulator.triangulateFace(solidRef.getPolygonsList().get(i)!));
        }
        return facets;
    }

    /// BORROW: `faceRef`: valid during the call
    private static triangulateFace(faceRef: _PolyhedralBoundedSolidFace): _StlFacetEmitter.Facet[] {
        const numericContext: ToleranceContext = PolyhedralBoundedSolidNumericPolicy.forFace(faceRef);
        /// OWN: new plane of `getContainingPlane`; released at the end of this function, once it is copied
        const plane: InfinitePlane | null = faceRef.getContainingPlane();
        if (plane === null) {
            throw new IllegalStateException(
                "STL export rejected: face " + faceRef.getId() + " has no containing plane",
            );
        }

        const basis: FaceBasis = _StlFaceTriangulator.buildBasis(faceRef, plane);
        const flattenedVertices: ProjectedVertex[] = [];
        const originalVertices: Vector3Dd[] = [];
        const polygon: Polygon2D = _StlFaceTriangulator.buildProjectedPolygon(
            faceRef,
            basis,
            numericContext,
            flattenedVertices,
            originalVertices,
        );

        const triangles: MonotoneDecompositionTriangulator.Triangle[] = [];
        const triangulator = new MonotoneDecompositionTriangulator();
        const triangleCount: number = triangulator.triangulate(polygon, triangles);
        if (triangleCount <= 0 || triangles.length === 0) {
            throw new IllegalStateException(
                "STL export rejected: face " + faceRef.getId() + " triangulation produced no triangles",
            );
        }

        const facets: _StlFacetEmitter.Facet[] = [];
        let i: number;
        for (i = 0; i < triangles.length; i++) {
            const triangle: MonotoneDecompositionTriangulator.Triangle = triangles[i]!;
            facets.push(
                _StlFaceTriangulator.buildFacet(
                    faceRef,
                    triangle,
                    originalVertices,
                    basis.getNormal(),
                    numericContext,
                    i,
                ),
            );
        }
        return facets;
    }

    /// BORROW: `faceRef`, `planeRef`: valid during the call
    private static buildBasis(faceRef: _PolyhedralBoundedSolidFace, planeRef: InfinitePlane): FaceBasis {
        const normal: Vector3Dd = planeRef.getNormal().normalized();
        const origin: Vector3Dd = _StlFaceTriangulator.chooseFaceAnchor(faceRef);
        const referenceAxis: Vector3Dd = _StlFaceTriangulator.chooseReferenceAxis(normal);
        const u: Vector3Dd = referenceAxis.crossProduct(normal).normalized();
        const v: Vector3Dd = normal.crossProduct(u).normalized();
        return new FaceBasis(origin, u, v, normal);
    }

    /// BORROW: `faceRef`: valid during the call
    private static buildProjectedPolygon(
        faceRef: _PolyhedralBoundedSolidFace,
        basis: FaceBasis,
        numericContext: ToleranceContext,
        flattenedVertices: ProjectedVertex[],
        originalVertices: Vector3Dd[],
    ): Polygon2D {
        /// OWN: returned to the caller
        const polygon = new Polygon2D();
        polygon.getLoops().length = 0;

        let i: number;
        for (i = 0; i < faceRef.getBoundariesList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const loopRef: _PolyhedralBoundedSolidLoop | null = faceRef.getBoundariesList().get(i);
            if (loopRef === null || loopRef.getBoundaryStartHalfEdge() === null) {
                throw new IllegalStateException(
                    "STL export rejected: face " + faceRef.getId() + " loop " + i + " has no traversable half-edge",
                );
            }

            const loopVertices: ProjectedVertex[] = _StlFaceTriangulator.collectLoopVertices(
                faceRef,
                i,
                loopRef,
                basis,
            );
            if (loopVertices.length < 3) {
                throw new IllegalStateException(
                    "STL export rejected: face " + faceRef.getId() + " loop " + i + " has fewer than 3 vertices",
                );
            }

            const area: number = _StlFaceTriangulator.signedArea(loopVertices);
            if (Math.abs(area) <= PolyhedralBoundedSolidNumericPolicy.areaTolerance2D(numericContext)) {
                throw new IllegalStateException(
                    "STL export rejected: face " + faceRef.getId() + " loop " + i + " has near-zero projected area",
                );
            }

            polygon.nextLoop();
            let j: number;
            for (j = 0; j < loopVertices.length; j++) {
                const vertex: ProjectedVertex = loopVertices[j]!;
                polygon.addVertex(vertex.getX(), vertex.getY());
                flattenedVertices.push(vertex);
                originalVertices.push(vertex.getOriginal());
            }
        }

        if (polygon.getLoops().length !== 0 && polygon.getLoops()[0]!.getVertices().length === 0) {
            polygon.eraseLastLoop();
        }
        return polygon;
    }

    /// BORROW: `faceRef`, `loopRef`: valid during the call
    private static collectLoopVertices(
        faceRef: _PolyhedralBoundedSolidFace,
        loopIndex: number,
        loopRef: _PolyhedralBoundedSolidLoop,
        basis: FaceBasis,
    ): ProjectedVertex[] {
        const vertices: ProjectedVertex[] = [];
        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this function
        const startRef: _PolyhedralBoundedSolidHalfEdge | null = loopRef.getBoundaryStartHalfEdge();
        /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
        let currentRef: _PolyhedralBoundedSolidHalfEdge | null = startRef;
        do {
            if (
                currentRef === null ||
                currentRef.getStartingVertex() === null ||
                currentRef.getStartingVertex().getPosition() === null
            ) {
                throw new IllegalStateException(
                    "STL export rejected: face " + faceRef.getId() + " loop " + loopIndex + " is not traversable",
                );
            }
            const point: Vector3Dd = currentRef.getStartingVertex().getPosition();
            const delta: Vector3Dd = point.subtract(basis.getOrigin());
            vertices.push(new ProjectedVertex(point, delta.dotProduct(basis.getU()), delta.dotProduct(basis.getV())));
            currentRef = currentRef.next();
            if (currentRef === null) {
                throw new IllegalStateException(
                    "STL export rejected: face " + faceRef.getId() + " loop " + loopIndex + " is not closed",
                );
            }
        } while (currentRef !== startRef);
        return vertices;
    }

    /// BORROW: `faceRef`: valid during the call
    private static buildFacet(
        faceRef: _PolyhedralBoundedSolidFace,
        triangle: MonotoneDecompositionTriangulator.Triangle,
        originalVertices: Vector3Dd[],
        faceNormal: Vector3Dd,
        numericContext: ToleranceContext,
        triangleIndex: number,
    ): _StlFacetEmitter.Facet {
        _StlFaceTriangulator.validateTriangleIndices(faceRef, triangle, originalVertices.length);

        const a: Vector3Dd = originalVertices[triangle.getPoint0()]!;
        let b: Vector3Dd = originalVertices[triangle.getPoint1()]!;
        let c: Vector3Dd = originalVertices[triangle.getPoint2()]!;

        if (
            !PolyhedralBoundedSolidNumericPolicy.pointsSeparated(a, b, numericContext) ||
            !PolyhedralBoundedSolidNumericPolicy.pointsSeparated(b, c, numericContext) ||
            !PolyhedralBoundedSolidNumericPolicy.pointsSeparated(a, c, numericContext)
        ) {
            throw new IllegalStateException(
                "STL export rejected: face " +
                    faceRef.getId() +
                    " triangulation produced " +
                    "a repeated-vertex triangle at index " +
                    triangleIndex,
            );
        }

        let normal: Vector3Dd = b.subtract(a).crossProduct(c.subtract(a));
        const normalLength: number = normal.length();
        if (normalLength <= PolyhedralBoundedSolidNumericPolicy.areaTolerance2D(numericContext)) {
            throw new IllegalStateException(
                "STL export rejected: face " +
                    faceRef.getId() +
                    " triangulation produced " +
                    "a zero-area triangle at index " +
                    triangleIndex,
            );
        }
        normal = normal.multiply(1.0 / normalLength);

        if (normal.dotProduct(faceNormal) < 0.0) {
            const temp: Vector3Dd = b;
            b = c;
            c = temp;
            normal = b.subtract(a).crossProduct(c.subtract(a)).normalized();
            if (normal.dotProduct(faceNormal) < 0.0) {
                normal = faceNormal;
            }
        }

        return new _StlFacetEmitter.Facet(normal, a, b, c);
    }

    /// BORROW: `faceRef`: valid during the call
    private static validateTriangleIndices(
        faceRef: _PolyhedralBoundedSolidFace,
        triangle: MonotoneDecompositionTriangulator.Triangle,
        vertexCount: number,
    ): void {
        if (
            triangle.getPoint0() < 0 ||
            triangle.getPoint0() >= vertexCount ||
            triangle.getPoint1() < 0 ||
            triangle.getPoint1() >= vertexCount ||
            triangle.getPoint2() < 0 ||
            triangle.getPoint2() >= vertexCount
        ) {
            throw new IllegalStateException(
                "STL export rejected: face " + faceRef.getId() + " triangulation returned an out-of-range index",
            );
        }
    }

    private static signedArea(vertices: ProjectedVertex[]): number {
        let areaTwice = 0.0;
        let i: number;
        for (i = 0; i < vertices.length; i++) {
            const current: ProjectedVertex = vertices[i]!;
            const next: ProjectedVertex = vertices[(i + 1) % vertices.length]!;
            areaTwice += current.getX() * next.getY() - next.getX() * current.getY();
        }
        return areaTwice * 0.5;
    }

    /// BORROW: `faceRef`: valid during the call
    private static chooseFaceAnchor(faceRef: _PolyhedralBoundedSolidFace): Vector3Dd {
        let i: number;
        for (i = 0; i < faceRef.getBoundariesList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const loopRef: _PolyhedralBoundedSolidLoop | null = faceRef.getBoundariesList().get(i);
            if (
                loopRef !== null &&
                loopRef.getBoundaryStartHalfEdge() !== null &&
                loopRef.getBoundaryStartHalfEdge()!.getStartingVertex() !== null
            ) {
                return loopRef.getBoundaryStartHalfEdge()!.getStartingVertex().getPosition();
            }
        }
        throw new IllegalStateException("STL export rejected: face " + faceRef.getId() + " has no anchor vertex");
    }

    private static chooseReferenceAxis(normal: Vector3Dd): Vector3Dd {
        const ax: number = Math.abs(normal.x());
        const ay: number = Math.abs(normal.y());
        const az: number = Math.abs(normal.z());
        if (ax <= ay && ax <= az) {
            return new Vector3Dd(1.0, 0.0, 0.0);
        }
        if (ay <= az) {
            return new Vector3Dd(0.0, 1.0, 0.0);
        }
        return new Vector3Dd(0.0, 0.0, 1.0);
    }
}

import { Double } from "../../../../../java/lang/Double.js";
import { IllegalStateException } from "../../../../../java/lang/IllegalStateException.js";
import { StringBuilder } from "../../../../../java/lang/StringBuilder.js";
import { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";
import type { PolyhedralBoundedSolid } from "../../../environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidGeometricValidator } from "../../../environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidGeometricValidator.js";
import {
    PolyhedralBoundedSolidNumericPolicy,
    type ToleranceContext,
} from "../../../environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.js";
import { PolyhedralBoundedSolidValidationEngine } from "../../../environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.js";
import type { _PolyhedralBoundedSolidEdge } from "../../../environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.js";
import type { _PolyhedralBoundedSolidFace } from "../../../environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.js";
import type { _PolyhedralBoundedSolidHalfEdge } from "../../../environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.js";
import type { _PolyhedralBoundedSolidLoop } from "../../../environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.js";

/**
Port of `vsdk.toolkit.io.geometry.stl._StlSolidValidator`, a package-private
class of the Java module: the preconditions `StlWriter` enforces before it
triangulates, in the Java order — no degenerate edge, planar faces, strict
loops, no coincident vertices, triangulable loops, and a solid that passes
`validateIntermediate` — each failing with the Java message. Numbers inside a
message go through the ported `Double.toString`, so the diagnostic text is the
one a JVM prints.
*/
export class _StlSolidValidator {
    private constructor() {}

    /// BORROW: `solidRef`: valid during the call
    public static validate(solidRef: PolyhedralBoundedSolid): void {
        const numericContext: ToleranceContext = PolyhedralBoundedSolidNumericPolicy.forSolid(solidRef);

        _StlSolidValidator.validateNoDegenerateEdges(solidRef, numericContext);

        const msg = new StringBuilder();
        if (
            !PolyhedralBoundedSolidGeometricValidator.validateAllFacesPlanarityAndPlanes(solidRef, numericContext, msg)
        ) {
            throw new IllegalStateException(
                "STL export rejected: non-planar face geometry detected:\n" + msg.toString(),
            );
        }

        msg.setLength(0);
        if (!PolyhedralBoundedSolidGeometricValidator.validateLoopsStrict(solidRef, numericContext, msg)) {
            throw new IllegalStateException(
                "STL export rejected: invalid face loop geometry detected:\n" + msg.toString(),
            );
        }

        msg.setLength(0);
        if (!PolyhedralBoundedSolidGeometricValidator.validateNoCoincidentVertices(solidRef, numericContext, msg)) {
            throw new IllegalStateException("STL export rejected: degenerate vertices detected:\n" + msg.toString());
        }

        _StlSolidValidator.validateFacesHaveTriangulableLoops(solidRef, numericContext);

        if (!PolyhedralBoundedSolidValidationEngine.validateIntermediate(solidRef, false)) {
            throw new IllegalStateException(
                "STL export rejected: solid failed validateIntermediate; " +
                    "export requires a manifold planar intermediate solid",
            );
        }
    }

    /// BORROW: `solidRef`: valid during the call
    private static validateNoDegenerateEdges(solidRef: PolyhedralBoundedSolid, numericContext: ToleranceContext): void {
        let i: number;
        for (i = 0; i < solidRef.getEdgesList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const edgeRef: _PolyhedralBoundedSolidEdge | null = solidRef.getEdgesList().get(i);
            if (edgeRef === null || edgeRef.getRightHalf() === null || edgeRef.getLeftHalf() === null) {
                continue;
            }
            /// BORROW: result of `_PolyhedralBoundedSolidEdge.getRightHalf`; valid in this function
            const rightHeRef: _PolyhedralBoundedSolidHalfEdge = edgeRef.getRightHalf()!;
            /// BORROW: result of `_PolyhedralBoundedSolidEdge.getLeftHalf`; valid in this function
            const leftHeRef: _PolyhedralBoundedSolidHalfEdge = edgeRef.getLeftHalf()!;
            const length: number = Vector3Dd.distance(
                rightHeRef.getStartingVertex().getPosition(),
                leftHeRef.getStartingVertex().getPosition(),
            );
            if (length <= numericContext.bigEpsilon()) {
                throw new IllegalStateException(
                    "STL export rejected: edge " +
                        edgeRef.getId() +
                        " is degenerate between vertices " +
                        rightHeRef.getStartingVertex().getId() +
                        " and " +
                        leftHeRef.getStartingVertex().getId() +
                        " (length " +
                        Double.toString(length) +
                        ")",
                );
            }
        }
    }

    /// BORROW: `solidRef`: valid during the call
    private static validateFacesHaveTriangulableLoops(
        solidRef: PolyhedralBoundedSolid,
        numericContext: ToleranceContext,
    ): void {
        let i: number;
        for (i = 0; i < solidRef.getPolygonsList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const faceRef: _PolyhedralBoundedSolidFace = solidRef.getPolygonsList().get(i)!;
            _StlSolidValidator.validateFaceLoops(faceRef, numericContext);
        }
    }

    /// BORROW: `faceRef`: valid during the call
    private static validateFaceLoops(faceRef: _PolyhedralBoundedSolidFace, _numericContext: ToleranceContext): void {
        if (faceRef.getContainingPlane() === null) {
            throw new IllegalStateException(
                "STL export rejected: face " + faceRef.getId() + " has no containing plane",
            );
        }
        let i: number;
        for (i = 0; i < faceRef.getBoundariesList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const loopRef: _PolyhedralBoundedSolidLoop | null = faceRef.getBoundariesList().get(i);
            if (loopRef === null || loopRef.getBoundaryStartHalfEdge() === null) {
                throw new IllegalStateException(
                    "STL export rejected: face " + faceRef.getId() + " loop " + i + " has no traversable boundary",
                );
            }
            const points: Vector3Dd[] = _StlSolidValidator.collectLoopPoints(faceRef, loopRef, i);
            if (points.length < 3) {
                throw new IllegalStateException(
                    "STL export rejected: face " + faceRef.getId() + " loop " + i + " has fewer than 3 vertices",
                );
            }
            const areaTolerance: number = PolyhedralBoundedSolidNumericPolicy.areaTolerance2D(
                PolyhedralBoundedSolidNumericPolicy.forFace(faceRef),
            );
            const projectedArea: number = _StlSolidValidator.projectedLoopAreaMagnitude(points, faceRef);
            if (projectedArea <= areaTolerance) {
                throw new IllegalStateException(
                    "STL export rejected: face " +
                        faceRef.getId() +
                        " loop " +
                        i +
                        " has near-zero area" +
                        _StlSolidValidator.buildLoopDiagnostics(faceRef, loopRef, i, projectedArea, areaTolerance),
                );
            }
        }
    }

    /// BORROW: `faceRef`, `loopRef`: valid during the call
    private static collectLoopPoints(
        faceRef: _PolyhedralBoundedSolidFace,
        loopRef: _PolyhedralBoundedSolidLoop,
        loopIndex: number,
    ): Vector3Dd[] {
        const points: Vector3Dd[] = [];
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
            points.push(currentRef.getStartingVertex().getPosition());
            currentRef = currentRef.next();
            if (currentRef === null) {
                throw new IllegalStateException(
                    "STL export rejected: face " + faceRef.getId() + " loop " + loopIndex + " is not closed",
                );
            }
        } while (currentRef !== startRef);
        return points;
    }

    /// BORROW: `faceRef`: valid during the call
    private static projectedLoopAreaMagnitude(points: Vector3Dd[], faceRef: _PolyhedralBoundedSolidFace): number {
        const anchor: Vector3Dd = points[0]!;
        const normal: Vector3Dd = faceRef.getContainingPlane()!.getNormal().normalized();
        const axis: Vector3Dd = _StlSolidValidator.chooseReferenceAxis(normal);
        const u: Vector3Dd = axis.crossProduct(normal).normalized();
        const v: Vector3Dd = normal.crossProduct(u).normalized();

        let areaTwice = 0.0;
        let i: number;
        for (i = 0; i < points.length; i++) {
            const current: Vector3Dd = points[i]!.subtract(anchor);
            const next: Vector3Dd = points[(i + 1) % points.length]!.subtract(anchor);
            const x0: number = current.dotProduct(u);
            const y0: number = current.dotProduct(v);
            const x1: number = next.dotProduct(u);
            const y1: number = next.dotProduct(v);
            areaTwice += x0 * y1 - x1 * y0;
        }
        return Math.abs(areaTwice * 0.5);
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

    /// BORROW: `faceRef`, `loopRef`: valid during the call
    private static buildLoopDiagnostics(
        faceRef: _PolyhedralBoundedSolidFace,
        loopRef: _PolyhedralBoundedSolidLoop,
        loopIndex: number,
        projectedArea: number,
        areaTolerance: number,
    ): string {
        let msg = "";
        msg += "\n  projectedArea=" + Double.toString(projectedArea);
        msg += " areaTolerance=" + Double.toString(areaTolerance);
        msg += " faceScale=" + Double.toString(PolyhedralBoundedSolidNumericPolicy.forFace(faceRef).modelScale());
        msg +=
            " solidScale=" +
            Double.toString(PolyhedralBoundedSolidNumericPolicy.forSolid(faceRef.getParentSolid()).modelScale());
        if (faceRef.getContainingPlane() !== null) {
            const normal: Vector3Dd = faceRef.getContainingPlane()!.getNormal();
            msg +=
                " normal=(" +
                Double.toString(normal.x()) +
                ", " +
                Double.toString(normal.y()) +
                ", " +
                Double.toString(normal.z()) +
                ")";
        }
        msg += "\n  loop " + loopIndex + " vertices:";

        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this function
        const startRef: _PolyhedralBoundedSolidHalfEdge | null = loopRef.getBoundaryStartHalfEdge();
        /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
        let currentRef: _PolyhedralBoundedSolidHalfEdge | null = startRef;
        do {
            msg +=
                "\n    v" +
                currentRef!.getStartingVertex().getId() +
                "=(" +
                Double.toString(currentRef!.getStartingVertex().getPosition().x()) +
                ", " +
                Double.toString(currentRef!.getStartingVertex().getPosition().y()) +
                ", " +
                Double.toString(currentRef!.getStartingVertex().getPosition().z()) +
                ")";
            currentRef = currentRef!.next();
        } while (currentRef !== null && currentRef !== startRef);
        return msg;
    }
}

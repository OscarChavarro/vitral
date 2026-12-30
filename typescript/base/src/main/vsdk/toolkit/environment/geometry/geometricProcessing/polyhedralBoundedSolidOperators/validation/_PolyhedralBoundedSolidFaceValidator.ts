import { VSDK } from "../../../../../common/VSDK.js";
import { Vector3Dd } from "../../../../../mathCore/linealAlgebra/Vector3Dd.js";
import { PolyhedralBoundedSolidGeometricValidator } from "../../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolidGeometricValidator.js";
import {
    PolyhedralBoundedSolidNumericPolicy,
    type ToleranceContext,
} from "../../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.js";
import type { _PolyhedralBoundedSolidFace } from "../../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.js";

/** Degeneracy checks used by the CSG finishing pipeline. */
export class _PolyhedralBoundedSolidFaceValidator {
    private constructor() {}
    /// BORROW: `faceRef`: valid during the call
    public static isSurfaceDegenerate(faceRef: _PolyhedralBoundedSolidFace): boolean {
        const context = PolyhedralBoundedSolidNumericPolicy.forFace(faceRef),
            points = PolyhedralBoundedSolidGeometricValidator.extractPointsFromFace(faceRef);
        if (points === null || !PolyhedralBoundedSolidGeometricValidator.validateFacePointsAreCoplanar(points, context))
            return true;
        return (
            this.faceArea(faceRef) <= context.bigEpsilon() * context.bigEpsilon() ||
            this.hasCloseNonAdjacentEdges(faceRef, context)
        );
    }
    /// BORROW: `faceRef`: valid during the call
    public static faceArea(faceRef: _PolyhedralBoundedSolidFace): number {
        let area = 0;
        for (let i = 0; i < faceRef.getBoundariesList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const loopRef = faceRef.getBoundariesList().get(i)!;
            /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this function
            const startRef = loopRef.getBoundaryStartHalfEdge();
            if (startRef === null) continue;
            /// BORROW: `edgeRef`: `startRef`, `nextRef`; valid in this function
            let edgeRef = startRef,
                vectorArea = new Vector3Dd();
            do {
                /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
                const nextRef = edgeRef.next();
                if (nextRef === null) break;
                vectorArea = vectorArea.add(
                    edgeRef.getStartingVertex().getPosition().crossProduct(nextRef.getStartingVertex().getPosition()),
                );
                edgeRef = nextRef;
            } while (edgeRef !== startRef);
            area += 0.5 * vectorArea.length();
        }
        return area;
    }
    /// BORROW: `faceRef`: valid during the call
    public static hasCloseNonAdjacentEdges(faceRef: _PolyhedralBoundedSolidFace, context: ToleranceContext): boolean {
        const segments = this.collectFaceSegments(faceRef),
            tolerance = Math.max(context.bigEpsilon() * 10, context.modelScale() * 1e-5);
        for (let i = 0; i < segments.length; i++)
            for (let j = i + 1; j < segments.length; j++) {
                if (segments[i]!.sharesEndpointWith(segments[j]!, context.bigEpsilon())) continue;
                if (
                    this.segmentDistance(
                        segments[i]!.getStart(),
                        segments[i]!.getEnd(),
                        segments[j]!.getStart(),
                        segments[j]!.getEnd(),
                    ) <= tolerance
                )
                    return true;
            }
        return false;
    }
    /// BORROW: `faceRef`: valid during the call
    private static collectFaceSegments(faceRef: _PolyhedralBoundedSolidFace): FaceSegment[] {
        const segments: FaceSegment[] = [];
        for (let i = 0; i < faceRef.getBoundariesList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const loopRef = faceRef.getBoundariesList().get(i)!;
            /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this function
            const startRef = loopRef.getBoundaryStartHalfEdge();
            if (startRef === null) continue;
            /// BORROW: `startRef`, `nextRef`; valid in this function
            let edgeRef = startRef;
            do {
                /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
                const nextRef = edgeRef.next();
                if (nextRef === null) break;
                segments.push(
                    new FaceSegment(
                        edgeRef.getStartingVertex().getPosition(),
                        nextRef.getStartingVertex().getPosition(),
                    ),
                );
                edgeRef = nextRef;
            } while (edgeRef !== startRef);
        }
        return segments;
    }
    private static segmentDistance(p1: Vector3Dd, q1: Vector3Dd, p2: Vector3Dd, q2: Vector3Dd): number {
        const d1 = q1.subtract(p1),
            d2 = q2.subtract(p2),
            r = p1.subtract(p2),
            a = d1.dotProduct(d1),
            e = d2.dotProduct(d2),
            f = d2.dotProduct(r);
        let s: number, t: number;
        if (a <= VSDK.EPSILON && e <= VSDK.EPSILON) return p1.subtract(p2).length();
        if (a <= VSDK.EPSILON) {
            s = 0;
            t = this.clamp(f / e, 0, 1);
        } else {
            const c = d1.dotProduct(r);
            if (e <= VSDK.EPSILON) {
                t = 0;
                s = this.clamp(-c / a, 0, 1);
            } else {
                const b = d1.dotProduct(d2),
                    denominator = a * e - b * b;
                s = denominator !== 0 ? this.clamp((b * f - c * e) / denominator, 0, 1) : 0;
                t = (b * s + f) / e;
                if (t < 0) {
                    t = 0;
                    s = this.clamp(-c / a, 0, 1);
                } else if (t > 1) {
                    t = 1;
                    s = this.clamp((b - c) / a, 0, 1);
                }
            }
        }
        return p1
            .add(d1.multiply(s))
            .subtract(p2.add(d2.multiply(t)))
            .length();
    }
    private static clamp(value: number, min: number, max: number): number {
        return value < min ? min : value > max ? max : value;
    }
}
class FaceSegment {
    public constructor(
        private readonly start: Vector3Dd,
        private readonly end: Vector3Dd,
    ) {}

    public getStart(): Vector3Dd {
        return this.start;
    }

    public getEnd(): Vector3Dd {
        return this.end;
    }
    public sharesEndpointWith(other: FaceSegment, tolerance: number): boolean {
        return (
            this.start.subtract(other.start).length() <= tolerance ||
            this.start.subtract(other.end).length() <= tolerance ||
            this.end.subtract(other.start).length() <= tolerance ||
            this.end.subtract(other.end).length() <= tolerance
        );
    }
}

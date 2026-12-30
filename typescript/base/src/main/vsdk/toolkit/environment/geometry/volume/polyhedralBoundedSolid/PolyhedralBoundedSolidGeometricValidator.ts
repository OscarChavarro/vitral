//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

import { Double } from "../../../../../../java/lang/Double.js";
import type { StringBuilder } from "../../../../../../java/lang/StringBuilder.js";
import { VSDK } from "../../../../common/VSDK.js";
import { Vector2Dd } from "../../../../mathCore/linealAlgebra/Vector2Dd.js";
import type { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import { Geometry } from "../../Geometry.js";
import { InfinitePlane } from "../../surface/InfinitePlane.js";
import type { _PolyhedralBoundedSolidFace } from "./nodes/_PolyhedralBoundedSolidFace.js";
import type { _PolyhedralBoundedSolidHalfEdge } from "./nodes/_PolyhedralBoundedSolidHalfEdge.js";
import type { _PolyhedralBoundedSolidLoop } from "./nodes/_PolyhedralBoundedSolidLoop.js";
import type { _PolyhedralBoundedSolidVertex } from "./nodes/_PolyhedralBoundedSolidVertex.js";
import type { PolyhedralBoundedSolid } from "./PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidFaceGeometry } from "./PolyhedralBoundedSolidFaceGeometry.js";
import { PolyhedralBoundedSolidNumericPolicy, type ToleranceContext } from "./PolyhedralBoundedSolidNumericPolicy.js";

/**
Geometric validation helpers for polyhedral B-Reps, centered on the planar
face model of [MANT1988].10.2.1 and the geometric primitives developed in
chapter [MANT1988].13.
*/
export class PolyhedralBoundedSolidGeometricValidator {
    private constructor() {}

    /**
    Checks whether a set of face vertices can define the planar polygon
    required by [MANT1988].10.2.1 and by the face-equation procedure of
    [MANT1988].13.1.

    Java overload with a tolerance context: implements the coplanarity
    precondition needed before applying the face equation ideas of
    [MANT1988].13.1 to a polyhedral face from [MANT1988].10.2.1.
    */
    public static validateFacePointsAreCoplanar(
        points: readonly Vector3Dd[] | null,
        numericContext?: ToleranceContext | null,
    ): boolean {
        if (numericContext === undefined) {
            return PolyhedralBoundedSolidGeometricValidator.validateFacePointsAreCoplanar(
                points,
                PolyhedralBoundedSolidNumericPolicy.forPoints(points),
            );
        }
        if (points === null || points.length < 3) {
            return false;
        }
        if (numericContext === null) {
            numericContext = PolyhedralBoundedSolidNumericPolicy.defaultContext();
        }

        let p0: Vector3Dd;
        let p1: Vector3Dd;
        let p2: Vector3Dd;
        p0 = points[0]!;
        let foundSeparatedPair = false;

        let i: number;
        for (i = 1; i < points.length; i++) {
            p1 = points[i]!;
            if (PolyhedralBoundedSolidNumericPolicy.pointsSeparated(p0, p1, numericContext)) {
                foundSeparatedPair = true;
                break;
            }
        }
        if (!foundSeparatedPair) {
            return false;
        }

        let a: Vector3Dd;
        let b: Vector3Dd;
        let n: Vector3Dd;
        let aDotB: number;
        /// OWN: released at the end of this function
        let facePlane: InfinitePlane | null = null;
        let j: number;
        let k: number;

        // The plane is the one of the last pair (i, j), in ascending
        // order, whose first admissible third point k is not collinear
        // with it. The pairs are visited from the last one backwards and
        // the search stops at the first that gives a plane: the same
        // plane as visiting every pair and keeping the last one, which
        // took a time cubic in the number of points (performance.md).
        for (i = points.length - 1; i >= 0 && facePlane === null; i--) {
            for (j = points.length - 1; j >= 0 && facePlane === null; j--) {
                for (k = 0; k < points.length; k++) {
                    if (i === j || i === k || j === k) {
                        continue;
                    }
                    p0 = points[i]!;
                    p1 = points[j]!;
                    p2 = points[k]!;
                    if (
                        PolyhedralBoundedSolidNumericPolicy.pointsSeparated(p0, p2, numericContext) &&
                        PolyhedralBoundedSolidNumericPolicy.pointsSeparated(p1, p2, numericContext)
                    ) {
                        a = p2.subtract(p0);
                        b = p1.subtract(p0);
                        a = a.normalized();
                        b = b.normalized();
                        aDotB = Math.abs(a.dotProduct(b));
                        if (aDotB < 1.0 - numericContext.unitVectorTolerance()) {
                            n = a.crossProduct(b);
                            n = n.normalized();
                            facePlane = new InfinitePlane(n, p0);
                        }
                        break;
                    }
                }
            }
        }

        if (facePlane === null) {
            return false;
        }

        for (i = 1; i < points.length; i++) {
            p0 = points[i]!;
            if (facePlane.doContainmentTest(p0, numericContext.epsilon()) !== Geometry.LIMIT) {
                return false;
            }
        }

        return true;
    }

    /// BORROW: `faceRef`: valid during the call
    public static extractPointsFromFace(faceRef: _PolyhedralBoundedSolidFace): Vector3Dd[] | null {
        let test = true;
        const points: Vector3Dd[] = [];
        let j: number;

        for (j = 0; j < faceRef.getBoundariesList().size(); j++) {
            /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`, result of
            /// `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
            let heRef: _PolyhedralBoundedSolidHalfEdge | null;

            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const loopRef = faceRef.getBoundariesList().get(j)!;
            heRef = loopRef.getBoundaryStartHalfEdge();
            if (heRef === null) {
                test = false;
                break;
            }
            /// BORROW: `heRef`; valid in this function
            const heStartRef = heRef;
            do {
                heRef = heRef!.next();
                if (heRef === null) {
                    test = false;
                    break;
                }
                points.push(heRef.getStartingVertex().getPosition());
            } while (heRef !== heStartRef);
        }

        if (!test) {
            return null;
        }
        return points;
    }

    /**
    Validates that a face instance matches the planar-face assumption from
    [MANT1988].10.2.1.

    Java overload with a tolerance context: validates the face-planarity
    invariant required before evaluating face equations as in
    [MANT1988].13.1.
    */
    /// BORROW: `faceRef`: valid during the call
    public static validateFaceIsPlanar(
        faceRef: _PolyhedralBoundedSolidFace,
        numericContext?: ToleranceContext | null,
    ): boolean {
        if (numericContext === undefined) {
            return PolyhedralBoundedSolidGeometricValidator.validateFaceIsPlanar(
                faceRef,
                PolyhedralBoundedSolidNumericPolicy.forFace(faceRef),
            );
        }
        const points = PolyhedralBoundedSolidGeometricValidator.extractPointsFromFace(faceRef);
        return (
            points !== null &&
            PolyhedralBoundedSolidGeometricValidator.validateFacePointsAreCoplanar(points, numericContext)
        );
    }

    /**
    Rebuilds the plane equations expected for face nodes in [MANT1988].10.2.1
    by first checking planarity and then evaluating planes in the spirit of
    [MANT1988].13.1.
    */
    /// BORROW: `solidRef`, `msgRef`: valid during the call
    public static validateAllFacesPlanarityAndPlanes(solidRef: PolyhedralBoundedSolid, msgRef: StringBuilder): boolean;
    /**
    Applies the face-planarity and face-equation checks corresponding to
    [MANT1988].10.2.1 and [MANT1988].13.1 to every face of the solid.
    */
    /// BORROW: `solidRef`, `msgRef`: valid during the call
    public static validateAllFacesPlanarityAndPlanes(
        solidRef: PolyhedralBoundedSolid,
        numericContext: ToleranceContext | null,
        msgRef: StringBuilder,
    ): boolean;
    /**
    As the overload without the flag; with it, a face without area (below
    collapsedFaceAreaThreshold) needs no plane.
    @param acceptingFacesWithoutArea true to let a face whose area is below
    collapsedFaceAreaThreshold go without a plane: the faces of wires and of
    isolated vertices, which go and come back along their edges
    */
    /// BORROW: `solidRef`, `msgRef`: valid during the call
    public static validateAllFacesPlanarityAndPlanes(
        solidRef: PolyhedralBoundedSolid,
        numericContext: ToleranceContext | null,
        acceptingFacesWithoutArea: boolean,
        msgRef: StringBuilder,
    ): boolean;
    public static validateAllFacesPlanarityAndPlanes(
        solidRef: PolyhedralBoundedSolid,
        numericContextOrMsg: ToleranceContext | StringBuilder | null,
        flagOrMsg?: boolean | StringBuilder,
        maybeMsg?: StringBuilder,
    ): boolean {
        if (flagOrMsg === undefined) {
            return PolyhedralBoundedSolidGeometricValidator.validateAllFacesPlanarityAndPlanes(
                solidRef,
                PolyhedralBoundedSolidNumericPolicy.forSolid(solidRef),
                false,
                numericContextOrMsg as StringBuilder,
            );
        }
        if (maybeMsg === undefined) {
            return PolyhedralBoundedSolidGeometricValidator.validateAllFacesPlanarityAndPlanes(
                solidRef,
                numericContextOrMsg as ToleranceContext | null,
                false,
                flagOrMsg as StringBuilder,
            );
        }
        const numericContext = numericContextOrMsg as ToleranceContext | null;
        const acceptingFacesWithoutArea = flagOrMsg as boolean;
        const msg = maybeMsg;
        let i: number;
        let test = true;
        const areaThreshold = PolyhedralBoundedSolidGeometricValidator.collapsedFaceAreaThreshold(numericContext!);
        for (i = 0; i < solidRef.getPolygonsList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const faceRef = solidRef.getPolygonsList().get(i)!;
            if (
                acceptingFacesWithoutArea &&
                PolyhedralBoundedSolidGeometricValidator.faceArea(faceRef) < areaThreshold
            ) {
                continue;
            }
            if (PolyhedralBoundedSolidGeometricValidator.validateFaceIsPlanar(faceRef, numericContext)) {
                if (faceRef.getContainingPlane() === null) {
                    msg.append("  - Face [")
                        .append(String(faceRef.getId()))
                        .append("] was not able to compute containing plane\n");
                    test = false;
                }
            } else {
                msg.append("  - Face [").append(String(faceRef.getId())).append("] is not coplanar\n");
                test = false;
            }
        }
        return test;
    }

    /**
    Convenience overload that derives the tolerance context from the solid.
    See {@link #validateConsistentFaceOrientations(PolyhedralBoundedSolid,
    PolyhedralBoundedSolidNumericPolicy.ToleranceContext, StringBuilder)}.
    */
    /// BORROW: `solidRef`, `msgRef`: valid during the call
    public static validateConsistentFaceOrientations(
        solidRef: PolyhedralBoundedSolid | null,
        msgRef: StringBuilder | null,
    ): boolean;
    /**
    Heuristic check for the consistent face-orientation invariant required by
    the 2-manifold boundary model of [MANT1988].10.2.1.  Instead of using a
    global centroid (which produces false positives on hollow shells like
    the Kurlander bowl), this routine compares each face plane normal
    against the normals of its topological neighbours through shared edges.
    An inverted face presents a normal that is strongly anti-parallel to
    every one of its neighbours (cos > 120 degrees, i.e. dot product
    smaller than `-INVERTED_FACE_THRESHOLD`).  Smooth curved surfaces
    (cos < 30 degrees), sharp creases (cos around 0) and even concave
    edges (cos > -0.5) all stay above the threshold; only a flipped
    triangle whose normal opposes every neighbour gets flagged.

    Limitation: still a heuristic.  A face that happens to be isolated
    (no manifold neighbours) is skipped.  False negatives are possible
    when an invariant inversion affects an entire connected patch
    consistently; for the Kurlander bowl case the inverted faces are
    always isolated triangles produced by fan-triangulation, so this is
    not currently an issue.
    */
    /// BORROW: `solidRef`, `msgRef`: valid during the call
    public static validateConsistentFaceOrientations(
        solidRef: PolyhedralBoundedSolid | null,
        numericContext: ToleranceContext | null,
        msgRef: StringBuilder | null,
    ): boolean;
    public static validateConsistentFaceOrientations(
        solidRef: PolyhedralBoundedSolid | null,
        numericContextOrMsg: ToleranceContext | StringBuilder | null,
        maybeMsg?: StringBuilder | null,
    ): boolean {
        if (maybeMsg === undefined) {
            return PolyhedralBoundedSolidGeometricValidator.validateConsistentFaceOrientations(
                solidRef,
                PolyhedralBoundedSolidNumericPolicy.forSolid(solidRef),
                numericContextOrMsg as StringBuilder | null,
            );
        }
        let numericContext = numericContextOrMsg as ToleranceContext | null;
        const msg = maybeMsg;
        let i: number;
        let test: boolean;

        if (solidRef === null || solidRef.getPolygonsList() === null || solidRef.getPolygonsList().size() === 0) {
            return true;
        }
        if (numericContext === null) {
            numericContext = PolyhedralBoundedSolidNumericPolicy.defaultContext();
        }
        test = true;
        for (i = 0; i < solidRef.getPolygonsList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const faceRef = solidRef.getPolygonsList().get(i)!;
            if (!PolyhedralBoundedSolidGeometricValidator.faceAgreesWithNeighbours(faceRef, msg)) {
                test = false;
            }
        }
        return test;
    }

    private static readonly INVERTED_FACE_THRESHOLD = 0.5;

    /// BORROW: `faceRef`, `msgRef`: valid during the call
    private static faceAgreesWithNeighbours(
        faceRef: _PolyhedralBoundedSolidFace | null,
        msgRef: StringBuilder | null,
    ): boolean {
        let i: number;
        let j: number;
        let neighbourCount: number;
        let anomalousCount: number;
        let worstDot: number;

        if (faceRef === null || faceRef.getBoundariesList() === null || faceRef.getBoundariesList().size() === 0) {
            return true;
        }
        /// OWN: released at the end of this function
        const planeF = faceRef.getContainingPlane();
        if (planeF === null) {
            return true;
        }
        const nF = planeF.getNormal();
        if (nF === null) {
            return true;
        }
        neighbourCount = 0;
        anomalousCount = 0;
        worstDot = 1.0;
        for (i = 0; i < faceRef.getBoundariesList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const loopRef: _PolyhedralBoundedSolidLoop | null = faceRef.getBoundariesList().get(i);
            if (loopRef === null || loopRef.getHalfEdgesList() === null) {
                continue;
            }
            for (j = 0; j < loopRef.getHalfEdgesList().size(); j++) {
                /// BORROW: result of `CircularArrayList.get`; valid in this function
                const heRef: _PolyhedralBoundedSolidHalfEdge | null = loopRef.getHalfEdgesList().get(j);
                if (
                    heRef === null ||
                    heRef.mirrorHalfEdge() === null ||
                    heRef.mirrorHalfEdge()!.getParentLoop() === null
                ) {
                    continue;
                }
                /// BORROW: result of `_PolyhedralBoundedSolidLoop.getParentFace`; valid in this function
                const neighbourRef: _PolyhedralBoundedSolidFace | null = heRef
                    .mirrorHalfEdge()!
                    .getParentLoop()
                    .getParentFace();
                if (neighbourRef === null || neighbourRef === faceRef) {
                    continue;
                }
                /// OWN: released at the end of this function
                const planeN = neighbourRef.getContainingPlane();
                if (planeN === null) {
                    continue;
                }
                const nN = planeN.getNormal();
                if (nN === null) {
                    continue;
                }
                neighbourCount++;
                const dot = nF.dotProduct(nN);
                if (dot < worstDot) {
                    worstDot = dot;
                }
                if (dot < -PolyhedralBoundedSolidGeometricValidator.INVERTED_FACE_THRESHOLD) {
                    anomalousCount++;
                }
            }
        }
        // Flag only when EVERY neighbour disagrees strongly (consistent
        // inversion sign).  A single sharp dihedral is not enough.
        if (neighbourCount >= 2 && anomalousCount === neighbourCount) {
            if (msgRef !== null) {
                msgRef
                    .append("  - Face [")
                    .append(String(faceRef.getId()))
                    .append("] is opposed to all ")
                    .append(String(neighbourCount))
                    .append(" neighbours (worst cos=")
                    .append(worstDot.toFixed(3))
                    .append(")\n");
            }
            return false;
        }
        return true;
    }

    /// BORROW: `faceRef`: valid during the call
    private static dominantCoordinateForFace(faceRef: _PolyhedralBoundedSolidFace): number {
        const n = faceRef.getContainingPlane()!.getNormal();
        if (Math.abs(n.x()) >= Math.abs(n.y()) && Math.abs(n.x()) >= Math.abs(n.z())) {
            return 1;
        }
        if (Math.abs(n.y()) >= Math.abs(n.x()) && Math.abs(n.y()) >= Math.abs(n.z())) {
            return 2;
        }
        return 3;
    }

    private static projectPointTo2D(input: Vector3Dd, dominantCoordinate: number): Vector2Dd {
        if (dominantCoordinate === 1) {
            return new Vector2Dd(input.y(), input.z());
        }
        if (dominantCoordinate === 2) {
            return new Vector2Dd(input.x(), input.z());
        }
        return new Vector2Dd(input.x(), input.y());
    }

    private static orientation2D(a: Vector2Dd, b: Vector2Dd, c: Vector2Dd): number {
        return (b.x() - a.x()) * (c.y() - a.y()) - (b.y() - a.y()) * (c.x() - a.x());
    }

    /**
    True when `p` is within the tolerance of the segment. The distance to
    the line is compared, so the answer does not depend on the length of the
    segment.
    */
    private static pointOnSegment2D(p: Vector2Dd, a: Vector2Dd, b: Vector2Dd, linearTolerance: number): boolean {
        if (
            Math.abs(PolyhedralBoundedSolidGeometricValidator.orientation2D(a, b, p)) >
            linearTolerance * PolyhedralBoundedSolidGeometricValidator.length2D(a, b)
        ) {
            return false;
        }
        const minX = Math.min(a.x(), b.x()) - linearTolerance;
        const maxX = Math.max(a.x(), b.x()) + linearTolerance;
        const minY = Math.min(a.y(), b.y()) - linearTolerance;
        const maxY = Math.max(a.y(), b.y()) + linearTolerance;
        return p.x() >= minX && p.x() <= maxX && p.y() >= minY && p.y() <= maxY;
    }

    private static length2D(a: Vector2Dd, b: Vector2Dd): number {
        const dx = b.x() - a.x();
        const dy = b.y() - a.y();

        return Math.sqrt(dx * dx + dy * dy);
    }

    private static segmentsIntersect2D(
        a1: Vector2Dd,
        a2: Vector2Dd,
        b1: Vector2Dd,
        b2: Vector2Dd,
        numericContext: ToleranceContext,
    ): boolean {
        const linearTolerance = PolyhedralBoundedSolidNumericPolicy.linearTolerance2D(numericContext);

        if (
            PolyhedralBoundedSolidGeometricValidator.pointsOnBothSides2D(b1, b2, a1, a2, linearTolerance) &&
            PolyhedralBoundedSolidGeometricValidator.pointsOnBothSides2D(a1, a2, b1, b2, linearTolerance)
        ) {
            return true;
        }

        return (
            PolyhedralBoundedSolidGeometricValidator.pointOnSegment2D(b1, a1, a2, linearTolerance) ||
            PolyhedralBoundedSolidGeometricValidator.pointOnSegment2D(b2, a1, a2, linearTolerance) ||
            PolyhedralBoundedSolidGeometricValidator.pointOnSegment2D(a1, b1, b2, linearTolerance) ||
            PolyhedralBoundedSolidGeometricValidator.pointOnSegment2D(a2, b1, b2, linearTolerance)
        );
    }

    /** True when the line from `a` to `b` separates `p` from `q` clearly. */
    private static pointsOnBothSides2D(
        p: Vector2Dd,
        q: Vector2Dd,
        a: Vector2Dd,
        b: Vector2Dd,
        linearTolerance: number,
    ): boolean {
        const tolerance = linearTolerance * PolyhedralBoundedSolidGeometricValidator.length2D(a, b);
        const sideOfP = PolyhedralBoundedSolidGeometricValidator.orientation2D(a, b, p);
        const sideOfQ = PolyhedralBoundedSolidGeometricValidator.orientation2D(a, b, q);

        return (sideOfP > tolerance && sideOfQ < -tolerance) || (sideOfP < -tolerance && sideOfQ > tolerance);
    }

    /**
    Two edges of one face that meet at a vertex of the solid. A boundary can
    pass more than once through a vertex: two corners of a face that touch
    there, with the surface of the solid going above one side and below the
    other. The edges must have nothing else in common.
    */
    /// BORROW: `heARef`, `heBRef`: valid during the call
    private static edgesMeetOnlyAtSharedVertex(
        heARef: _PolyhedralBoundedSolidHalfEdge,
        heBRef: _PolyhedralBoundedSolidHalfEdge,
        dominantCoordinate: number,
        numericContext: ToleranceContext,
    ): boolean {
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getStartingVertex`; valid in this function
        const a1Ref = heARef.getStartingVertex();
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getStartingVertex`; valid in this function
        const a2Ref = heARef.next()!.getStartingVertex();
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getStartingVertex`; valid in this function
        const b1Ref = heBRef.getStartingVertex();
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getStartingVertex`; valid in this function
        const b2Ref = heBRef.next()!.getStartingVertex();
        /// BORROW: `a1Ref`, `a2Ref`; valid in this function
        let sharedRef: _PolyhedralBoundedSolidVertex;

        if (a1Ref === b1Ref || a1Ref === b2Ref) {
            sharedRef = a1Ref;
        } else if (a2Ref === b1Ref || a2Ref === b2Ref) {
            sharedRef = a2Ref;
        } else {
            return false;
        }
        const p = PolyhedralBoundedSolidGeometricValidator.projectPointTo2D(
            sharedRef.getPosition(),
            dominantCoordinate,
        );
        const a = PolyhedralBoundedSolidGeometricValidator.projectPointTo2D(
            (sharedRef === a1Ref ? a2Ref : a1Ref).getPosition(),
            dominantCoordinate,
        );
        const b = PolyhedralBoundedSolidGeometricValidator.projectPointTo2D(
            (sharedRef === b1Ref ? b2Ref : b1Ref).getPosition(),
            dominantCoordinate,
        );
        const linearTolerance = PolyhedralBoundedSolidNumericPolicy.linearTolerance2D(numericContext);

        return (
            !PolyhedralBoundedSolidGeometricValidator.pointOnSegment2D(a, p, b, linearTolerance) &&
            !PolyhedralBoundedSolidGeometricValidator.pointOnSegment2D(b, p, a, linearTolerance)
        );
    }

    /// BORROW: `faceRef`, `loopRef`, `msgRef`: valid during the call
    private static loopHasSelfIntersection(
        faceRef: _PolyhedralBoundedSolidFace,
        loopRef: _PolyhedralBoundedSolidLoop,
        numericContext: ToleranceContext,
        msgRef: StringBuilder,
    ): boolean {
        const n = loopRef.getHalfEdgesList().size();
        if (n < 3) {
            msgRef
                .append("  - Face [")
                .append(String(faceRef.getId()))
                .append("] has a loop with fewer than 3 edges.\n");
            return true;
        }

        const dominantCoordinate = PolyhedralBoundedSolidGeometricValidator.dominantCoordinateForFace(faceRef);
        let i: number;
        let j: number;
        for (i = 0; i < n; i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const heARef = loopRef.getHalfEdgesList().get(i)!;
            /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
            const heANextRef = heARef.next();
            if (heANextRef === null) {
                msgRef
                    .append("  - Face [")
                    .append(String(faceRef.getId()))
                    .append("] has a non-closed loop during strict validation.\n");
                return true;
            }
            const a1 = PolyhedralBoundedSolidGeometricValidator.projectPointTo2D(
                heARef.getStartingVertex().getPosition(),
                dominantCoordinate,
            );
            const a2 = PolyhedralBoundedSolidGeometricValidator.projectPointTo2D(
                heANextRef.getStartingVertex().getPosition(),
                dominantCoordinate,
            );

            for (j = i + 1; j < n; j++) {
                if (j === (i + 1) % n || i === (j + 1) % n) {
                    continue;
                }
                /// BORROW: result of `CircularArrayList.get`; valid in this function
                const heBRef = loopRef.getHalfEdgesList().get(j)!;
                /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
                const heBNextRef = heBRef.next();
                if (heBNextRef === null) {
                    msgRef
                        .append("  - Face [")
                        .append(String(faceRef.getId()))
                        .append("] has a non-closed loop during strict validation.\n");
                    return true;
                }
                const b1 = PolyhedralBoundedSolidGeometricValidator.projectPointTo2D(
                    heBRef.getStartingVertex().getPosition(),
                    dominantCoordinate,
                );
                const b2 = PolyhedralBoundedSolidGeometricValidator.projectPointTo2D(
                    heBNextRef.getStartingVertex().getPosition(),
                    dominantCoordinate,
                );

                if (
                    PolyhedralBoundedSolidGeometricValidator.segmentsIntersect2D(a1, a2, b1, b2, numericContext) &&
                    !PolyhedralBoundedSolidGeometricValidator.edgesMeetOnlyAtSharedVertex(
                        heARef,
                        heBRef,
                        dominantCoordinate,
                        numericContext,
                    )
                ) {
                    msgRef
                        .append("  - Face [")
                        .append(String(faceRef.getId()))
                        .append("] has a self-intersecting loop.\n");
                    return true;
                }
            }
        }
        return false;
    }

    /// BORROW: `faceRef`, `loopARef`, `loopBRef`, `msgRef`: valid during the call
    private static loopsIntersect(
        faceRef: _PolyhedralBoundedSolidFace,
        loopARef: _PolyhedralBoundedSolidLoop,
        loopBRef: _PolyhedralBoundedSolidLoop,
        numericContext: ToleranceContext,
        msgRef: StringBuilder,
    ): boolean {
        const dominantCoordinate = PolyhedralBoundedSolidGeometricValidator.dominantCoordinateForFace(faceRef);
        let i: number;
        let j: number;
        for (i = 0; i < loopARef.getHalfEdgesList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const heARef = loopARef.getHalfEdgesList().get(i)!;
            /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
            const heANextRef = heARef.next();
            if (heANextRef === null) {
                msgRef
                    .append("  - Face [")
                    .append(String(faceRef.getId()))
                    .append("] has a non-closed loop during strict validation.\n");
                return true;
            }
            const a1 = PolyhedralBoundedSolidGeometricValidator.projectPointTo2D(
                heARef.getStartingVertex().getPosition(),
                dominantCoordinate,
            );
            const a2 = PolyhedralBoundedSolidGeometricValidator.projectPointTo2D(
                heANextRef.getStartingVertex().getPosition(),
                dominantCoordinate,
            );

            for (j = 0; j < loopBRef.getHalfEdgesList().size(); j++) {
                /// BORROW: result of `CircularArrayList.get`; valid in this function
                const heBRef = loopBRef.getHalfEdgesList().get(j)!;
                /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
                const heBNextRef = heBRef.next();
                if (heBNextRef === null) {
                    msgRef
                        .append("  - Face [")
                        .append(String(faceRef.getId()))
                        .append("] has a non-closed loop during strict validation.\n");
                    return true;
                }
                const b1 = PolyhedralBoundedSolidGeometricValidator.projectPointTo2D(
                    heBRef.getStartingVertex().getPosition(),
                    dominantCoordinate,
                );
                const b2 = PolyhedralBoundedSolidGeometricValidator.projectPointTo2D(
                    heBNextRef.getStartingVertex().getPosition(),
                    dominantCoordinate,
                );
                if (
                    PolyhedralBoundedSolidGeometricValidator.segmentsIntersect2D(a1, a2, b1, b2, numericContext) &&
                    !PolyhedralBoundedSolidGeometricValidator.edgesMeetOnlyAtSharedVertex(
                        heARef,
                        heBRef,
                        dominantCoordinate,
                        numericContext,
                    )
                ) {
                    msgRef.append("  - Face [").append(String(faceRef.getId())).append("] has intersecting loops.\n");
                    return true;
                }
            }
        }
        return false;
    }

    /**
    Tolerances to look for elements that touch or cross each other: a tenth
    of the usual ones. The set operations can leave details as small as the
    usual ones, which must not be taken for contacts.
    */
    private static contactContext(numericContext: ToleranceContext): ToleranceContext {
        return PolyhedralBoundedSolidNumericPolicy.fromScale(0.1 * numericContext.modelScale());
    }

    /**
    Validates that loops can act as proper planar face boundaries, consistent
    with the face/loop organization of [MANT1988].10.2.1 and the planar
    geometric reasoning of chapter [MANT1988].13.
    */
    /// BORROW: `solidRef`, `msgRef`: valid during the call
    public static validateLoopsStrict(solidRef: PolyhedralBoundedSolid, msgRef: StringBuilder): boolean;
    /**
    Enforces strict geometric loop consistency for the planar polygons assumed
    by [MANT1988].10.2.1 and manipulated by the geometric tools of chapter
    [MANT1988].13.
    */
    /// BORROW: `solidRef`, `msgRef`: valid during the call
    public static validateLoopsStrict(
        solidRef: PolyhedralBoundedSolid,
        numericContext: ToleranceContext,
        msgRef: StringBuilder,
    ): boolean;
    public static validateLoopsStrict(
        solidRef: PolyhedralBoundedSolid,
        numericContextOrMsg: ToleranceContext | StringBuilder,
        maybeMsg?: StringBuilder,
    ): boolean {
        if (maybeMsg === undefined) {
            return PolyhedralBoundedSolidGeometricValidator.validateLoopsStrict(
                solidRef,
                PolyhedralBoundedSolidNumericPolicy.forSolid(solidRef),
                numericContextOrMsg as StringBuilder,
            );
        }
        const numericContext = numericContextOrMsg as ToleranceContext;
        const msg = maybeMsg;
        const contact = PolyhedralBoundedSolidGeometricValidator.contactContext(numericContext);
        let i: number;
        let j: number;
        let k: number;
        for (i = 0; i < solidRef.getPolygonsList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const faceRef = solidRef.getPolygonsList().get(i)!;
            if (faceRef.getContainingPlane() === null) {
                msg.append("  - Face [")
                    .append(String(faceRef.getId()))
                    .append("] has no containing plane for strict checks.\n");
                return false;
            }

            for (j = 0; j < faceRef.getBoundariesList().size(); j++) {
                /// BORROW: result of `CircularArrayList.get`; valid in this function
                const loopRef = faceRef.getBoundariesList().get(j)!;
                if (PolyhedralBoundedSolidGeometricValidator.loopHasSelfIntersection(faceRef, loopRef, contact, msg)) {
                    return false;
                }
            }
            for (j = 0; j < faceRef.getBoundariesList().size(); j++) {
                for (k = j + 1; k < faceRef.getBoundariesList().size(); k++) {
                    if (
                        PolyhedralBoundedSolidGeometricValidator.loopsIntersect(
                            faceRef,
                            faceRef.getBoundariesList().get(j)!,
                            faceRef.getBoundariesList().get(k)!,
                            contact,
                            msg,
                        )
                    ) {
                        return false;
                    }
                }
            }
        }
        return true;
    }

    /**
    True when all the vertices of one of the faces are within the tolerance
    of the plane of the other. An angle would not do: two big faces can make
    a small one and be far apart away from their common edge.
    */
    /// BORROW: `faceARef`, `faceBRef`, `planeARef`, `planeBRef`: valid during the call
    private static facesAreCoplanar(
        faceARef: _PolyhedralBoundedSolidFace,
        faceBRef: _PolyhedralBoundedSolidFace,
        planeARef: InfinitePlane | null,
        planeBRef: InfinitePlane | null,
        numericContext: ToleranceContext,
    ): boolean {
        return (
            planeARef !== null &&
            planeBRef !== null &&
            (PolyhedralBoundedSolidGeometricValidator.faceIsOnPlane(faceARef, planeBRef, numericContext) ||
                PolyhedralBoundedSolidGeometricValidator.faceIsOnPlane(faceBRef, planeARef, numericContext))
        );
    }

    /** True when all the vertices of the face are within the tolerance. */
    /// BORROW: `faceRef`, `planeRef`: valid during the call
    private static faceIsOnPlane(
        faceRef: _PolyhedralBoundedSolidFace,
        planeRef: InfinitePlane,
        numericContext: ToleranceContext,
    ): boolean {
        let i: number;
        let j: number;

        for (i = 0; i < faceRef.getBoundariesList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const loopRef = faceRef.getBoundariesList().get(i)!;
            for (j = 0; j < loopRef.getHalfEdgesList().size(); j++) {
                if (
                    Math.abs(
                        planeRef.pointDistance(loopRef.getHalfEdgesList().get(j)!.getStartingVertex().getPosition()),
                    ) > numericContext.bigEpsilon()
                ) {
                    return false;
                }
            }
        }
        return true;
    }

    /// BORROW: `aRef`, `bRef`: valid during the call
    private static segmentSharesEndpoint(
        aRef: _PolyhedralBoundedSolidHalfEdge,
        bRef: _PolyhedralBoundedSolidHalfEdge,
    ): boolean {
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
        const anRef = aRef.next();
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
        const bnRef = bRef.next();
        if (anRef === null || bnRef === null) {
            return false;
        }
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getStartingVertex`; valid in this function
        const a0Ref: _PolyhedralBoundedSolidVertex = aRef.getStartingVertex();
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getStartingVertex`; valid in this function
        const a1Ref: _PolyhedralBoundedSolidVertex = anRef.getStartingVertex();
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getStartingVertex`; valid in this function
        const b0Ref: _PolyhedralBoundedSolidVertex = bRef.getStartingVertex();
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getStartingVertex`; valid in this function
        const b1Ref: _PolyhedralBoundedSolidVertex = bnRef.getStartingVertex();
        return a0Ref === b0Ref || a0Ref === b1Ref || a1Ref === b0Ref || a1Ref === b1Ref;
    }

    /// BORROW: `vRef`, `faceRef`, `faceGeometryRef`: valid during the call
    private static vertexStrictlyInsideFace(
        vRef: _PolyhedralBoundedSolidVertex,
        faceRef: _PolyhedralBoundedSolidFace,
        faceGeometryRef: PolyhedralBoundedSolidFaceGeometry,
        numericContext: ToleranceContext,
    ): boolean {
        /// BORROW: result of `PolyhedralBoundedSolidFaceGeometry.getPlane`; valid in this function
        const planeRef = faceGeometryRef.getPlane()!;
        if (planeRef.doContainmentTest(vRef.getPosition(), numericContext.bigEpsilon()) !== Geometry.LIMIT) {
            return false;
        }
        if (faceGeometryRef.projectionExcludes(vRef.getPosition(), numericContext.bigEpsilon())) {
            return false;
        }
        return faceRef.testPointInside(vRef.getPosition(), numericContext.bigEpsilon(), planeRef) === Geometry.INSIDE;
    }

    /// BORROW: `heRef`, `faceRef`, `faceGeometryRef`: valid during the call
    private static edgePiercesFaceInterior(
        heRef: _PolyhedralBoundedSolidHalfEdge,
        faceRef: _PolyhedralBoundedSolidFace,
        faceGeometryRef: PolyhedralBoundedSolidFaceGeometry,
        numericContext: ToleranceContext,
    ): boolean {
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
        const nextRef = heRef.next();
        /// BORROW: result of `PolyhedralBoundedSolidFaceGeometry.getPlane`; valid in this function
        const planeRef = faceGeometryRef.getPlane();
        if (nextRef === null || planeRef === null) {
            return false;
        }

        const p0 = heRef.getStartingVertex().getPosition();
        const p1 = nextRef.getStartingVertex().getPosition();
        const d0 = planeRef.pointDistance(p0);
        const d1 = planeRef.pointDistance(p1);

        if (Math.abs(d0) <= numericContext.bigEpsilon() && Math.abs(d1) <= numericContext.bigEpsilon()) {
            return false;
        }
        if (d0 * d1 > 0) {
            return false;
        }

        const denom = d0 - d1;
        if (PolyhedralBoundedSolidNumericPolicy.isZero(denom, numericContext)) {
            return false;
        }
        const t = d0 / denom;
        if (!PolyhedralBoundedSolidNumericPolicy.unitIntervalContainsStrictly(t, numericContext)) {
            return false;
        }

        const p = p0.add(p1.subtract(p0).multiply(t));
        if (faceGeometryRef.projectionExcludes(p, numericContext.bigEpsilon())) {
            return false;
        }
        return faceRef.testPointInside(p, numericContext.bigEpsilon(), planeRef) === Geometry.INSIDE;
    }

    /// BORROW: `faceARef`, `faceBRef`, `geometryARef`, `geometryBRef`, `msgRef`: valid during the call
    private static facesHaveImproperIntersection(
        faceARef: _PolyhedralBoundedSolidFace,
        faceBRef: _PolyhedralBoundedSolidFace,
        geometryARef: PolyhedralBoundedSolidFaceGeometry,
        geometryBRef: PolyhedralBoundedSolidFaceGeometry,
        numericContext: ToleranceContext,
        msgRef: StringBuilder,
    ): boolean {
        let i: number;
        let j: number;
        let k: number;
        /// BORROW: result of `CircularArrayList.get`; valid in this function
        let heRef: _PolyhedralBoundedSolidHalfEdge;

        for (i = 0; i < faceARef.getBoundariesList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const loopRef = faceARef.getBoundariesList().get(i)!;
            for (j = 0; j < loopRef.getHalfEdgesList().size(); j++) {
                heRef = loopRef.getHalfEdgesList().get(j)!;
                if (
                    geometryBRef.getPlane() !== null &&
                    PolyhedralBoundedSolidGeometricValidator.vertexStrictlyInsideFace(
                        heRef.getStartingVertex(),
                        faceBRef,
                        geometryBRef,
                        numericContext,
                    )
                ) {
                    msgRef
                        .append("  - Faces [")
                        .append(String(faceARef.getId()))
                        .append("] and [")
                        .append(String(faceBRef.getId()))
                        .append("] intersect improperly.\n");
                    return true;
                }
                if (
                    PolyhedralBoundedSolidGeometricValidator.edgePiercesFaceInterior(
                        heRef,
                        faceBRef,
                        geometryBRef,
                        numericContext,
                    )
                ) {
                    msgRef
                        .append("  - Faces [")
                        .append(String(faceARef.getId()))
                        .append("] and [")
                        .append(String(faceBRef.getId()))
                        .append("] intersect improperly.\n");
                    return true;
                }
            }
        }

        for (i = 0; i < faceBRef.getBoundariesList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const loopRef = faceBRef.getBoundariesList().get(i)!;
            for (j = 0; j < loopRef.getHalfEdgesList().size(); j++) {
                heRef = loopRef.getHalfEdgesList().get(j)!;
                if (
                    geometryARef.getPlane() !== null &&
                    PolyhedralBoundedSolidGeometricValidator.vertexStrictlyInsideFace(
                        heRef.getStartingVertex(),
                        faceARef,
                        geometryARef,
                        numericContext,
                    )
                ) {
                    msgRef
                        .append("  - Faces [")
                        .append(String(faceARef.getId()))
                        .append("] and [")
                        .append(String(faceBRef.getId()))
                        .append("] intersect improperly.\n");
                    return true;
                }
                if (
                    PolyhedralBoundedSolidGeometricValidator.edgePiercesFaceInterior(
                        heRef,
                        faceARef,
                        geometryARef,
                        numericContext,
                    )
                ) {
                    msgRef
                        .append("  - Faces [")
                        .append(String(faceARef.getId()))
                        .append("] and [")
                        .append(String(faceBRef.getId()))
                        .append("] intersect improperly.\n");
                    return true;
                }
            }
        }

        if (
            PolyhedralBoundedSolidGeometricValidator.facesAreCoplanar(
                faceARef,
                faceBRef,
                geometryARef.getPlane(),
                geometryBRef.getPlane(),
                numericContext,
            )
        ) {
            const dominantCoordinate = PolyhedralBoundedSolidGeometricValidator.dominantCoordinateForFace(faceARef);
            for (i = 0; i < faceARef.getBoundariesList().size(); i++) {
                /// BORROW: result of `CircularArrayList.get`; valid in this function
                const loopARef = faceARef.getBoundariesList().get(i)!;
                for (j = 0; j < loopARef.getHalfEdgesList().size(); j++) {
                    /// BORROW: result of `CircularArrayList.get`; valid in this function
                    const heARef = loopARef.getHalfEdgesList().get(j)!;
                    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
                    const heANextRef = heARef.next();
                    if (heANextRef === null) {
                        continue;
                    }
                    const a1 = PolyhedralBoundedSolidGeometricValidator.projectPointTo2D(
                        heARef.getStartingVertex().getPosition(),
                        dominantCoordinate,
                    );
                    const a2 = PolyhedralBoundedSolidGeometricValidator.projectPointTo2D(
                        heANextRef.getStartingVertex().getPosition(),
                        dominantCoordinate,
                    );

                    for (k = 0; k < faceBRef.getBoundariesList().size(); k++) {
                        /// BORROW: result of `CircularArrayList.get`; valid in this function
                        const loopBRef = faceBRef.getBoundariesList().get(k)!;
                        for (let m = 0; m < loopBRef.getHalfEdgesList().size(); m++) {
                            /// BORROW: result of `CircularArrayList.get`; valid in this function
                            const heBRef = loopBRef.getHalfEdgesList().get(m)!;
                            /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
                            const heBNextRef = heBRef.next();
                            if (heBNextRef === null) {
                                continue;
                            }
                            if (heARef.getParentEdge() === heBRef.getParentEdge()) {
                                continue;
                            }
                            const b1 = PolyhedralBoundedSolidGeometricValidator.projectPointTo2D(
                                heBRef.getStartingVertex().getPosition(),
                                dominantCoordinate,
                            );
                            const b2 = PolyhedralBoundedSolidGeometricValidator.projectPointTo2D(
                                heBNextRef.getStartingVertex().getPosition(),
                                dominantCoordinate,
                            );
                            if (
                                PolyhedralBoundedSolidGeometricValidator.segmentsIntersect2D(
                                    a1,
                                    a2,
                                    b1,
                                    b2,
                                    numericContext,
                                ) &&
                                !PolyhedralBoundedSolidGeometricValidator.segmentSharesEndpoint(heARef, heBRef)
                            ) {
                                msgRef
                                    .append("  - Faces [")
                                    .append(String(faceARef.getId()))
                                    .append("] and [")
                                    .append(String(faceBRef.getId()))
                                    .append("] intersect improperly.\n");
                                return true;
                            }
                        }
                    }
                }
            }
        }

        return false;
    }

    /**
    Validates the no-self-intersection requirement stated for valid boundary
    models in [MANT1988].15.2, criterion 3.
    */
    /// BORROW: `solidRef`, `msgRef`: valid during the call
    public static validateFaceIntersectionsStrict(solidRef: PolyhedralBoundedSolid, msgRef: StringBuilder): boolean;
    /**
    Applies strict face/face intersection checks to preserve the validity
    condition from [MANT1988].15.2, criterion 3, using predicates from chapter
    [MANT1988].13.
    */
    /// BORROW: `solidRef`, `msgRef`: valid during the call
    public static validateFaceIntersectionsStrict(
        solidRef: PolyhedralBoundedSolid,
        numericContext: ToleranceContext,
        msgRef: StringBuilder,
    ): boolean;
    public static validateFaceIntersectionsStrict(
        solidRef: PolyhedralBoundedSolid,
        numericContextOrMsg: ToleranceContext | StringBuilder,
        maybeMsg?: StringBuilder,
    ): boolean {
        if (maybeMsg === undefined) {
            return PolyhedralBoundedSolidGeometricValidator.validateFaceIntersectionsStrict(
                solidRef,
                PolyhedralBoundedSolidNumericPolicy.forSolid(solidRef),
                numericContextOrMsg as StringBuilder,
            );
        }
        const numericContext = numericContextOrMsg as ToleranceContext;
        const msg = maybeMsg;
        const contact = PolyhedralBoundedSolidGeometricValidator.contactContext(numericContext);
        let i: number;
        let j: number;
        const n = solidRef.getPolygonsList().size();
        const faces: _PolyhedralBoundedSolidFace[] = new Array<_PolyhedralBoundedSolidFace>(n);
        let geometry: PolyhedralBoundedSolidFaceGeometry[];
        const margin: number[] = new Array<number>(n).fill(0.0);

        // Stage G (Fable5.2Analysis.md): planes are computed once per pass
        // instead of once per face pair and per point, and face pairs whose
        // grown boxes are apart are skipped. Every improper intersection has
        // a witness point that lies in both grown boxes: a vertex of one face
        // inside the other, the point where an edge pierces a face, or a
        // crossing of two coplanar edges.
        geometry = PolyhedralBoundedSolidFaceGeometry.of(solidRef);
        for (i = 0; i < n; i++) {
            faces[i] = solidRef.getPolygonsList().get(i)!;
            margin[i] = geometry[i]!.containmentMargin(contact.bigEpsilon());
        }
        for (i = 0; i < n; i++) {
            for (j = i + 1; j < n; j++) {
                if (geometry[i]!.boxSeparatedFrom(geometry[j]!, margin[i]! + margin[j]!)) {
                    continue;
                }
                if (
                    PolyhedralBoundedSolidGeometricValidator.facesHaveImproperIntersection(
                        faces[i]!,
                        faces[j]!,
                        geometry[i]!,
                        geometry[j]!,
                        contact,
                        msg,
                    )
                ) {
                    return false;
                }
            }
        }
        return true;
    }

    /**
    Area below which a face is collapsed: VSDK.EPSILON scaled by the square
    of the model scale, so that it equals EPSILON for models of unit size and
    is invariant under a uniform change of units.
    */
    public static collapsedFaceAreaThreshold(numericContext: ToleranceContext): number {
        return VSDK.EPSILON * numericContext.modelScale() * numericContext.modelScale();
    }

    /**
    Area of a face: half the length of the Newell vector summed over all its
    loops, so inner loops (holes, oriented the other way) are subtracted.
    */
    /// BORROW: `faceRef`: valid during the call
    public static faceArea(faceRef: _PolyhedralBoundedSolidFace): number {
        let nx = 0.0;
        let ny = 0.0;
        let nz = 0.0;
        let i: number;

        for (i = 0; i < faceRef.getBoundariesList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const loopRef = faceRef.getBoundariesList().get(i);
            /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this function
            let startRef: _PolyhedralBoundedSolidHalfEdge;
            /// BORROW: `startRef`, `nextRef`; valid in this function
            let heRef: _PolyhedralBoundedSolidHalfEdge;
            if (loopRef === null || loopRef.getBoundaryStartHalfEdge() === null) {
                continue;
            }
            startRef = loopRef.getBoundaryStartHalfEdge()!;
            heRef = startRef;
            do {
                /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
                const nextRef = heRef.next();
                if (nextRef === null) {
                    break;
                }
                const p = heRef.getStartingVertex().getPosition();
                const q = nextRef.getStartingVertex().getPosition();
                nx += (p.y() - q.y()) * (p.z() + q.z());
                ny += (p.z() - q.z()) * (p.x() + q.x());
                nz += (p.x() - q.x()) * (p.y() + q.y());
                heRef = nextRef;
            } while (heRef !== startRef);
        }
        return 0.5 * Math.sqrt(nx * nx + ny * ny + nz * nz);
    }

    /**
    Rejects collapsed laminae. A lamina is a shell made of exactly two faces
    (which then share all their edges, back to back); it has zero volume and
    is a valid result. It is collapsed when its area is below
    collapsedFaceAreaThreshold. Small faces of shells that enclose volume
    (slivers of a tessellation) are not judged by this rule.
    */
    /// BORROW: `solidRef`, `msgRef`: valid during the call
    public static validateNoCollapsedLaminae(
        solidRef: PolyhedralBoundedSolid,
        numericContext: ToleranceContext,
        msgRef: StringBuilder,
    ): boolean {
        const threshold = PolyhedralBoundedSolidGeometricValidator.collapsedFaceAreaThreshold(numericContext);
        const shellOf = new Map<_PolyhedralBoundedSolidFace, number>();
        const shells: _PolyhedralBoundedSolidFace[][] = [];
        let ok = true;
        let i: number;

        for (i = 0; i < solidRef.getPolygonsList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const seedRef = solidRef.getPolygonsList().get(i)!;
            if (shellOf.has(seedRef)) {
                continue;
            }
            const shell: _PolyhedralBoundedSolidFace[] = [];
            const pending: _PolyhedralBoundedSolidFace[] = [];
            let pendingHead = 0;
            shellOf.set(seedRef, shells.length);
            pending.push(seedRef);
            while (pendingHead < pending.length) {
                /// BORROW: element of `pending`; valid in this function
                const faceRef = pending[pendingHead++]!;
                shell.push(faceRef);
                for (let j = 0; j < faceRef.getBoundariesList().size(); j++) {
                    /// BORROW: result of `CircularArrayList.get`; valid in this function
                    const loopRef = faceRef.getBoundariesList().get(j)!;
                    for (let k = 0; k < loopRef.getHalfEdgesList().size(); k++) {
                        /// BORROW: result of `CircularArrayList.get`; valid in this function
                        const heRef = loopRef.getHalfEdgesList().get(k)!;
                        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.mirrorHalfEdge`; valid in this function
                        const mateRef = heRef.getParentEdge() === null ? null : heRef.mirrorHalfEdge();
                        if (mateRef === null || mateRef.getParentLoop() === null) {
                            continue;
                        }
                        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getParentFace`; valid in this function
                        const otherRef = mateRef.getParentLoop().getParentFace();
                        if (otherRef !== null && !shellOf.has(otherRef)) {
                            shellOf.set(otherRef, shells.length);
                            pending.push(otherRef);
                        }
                    }
                }
            }
            shells.push(shell);
        }

        for (i = 0; i < shells.length; i++) {
            const shell = shells[i]!;
            if (shell.length !== 2) {
                continue;
            }
            const area = PolyhedralBoundedSolidGeometricValidator.faceArea(shell[0]!);
            if (area < threshold) {
                msgRef
                    .append("  - Lamina of faces [")
                    .append(String(shell[0]!.getId()))
                    .append("] and [")
                    .append(String(shell[1]!.getId()))
                    .append("] is collapsed: area ")
                    .append(Double.toString(area))
                    .append(" < ")
                    .append(Double.toString(threshold))
                    .append(".\n");
                ok = false;
            }
        }
        return ok;
    }

    /**
    Checks that no two distinct vertices in {@code solid} are geometrically
    coincident (distance ≤ {@code context.bigEpsilon()}).  Coincident vertices
    in a boolean operand can cause the null-edge connector of [MANT1988].15.7
    to produce "loose" half-edges and an empty result.
    @param solidRef solid to inspect.
    @param context tolerance context; use {@code forSolids(a,b)} for boolean
    operand pairs so both solids share the same scale.
    @param msgRef collects one line per coincident pair found.
    @return true when no coincident vertices are found.
    */
    /// BORROW: `solidRef`, `msgRef`: valid during the call
    public static validateNoCoincidentVertices(
        solidRef: PolyhedralBoundedSolid,
        context: ToleranceContext,
        msgRef: StringBuilder,
    ): boolean {
        let i: number;
        let j: number;
        let ok: boolean;
        /// BORROW: result of `CircularArrayList.get`; valid in this function
        let viRef: _PolyhedralBoundedSolidVertex | null;
        /// BORROW: result of `CircularArrayList.get`; valid in this function
        let vjRef: _PolyhedralBoundedSolidVertex | null;

        ok = true;
        for (i = 0; i < solidRef.getVerticesList().size(); i++) {
            viRef = solidRef.getVerticesList().get(i);
            if (viRef === null || viRef.getPosition() === null) {
                continue;
            }
            for (j = i + 1; j < solidRef.getVerticesList().size(); j++) {
                vjRef = solidRef.getVerticesList().get(j);
                if (vjRef === null || vjRef.getPosition() === null) {
                    continue;
                }
                if (
                    PolyhedralBoundedSolidNumericPolicy.pointsCoincident(
                        viRef.getPosition(),
                        vjRef.getPosition(),
                        context,
                    )
                ) {
                    msgRef
                        .append("  coincident vertices: v")
                        .append(String(viRef.getId()))
                        .append(" and v")
                        .append(String(vjRef.getId()))
                        .append(" at ")
                        .append(String(viRef.getPosition()))
                        .append("\n");
                    ok = false;
                }
            }
        }
        return ok;
    }

    /**
    Checks that {@code solid.getMaxFaceId()} and {@code solid.getMaxVertexId()}
    are consistent with the IDs actually present in the face and vertex lists.
    Specifically: no face id exceeds maxFaceId, no vertex id exceeds maxVertexId,
    and no two faces (or vertices) share the same id.
    @param solidRef solid to inspect.
    @param msgRef collects one line per violation found.
    @return true when IDs are unique and the stored maxima cover all elements.
    */
    /// BORROW: `solidRef`, `msgRef`: valid during the call
    public static validateUniqueFaceAndVertexIds(solidRef: PolyhedralBoundedSolid, msgRef: StringBuilder): boolean {
        let ok: boolean;
        let i: number;
        let j: number;
        /// BORROW: result of `CircularArrayList.get`; valid in this function
        let fiRef: _PolyhedralBoundedSolidFace | null;
        /// BORROW: result of `CircularArrayList.get`; valid in this function
        let fjRef: _PolyhedralBoundedSolidFace | null;
        /// BORROW: result of `CircularArrayList.get`; valid in this function
        let viRef: _PolyhedralBoundedSolidVertex | null;
        /// BORROW: result of `CircularArrayList.get`; valid in this function
        let vjRef: _PolyhedralBoundedSolidVertex | null;

        ok = true;

        for (i = 0; i < solidRef.getPolygonsList().size(); i++) {
            fiRef = solidRef.getPolygonsList().get(i);
            if (fiRef === null) {
                continue;
            }
            if (fiRef.getId() > solidRef.getMaxFaceId()) {
                msgRef
                    .append("  face id ")
                    .append(String(fiRef.getId()))
                    .append(" exceeds maxFaceId=")
                    .append(String(solidRef.getMaxFaceId()))
                    .append("\n");
                ok = false;
            }
            for (j = i + 1; j < solidRef.getPolygonsList().size(); j++) {
                fjRef = solidRef.getPolygonsList().get(j);
                if (fjRef !== null && fiRef.getId() === fjRef.getId()) {
                    msgRef.append("  duplicate face id=").append(String(fiRef.getId())).append("\n");
                    ok = false;
                }
            }
        }

        for (i = 0; i < solidRef.getVerticesList().size(); i++) {
            viRef = solidRef.getVerticesList().get(i);
            if (viRef === null) {
                continue;
            }
            if (viRef.getId() > solidRef.getMaxVertexId()) {
                msgRef
                    .append("  vertex id ")
                    .append(String(viRef.getId()))
                    .append(" exceeds maxVertexId=")
                    .append(String(solidRef.getMaxVertexId()))
                    .append("\n");
                ok = false;
            }
            for (j = i + 1; j < solidRef.getVerticesList().size(); j++) {
                vjRef = solidRef.getVerticesList().get(j);
                if (vjRef !== null && viRef.getId() === vjRef.getId()) {
                    msgRef.append("  duplicate vertex id=").append(String(viRef.getId())).append("\n");
                    ok = false;
                }
            }
        }

        return ok;
    }
}

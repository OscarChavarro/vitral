//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

import { Double } from "../../../../../../java/lang/Double.js";
import type { StringBuilder } from "../../../../../../java/lang/StringBuilder.js";
import { VSDK } from "../../../../common/VSDK.js";
import { Vector2Dd } from "../../../../common/linealAlgebra/Vector2Dd.js";
import type { Vector3Dd } from "../../../../common/linealAlgebra/Vector3Dd.js";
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

    public static extractPointsFromFace(face: _PolyhedralBoundedSolidFace): Vector3Dd[] | null {
        let test = true;
        const points: Vector3Dd[] = [];
        let j: number;

        for (j = 0; j < face.getBoundariesList().size(); j++) {
            let he: _PolyhedralBoundedSolidHalfEdge | null;

            const loop = face.getBoundariesList().get(j)!;
            he = loop.getBoundaryStartHalfEdge();
            if (he === null) {
                test = false;
                break;
            }
            const heStart = he;
            do {
                he = he!.next();
                if (he === null) {
                    test = false;
                    break;
                }
                points.push(he.getStartingVertex().getPosition());
            } while (he !== heStart);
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
    public static validateFaceIsPlanar(
        face: _PolyhedralBoundedSolidFace,
        numericContext?: ToleranceContext | null,
    ): boolean {
        if (numericContext === undefined) {
            return PolyhedralBoundedSolidGeometricValidator.validateFaceIsPlanar(
                face,
                PolyhedralBoundedSolidNumericPolicy.forFace(face),
            );
        }
        const points = PolyhedralBoundedSolidGeometricValidator.extractPointsFromFace(face);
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
    public static validateAllFacesPlanarityAndPlanes(solid: PolyhedralBoundedSolid, msg: StringBuilder): boolean;
    /**
    Applies the face-planarity and face-equation checks corresponding to
    [MANT1988].10.2.1 and [MANT1988].13.1 to every face of the solid.
    */
    public static validateAllFacesPlanarityAndPlanes(
        solid: PolyhedralBoundedSolid,
        numericContext: ToleranceContext | null,
        msg: StringBuilder,
    ): boolean;
    /**
    As the overload without the flag; with it, a face without area (below
    collapsedFaceAreaThreshold) needs no plane.
    @param acceptingFacesWithoutArea true to let a face whose area is below
    collapsedFaceAreaThreshold go without a plane: the faces of wires and of
    isolated vertices, which go and come back along their edges
    */
    public static validateAllFacesPlanarityAndPlanes(
        solid: PolyhedralBoundedSolid,
        numericContext: ToleranceContext | null,
        acceptingFacesWithoutArea: boolean,
        msg: StringBuilder,
    ): boolean;
    public static validateAllFacesPlanarityAndPlanes(
        solid: PolyhedralBoundedSolid,
        numericContextOrMsg: ToleranceContext | StringBuilder | null,
        flagOrMsg?: boolean | StringBuilder,
        maybeMsg?: StringBuilder,
    ): boolean {
        if (flagOrMsg === undefined) {
            return PolyhedralBoundedSolidGeometricValidator.validateAllFacesPlanarityAndPlanes(
                solid,
                PolyhedralBoundedSolidNumericPolicy.forSolid(solid),
                false,
                numericContextOrMsg as StringBuilder,
            );
        }
        if (maybeMsg === undefined) {
            return PolyhedralBoundedSolidGeometricValidator.validateAllFacesPlanarityAndPlanes(
                solid,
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
        for (i = 0; i < solid.getPolygonsList().size(); i++) {
            const face = solid.getPolygonsList().get(i)!;
            if (acceptingFacesWithoutArea && PolyhedralBoundedSolidGeometricValidator.faceArea(face) < areaThreshold) {
                continue;
            }
            if (PolyhedralBoundedSolidGeometricValidator.validateFaceIsPlanar(face, numericContext)) {
                if (face.getContainingPlane() === null) {
                    msg.append("  - Face [")
                        .append(String(face.getId()))
                        .append("] was not able to compute containing plane\n");
                    test = false;
                }
            } else {
                msg.append("  - Face [").append(String(face.getId())).append("] is not coplanar\n");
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
    public static validateConsistentFaceOrientations(
        solid: PolyhedralBoundedSolid | null,
        msg: StringBuilder | null,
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
    public static validateConsistentFaceOrientations(
        solid: PolyhedralBoundedSolid | null,
        numericContext: ToleranceContext | null,
        msg: StringBuilder | null,
    ): boolean;
    public static validateConsistentFaceOrientations(
        solid: PolyhedralBoundedSolid | null,
        numericContextOrMsg: ToleranceContext | StringBuilder | null,
        maybeMsg?: StringBuilder | null,
    ): boolean {
        if (maybeMsg === undefined) {
            return PolyhedralBoundedSolidGeometricValidator.validateConsistentFaceOrientations(
                solid,
                PolyhedralBoundedSolidNumericPolicy.forSolid(solid),
                numericContextOrMsg as StringBuilder | null,
            );
        }
        let numericContext = numericContextOrMsg as ToleranceContext | null;
        const msg = maybeMsg;
        let i: number;
        let test: boolean;

        if (solid === null || solid.getPolygonsList() === null || solid.getPolygonsList().size() === 0) {
            return true;
        }
        if (numericContext === null) {
            numericContext = PolyhedralBoundedSolidNumericPolicy.defaultContext();
        }
        test = true;
        for (i = 0; i < solid.getPolygonsList().size(); i++) {
            const face = solid.getPolygonsList().get(i)!;
            if (!PolyhedralBoundedSolidGeometricValidator.faceAgreesWithNeighbours(face, msg)) {
                test = false;
            }
        }
        return test;
    }

    private static readonly INVERTED_FACE_THRESHOLD = 0.5;

    private static faceAgreesWithNeighbours(
        face: _PolyhedralBoundedSolidFace | null,
        msg: StringBuilder | null,
    ): boolean {
        let i: number;
        let j: number;
        let neighbourCount: number;
        let anomalousCount: number;
        let worstDot: number;

        if (face === null || face.getBoundariesList() === null || face.getBoundariesList().size() === 0) {
            return true;
        }
        const planeF = face.getContainingPlane();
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
        for (i = 0; i < face.getBoundariesList().size(); i++) {
            const loop: _PolyhedralBoundedSolidLoop | null = face.getBoundariesList().get(i);
            if (loop === null || loop.getHalfEdgesList() === null) {
                continue;
            }
            for (j = 0; j < loop.getHalfEdgesList().size(); j++) {
                const he: _PolyhedralBoundedSolidHalfEdge | null = loop.getHalfEdgesList().get(j);
                if (he === null || he.mirrorHalfEdge() === null || he.mirrorHalfEdge()!.getParentLoop() === null) {
                    continue;
                }
                const neighbour: _PolyhedralBoundedSolidFace | null = he
                    .mirrorHalfEdge()!
                    .getParentLoop()
                    .getParentFace();
                if (neighbour === null || neighbour === face) {
                    continue;
                }
                const planeN = neighbour.getContainingPlane();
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
            if (msg !== null) {
                msg.append("  - Face [")
                    .append(String(face.getId()))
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

    private static dominantCoordinateForFace(face: _PolyhedralBoundedSolidFace): number {
        const n = face.getContainingPlane()!.getNormal();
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
    private static edgesMeetOnlyAtSharedVertex(
        heA: _PolyhedralBoundedSolidHalfEdge,
        heB: _PolyhedralBoundedSolidHalfEdge,
        dominantCoordinate: number,
        numericContext: ToleranceContext,
    ): boolean {
        const a1 = heA.getStartingVertex();
        const a2 = heA.next()!.getStartingVertex();
        const b1 = heB.getStartingVertex();
        const b2 = heB.next()!.getStartingVertex();
        let shared: _PolyhedralBoundedSolidVertex;

        if (a1 === b1 || a1 === b2) {
            shared = a1;
        } else if (a2 === b1 || a2 === b2) {
            shared = a2;
        } else {
            return false;
        }
        const p = PolyhedralBoundedSolidGeometricValidator.projectPointTo2D(shared.getPosition(), dominantCoordinate);
        const a = PolyhedralBoundedSolidGeometricValidator.projectPointTo2D(
            (shared === a1 ? a2 : a1).getPosition(),
            dominantCoordinate,
        );
        const b = PolyhedralBoundedSolidGeometricValidator.projectPointTo2D(
            (shared === b1 ? b2 : b1).getPosition(),
            dominantCoordinate,
        );
        const linearTolerance = PolyhedralBoundedSolidNumericPolicy.linearTolerance2D(numericContext);

        return (
            !PolyhedralBoundedSolidGeometricValidator.pointOnSegment2D(a, p, b, linearTolerance) &&
            !PolyhedralBoundedSolidGeometricValidator.pointOnSegment2D(b, p, a, linearTolerance)
        );
    }

    private static loopHasSelfIntersection(
        face: _PolyhedralBoundedSolidFace,
        loop: _PolyhedralBoundedSolidLoop,
        numericContext: ToleranceContext,
        msg: StringBuilder,
    ): boolean {
        const n = loop.getHalfEdgesList().size();
        if (n < 3) {
            msg.append("  - Face [").append(String(face.getId())).append("] has a loop with fewer than 3 edges.\n");
            return true;
        }

        const dominantCoordinate = PolyhedralBoundedSolidGeometricValidator.dominantCoordinateForFace(face);
        let i: number;
        let j: number;
        for (i = 0; i < n; i++) {
            const heA = loop.getHalfEdgesList().get(i)!;
            const heANext = heA.next();
            if (heANext === null) {
                msg.append("  - Face [")
                    .append(String(face.getId()))
                    .append("] has a non-closed loop during strict validation.\n");
                return true;
            }
            const a1 = PolyhedralBoundedSolidGeometricValidator.projectPointTo2D(
                heA.getStartingVertex().getPosition(),
                dominantCoordinate,
            );
            const a2 = PolyhedralBoundedSolidGeometricValidator.projectPointTo2D(
                heANext.getStartingVertex().getPosition(),
                dominantCoordinate,
            );

            for (j = i + 1; j < n; j++) {
                if (j === (i + 1) % n || i === (j + 1) % n) {
                    continue;
                }
                const heB = loop.getHalfEdgesList().get(j)!;
                const heBNext = heB.next();
                if (heBNext === null) {
                    msg.append("  - Face [")
                        .append(String(face.getId()))
                        .append("] has a non-closed loop during strict validation.\n");
                    return true;
                }
                const b1 = PolyhedralBoundedSolidGeometricValidator.projectPointTo2D(
                    heB.getStartingVertex().getPosition(),
                    dominantCoordinate,
                );
                const b2 = PolyhedralBoundedSolidGeometricValidator.projectPointTo2D(
                    heBNext.getStartingVertex().getPosition(),
                    dominantCoordinate,
                );

                if (
                    PolyhedralBoundedSolidGeometricValidator.segmentsIntersect2D(a1, a2, b1, b2, numericContext) &&
                    !PolyhedralBoundedSolidGeometricValidator.edgesMeetOnlyAtSharedVertex(
                        heA,
                        heB,
                        dominantCoordinate,
                        numericContext,
                    )
                ) {
                    msg.append("  - Face [").append(String(face.getId())).append("] has a self-intersecting loop.\n");
                    return true;
                }
            }
        }
        return false;
    }

    private static loopsIntersect(
        face: _PolyhedralBoundedSolidFace,
        loopA: _PolyhedralBoundedSolidLoop,
        loopB: _PolyhedralBoundedSolidLoop,
        numericContext: ToleranceContext,
        msg: StringBuilder,
    ): boolean {
        const dominantCoordinate = PolyhedralBoundedSolidGeometricValidator.dominantCoordinateForFace(face);
        let i: number;
        let j: number;
        for (i = 0; i < loopA.getHalfEdgesList().size(); i++) {
            const heA = loopA.getHalfEdgesList().get(i)!;
            const heANext = heA.next();
            if (heANext === null) {
                msg.append("  - Face [")
                    .append(String(face.getId()))
                    .append("] has a non-closed loop during strict validation.\n");
                return true;
            }
            const a1 = PolyhedralBoundedSolidGeometricValidator.projectPointTo2D(
                heA.getStartingVertex().getPosition(),
                dominantCoordinate,
            );
            const a2 = PolyhedralBoundedSolidGeometricValidator.projectPointTo2D(
                heANext.getStartingVertex().getPosition(),
                dominantCoordinate,
            );

            for (j = 0; j < loopB.getHalfEdgesList().size(); j++) {
                const heB = loopB.getHalfEdgesList().get(j)!;
                const heBNext = heB.next();
                if (heBNext === null) {
                    msg.append("  - Face [")
                        .append(String(face.getId()))
                        .append("] has a non-closed loop during strict validation.\n");
                    return true;
                }
                const b1 = PolyhedralBoundedSolidGeometricValidator.projectPointTo2D(
                    heB.getStartingVertex().getPosition(),
                    dominantCoordinate,
                );
                const b2 = PolyhedralBoundedSolidGeometricValidator.projectPointTo2D(
                    heBNext.getStartingVertex().getPosition(),
                    dominantCoordinate,
                );
                if (
                    PolyhedralBoundedSolidGeometricValidator.segmentsIntersect2D(a1, a2, b1, b2, numericContext) &&
                    !PolyhedralBoundedSolidGeometricValidator.edgesMeetOnlyAtSharedVertex(
                        heA,
                        heB,
                        dominantCoordinate,
                        numericContext,
                    )
                ) {
                    msg.append("  - Face [").append(String(face.getId())).append("] has intersecting loops.\n");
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
    public static validateLoopsStrict(solid: PolyhedralBoundedSolid, msg: StringBuilder): boolean;
    /**
    Enforces strict geometric loop consistency for the planar polygons assumed
    by [MANT1988].10.2.1 and manipulated by the geometric tools of chapter
    [MANT1988].13.
    */
    public static validateLoopsStrict(
        solid: PolyhedralBoundedSolid,
        numericContext: ToleranceContext,
        msg: StringBuilder,
    ): boolean;
    public static validateLoopsStrict(
        solid: PolyhedralBoundedSolid,
        numericContextOrMsg: ToleranceContext | StringBuilder,
        maybeMsg?: StringBuilder,
    ): boolean {
        if (maybeMsg === undefined) {
            return PolyhedralBoundedSolidGeometricValidator.validateLoopsStrict(
                solid,
                PolyhedralBoundedSolidNumericPolicy.forSolid(solid),
                numericContextOrMsg as StringBuilder,
            );
        }
        const numericContext = numericContextOrMsg as ToleranceContext;
        const msg = maybeMsg;
        const contact = PolyhedralBoundedSolidGeometricValidator.contactContext(numericContext);
        let i: number;
        let j: number;
        let k: number;
        for (i = 0; i < solid.getPolygonsList().size(); i++) {
            const face = solid.getPolygonsList().get(i)!;
            if (face.getContainingPlane() === null) {
                msg.append("  - Face [")
                    .append(String(face.getId()))
                    .append("] has no containing plane for strict checks.\n");
                return false;
            }

            for (j = 0; j < face.getBoundariesList().size(); j++) {
                const loop = face.getBoundariesList().get(j)!;
                if (PolyhedralBoundedSolidGeometricValidator.loopHasSelfIntersection(face, loop, contact, msg)) {
                    return false;
                }
            }
            for (j = 0; j < face.getBoundariesList().size(); j++) {
                for (k = j + 1; k < face.getBoundariesList().size(); k++) {
                    if (
                        PolyhedralBoundedSolidGeometricValidator.loopsIntersect(
                            face,
                            face.getBoundariesList().get(j)!,
                            face.getBoundariesList().get(k)!,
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
    private static facesAreCoplanar(
        faceA: _PolyhedralBoundedSolidFace,
        faceB: _PolyhedralBoundedSolidFace,
        planeA: InfinitePlane | null,
        planeB: InfinitePlane | null,
        numericContext: ToleranceContext,
    ): boolean {
        return (
            planeA !== null &&
            planeB !== null &&
            (PolyhedralBoundedSolidGeometricValidator.faceIsOnPlane(faceA, planeB, numericContext) ||
                PolyhedralBoundedSolidGeometricValidator.faceIsOnPlane(faceB, planeA, numericContext))
        );
    }

    /** True when all the vertices of the face are within the tolerance. */
    private static faceIsOnPlane(
        face: _PolyhedralBoundedSolidFace,
        plane: InfinitePlane,
        numericContext: ToleranceContext,
    ): boolean {
        let i: number;
        let j: number;

        for (i = 0; i < face.getBoundariesList().size(); i++) {
            const loop = face.getBoundariesList().get(i)!;
            for (j = 0; j < loop.getHalfEdgesList().size(); j++) {
                if (
                    Math.abs(plane.pointDistance(loop.getHalfEdgesList().get(j)!.getStartingVertex().getPosition())) >
                    numericContext.bigEpsilon()
                ) {
                    return false;
                }
            }
        }
        return true;
    }

    private static segmentSharesEndpoint(
        a: _PolyhedralBoundedSolidHalfEdge,
        b: _PolyhedralBoundedSolidHalfEdge,
    ): boolean {
        const an = a.next();
        const bn = b.next();
        if (an === null || bn === null) {
            return false;
        }
        const a0: _PolyhedralBoundedSolidVertex = a.getStartingVertex();
        const a1: _PolyhedralBoundedSolidVertex = an.getStartingVertex();
        const b0: _PolyhedralBoundedSolidVertex = b.getStartingVertex();
        const b1: _PolyhedralBoundedSolidVertex = bn.getStartingVertex();
        return a0 === b0 || a0 === b1 || a1 === b0 || a1 === b1;
    }

    private static vertexStrictlyInsideFace(
        v: _PolyhedralBoundedSolidVertex,
        face: _PolyhedralBoundedSolidFace,
        faceGeometry: PolyhedralBoundedSolidFaceGeometry,
        numericContext: ToleranceContext,
    ): boolean {
        const plane = faceGeometry.getPlane()!;
        if (plane.doContainmentTest(v.getPosition(), numericContext.bigEpsilon()) !== Geometry.LIMIT) {
            return false;
        }
        if (faceGeometry.projectionExcludes(v.getPosition(), numericContext.bigEpsilon())) {
            return false;
        }
        return face.testPointInside(v.getPosition(), numericContext.bigEpsilon(), plane) === Geometry.INSIDE;
    }

    private static edgePiercesFaceInterior(
        he: _PolyhedralBoundedSolidHalfEdge,
        face: _PolyhedralBoundedSolidFace,
        faceGeometry: PolyhedralBoundedSolidFaceGeometry,
        numericContext: ToleranceContext,
    ): boolean {
        const next = he.next();
        const plane = faceGeometry.getPlane();
        if (next === null || plane === null) {
            return false;
        }

        const p0 = he.getStartingVertex().getPosition();
        const p1 = next.getStartingVertex().getPosition();
        const d0 = plane.pointDistance(p0);
        const d1 = plane.pointDistance(p1);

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
        if (faceGeometry.projectionExcludes(p, numericContext.bigEpsilon())) {
            return false;
        }
        return face.testPointInside(p, numericContext.bigEpsilon(), plane) === Geometry.INSIDE;
    }

    private static facesHaveImproperIntersection(
        faceA: _PolyhedralBoundedSolidFace,
        faceB: _PolyhedralBoundedSolidFace,
        geometryA: PolyhedralBoundedSolidFaceGeometry,
        geometryB: PolyhedralBoundedSolidFaceGeometry,
        numericContext: ToleranceContext,
        msg: StringBuilder,
    ): boolean {
        let i: number;
        let j: number;
        let k: number;
        let he: _PolyhedralBoundedSolidHalfEdge;

        for (i = 0; i < faceA.getBoundariesList().size(); i++) {
            const loop = faceA.getBoundariesList().get(i)!;
            for (j = 0; j < loop.getHalfEdgesList().size(); j++) {
                he = loop.getHalfEdgesList().get(j)!;
                if (
                    geometryB.getPlane() !== null &&
                    PolyhedralBoundedSolidGeometricValidator.vertexStrictlyInsideFace(
                        he.getStartingVertex(),
                        faceB,
                        geometryB,
                        numericContext,
                    )
                ) {
                    msg.append("  - Faces [")
                        .append(String(faceA.getId()))
                        .append("] and [")
                        .append(String(faceB.getId()))
                        .append("] intersect improperly.\n");
                    return true;
                }
                if (
                    PolyhedralBoundedSolidGeometricValidator.edgePiercesFaceInterior(
                        he,
                        faceB,
                        geometryB,
                        numericContext,
                    )
                ) {
                    msg.append("  - Faces [")
                        .append(String(faceA.getId()))
                        .append("] and [")
                        .append(String(faceB.getId()))
                        .append("] intersect improperly.\n");
                    return true;
                }
            }
        }

        for (i = 0; i < faceB.getBoundariesList().size(); i++) {
            const loop = faceB.getBoundariesList().get(i)!;
            for (j = 0; j < loop.getHalfEdgesList().size(); j++) {
                he = loop.getHalfEdgesList().get(j)!;
                if (
                    geometryA.getPlane() !== null &&
                    PolyhedralBoundedSolidGeometricValidator.vertexStrictlyInsideFace(
                        he.getStartingVertex(),
                        faceA,
                        geometryA,
                        numericContext,
                    )
                ) {
                    msg.append("  - Faces [")
                        .append(String(faceA.getId()))
                        .append("] and [")
                        .append(String(faceB.getId()))
                        .append("] intersect improperly.\n");
                    return true;
                }
                if (
                    PolyhedralBoundedSolidGeometricValidator.edgePiercesFaceInterior(
                        he,
                        faceA,
                        geometryA,
                        numericContext,
                    )
                ) {
                    msg.append("  - Faces [")
                        .append(String(faceA.getId()))
                        .append("] and [")
                        .append(String(faceB.getId()))
                        .append("] intersect improperly.\n");
                    return true;
                }
            }
        }

        if (
            PolyhedralBoundedSolidGeometricValidator.facesAreCoplanar(
                faceA,
                faceB,
                geometryA.getPlane(),
                geometryB.getPlane(),
                numericContext,
            )
        ) {
            const dominantCoordinate = PolyhedralBoundedSolidGeometricValidator.dominantCoordinateForFace(faceA);
            for (i = 0; i < faceA.getBoundariesList().size(); i++) {
                const loopA = faceA.getBoundariesList().get(i)!;
                for (j = 0; j < loopA.getHalfEdgesList().size(); j++) {
                    const heA = loopA.getHalfEdgesList().get(j)!;
                    const heANext = heA.next();
                    if (heANext === null) {
                        continue;
                    }
                    const a1 = PolyhedralBoundedSolidGeometricValidator.projectPointTo2D(
                        heA.getStartingVertex().getPosition(),
                        dominantCoordinate,
                    );
                    const a2 = PolyhedralBoundedSolidGeometricValidator.projectPointTo2D(
                        heANext.getStartingVertex().getPosition(),
                        dominantCoordinate,
                    );

                    for (k = 0; k < faceB.getBoundariesList().size(); k++) {
                        const loopB = faceB.getBoundariesList().get(k)!;
                        for (let m = 0; m < loopB.getHalfEdgesList().size(); m++) {
                            const heB = loopB.getHalfEdgesList().get(m)!;
                            const heBNext = heB.next();
                            if (heBNext === null) {
                                continue;
                            }
                            if (heA.getParentEdge() === heB.getParentEdge()) {
                                continue;
                            }
                            const b1 = PolyhedralBoundedSolidGeometricValidator.projectPointTo2D(
                                heB.getStartingVertex().getPosition(),
                                dominantCoordinate,
                            );
                            const b2 = PolyhedralBoundedSolidGeometricValidator.projectPointTo2D(
                                heBNext.getStartingVertex().getPosition(),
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
                                !PolyhedralBoundedSolidGeometricValidator.segmentSharesEndpoint(heA, heB)
                            ) {
                                msg.append("  - Faces [")
                                    .append(String(faceA.getId()))
                                    .append("] and [")
                                    .append(String(faceB.getId()))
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
    public static validateFaceIntersectionsStrict(solid: PolyhedralBoundedSolid, msg: StringBuilder): boolean;
    /**
    Applies strict face/face intersection checks to preserve the validity
    condition from [MANT1988].15.2, criterion 3, using predicates from chapter
    [MANT1988].13.
    */
    public static validateFaceIntersectionsStrict(
        solid: PolyhedralBoundedSolid,
        numericContext: ToleranceContext,
        msg: StringBuilder,
    ): boolean;
    public static validateFaceIntersectionsStrict(
        solid: PolyhedralBoundedSolid,
        numericContextOrMsg: ToleranceContext | StringBuilder,
        maybeMsg?: StringBuilder,
    ): boolean {
        if (maybeMsg === undefined) {
            return PolyhedralBoundedSolidGeometricValidator.validateFaceIntersectionsStrict(
                solid,
                PolyhedralBoundedSolidNumericPolicy.forSolid(solid),
                numericContextOrMsg as StringBuilder,
            );
        }
        const numericContext = numericContextOrMsg as ToleranceContext;
        const msg = maybeMsg;
        const contact = PolyhedralBoundedSolidGeometricValidator.contactContext(numericContext);
        let i: number;
        let j: number;
        const n = solid.getPolygonsList().size();
        const faces: _PolyhedralBoundedSolidFace[] = new Array<_PolyhedralBoundedSolidFace>(n);
        let geometry: PolyhedralBoundedSolidFaceGeometry[];
        const margin: number[] = new Array<number>(n).fill(0.0);

        // Stage G (Fable5.2Analysis.md): planes are computed once per pass
        // instead of once per face pair and per point, and face pairs whose
        // grown boxes are apart are skipped. Every improper intersection has
        // a witness point that lies in both grown boxes: a vertex of one face
        // inside the other, the point where an edge pierces a face, or a
        // crossing of two coplanar edges.
        geometry = PolyhedralBoundedSolidFaceGeometry.of(solid);
        for (i = 0; i < n; i++) {
            faces[i] = solid.getPolygonsList().get(i)!;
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
    public static faceArea(face: _PolyhedralBoundedSolidFace): number {
        let nx = 0.0;
        let ny = 0.0;
        let nz = 0.0;
        let i: number;

        for (i = 0; i < face.getBoundariesList().size(); i++) {
            const loop = face.getBoundariesList().get(i);
            let start: _PolyhedralBoundedSolidHalfEdge;
            let he: _PolyhedralBoundedSolidHalfEdge;
            if (loop === null || loop.getBoundaryStartHalfEdge() === null) {
                continue;
            }
            start = loop.getBoundaryStartHalfEdge()!;
            he = start;
            do {
                const next = he.next();
                if (next === null) {
                    break;
                }
                const p = he.getStartingVertex().getPosition();
                const q = next.getStartingVertex().getPosition();
                nx += (p.y() - q.y()) * (p.z() + q.z());
                ny += (p.z() - q.z()) * (p.x() + q.x());
                nz += (p.x() - q.x()) * (p.y() + q.y());
                he = next;
            } while (he !== start);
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
    public static validateNoCollapsedLaminae(
        solid: PolyhedralBoundedSolid,
        numericContext: ToleranceContext,
        msg: StringBuilder,
    ): boolean {
        const threshold = PolyhedralBoundedSolidGeometricValidator.collapsedFaceAreaThreshold(numericContext);
        const shellOf = new Map<_PolyhedralBoundedSolidFace, number>();
        const shells: _PolyhedralBoundedSolidFace[][] = [];
        let ok = true;
        let i: number;

        for (i = 0; i < solid.getPolygonsList().size(); i++) {
            const seed = solid.getPolygonsList().get(i)!;
            if (shellOf.has(seed)) {
                continue;
            }
            const shell: _PolyhedralBoundedSolidFace[] = [];
            const pending: _PolyhedralBoundedSolidFace[] = [];
            let pendingHead = 0;
            shellOf.set(seed, shells.length);
            pending.push(seed);
            while (pendingHead < pending.length) {
                const face = pending[pendingHead++]!;
                shell.push(face);
                for (let j = 0; j < face.getBoundariesList().size(); j++) {
                    const loop = face.getBoundariesList().get(j)!;
                    for (let k = 0; k < loop.getHalfEdgesList().size(); k++) {
                        const he = loop.getHalfEdgesList().get(k)!;
                        const mate = he.getParentEdge() === null ? null : he.mirrorHalfEdge();
                        if (mate === null || mate.getParentLoop() === null) {
                            continue;
                        }
                        const other = mate.getParentLoop().getParentFace();
                        if (other !== null && !shellOf.has(other)) {
                            shellOf.set(other, shells.length);
                            pending.push(other);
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
                msg.append("  - Lamina of faces [")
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
    @param solid solid to inspect.
    @param context tolerance context; use {@code forSolids(a,b)} for boolean
    operand pairs so both solids share the same scale.
    @param msg collects one line per coincident pair found.
    @return true when no coincident vertices are found.
    */
    public static validateNoCoincidentVertices(
        solid: PolyhedralBoundedSolid,
        context: ToleranceContext,
        msg: StringBuilder,
    ): boolean {
        let i: number;
        let j: number;
        let ok: boolean;
        let vi: _PolyhedralBoundedSolidVertex | null;
        let vj: _PolyhedralBoundedSolidVertex | null;

        ok = true;
        for (i = 0; i < solid.getVerticesList().size(); i++) {
            vi = solid.getVerticesList().get(i);
            if (vi === null || vi.getPosition() === null) {
                continue;
            }
            for (j = i + 1; j < solid.getVerticesList().size(); j++) {
                vj = solid.getVerticesList().get(j);
                if (vj === null || vj.getPosition() === null) {
                    continue;
                }
                if (PolyhedralBoundedSolidNumericPolicy.pointsCoincident(vi.getPosition(), vj.getPosition(), context)) {
                    msg.append("  coincident vertices: v")
                        .append(String(vi.getId()))
                        .append(" and v")
                        .append(String(vj.getId()))
                        .append(" at ")
                        .append(String(vi.getPosition()))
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
    @param solid solid to inspect.
    @param msg collects one line per violation found.
    @return true when IDs are unique and the stored maxima cover all elements.
    */
    public static validateUniqueFaceAndVertexIds(solid: PolyhedralBoundedSolid, msg: StringBuilder): boolean {
        let ok: boolean;
        let i: number;
        let j: number;
        let fi: _PolyhedralBoundedSolidFace | null;
        let fj: _PolyhedralBoundedSolidFace | null;
        let vi: _PolyhedralBoundedSolidVertex | null;
        let vj: _PolyhedralBoundedSolidVertex | null;

        ok = true;

        for (i = 0; i < solid.getPolygonsList().size(); i++) {
            fi = solid.getPolygonsList().get(i);
            if (fi === null) {
                continue;
            }
            if (fi.getId() > solid.getMaxFaceId()) {
                msg.append("  face id ")
                    .append(String(fi.getId()))
                    .append(" exceeds maxFaceId=")
                    .append(String(solid.getMaxFaceId()))
                    .append("\n");
                ok = false;
            }
            for (j = i + 1; j < solid.getPolygonsList().size(); j++) {
                fj = solid.getPolygonsList().get(j);
                if (fj !== null && fi.getId() === fj.getId()) {
                    msg.append("  duplicate face id=").append(String(fi.getId())).append("\n");
                    ok = false;
                }
            }
        }

        for (i = 0; i < solid.getVerticesList().size(); i++) {
            vi = solid.getVerticesList().get(i);
            if (vi === null) {
                continue;
            }
            if (vi.getId() > solid.getMaxVertexId()) {
                msg.append("  vertex id ")
                    .append(String(vi.getId()))
                    .append(" exceeds maxVertexId=")
                    .append(String(solid.getMaxVertexId()))
                    .append("\n");
                ok = false;
            }
            for (j = i + 1; j < solid.getVerticesList().size(); j++) {
                vj = solid.getVerticesList().get(j);
                if (vj !== null && vi.getId() === vj.getId()) {
                    msg.append("  duplicate vertex id=").append(String(vi.getId())).append("\n");
                    ok = false;
                }
            }
        }

        return ok;
    }
}

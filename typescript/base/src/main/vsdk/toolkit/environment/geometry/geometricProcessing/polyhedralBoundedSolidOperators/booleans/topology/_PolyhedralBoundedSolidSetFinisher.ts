//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

import { ArrayList } from "../../../../../../../../java/util/ArrayList.js";
import { Vector3Dd } from "../../../../../../common/linealAlgebra/Vector3Dd.js";
import { Geometry } from "../../../../Geometry.js";
import { PolyhedralBoundedSolid } from "../../../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidEulerOperators } from "../../../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.js";
import { PolyhedralBoundedSolidFaceGeometry } from "../../../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolidFaceGeometry.js";
import { PolyhedralBoundedSolidGeometricValidator } from "../../../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolidGeometricValidator.js";
import { PolyhedralBoundedSolidNumericPolicy } from "../../../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.js";
import { PolyhedralBoundedSolidTopologyEditing } from "../../../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologyEditing.js";
import { _PolyhedralBoundedSolidFace } from "../../../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.js";
import { _PolyhedralBoundedSolidHalfEdge } from "../../../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.js";
import { _PolyhedralBoundedSolidLoop } from "../../../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.js";
import { SolidOperationFailedException } from "../../SolidOperationFailedException.js";
import { _PolyhedralBoundedSolidOperator } from "../../_PolyhedralBoundedSolidOperator.js";
import { _SetOperationContext } from "../_SetOperationContext.js";
import { _SetOperationTrace } from "../_SetOperationTrace.js";
import { _PolyhedralBoundedSolidSetNeighborhoodClassifier } from "../classification/_PolyhedralBoundedSolidSetNeighborhoodClassifier.js";
import { _PolyhedralBoundedSolidSetNonIntersectingClassifier } from "../classification/_PolyhedralBoundedSolidSetNonIntersectingClassifier.js";
import { _SetOperationCurveRay } from "../classification/_SetOperationCurveRay.js";
import { _PolyhedralBoundedSolidSetIntersector } from "../intersection/_PolyhedralBoundedSolidSetIntersector.js";
import { _PolyhedralBoundedSolidFaceTriangulator } from "./_PolyhedralBoundedSolidFaceTriangulator.js";

/**
Finish stage (big phase 4) for set operations, corresponding to the answer
integration step of program [MANT1988].15.15.
*/
export class _PolyhedralBoundedSolidSetFinisher extends _PolyhedralBoundedSolidOperator {
    /** §9.2 instrumentation: faces triangulated in the most recent finish(). */
    private static lastTriangulatedFaceCount = 0;

    public static getLastTriangulatedFaceCount(): number {
        return _PolyhedralBoundedSolidSetFinisher.lastTriangulatedFaceCount;
    }

    /**
    Restores the planar-face invariant of [MANT1988].10.2.1. The vertices
    that the operation adds to a face are on its plane up to the tolerance
    only, and the faces that it joins can have different normals, so some
    faces of the result need to be divided in triangles.
    */
    public static triangulateNonPlanarFaces(solid: PolyhedralBoundedSolid): void {
        let i: number;
        let safetyCount: number;
        let maxIterations: number;
        let initialCount: number;

        _PolyhedralBoundedSolidSetFinisher.lastTriangulatedFaceCount = 0;
        i = 0;
        safetyCount = 0;
        initialCount = solid.getPolygonsList().size();
        maxIterations = 50 * (initialCount + 1);
        while (i < solid.getPolygonsList().size() && safetyCount < maxIterations) {
            let face: _PolyhedralBoundedSolidFace;
            let loopSize: number;

            safetyCount++;
            face = solid.getPolygonsList().get(i)!;
            if (PolyhedralBoundedSolidGeometricValidator.validateFaceIsPlanar(face)) {
                i++;
                continue;
            }
            loopSize = face.getBoundariesList().get(0)!.getHalfEdgesList().size();
            if (face.getBoundariesList().size() === 1 && loopSize <= 3) {
                // Degenerate or collinear small face.
                let loop0: _PolyhedralBoundedSolidLoop = face.getBoundariesList().get(0)!;
                // §9.5-degenerate: size-1 self-referential face with orphaned
                // mirror cannot be killed via lkef. Prune it directly — the
                // edge is dangling (mirror has no parentLoop) so removing the
                // face and edge is safe and leaves the solid consistent.
                if (
                    loopSize === 1 &&
                    loop0.getHalfEdgesList().get(0) !== null &&
                    loop0.getHalfEdgesList().get(0)!.next() === loop0.getHalfEdgesList().get(0)
                ) {
                    let h0: _PolyhedralBoundedSolidHalfEdge = loop0.getHalfEdgesList().get(0)!;
                    if (h0.mirrorHalfEdge() === null || h0.mirrorHalfEdge()!.getParentLoop() === null) {
                        solid.getPolygonsList().remove(i);
                        if (h0.getParentEdge() !== null) {
                            let edgeIdx: number;
                            for (edgeIdx = 0; edgeIdx < solid.getEdgesList().size(); edgeIdx++) {
                                if (solid.getEdgesList().get(edgeIdx) === h0.getParentEdge()) {
                                    solid.getEdgesList().remove(edgeIdx);
                                    break;
                                }
                            }
                        }
                        continue; // don't increment i: next face slides to i
                    }
                }
                // Try to absorb into adjacent face via lkef. When lkef
                // succeeds, the absorbed vertices may make the adjacent face
                // non-planar; restart the scan from index 0 so it is re-checked.
                let killed = false;
                let k: number;
                for (k = 0; k < loop0.getHalfEdgesList().size(); k++) {
                    let h: _PolyhedralBoundedSolidHalfEdge = loop0.getHalfEdgesList().get(k)!;
                    if (
                        h !== null &&
                        h.mirrorHalfEdge() !== null &&
                        h.mirrorHalfEdge()!.getParentLoop() !== null &&
                        h.mirrorHalfEdge()!.getParentLoop().getParentFace() !== face
                    ) {
                        PolyhedralBoundedSolidEulerOperators.lkef(solid, h.mirrorHalfEdge()!, h);
                        killed = true;
                        break;
                    }
                }
                if (killed) {
                    i = 0; // restart to re-check faces that absorbed the triangle
                } else {
                    i++;
                }
                continue;
            }
            _PolyhedralBoundedSolidSetFinisher.lastTriangulatedFaceCount +=
                _PolyhedralBoundedSolidFaceTriangulator.triangulate(solid, face);
            i++;
        }
    }

    /** Adds to `reached` every face connected to `seed` through edges. */
    private static flood(
        seed: _PolyhedralBoundedSolidFace,
        reached: Map<_PolyhedralBoundedSolidFace, boolean>,
        component: ArrayList<_PolyhedralBoundedSolidFace> | null,
    ): void {
        let pending: ArrayList<_PolyhedralBoundedSolidFace> = new ArrayList<_PolyhedralBoundedSolidFace>();
        let i: number;

        if (seed === null || reached.has(seed)) {
            return;
        }
        reached.set(seed, true);
        pending.add(seed);
        while (!pending.isEmpty()) {
            let face: _PolyhedralBoundedSolidFace = pending.remove(pending.size() - 1);
            if (component !== null) {
                component.add(face);
            }
            for (i = 0; i < face.getBoundariesList().size(); i++) {
                let loop: _PolyhedralBoundedSolidLoop = face.getBoundariesList().get(i)!;
                let start: _PolyhedralBoundedSolidHalfEdge = loop.getBoundaryStartHalfEdge()!;
                let he: _PolyhedralBoundedSolidHalfEdge = start;
                let guard = loop.getHalfEdgesList().size();
                if (start === null) {
                    continue;
                }
                do {
                    let mate: _PolyhedralBoundedSolidHalfEdge = he.mirrorHalfEdge()!;
                    if (
                        mate !== null &&
                        mate.getParentLoop() !== null &&
                        mate.getParentLoop().getParentFace() !== null &&
                        !reached.has(mate.getParentLoop().getParentFace())
                    ) {
                        reached.set(mate.getParentLoop().getParentFace(), true);
                        pending.add(mate.getParentLoop().getParentFace());
                    }
                    he = he.next()!;
                    guard--;
                } while (he !== null && he !== start && guard >= 0);
            }
        }
    }

    //= Shells that the curve does not cut =================================

    /**
    One face of every shell of `solid` that no cut reaches and that the
    result takes. The whole shell is on the same side of `other`: the one of
    any of its points that is not a plain contact.
    @param cutFaces faces that lead to every part of `solid` that has been
           cut
    @param other the other solid, as it was before the operation edited it
    */
    private static shellsToKeep(
        which: number,
        solid: PolyhedralBoundedSolid,
        cutFaces: ArrayList<_PolyhedralBoundedSolidFace>,
        other: PolyhedralBoundedSolid,
        op: number,
    ): ArrayList<_PolyhedralBoundedSolidFace> {
        let seeds: ArrayList<_PolyhedralBoundedSolidFace> = new ArrayList<_PolyhedralBoundedSolidFace>();
        let reached: Map<_PolyhedralBoundedSolidFace, boolean> = new Map<_PolyhedralBoundedSolidFace, boolean>();
        let otherFaces: PolyhedralBoundedSolidFaceGeometry[] | null = null;
        let i: number;

        for (i = 0; i < cutFaces.size(); i++) {
            _PolyhedralBoundedSolidSetFinisher.flood(cutFaces.get(i), reached, null);
        }
        for (i = 0; i < solid.getPolygonsList().size(); i++) {
            let face: _PolyhedralBoundedSolidFace = solid.getPolygonsList().get(i)!;
            if (reached.has(face)) {
                continue;
            }
            let shell: ArrayList<_PolyhedralBoundedSolidFace> = new ArrayList<_PolyhedralBoundedSolidFace>();
            _PolyhedralBoundedSolidSetFinisher.flood(face, reached, shell);
            if (otherFaces === null) {
                otherFaces = PolyhedralBoundedSolidFaceGeometry.of(other);
            }
            let inside = _PolyhedralBoundedSolidSetFinisher.shellCountsAsInside(which, shell, other, otherFaces, op);
            if (_PolyhedralBoundedSolidSetNeighborhoodClassifier.isKept(which, inside, op)) {
                seeds.add(face);
                _SetOperationTrace.tracePipelineSummary(
                    "finish keeps a whole shell of " +
                        shell.size() +
                        " faces, counted as " +
                        (inside ? "inside" : "outside") +
                        " the other solid",
                );
            }
        }
        return seeds;
    }

    /**
    A point away from the other surface decides. Only a shell that is all
    over the other surface is decided by the faces that they share.
    */
    private static shellCountsAsInside(
        which: number,
        shell: ArrayList<_PolyhedralBoundedSolidFace>,
        other: PolyhedralBoundedSolid,
        otherFaces: PolyhedralBoundedSolidFaceGeometry[],
        op: number,
    ): boolean {
        let tolerance = _PolyhedralBoundedSolidSetIntersector.reach(1.0);
        let sharedOrientation = 0;
        let i: number;

        for (i = 0; i < shell.size(); i++) {
            let face: _PolyhedralBoundedSolidFace = shell.get(i);
            let witness = _PolyhedralBoundedSolidSetNonIntersectingClassifier.faceInteriorWitness(face);
            if (witness === null) {
                continue;
            }
            let status = _PolyhedralBoundedSolidSetNonIntersectingClassifier.classifyPointAgainstSolid(
                other,
                otherFaces,
                witness,
                tolerance,
            );
            if (status !== Geometry.LIMIT) {
                return status === Geometry.INSIDE;
            }
            if (sharedOrientation === 0) {
                sharedOrientation = _PolyhedralBoundedSolidSetFinisher.orientationOfSharedSurface(
                    face,
                    witness,
                    other,
                    otherFaces,
                );
            }
        }
        if (sharedOrientation !== 0) {
            return _PolyhedralBoundedSolidSetNeighborhoodClassifier.sharedSurfaceCountsAsInside(
                which,
                sharedOrientation > 0,
                op,
            );
        }
        throw new SolidOperationFailedException(
            "Boolean operation cannot tell on which side of the other solid " +
                "a shell of " +
                shell.size() +
                " faces lies",
        );
    }

    /**
    1 or -1 when `point`, inside `face`, is on a parallel face of `other`
    with the same or the opposite normal; 0 when it is on none.
    */
    private static orientationOfSharedSurface(
        face: _PolyhedralBoundedSolidFace,
        point: Vector3Dd,
        other: PolyhedralBoundedSolid,
        otherFaces: PolyhedralBoundedSolidFaceGeometry[],
    ): number {
        let normal: Vector3Dd = face.getContainingPlane()!.getNormal();
        let tolerance = _PolyhedralBoundedSolidSetIntersector.reach(1.0);
        let i: number;

        for (i = 0; i < otherFaces.length; i++) {
            let plane = otherFaces[i]!.getPlane();
            if (
                plane !== null &&
                Math.abs(plane.pointDistance(point)) <= tolerance &&
                PolyhedralBoundedSolidNumericPolicy.unitVectorsParallel(
                    normal,
                    plane.getNormal(),
                    _PolyhedralBoundedSolidOperator.numericContext,
                ) &&
                other.getPolygonsList().get(i)!.testPointInside(point, tolerance, plane) !== Geometry.OUTSIDE
            ) {
                return normal.dotProduct(plane.getNormal()) > 0.0 ? 1 : -1;
            }
        }
        return 0;
    }

    //= Answer integration =================================================

    /**
    Answer of the operation when the surfaces of the solids do not cross
    ([MANT1988] Sec. 15.4): the shells of each one that the result takes.
    The solids must not have been edited.
    */
    public static finishWithoutCurve(
        solidA: PolyhedralBoundedSolid,
        solidB: PolyhedralBoundedSolid,
        outRes: PolyhedralBoundedSolid,
        op: number,
    ): void {
        _PolyhedralBoundedSolidSetFinisher.finish(
            solidA,
            solidB,
            solidA,
            solidB,
            outRes,
            op,
            new _SetOperationContext(1.0),
        );
    }

    /**
    Answer integrator for the set operations ([MANT1988] Program 15.15):
    separates the solids along the null faces left by connect, takes from
    each one the parts that belong to the result and glues them.
    @param originalA solid A before the operation edited it
    @param originalB solid B before the operation edited it
    */
    public static finish(
        inSolidA: PolyhedralBoundedSolid,
        inSolidB: PolyhedralBoundedSolid,
        originalA: PolyhedralBoundedSolid,
        originalB: PolyhedralBoundedSolid,
        outRes: PolyhedralBoundedSolid,
        op: number,
        ctx: _SetOperationContext,
    ): void {
        let keptA: ArrayList<_PolyhedralBoundedSolidFace> = new ArrayList<_PolyhedralBoundedSolidFace>();
        let keptB: ArrayList<_PolyhedralBoundedSolidFace> = new ArrayList<_PolyhedralBoundedSolidFace>();
        let cutA: ArrayList<_PolyhedralBoundedSolidFace> = new ArrayList<_PolyhedralBoundedSolidFace>();
        let cutB: ArrayList<_PolyhedralBoundedSolidFace> = new ArrayList<_PolyhedralBoundedSolidFace>();
        let curves = ctx.getSonfa() === null ? 0 : ctx.getSonfa()!.size();
        let i: number;

        _SetOperationTrace.tracePipelineSummary("finish start op=" + op + " curves=" + curves);
        for (i = 0; i < curves; i++) {
            keptA.add(
                _PolyhedralBoundedSolidSetFinisher.openNullFace(
                    _SetOperationCurveRay.A,
                    inSolidA,
                    ctx.getSonfa()!.get(i),
                    ctx,
                    op,
                    cutA,
                ),
            );
            keptB.add(
                _PolyhedralBoundedSolidSetFinisher.openNullFace(
                    _SetOperationCurveRay.B,
                    inSolidB,
                    ctx.getSonfb()!.get(i),
                    ctx,
                    op,
                    cutB,
                ),
            );
        }

        // Shells that the curve does not reach are not connected to any
        // null face. Both lists are made before a solid is taken apart.
        let wholeShellsOfA: ArrayList<_PolyhedralBoundedSolidFace> = _PolyhedralBoundedSolidSetFinisher.shellsToKeep(
            _SetOperationCurveRay.A,
            inSolidA,
            cutA,
            originalB,
            op,
        );
        let wholeShellsOfB: ArrayList<_PolyhedralBoundedSolidFace> = _PolyhedralBoundedSolidSetFinisher.shellsToKeep(
            _SetOperationCurveRay.B,
            inSolidB,
            cutB,
            originalA,
            op,
        );

        if (op === _PolyhedralBoundedSolidOperator.SUBTRACT) {
            inSolidB.revert();
        }
        for (i = 0; i < curves; i++) {
            _PolyhedralBoundedSolidOperator.movefac(keptA.get(i), outRes);
            _PolyhedralBoundedSolidOperator.movefac(keptB.get(i), outRes);
        }
        for (i = 0; i < wholeShellsOfA.size(); i++) {
            _PolyhedralBoundedSolidOperator.movefac(wholeShellsOfA.get(i), outRes);
        }
        for (i = 0; i < wholeShellsOfB.size(); i++) {
            _PolyhedralBoundedSolidOperator.movefac(wholeShellsOfB.get(i), outRes);
        }
        _PolyhedralBoundedSolidOperator.cleanup(outRes);

        for (i = 0; i < curves; i++) {
            _PolyhedralBoundedSolidSetFinisher.glue(outRes, keptA.get(i), keptB.get(i));
        }
        _PolyhedralBoundedSolidOperator.cleanup(outRes);
        _PolyhedralBoundedSolidSetFinisher.triangulateNonPlanarFaces(outRes);
        PolyhedralBoundedSolidTopologyEditing.compactIds(outRes);
        _SetOperationTrace.tracePipelineSummary(
            "finish end outRes faces=" +
                outRes.getPolygonsList().size() +
                " edges=" +
                outRes.getEdgesList().size() +
                " vertices=" +
                outRes.getVerticesList().size(),
        );
    }

    /**
    Gives each copy of the curve in a null face a face of its own, which
    separates the parts of the solid on the two sides of the curve.
    @return the face of the part that the result takes
    */
    private static openNullFace(
        which: number,
        solid: PolyhedralBoundedSolid,
        nullFace: _PolyhedralBoundedSolidFace,
        ctx: _SetOperationContext,
        op: number,
        cutFaces: ArrayList<_PolyhedralBoundedSolidFace>,
    ): _PolyhedralBoundedSolidFace {
        if (nullFace.getBoundariesList().size() !== 2) {
            throw new SolidOperationFailedException(
                "Boolean operation: a null face has " + nullFace.getBoundariesList().size() + " loops instead of 2",
            );
        }
        let other: _PolyhedralBoundedSolidFace = PolyhedralBoundedSolidEulerOperators.lmfkrh(
            solid,
            nullFace.getBoundariesList().get(1)!,
            solid.getMaxFaceId() + 1,
        );
        let inside = ctx
            .getInsideByVertex()
            .get(nullFace.getBoundariesList().get(0)!.getBoundaryStartHalfEdge()!.getStartingVertex());

        cutFaces.add(nullFace);
        cutFaces.add(other);
        return _PolyhedralBoundedSolidSetNeighborhoodClassifier.isKept(which, inside!, op) ? nullFace : other;
    }

    /**
    Glues the two copies of the curve ([MANT1988] Programs 12.9 and 15.15).
    The curve can pass more than once through a point, so the loops are
    matched by a segment and not by a vertex.
    */
    private static glue(
        solid: PolyhedralBoundedSolid,
        faceA: _PolyhedralBoundedSolidFace,
        faceB: _PolyhedralBoundedSolidFace,
    ): void {
        let h1: _PolyhedralBoundedSolidHalfEdge = faceA.getBoundariesList().get(0)!.getBoundaryStartHalfEdge()!;
        let start: _PolyhedralBoundedSolidHalfEdge = faceB.getBoundariesList().get(0)!.getBoundaryStartHalfEdge()!;
        let h2: _PolyhedralBoundedSolidHalfEdge = start;
        let h1next: _PolyhedralBoundedSolidHalfEdge;

        while (!_PolyhedralBoundedSolidSetFinisher.isSegmentOf(h1, h2.previous()!)) {
            h2 = h2.next()!;
            if (h2 === start) {
                throw new SolidOperationFailedException(
                    "Boolean operation: the two copies of the intersection " + "curve do not match",
                );
            }
        }
        if (
            faceA.getBoundariesList().get(0)!.getHalfEdgesList().size() !==
            faceB.getBoundariesList().get(0)!.getHalfEdgesList().size()
        ) {
            throw new SolidOperationFailedException(
                "Boolean operation: the two copies of the intersection " + "curve have different lengths",
            );
        }
        PolyhedralBoundedSolidEulerOperators.lkfmrh(solid, faceA, faceB);
        PolyhedralBoundedSolidEulerOperators.lmekr(solid, h1, h2);
        PolyhedralBoundedSolidEulerOperators.lkev(solid, h1.previous(), h2.previous());
        while (h1.next() !== h2) {
            h1next = h1.next()!;
            PolyhedralBoundedSolidEulerOperators.lmef(solid, h1.next(), h1.previous(), solid.getMaxFaceId() + 1);
            PolyhedralBoundedSolidEulerOperators.lkev(solid, h1.next(), h1.next()!.mirrorHalfEdge());
            PolyhedralBoundedSolidEulerOperators.lkef(solid, h1.mirrorHalfEdge()!, h1);
            h1 = h1next;
        }
        PolyhedralBoundedSolidEulerOperators.lkef(solid, h1.mirrorHalfEdge()!, h1);
    }

    /** True when `back` goes over the same segment as `he`, backwards. */
    private static isSegmentOf(he: _PolyhedralBoundedSolidHalfEdge, back: _PolyhedralBoundedSolidHalfEdge): boolean {
        let tolerance = _PolyhedralBoundedSolidOperator.numericContext.bigEpsilon();

        return he.vertexPositionMatch(back.next()!, tolerance) && he.next()!.vertexPositionMatch(back, tolerance);
    }
}

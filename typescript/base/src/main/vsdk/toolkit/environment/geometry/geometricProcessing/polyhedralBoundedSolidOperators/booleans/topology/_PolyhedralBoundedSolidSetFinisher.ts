//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

import { ArrayList } from "../../../../../../../../java/util/ArrayList.js";
import { Vector3Dd } from "../../../../../../mathCore/linealAlgebra/Vector3Dd.js";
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
    /// BORROW: `solidRef`: solid of the caller, read or edited in place
    public static triangulateNonPlanarFaces(solidRef: PolyhedralBoundedSolid): void {
        let i: number;
        let safetyCount: number;
        let maxIterations: number;
        let initialCount: number;

        _PolyhedralBoundedSolidSetFinisher.lastTriangulatedFaceCount = 0;
        i = 0;
        safetyCount = 0;
        initialCount = solidRef.getPolygonsList().size();
        maxIterations = 50 * (initialCount + 1);
        while (i < solidRef.getPolygonsList().size() && safetyCount < maxIterations) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            let faceRef: _PolyhedralBoundedSolidFace;
            let loopSize: number;

            safetyCount++;
            faceRef = solidRef.getPolygonsList().get(i)!;
            if (PolyhedralBoundedSolidGeometricValidator.validateFaceIsPlanar(faceRef)) {
                i++;
                continue;
            }
            loopSize = faceRef.getBoundariesList().get(0)!.getHalfEdgesList().size();
            if (faceRef.getBoundariesList().size() === 1 && loopSize <= 3) {
                // Degenerate or collinear small face.
                /// BORROW: result of `CircularArrayList.get`; valid in this function
                let loop0Ref: _PolyhedralBoundedSolidLoop = faceRef.getBoundariesList().get(0)!;
                // §9.5-degenerate: size-1 self-referential face with orphaned
                // mirror cannot be killed via lkef. Prune it directly — the
                // edge is dangling (mirror has no parentLoop) so removing the
                // face and edge is safe and leaves the solid consistent.
                if (
                    loopSize === 1 &&
                    loop0Ref.getHalfEdgesList().get(0) !== null &&
                    loop0Ref.getHalfEdgesList().get(0)!.next() === loop0Ref.getHalfEdgesList().get(0)
                ) {
                    /// BORROW: result of `CircularArrayList.get`; valid in this function
                    let h0Ref: _PolyhedralBoundedSolidHalfEdge = loop0Ref.getHalfEdgesList().get(0)!;
                    if (h0Ref.mirrorHalfEdge() === null || h0Ref.mirrorHalfEdge()!.getParentLoop() === null) {
                        solidRef.getPolygonsList().remove(i);
                        if (h0Ref.getParentEdge() !== null) {
                            let edgeIdx: number;
                            for (edgeIdx = 0; edgeIdx < solidRef.getEdgesList().size(); edgeIdx++) {
                                if (solidRef.getEdgesList().get(edgeIdx) === h0Ref.getParentEdge()) {
                                    solidRef.getEdgesList().remove(edgeIdx);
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
                for (k = 0; k < loop0Ref.getHalfEdgesList().size(); k++) {
                    /// BORROW: result of `CircularArrayList.get`; valid in this function
                    let hRef: _PolyhedralBoundedSolidHalfEdge = loop0Ref.getHalfEdgesList().get(k)!;
                    if (
                        hRef !== null &&
                        hRef.mirrorHalfEdge() !== null &&
                        hRef.mirrorHalfEdge()!.getParentLoop() !== null &&
                        hRef.mirrorHalfEdge()!.getParentLoop().getParentFace() !== faceRef
                    ) {
                        PolyhedralBoundedSolidEulerOperators.lkef(solidRef, hRef.mirrorHalfEdge()!, hRef);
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
                _PolyhedralBoundedSolidFaceTriangulator.triangulate(solidRef, faceRef);
            i++;
        }
    }

    /** Adds to `reached` every face connected to `seedRef` through edges. */
    /// ARENA: `seedRef`: face of the solid's `polygonsList`; released with the solid
    /// BORROW: `componentRef`: valid during the call
    private static flood(
        seedRef: _PolyhedralBoundedSolidFace,
        reached: Map<_PolyhedralBoundedSolidFace, boolean>,
        componentRef: ArrayList<_PolyhedralBoundedSolidFace> | null,
    ): void {
        let pending: ArrayList<_PolyhedralBoundedSolidFace> = new ArrayList<_PolyhedralBoundedSolidFace>();
        let i: number;

        if (seedRef === null || reached.has(seedRef)) {
            return;
        }
        reached.set(seedRef, true);
        pending.add(seedRef);
        while (!pending.isEmpty()) {
            /// BORROW: element of `pending`; valid in this function
            let faceRef: _PolyhedralBoundedSolidFace = pending.remove(pending.size() - 1);
            if (componentRef !== null) {
                componentRef.add(faceRef);
            }
            for (i = 0; i < faceRef.getBoundariesList().size(); i++) {
                /// BORROW: result of `CircularArrayList.get`; valid in this function
                let loopRef: _PolyhedralBoundedSolidLoop = faceRef.getBoundariesList().get(i)!;
                /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this function
                let startRef: _PolyhedralBoundedSolidHalfEdge = loopRef.getBoundaryStartHalfEdge()!;
                /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
                let heRef: _PolyhedralBoundedSolidHalfEdge = startRef;
                let guard = loopRef.getHalfEdgesList().size();
                if (startRef === null) {
                    continue;
                }
                do {
                    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.mirrorHalfEdge`; valid in this function
                    let mateRef: _PolyhedralBoundedSolidHalfEdge = heRef.mirrorHalfEdge()!;
                    if (
                        mateRef !== null &&
                        mateRef.getParentLoop() !== null &&
                        mateRef.getParentLoop().getParentFace() !== null &&
                        !reached.has(mateRef.getParentLoop().getParentFace())
                    ) {
                        reached.set(mateRef.getParentLoop().getParentFace(), true);
                        pending.add(mateRef.getParentLoop().getParentFace());
                    }
                    heRef = heRef.next()!;
                    guard--;
                } while (heRef !== null && heRef !== startRef && guard >= 0);
            }
        }
    }

    //= Shells that the curve does not cut =================================

    /**
    One face of every shell of `solidRef` that no cut reaches and that the
    result takes. The whole shell is on the same side of `otherRef`: the one of
    any of its points that is not a plain contact.
    @param cutFaces faces that lead to every part of `solidRef` that has been
           cut
    @param otherRef the other solid, as it was before the operation edited it
    */
    /// BORROW: `solidRef`: valid during the call
    /// BORROW: `otherRef`: solid of the caller, read or edited in place
    private static shellsToKeep(
        which: number,
        solidRef: PolyhedralBoundedSolid,
        cutFaces: ArrayList<_PolyhedralBoundedSolidFace>,
        otherRef: PolyhedralBoundedSolid,
        op: number,
    ): ArrayList<_PolyhedralBoundedSolidFace> {
        let seeds: ArrayList<_PolyhedralBoundedSolidFace> = new ArrayList<_PolyhedralBoundedSolidFace>();
        let reached: Map<_PolyhedralBoundedSolidFace, boolean> = new Map<_PolyhedralBoundedSolidFace, boolean>();
        let otherFaces: PolyhedralBoundedSolidFaceGeometry[] | null = null;
        let i: number;

        for (i = 0; i < cutFaces.size(); i++) {
            _PolyhedralBoundedSolidSetFinisher.flood(cutFaces.get(i), reached, null);
        }
        for (i = 0; i < solidRef.getPolygonsList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            let faceRef: _PolyhedralBoundedSolidFace = solidRef.getPolygonsList().get(i)!;
            if (reached.has(faceRef)) {
                continue;
            }
            let shell: ArrayList<_PolyhedralBoundedSolidFace> = new ArrayList<_PolyhedralBoundedSolidFace>();
            _PolyhedralBoundedSolidSetFinisher.flood(faceRef, reached, shell);
            if (otherFaces === null) {
                otherFaces = PolyhedralBoundedSolidFaceGeometry.of(otherRef);
            }
            let inside = _PolyhedralBoundedSolidSetFinisher.shellCountsAsInside(which, shell, otherRef, otherFaces, op);
            if (_PolyhedralBoundedSolidSetNeighborhoodClassifier.isKept(which, inside, op)) {
                seeds.add(faceRef);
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
    /// BORROW: `otherRef`: valid during the call
    private static shellCountsAsInside(
        which: number,
        shell: ArrayList<_PolyhedralBoundedSolidFace>,
        otherRef: PolyhedralBoundedSolid,
        otherFaces: PolyhedralBoundedSolidFaceGeometry[],
        op: number,
    ): boolean {
        let tolerance = _PolyhedralBoundedSolidSetIntersector.reach(1.0);
        let sharedOrientation = 0;
        let i: number;

        for (i = 0; i < shell.size(); i++) {
            /// BORROW: element of `shell`; valid in this function
            let faceRef: _PolyhedralBoundedSolidFace = shell.get(i);
            let witness = _PolyhedralBoundedSolidSetNonIntersectingClassifier.faceInteriorWitness(faceRef);
            if (witness === null) {
                continue;
            }
            let status = _PolyhedralBoundedSolidSetNonIntersectingClassifier.classifyPointAgainstSolid(
                otherRef,
                otherFaces,
                witness,
                tolerance,
            );
            if (status !== Geometry.LIMIT) {
                return status === Geometry.INSIDE;
            }
            if (sharedOrientation === 0) {
                sharedOrientation = _PolyhedralBoundedSolidSetFinisher.orientationOfSharedSurface(
                    faceRef,
                    witness,
                    otherRef,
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
    1 or -1 when `point`, inside `faceRef`, is on a parallel face of `otherRef`
    with the same or the opposite normal; 0 when it is on none.
    */
    /// BORROW: `faceRef`, `otherRef`: valid during the call
    private static orientationOfSharedSurface(
        faceRef: _PolyhedralBoundedSolidFace,
        point: Vector3Dd,
        otherRef: PolyhedralBoundedSolid,
        otherFaces: PolyhedralBoundedSolidFaceGeometry[],
    ): number {
        let normal: Vector3Dd = faceRef.getContainingPlane()!.getNormal();
        let tolerance = _PolyhedralBoundedSolidSetIntersector.reach(1.0);
        let i: number;

        for (i = 0; i < otherFaces.length; i++) {
            /// BORROW: result of `PolyhedralBoundedSolidFaceGeometry.getPlane`; valid in this function
            let planeRef = otherFaces[i]!.getPlane();
            if (
                planeRef !== null &&
                Math.abs(planeRef.pointDistance(point)) <= tolerance &&
                PolyhedralBoundedSolidNumericPolicy.unitVectorsParallel(
                    normal,
                    planeRef.getNormal(),
                    _PolyhedralBoundedSolidOperator.numericContext,
                ) &&
                otherRef.getPolygonsList().get(i)!.testPointInside(point, tolerance, planeRef) !== Geometry.OUTSIDE
            ) {
                return normal.dotProduct(planeRef.getNormal()) > 0.0 ? 1 : -1;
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
    /// BORROW: `solidARef`, `solidBRef`, `outResRef`: solid of the caller, read or edited in place
    public static finishWithoutCurve(
        solidARef: PolyhedralBoundedSolid,
        solidBRef: PolyhedralBoundedSolid,
        outResRef: PolyhedralBoundedSolid,
        op: number,
    ): void {
        _PolyhedralBoundedSolidSetFinisher.finish(
            solidARef,
            solidBRef,
            solidARef,
            solidBRef,
            outResRef,
            op,
            new _SetOperationContext(1.0),
        );
    }

    /**
    Answer integrator for the set operations ([MANT1988] Program 15.15):
    separates the solids along the null faces left by connect, takes from
    each one the parts that belong to the result and glues them.
    @param originalARef solid A before the operation edited it
    @param originalBRef solid B before the operation edited it
    */
    /// BORROW: `inSolidARef`, `inSolidBRef`, `originalARef`, `originalBRef`, `outResRef`: solid of the caller, read or
    /// edited in place
    public static finish(
        inSolidARef: PolyhedralBoundedSolid,
        inSolidBRef: PolyhedralBoundedSolid,
        originalARef: PolyhedralBoundedSolid,
        originalBRef: PolyhedralBoundedSolid,
        outResRef: PolyhedralBoundedSolid,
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
                    inSolidARef,
                    ctx.getSonfa()!.get(i),
                    ctx,
                    op,
                    cutA,
                ),
            );
            keptB.add(
                _PolyhedralBoundedSolidSetFinisher.openNullFace(
                    _SetOperationCurveRay.B,
                    inSolidBRef,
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
            inSolidARef,
            cutA,
            originalBRef,
            op,
        );
        let wholeShellsOfB: ArrayList<_PolyhedralBoundedSolidFace> = _PolyhedralBoundedSolidSetFinisher.shellsToKeep(
            _SetOperationCurveRay.B,
            inSolidBRef,
            cutB,
            originalARef,
            op,
        );

        if (op === _PolyhedralBoundedSolidOperator.SUBTRACT) {
            inSolidBRef.revert();
        }
        for (i = 0; i < curves; i++) {
            _PolyhedralBoundedSolidOperator.movefac(keptA.get(i), outResRef);
            _PolyhedralBoundedSolidOperator.movefac(keptB.get(i), outResRef);
        }
        for (i = 0; i < wholeShellsOfA.size(); i++) {
            _PolyhedralBoundedSolidOperator.movefac(wholeShellsOfA.get(i), outResRef);
        }
        for (i = 0; i < wholeShellsOfB.size(); i++) {
            _PolyhedralBoundedSolidOperator.movefac(wholeShellsOfB.get(i), outResRef);
        }
        _PolyhedralBoundedSolidOperator.cleanup(outResRef);

        for (i = 0; i < curves; i++) {
            _PolyhedralBoundedSolidSetFinisher.glue(outResRef, keptA.get(i), keptB.get(i));
        }
        _PolyhedralBoundedSolidOperator.cleanup(outResRef);
        _PolyhedralBoundedSolidSetFinisher.triangulateNonPlanarFaces(outResRef);
        PolyhedralBoundedSolidTopologyEditing.compactIds(outResRef);
        _SetOperationTrace.tracePipelineSummary(
            "finish end outRes faces=" +
                outResRef.getPolygonsList().size() +
                " edges=" +
                outResRef.getEdgesList().size() +
                " vertices=" +
                outResRef.getVerticesList().size(),
        );
    }

    /**
    Gives each copy of the curve in a null face a face of its own, which
    separates the parts of the solid on the two sides of the curve.
    @return the face of the part that the result takes
    */
    /// ARENA: `nullFaceRef`: face of the solid's `polygonsList`; released with the solid
    /// BORROW: `solidRef`: solid of the caller, read or edited in place
    private static openNullFace(
        which: number,
        solidRef: PolyhedralBoundedSolid,
        nullFaceRef: _PolyhedralBoundedSolidFace,
        ctx: _SetOperationContext,
        op: number,
        cutFaces: ArrayList<_PolyhedralBoundedSolidFace>,
    ): _PolyhedralBoundedSolidFace {
        if (nullFaceRef.getBoundariesList().size() !== 2) {
            throw new SolidOperationFailedException(
                "Boolean operation: a null face has " + nullFaceRef.getBoundariesList().size() + " loops instead of 2",
            );
        }
        /// ARENA: new face of the solid's `polygonsList`; released with the solid
        let otherRef: _PolyhedralBoundedSolidFace = PolyhedralBoundedSolidEulerOperators.lmfkrh(
            solidRef,
            nullFaceRef.getBoundariesList().get(1)!,
            solidRef.getMaxFaceId() + 1,
        );
        let inside = ctx
            .getInsideByVertex()
            .get(nullFaceRef.getBoundariesList().get(0)!.getBoundaryStartHalfEdge()!.getStartingVertex());

        cutFaces.add(nullFaceRef);
        cutFaces.add(otherRef);
        return _PolyhedralBoundedSolidSetNeighborhoodClassifier.isKept(which, inside!, op) ? nullFaceRef : otherRef;
    }

    /**
    Glues the two copies of the curve ([MANT1988] Programs 12.9 and 15.15).
    The curve can pass more than once through a point, so the loops are
    matched by a segment and not by a vertex.
    */
    /// ARENA: `faceARef`: face of the solid's `polygonsList`; released with the solid
    /// ARENA: `faceBRef`: face of `solidRef`; retired here, it can be read until the solid is released
    /// BORROW: `solidRef`: solid of the caller, read or edited in place
    private static glue(
        solidRef: PolyhedralBoundedSolid,
        faceARef: _PolyhedralBoundedSolidFace,
        faceBRef: _PolyhedralBoundedSolidFace,
    ): void {
        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`, `h1nextRef`; valid in this
        /// function
        let h1Ref: _PolyhedralBoundedSolidHalfEdge = faceARef.getBoundariesList().get(0)!.getBoundaryStartHalfEdge()!;
        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this function
        let startRef: _PolyhedralBoundedSolidHalfEdge = faceBRef
            .getBoundariesList()
            .get(0)!
            .getBoundaryStartHalfEdge()!;
        /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
        let h2Ref: _PolyhedralBoundedSolidHalfEdge = startRef;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
        let h1nextRef: _PolyhedralBoundedSolidHalfEdge;

        while (!_PolyhedralBoundedSolidSetFinisher.isSegmentOf(h1Ref, h2Ref.previous()!)) {
            h2Ref = h2Ref.next()!;
            if (h2Ref === startRef) {
                throw new SolidOperationFailedException(
                    "Boolean operation: the two copies of the intersection " + "curve do not match",
                );
            }
        }
        if (
            faceARef.getBoundariesList().get(0)!.getHalfEdgesList().size() !==
            faceBRef.getBoundariesList().get(0)!.getHalfEdgesList().size()
        ) {
            throw new SolidOperationFailedException(
                "Boolean operation: the two copies of the intersection " + "curve have different lengths",
            );
        }
        PolyhedralBoundedSolidEulerOperators.lkfmrh(solidRef, faceARef, faceBRef);
        PolyhedralBoundedSolidEulerOperators.lmekr(solidRef, h1Ref, h2Ref);
        PolyhedralBoundedSolidEulerOperators.lkev(solidRef, h1Ref.previous(), h2Ref.previous());
        while (h1Ref.next() !== h2Ref) {
            h1nextRef = h1Ref.next()!;
            PolyhedralBoundedSolidEulerOperators.lmef(
                solidRef,
                h1Ref.next(),
                h1Ref.previous(),
                solidRef.getMaxFaceId() + 1,
            );
            PolyhedralBoundedSolidEulerOperators.lkev(solidRef, h1Ref.next(), h1Ref.next()!.mirrorHalfEdge());
            PolyhedralBoundedSolidEulerOperators.lkef(solidRef, h1Ref.mirrorHalfEdge()!, h1Ref);
            h1Ref = h1nextRef;
        }
        PolyhedralBoundedSolidEulerOperators.lkef(solidRef, h1Ref.mirrorHalfEdge()!, h1Ref);
    }

    /** True when `backRef` goes over the same segment as `heRef`, backwards. */
    /// BORROW: `heRef`, `backRef`: valid during the call
    private static isSegmentOf(
        heRef: _PolyhedralBoundedSolidHalfEdge,
        backRef: _PolyhedralBoundedSolidHalfEdge,
    ): boolean {
        let tolerance = _PolyhedralBoundedSolidOperator.numericContext.bigEpsilon();

        return (
            heRef.vertexPositionMatch(backRef.next()!, tolerance) &&
            heRef.next()!.vertexPositionMatch(backRef, tolerance)
        );
    }
}

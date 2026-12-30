//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =
//= [.wMANT2008] Mantyla Martti. "Personal Home Page", <<shar>> archive     =
//=     containing the C programs from [MANT1988]. Available at             =
//=     http://www.cs.hut.fi/~mam . Last visited April 12 / 2008.           =

import { VSDK } from "../../../../common/VSDK.js";
import { VSDKFatalException } from "../../../../common/VSDKFatalException.js";
import { Logger } from "../../../../common/logging/Logger.js";
import { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import type { InfinitePlane } from "../../surface/InfinitePlane.js";
import type { _PolyhedralBoundedSolidEdge } from "./nodes/_PolyhedralBoundedSolidEdge.js";
import type { _PolyhedralBoundedSolidFace } from "./nodes/_PolyhedralBoundedSolidFace.js";
import type { _PolyhedralBoundedSolidHalfEdge } from "./nodes/_PolyhedralBoundedSolidHalfEdge.js";
import type { _PolyhedralBoundedSolidLoop } from "./nodes/_PolyhedralBoundedSolidLoop.js";
import type { _PolyhedralBoundedSolidVertex } from "./nodes/_PolyhedralBoundedSolidVertex.js";
import type { PolyhedralBoundedSolid } from "./PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidEulerOperators } from "./PolyhedralBoundedSolidEulerOperators.js";
import { PolyhedralBoundedSolidGeometricValidator } from "./PolyhedralBoundedSolidGeometricValidator.js";
import { PolyhedralBoundedSolidNumericPolicy, type ToleranceContext } from "./PolyhedralBoundedSolidNumericPolicy.js";
import { _PolyhedralBoundedSolidBooleanTopologyPredicates } from "./_PolyhedralBoundedSolidBooleanTopologyPredicates.js";
import { PolyhedralBoundedSolidRepair } from "./PolyhedralBoundedSolidRepair.js";

/**
Contains topology-editing operations for `PolyhedralBoundedSolid` that are
built on Euler operators.
*/
export class PolyhedralBoundedSolidTopologyEditing {
    private constructor() {}

    /// BORROW: `solidRef`: valid during the call
    private static remakeLoopBoundaryStartHalfEdgesReferences(solidRef: PolyhedralBoundedSolid): void {
        let i: number;
        let j: number;

        for (i = 0; i < solidRef.getPolygonsList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const faceRef = solidRef.getPolygonsList().get(i)!;
            for (j = 0; j < faceRef.getBoundariesList().size(); j++) {
                /// BORROW: result of `CircularArrayList.get`; valid in this function
                const loopRef = faceRef.getBoundariesList().get(j)!;
                loopRef.setParentFace(faceRef);
                if (loopRef.getHalfEdgesList().size() > 0) {
                    loopRef.setBoundaryStartHalfEdge(loopRef.getHalfEdgesList().get(0));
                } else {
                    loopRef.setBoundaryStartHalfEdge(null);
                }
            }
        }
    }

    /**
    After section [MANT1988].12.4.2 and program [MANT1988].12.9.
    @param solidRef target solid instance.
    @param faceId face id to glue.

    Java overload `loopGlue(PolyhedralBoundedSolid, _PolyhedralBoundedSolidFace)`:
    glues two coincident loops from a face by applying Euler operators.
    @param faceRef face containing at least two loops to glue.
    */
    /// BORROW: `solidRef`: solid of the caller, read or edited in place
    /// BORROW: `faceOrIdRef`: valid during the call
    public static loopGlue(
        solidRef: PolyhedralBoundedSolid,
        faceOrIdRef: number | _PolyhedralBoundedSolidFace | null,
    ): void {
        if (typeof faceOrIdRef === "number") {
            const faceId = faceOrIdRef;
            /// BORROW: result of `PolyhedralBoundedSolid.findFace`; valid in this function
            const faceRef = solidRef.findFace(faceId);
            if (faceRef === null) {
                Logger.reportMessage(solidRef, VSDK.WARNING, "loopGlue", "Face " + faceId + " not found.");
                return;
            }
            PolyhedralBoundedSolidTopologyEditing.loopGlue(solidRef, faceRef);
            return;
        }
        /// BORROW: parameter `faceOrIdRef`; valid in this function
        const faceRef = faceOrIdRef;

        if (faceRef === null) {
            Logger.reportMessage(solidRef, VSDK.WARNING, "loopGlue", "Null face received.");
            return;
        }
        if (faceRef.getBoundariesList().size() < 2) {
            Logger.reportMessage(
                solidRef,
                VSDK.WARNING,
                "loopGlue",
                "Face " + faceRef.getId() + " does not contain at least two loops.",
            );
            return;
        }

        //-----------------------------------------------------------------
        /// BORROW: element of `gluePair`, `h1nextRef`; valid in this function
        let h1Ref: _PolyhedralBoundedSolidHalfEdge;
        /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid
        let h2Ref: _PolyhedralBoundedSolidHalfEdge;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
        let h1nextRef: _PolyhedralBoundedSolidHalfEdge;

        let gluePair: _PolyhedralBoundedSolidHalfEdge[] | null = null;
        let i: number;
        let j: number;
        for (i = 0; i < faceRef.getBoundariesList().size() && gluePair === null; i++) {
            for (j = i + 1; j < faceRef.getBoundariesList().size(); j++) {
                gluePair = PolyhedralBoundedSolidTopologyEditing.findMatchingLoopVertices(
                    solidRef,
                    faceRef.getBoundariesList().get(i)!.getBoundaryStartHalfEdge(),
                    faceRef.getBoundariesList().get(j)!.getBoundaryStartHalfEdge(),
                );
                if (gluePair !== null) {
                    break;
                }
            }
        }

        if (gluePair === null) {
            Logger.reportMessage(
                solidRef,
                VSDK.WARNING,
                "loopGlue",
                "No matching starting vertex found between candidate loops.",
            );
            return;
        }
        h1Ref = gluePair[0]!;
        h2Ref = gluePair[1]!;

        if (
            PolyhedralBoundedSolidTopologyEditing.isDegenerateLoop(solidRef, h1Ref.getParentLoop()) &&
            PolyhedralBoundedSolidTopologyEditing.isDegenerateLoop(solidRef, h2Ref.getParentLoop())
        ) {
            PolyhedralBoundedSolidTopologyEditing.removeLoop(faceRef, h1Ref.getParentLoop());
            PolyhedralBoundedSolidTopologyEditing.removeLoop(faceRef, h2Ref.getParentLoop());
            PolyhedralBoundedSolidTopologyEditing.remakeLoopBoundaryStartHalfEdgesReferences(solidRef);
            return;
        }
        // A degenerate ring (size < 3) cannot be bridged by lmekr without
        // creating a self-loop edge. The gluePair search may return either
        // loop as h1 or h2 — check both to cover the swapped case.
        if (PolyhedralBoundedSolidTopologyEditing.isDegenerateLoop(solidRef, h2Ref.getParentLoop())) {
            PolyhedralBoundedSolidTopologyEditing.removeLoop(faceRef, h2Ref.getParentLoop());
            PolyhedralBoundedSolidTopologyEditing.remakeLoopBoundaryStartHalfEdgesReferences(solidRef);
            return;
        }
        if (PolyhedralBoundedSolidTopologyEditing.isDegenerateLoop(solidRef, h1Ref.getParentLoop())) {
            PolyhedralBoundedSolidTopologyEditing.removeLoop(faceRef, h1Ref.getParentLoop());
            PolyhedralBoundedSolidTopologyEditing.remakeLoopBoundaryStartHalfEdgesReferences(solidRef);
            return;
        }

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
        PolyhedralBoundedSolidTopologyEditing.remakeLoopBoundaryStartHalfEdgesReferences(solidRef);
    }

    /**
    Modifies ids for current solid's vertices, edges, faces and half-edges to
    make them consecutive from 1.
    @param solidRef target solid instance.
    */
    /// BORROW: `solidRef`: valid during the call
    public static compactIds(solidRef: PolyhedralBoundedSolid): void {
        let i: number;
        let j: number;

        for (i = 0; i < solidRef.getVerticesList().size(); i++) {
            solidRef
                .getVerticesList()
                .get(i)!
                .setId(i + 1);
        }
        solidRef.setMaxVertexId(i);
        for (i = 0; i < solidRef.getEdgesList().size(); i++) {
            solidRef
                .getEdgesList()
                .get(i)!
                .setId(i + 1);
        }

        let k = 1;
        for (i = 0; i < solidRef.getPolygonsList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const faceRef = solidRef.getPolygonsList().get(i)!;
            faceRef.setId(i + 1);
            for (j = 0; j < faceRef.getBoundariesList().size(); j++) {
                /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`, result of
                /// `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
                let heRef: _PolyhedralBoundedSolidHalfEdge | null;

                /// BORROW: result of `CircularArrayList.get`; valid in this function
                const loopRef = faceRef.getBoundariesList().get(j)!;

                heRef = loopRef.getBoundaryStartHalfEdge();
                if (heRef === null) {
                    continue;
                }
                /// BORROW: `heRef`; valid in this function
                const heStartRef = heRef;
                do {
                    heRef!.setId(k);
                    k++;
                    heRef = heRef!.next();
                    if (heRef === null) {
                        break;
                    }
                } while (heRef !== heStartRef);
            }
        }
        solidRef.setMaxFaceId(i);
    }

    /**
    Finds a pair of coincident vertices between two loops so `loopGlue` can
    start from a geometrically meaningful bridge instead of assuming each loop
    starts at the matching vertex.

    This helper is not part of the original [MANT1988] text; it was added to
    make the implementation more robust when intermediate Boolean topology
    leaves valid loops with arbitrary boundary start half-edges.
    @param solidRef target solid instance.
    @param firstRef start half-edge of the first loop.
    @param secondRef start half-edge of the second loop.
    @return pair of matching half-edges, or null when no match exists.
    */
    /// ARENA: `firstRef`, `secondRef`: half-edge of the `halfEdgesList` of its loop; released with the solid
    /// BORROW: `solidRef`: valid during the call
    private static findMatchingLoopVertices(
        solidRef: PolyhedralBoundedSolid,
        firstRef: _PolyhedralBoundedSolidHalfEdge | null,
        secondRef: _PolyhedralBoundedSolidHalfEdge | null,
    ): _PolyhedralBoundedSolidHalfEdge[] | null {
        const numericContext = PolyhedralBoundedSolidNumericPolicy.forSolid(solidRef);
        if (firstRef === null || secondRef === null) {
            return null;
        }

        /// BORROW: parameter `firstRef`, result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
        let h1Ref: _PolyhedralBoundedSolidHalfEdge = firstRef;
        do {
            /// BORROW: parameter `secondRef`, result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
            let h2Ref: _PolyhedralBoundedSolidHalfEdge = secondRef;
            do {
                if (h1Ref.vertexPositionMatch(h2Ref, numericContext.bigEpsilon())) {
                    return [h1Ref, h2Ref];
                }
                h2Ref = h2Ref.next()!;
            } while (h2Ref !== secondRef);
            h1Ref = h1Ref.next()!;
        } while (h1Ref !== firstRef);

        return null;
    }

    /**
    Detects loops that do not contain enough distinct geometric vertices to
    describe an area.

    This helper is not part of the original [MANT1988] text; it was added to
    make the implementation more robust when cleanup stages produce collapsed
    loops that should be removed instead of glued as regular rings.
    @param solidRef target solid instance.
    @param loopRef loop to evaluate.
    @return true when the loop is degenerate, false otherwise.
    */
    /// BORROW: `solidRef`, `loopRef`: valid during the call
    private static isDegenerateLoop(
        solidRef: PolyhedralBoundedSolid,
        loopRef: _PolyhedralBoundedSolidLoop | null,
    ): boolean {
        if (loopRef === null || loopRef.getHalfEdgesList().size() < 3) {
            return true;
        }

        const numericContext = PolyhedralBoundedSolidNumericPolicy.forSolid(solidRef);
        let distinctCount = 0;
        let i: number;
        for (i = 0; i < loopRef.getHalfEdgesList().size(); i++) {
            let j: number;
            for (j = 0; j < i; j++) {
                if (
                    PolyhedralBoundedSolidNumericPolicy.pointsCoincident(
                        loopRef.getHalfEdgesList().get(i)!.getStartingVertex().getPosition(),
                        loopRef.getHalfEdgesList().get(j)!.getStartingVertex().getPosition(),
                        numericContext,
                    )
                ) {
                    // Self-touching loop: vertex i shares position with vertex j.
                    // This creates a figure-8 boundary that cannot bound a valid face.
                    Logger.reportMessage(
                        solidRef,
                        VSDK.WARNING,
                        "isDegenerateLoop",
                        "finish: skipped degenerate loop with self-touching boundary " +
                            "(vertex " +
                            loopRef.getHalfEdgesList().get(i)!.getStartingVertex().getId() +
                            " coincides with vertex " +
                            loopRef.getHalfEdgesList().get(j)!.getStartingVertex().getId() +
                            ")",
                    );
                    return true;
                }
            }
            distinctCount++;
        }
        // A valid face boundary needs at least 3 geometrically distinct vertices.
        return distinctCount < 3;
    }

    /**
    Removes a loop reference from a face without applying a full Euler
    operator, for cases where the loop has already collapsed geometrically.

    This helper is not part of the original [MANT1988] text; it was added to
    make the implementation more robust around degenerate intermediate loops
    created by Boolean cleanup.
    @param faceRef owner face.
    @param loopRef loop to remove.
    */
    /// ARENA: `loopRef`: loop of `faceRef`; retired here with its half-edges, released with the solid
    /// BORROW: `faceRef`: valid during the call
    private static removeLoop(faceRef: _PolyhedralBoundedSolidFace, loopRef: _PolyhedralBoundedSolidLoop): void {
        let i: number;
        for (i = 0; i < faceRef.getBoundariesList().size(); i++) {
            if (faceRef.getBoundariesList().get(i) === loopRef) {
                faceRef.getBoundariesList().remove(i);
                return;
            }
        }
    }

    /**
    Detects the duplicated coplanar-ring configuration that can appear after
    boolean result integration. The reorganization is meant to expose the
    pair of coincident loops that `loopglue` consumes in section
    [MANT1988].12.4.2, as required by the maximal-face cleanup from section
    [MANT1988].15.5 and the finishing stage of program [MANT1988].15.15.
    @param solidRef target solid instance.
    @param multiLoopFaceRef multi-loop candidate face.
    @param simpleFaceRef single-loop candidate face.
    @param numericContext numeric tolerance context.
    @return true when a reduction was applied, false otherwise.
    */
    /// ARENA: `multiLoopFaceRef`, `simpleFaceRef`: face of the solid's `polygonsList`; released with the solid
    /// BORROW: `solidRef`: solid of the caller, read or edited in place
    private static reduceCoincidentSimpleFaceOnMultiLoopFace(
        solidRef: PolyhedralBoundedSolid,
        multiLoopFaceRef: _PolyhedralBoundedSolidFace | null,
        simpleFaceRef: _PolyhedralBoundedSolidFace | null,
        numericContext: ToleranceContext,
    ): boolean {
        let i: number;

        if (multiLoopFaceRef === null || simpleFaceRef === null || multiLoopFaceRef === simpleFaceRef) {
            return false;
        }
        if (multiLoopFaceRef.getBoundariesList().size() < 2 || simpleFaceRef.getBoundariesList().size() !== 1) {
            return false;
        }
        /// OWN: released at the end of this function
        const multiLoopPlane = multiLoopFaceRef.getContainingPlane();
        /// OWN: released at the end of this function
        const simplePlane = simpleFaceRef.getContainingPlane();
        if (multiLoopPlane === null || simplePlane === null) {
            return false;
        }
        if (
            !_PolyhedralBoundedSolidBooleanTopologyPredicates.planesCoincidentIgnoringOrientation(
                multiLoopPlane,
                simplePlane,
                numericContext.epsilon(),
            )
        ) {
            return false;
        }

        /// BORROW: result of `CircularArrayList.get`; valid in this function
        const simpleLoopRef = simpleFaceRef.getBoundariesList().get(0)!;
        const coincidentLoops: _PolyhedralBoundedSolidLoop[] = [];
        for (i = 0; i < multiLoopFaceRef.getBoundariesList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const candidateRef = multiLoopFaceRef.getBoundariesList().get(i)!;
            if (
                _PolyhedralBoundedSolidBooleanTopologyPredicates.loopsCoincident(
                    candidateRef,
                    simpleLoopRef,
                    numericContext,
                )
            ) {
                coincidentLoops.push(candidateRef);
            }
        }

        if (coincidentLoops.length < 2) {
            return false;
        }

        /// BORROW: element of `coincidentLoops`; valid in this function
        const outerGlueLoopRef = coincidentLoops[0]!;
        /// BORROW: element of `coincidentLoops`; valid in this function
        const duplicateGlueLoopRef = coincidentLoops[1]!;
        const loopsToMove: _PolyhedralBoundedSolidLoop[] = [];
        for (i = 0; i < multiLoopFaceRef.getBoundariesList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const candidateRef = multiLoopFaceRef.getBoundariesList().get(i)!;
            if (candidateRef !== outerGlueLoopRef && candidateRef !== duplicateGlueLoopRef) {
                loopsToMove.push(candidateRef);
            }
        }

        if (loopsToMove.length === 0) {
            return false;
        }

        for (i = 0; i < loopsToMove.length; i++) {
            if (!PolyhedralBoundedSolidEulerOperators.lringmv(solidRef, loopsToMove[i]!, simpleFaceRef, false)) {
                return false;
            }
        }

        if (multiLoopFaceRef.getBoundariesList().size() !== 2) {
            return false;
        }

        PolyhedralBoundedSolidEulerOperators.lringmv(solidRef, outerGlueLoopRef, multiLoopFaceRef, true);
        PolyhedralBoundedSolidTopologyEditing.loopGlue(solidRef, multiLoopFaceRef.getId());
        return true;
    }

    /// BORROW: `faceARef`, `faceBRef`: valid during the call
    private static hasCoincidentMultiLoopReductionCandidate(
        faceARef: _PolyhedralBoundedSolidFace,
        faceBRef: _PolyhedralBoundedSolidFace,
        numericContext: ToleranceContext,
    ): boolean {
        return (
            PolyhedralBoundedSolidTopologyEditing.countCoincidentLoops(faceARef, faceBRef, numericContext) >= 2 ||
            PolyhedralBoundedSolidTopologyEditing.countCoincidentLoops(faceBRef, faceARef, numericContext) >= 2
        );
    }

    /// BORROW: `multiLoopFaceRef`, `simpleFaceRef`: valid during the call
    private static countCoincidentLoops(
        multiLoopFaceRef: _PolyhedralBoundedSolidFace | null,
        simpleFaceRef: _PolyhedralBoundedSolidFace | null,
        numericContext: ToleranceContext,
    ): number {
        let i: number;
        let coincidentCount: number;

        if (
            multiLoopFaceRef === null ||
            simpleFaceRef === null ||
            multiLoopFaceRef.getBoundariesList().size() < 2 ||
            simpleFaceRef.getBoundariesList().size() !== 1
        ) {
            return 0;
        }

        /// BORROW: result of `CircularArrayList.get`; valid in this function
        const simpleLoopRef = simpleFaceRef.getBoundariesList().get(0)!;
        coincidentCount = 0;
        for (i = 0; i < multiLoopFaceRef.getBoundariesList().size(); i++) {
            if (
                _PolyhedralBoundedSolidBooleanTopologyPredicates.loopsCoincident(
                    multiLoopFaceRef.getBoundariesList().get(i)!,
                    simpleLoopRef,
                    numericContext,
                )
            ) {
                coincidentCount++;
            }
        }
        return coincidentCount;
    }

    /// BORROW: `solidRef`, `edgeRef`: valid during the call
    private static removeEdgeRecord(
        solidRef: PolyhedralBoundedSolid,
        edgeRef: _PolyhedralBoundedSolidEdge | null,
    ): void {
        let i: number;

        if (edgeRef === null) {
            return;
        }

        for (i = 0; i < solidRef.getEdgesList().size(); i++) {
            if (solidRef.getEdgesList().get(i) === edgeRef) {
                solidRef.getEdgesList().remove(i);
                return;
            }
        }
    }

    /// ARENA: `faceRef`: face of the solid; taken out of `polygonsList` here when it has no loops
    /// ARENA: `loopRef`: loop of `faceRef`; taken out of its `boundariesList` here when it is empty
    /// BORROW: `solidRef`: valid during the call
    private static removeEmptyLoopAndFaceIfNeeded(
        solidRef: PolyhedralBoundedSolid,
        faceRef: _PolyhedralBoundedSolidFace | null,
        loopRef: _PolyhedralBoundedSolidLoop | null,
    ): void {
        if (faceRef === null || loopRef === null) {
            return;
        }

        if (loopRef.getHalfEdgesList().size() === 0) {
            faceRef.getBoundariesList().locateWindowAtElem(loopRef);
            faceRef.getBoundariesList().removeElemAtWindow();
        }

        if (faceRef.getBoundariesList().size() === 0) {
            solidRef.getPolygonsList().locateWindowAtElem(faceRef);
            solidRef.getPolygonsList().removeElemAtWindow();
        }
    }

    /**
    Repairs a duplicated geometric strut represented as two consecutive
    topological edges over the same geometric segment, each mirrored on
    different faces.

    This helper is not part of the original [MANT1988] text; it was added to
    make the implementation more robust when `maximizeFaces` encounters the
    kind of duplicated geometric strut that can survive Boolean connect/finish.
    @param solidRef target solid instance.
    @param firstRef first consecutive half-edge.
    @param secondRef second consecutive half-edge.
    @param iteration current cleanup iteration.
    @return true when a repair was applied, false otherwise.
    */
    /// ARENA: `firstRef`, `secondRef`: half-edge of the solid; taken out of its loop here
    /// BORROW: `solidRef`: valid during the call
    private static zipConsecutiveGeometricDanglingEdgePair(
        solidRef: PolyhedralBoundedSolid,
        firstRef: _PolyhedralBoundedSolidHalfEdge,
        secondRef: _PolyhedralBoundedSolidHalfEdge,
        _iteration: number,
    ): boolean {
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.mirrorHalfEdge`; valid in this function
        const firstMirrorRef = firstRef.mirrorHalfEdge();
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.mirrorHalfEdge`; valid in this function
        const secondMirrorRef = secondRef.mirrorHalfEdge();
        if (
            firstMirrorRef === null ||
            secondMirrorRef === null ||
            firstMirrorRef.getParentLoop() === null ||
            secondMirrorRef.getParentLoop() === null ||
            firstMirrorRef.getParentLoop().getParentFace() === null ||
            secondMirrorRef.getParentLoop().getParentFace() === null ||
            firstMirrorRef.getParentLoop().getParentFace() === secondMirrorRef.getParentLoop().getParentFace()
        ) {
            return false;
        }

        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getParentEdge`; valid in this function
        const keptEdgeRef = firstRef.getParentEdge()!;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getParentEdge`; valid in this function
        const droppedEdgeRef = secondRef.getParentEdge();
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getParentLoop`; valid in this function
        const degenerateLoopRef = firstRef.getParentLoop();
        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getParentFace`; valid in this function
        const degenerateFaceRef = degenerateLoopRef.getParentFace();

        degenerateLoopRef.unlistHalfEdge(firstRef);
        degenerateLoopRef.unlistHalfEdge(secondRef);

        PolyhedralBoundedSolidTopologyEditing.removeEdgeRecord(solidRef, droppedEdgeRef);
        keptEdgeRef.setRightHalf(firstMirrorRef);
        keptEdgeRef.setLeftHalf(secondMirrorRef);
        firstMirrorRef.setParentEdge(keptEdgeRef);
        secondMirrorRef.setParentEdge(keptEdgeRef);

        PolyhedralBoundedSolidEulerOperators.lkef(solidRef, firstMirrorRef, secondMirrorRef);
        PolyhedralBoundedSolidTopologyEditing.removeEmptyLoopAndFaceIfNeeded(
            solidRef,
            degenerateFaceRef,
            degenerateLoopRef,
        );
        return true;
    }

    /**
    Searches the solid for a duplicated geometric strut that can be repaired
    by `zipConsecutiveGeometricDanglingEdgePair`.

    This helper is not part of the original [MANT1988] text; it was added to
    make the implementation more robust by broadening maximal-face cleanup
    beyond the exact topological cases described in the book.
    @param solidRef target solid instance.
    @param numericContext numeric tolerance context.
    @param iteration current cleanup iteration.
    @return true when a repair was applied, false otherwise.
    */
    /// BORROW: `solidRef`: valid during the call
    private static zipConsecutiveGeometricDanglingEdgePairs(
        solidRef: PolyhedralBoundedSolid,
        numericContext: ToleranceContext,
        iteration: number,
    ): boolean {
        let i: number;
        let j: number;
        /// BORROW: result of `CircularArrayList.get`; valid in this function
        let firstRef: _PolyhedralBoundedSolidHalfEdge;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
        let secondRef: _PolyhedralBoundedSolidHalfEdge | null;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.mirrorHalfEdge`; valid in this function
        let firstMirrorRef: _PolyhedralBoundedSolidHalfEdge | null;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.mirrorHalfEdge`; valid in this function
        let secondMirrorRef: _PolyhedralBoundedSolidHalfEdge | null;
        /// OWN: released at the end of this function
        let firstMirrorPlane: InfinitePlane | null;
        /// OWN: released at the end of this function
        let secondMirrorPlane: InfinitePlane | null;

        for (i = 0; i < solidRef.getPolygonsList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const faceRef = solidRef.getPolygonsList().get(i)!;
            for (j = 0; j < faceRef.getBoundariesList().size(); j++) {
                /// BORROW: result of `CircularArrayList.get`; valid in this function
                const loopRef = faceRef.getBoundariesList().get(j)!;
                let k: number;

                if (loopRef.getHalfEdgesList().size() < 2) {
                    continue;
                }

                for (k = 0; k < loopRef.getHalfEdgesList().size(); k++) {
                    firstRef = loopRef.getHalfEdgesList().get(k)!;
                    secondRef = firstRef.next();
                    if (
                        secondRef === null ||
                        firstRef === secondRef ||
                        firstRef.getParentEdge() === null ||
                        secondRef.getParentEdge() === null ||
                        firstRef.getParentEdge() === secondRef.getParentEdge() ||
                        firstRef.getStartingVertex() === null ||
                        secondRef.getStartingVertex() === null
                    ) {
                        continue;
                    }

                    if (
                        !PolyhedralBoundedSolidNumericPolicy.pointsCoincident(
                            firstRef.getStartingVertex().getPosition(),
                            secondRef.getStartingVertex().getPosition(),
                            numericContext,
                        )
                    ) {
                        continue;
                    }

                    firstMirrorRef = firstRef.mirrorHalfEdge();
                    secondMirrorRef = secondRef.mirrorHalfEdge();
                    if (
                        firstMirrorRef === null ||
                        secondMirrorRef === null ||
                        firstMirrorRef.getParentLoop() === null ||
                        secondMirrorRef.getParentLoop() === null ||
                        firstMirrorRef.getParentLoop().getParentFace() === null ||
                        secondMirrorRef.getParentLoop().getParentFace() === null ||
                        firstMirrorRef.getParentLoop().getParentFace() ===
                            secondMirrorRef.getParentLoop().getParentFace()
                    ) {
                        continue;
                    }

                    firstMirrorPlane = firstMirrorRef.getParentLoop().getParentFace().getContainingPlane();
                    secondMirrorPlane = secondMirrorRef.getParentLoop().getParentFace().getContainingPlane();
                    if (firstMirrorPlane === null || secondMirrorPlane === null) {
                        continue;
                    }
                    if (
                        !_PolyhedralBoundedSolidBooleanTopologyPredicates.planesCoincidentIgnoringOrientation(
                            firstMirrorPlane,
                            secondMirrorPlane,
                            numericContext.epsilon(),
                        )
                    ) {
                        continue;
                    }

                    return PolyhedralBoundedSolidTopologyEditing.zipConsecutiveGeometricDanglingEdgePair(
                        solidRef,
                        firstRef,
                        secondRef,
                        iteration,
                    );
                }
            }
        }
        return false;
    }

    /// BORROW: `solidRef`: valid during the call
    private static remakeEmanatingHalfedgesReferences(solidRef: PolyhedralBoundedSolid): void {
        PolyhedralBoundedSolidRepair.remakeEmanatingHalfEdgeReferences(solidRef);
    }

    /**
    Planarity guard: collects vertices from both loops of an edge's two
    adjacent faces and checks that all combined points are coplanar. Prevents
    {@code maximizeFaces} from merging two faces whose union would be
    non-planar even though their individual planes nominally overlap.
    */
    /// BORROW: `rightHalfRef`, `leftHalfRef`: valid during the call
    private static wouldMergedFaceBeCoplanar(
        rightHalfRef: _PolyhedralBoundedSolidHalfEdge,
        leftHalfRef: _PolyhedralBoundedSolidHalfEdge,
        numericContext: ToleranceContext,
    ): boolean {
        const points: Vector3Dd[] = [];
        /// ARENA: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this function
        let startRef: _PolyhedralBoundedSolidHalfEdge | null;
        /// ARENA: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
        let curRef: _PolyhedralBoundedSolidHalfEdge | null;

        startRef = rightHalfRef.getParentLoop().getBoundaryStartHalfEdge();
        curRef = startRef;
        if (curRef !== null) {
            do {
                if (curRef.getStartingVertex() !== null && curRef.getStartingVertex().getPosition() !== null) {
                    points.push(curRef.getStartingVertex().getPosition());
                }
                curRef = curRef.next();
            } while (curRef !== null && curRef !== startRef);
        }
        startRef = leftHalfRef.getParentLoop().getBoundaryStartHalfEdge();
        curRef = startRef;
        if (curRef !== null) {
            do {
                if (curRef.getStartingVertex() !== null && curRef.getStartingVertex().getPosition() !== null) {
                    points.push(curRef.getStartingVertex().getPosition());
                }
                curRef = curRef.next();
            } while (curRef !== null && curRef !== startRef);
        }
        return PolyhedralBoundedSolidGeometricValidator.validateFacePointsAreCoplanar(points, numericContext);
    }

    /**
    Removes all "inessential" edges of current solid (i.e. edges that
    separates two coplanar faces, or that occurs just in a single face).
    This is an answer to problem [MANT1988].15.2.
    For some operations on solid polyhedra such as boolean set operations,
    it is required that faces of solids be "maximal", i.e. that all coplanar
    neighbor faces have been combined, and all "inessential" edges have been
    removed, as noted on section [MANT1988].15.5. Current implementation also
    performs an additional coplanar-ring reduction so that coincident sheets
    can be eliminated with `loopglue`, consistent with section
    [MANT1988].12.4.2 and the result-finishing strategy of program
    [MANT1988].15.15.
    @param solidRef target solid instance.
    */
    /// BORROW: `solidRef`: solid of the caller, read or edited in place
    public static maximizeFaces(solidRef: PolyhedralBoundedSolid): void {
        let i: number;
        let j: number;
        /// BORROW: result of `CircularArrayList.get`; valid in this function
        let eRef: _PolyhedralBoundedSolidEdge;
        /// BORROW: `heStartRef`, result of `_PolyhedralBoundedSolidHalfEdge.next`, result of
        /// `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this function
        let heRef: _PolyhedralBoundedSolidHalfEdge | null;
        /// OWN: released at the end of this function
        let a: InfinitePlane | null;
        /// OWN: released at the end of this function
        let b: InfinitePlane | null;
        let p0: Vector3Dd;
        let p1: Vector3Dd;
        let p2: Vector3Dd;
        /// BORROW: `leftHalfRef`, `rightHalfRef`, result of `_PolyhedralBoundedSolidVertex.getEmanatingHalfEdge`; valid
        /// in this function
        let heStartRef: _PolyhedralBoundedSolidHalfEdge | null;
        let restart: boolean;
        let numericContext: ToleranceContext;
        let iteration: number;

        restart = true;
        iteration = 0;
        while (restart) {
            restart = false;
            iteration++;
            numericContext = PolyhedralBoundedSolidNumericPolicy.forSolid(solidRef);
            PolyhedralBoundedSolidTopologyEditing.remakeEmanatingHalfedgesReferences(solidRef);
            //- Collapse residual line-faces --------------------------------
            for (i = 0; i < solidRef.getPolygonsList().size(); i++) {
                /// BORROW: result of `CircularArrayList.get`; valid in this function
                const faceRef = solidRef.getPolygonsList().get(i)!;
                if (faceRef.getBoundariesList().size() !== 1) {
                    continue;
                }
                /// BORROW: result of `CircularArrayList.get`; valid in this function
                const loopRef = faceRef.getBoundariesList().get(0)!;
                if (loopRef.getHalfEdgesList().size() !== 2) {
                    continue;
                }
                /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this function
                const collapseHeRef = loopRef.getBoundaryStartHalfEdge();
                if (collapseHeRef === null) {
                    continue;
                }
                /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.mirrorHalfEdge`; valid in this function
                const neighborHeRef = collapseHeRef.mirrorHalfEdge();
                if (
                    collapseHeRef.getParentEdge() === null ||
                    neighborHeRef === null ||
                    neighborHeRef.getParentLoop() === null ||
                    neighborHeRef.getParentLoop().getParentFace() === null ||
                    neighborHeRef.getParentLoop().getParentFace() === faceRef
                ) {
                    continue;
                }
                PolyhedralBoundedSolidEulerOperators.lkef(solidRef, collapseHeRef, neighborHeRef);
                restart = true;
                break;
            }
            if (restart) {
                continue;
            }

            //- Eliminate null edges --------------------------------------
            for (i = 0; i < solidRef.getEdgesList().size(); i++) {
                eRef = solidRef.getEdgesList().get(i)!;
                p1 = eRef.getRightHalf()!.getStartingVertex().getPosition();
                p2 = eRef.getLeftHalf()!.getStartingVertex().getPosition();
                if (PolyhedralBoundedSolidNumericPolicy.pointsCoincident(p1, p2, numericContext)) {
                    PolyhedralBoundedSolidEulerOperators.lkev(solidRef, eRef.getRightHalf(), eRef.getLeftHalf());
                    restart = true;
                    break;
                }
            }
            if (restart) {
                continue;
            }

            //- Zip duplicated geometric struts ---------------------------
            if (
                PolyhedralBoundedSolidTopologyEditing.zipConsecutiveGeometricDanglingEdgePairs(
                    solidRef,
                    numericContext,
                    iteration,
                )
            ) {
                restart = true;
                continue;
            }

            //- Join coplanar faces ---------------------------------------
            for (i = 0; i < solidRef.getEdgesList().size(); i++) {
                eRef = solidRef.getEdgesList().get(i)!;
                /// ARENA: result of `_PolyhedralBoundedSolidEdge.getRightHalf`; valid in this function
                const rightHalfRef = eRef.getRightHalf()!;
                /// ARENA: result of `_PolyhedralBoundedSolidEdge.getLeftHalf`; valid in this function
                const leftHalfRef = eRef.getLeftHalf()!;
                a = rightHalfRef.getParentLoop().getParentFace().getContainingPlane();
                b = leftHalfRef.getParentLoop().getParentFace().getContainingPlane();
                if (
                    rightHalfRef.getParentLoop().getParentFace() === leftHalfRef.getParentLoop().getParentFace() &&
                    rightHalfRef.getParentLoop() !== leftHalfRef.getParentLoop()
                ) {
                    // Case 1: need to remove an edge separating to
                    // different coplanar faces (join faces). Order doesn't
                    // matter.
                    PolyhedralBoundedSolidEulerOperators.lkemr(solidRef, rightHalfRef, leftHalfRef);
                    restart = true;
                    break;
                } else if (
                    a !== null &&
                    b !== null &&
                    a.overlapsWith(b, numericContext.epsilon()) &&
                    rightHalfRef.getParentLoop() !== leftHalfRef.getParentLoop()
                ) {
                    if (
                        PolyhedralBoundedSolidTopologyEditing.hasCoincidentMultiLoopReductionCandidate(
                            rightHalfRef.getParentLoop().getParentFace(),
                            leftHalfRef.getParentLoop().getParentFace(),
                            numericContext,
                        )
                    ) {
                        continue;
                    }
                    // Planarity guard: even though both face planes overlap,
                    // the merged polygon may be non-planar due to
                    // floating-point drift (e.g. triangulated curved
                    // surfaces). Skip if the combined vertex set is not
                    // coplanar.
                    if (
                        !PolyhedralBoundedSolidTopologyEditing.wouldMergedFaceBeCoplanar(
                            rightHalfRef,
                            leftHalfRef,
                            numericContext,
                        )
                    ) {
                        continue;
                    }
                    PolyhedralBoundedSolidEulerOperators.lkef(solidRef, rightHalfRef, leftHalfRef);
                    restart = true;
                    break;
                } else if (
                    rightHalfRef.getParentLoop().getParentFace() === leftHalfRef.getParentLoop().getParentFace() &&
                    rightHalfRef.getParentLoop() === leftHalfRef.getParentLoop() &&
                    (leftHalfRef === rightHalfRef.next() || rightHalfRef === leftHalfRef.next())
                ) {
                    // Case 3:. Need to remove a dangling edge, with two
                    // half-edges lying over the same face. Do not remove any
                    // face, rather, remove the dangling edge and its dangling
                    // vertex. To test, use object from figure [MANT1988].15.1.
                    // or code from SimpleTestGeometryLibrary method
                    // createTestObjectPairMANT1988_15_1
                    if (leftHalfRef === rightHalfRef.next()) {
                        heStartRef = leftHalfRef;
                    } else {
                        heStartRef = rightHalfRef;
                    }
                    PolyhedralBoundedSolidEulerOperators.lkev(solidRef, heStartRef, heStartRef.mirrorHalfEdge());
                    restart = true;
                    break;
                } else if (
                    rightHalfRef.getParentLoop().getParentFace() === leftHalfRef.getParentLoop().getParentFace() &&
                    rightHalfRef.getParentLoop() === leftHalfRef.getParentLoop() &&
                    leftHalfRef !== rightHalfRef.next() &&
                    rightHalfRef !== leftHalfRef.next()
                ) {
                    // Case 4. Need to remove an edge on a self-intersecting
                    // loop, causing that loop to break on two rings. To test
                    // use "buildCsgTest4" pair on
                    // PolyhedralBoundedSolidModelingTools testsuite program
                    // (union of two L-shaped boxes to form a hollowed brick).
                    // It is important to break the loops in such a way that
                    // bigger loop be the first loop, and smaller loop is the
                    // inner ring.

                    // Estimate the size of semiloop starting at e.leftHalf
                    /// OWN: released at the end of this function
                    const minmax = solidRef.getMinMax();
                    let min = new Vector3Dd(minmax[3]!, minmax[4]!, minmax[5]!);
                    let max = new Vector3Dd(minmax[0]!, minmax[1]!, minmax[2]!);
                    let p: Vector3Dd;
                    heStartRef = leftHalfRef;
                    heRef = heStartRef;
                    do {
                        heRef = heRef!.next();
                        if (heRef === null) {
                            // Loop is not closed!
                            break;
                        }
                        p = heRef.getStartingVertex().getPosition();
                        if (p.x() > max.x()) max = max.withX(p.x());
                        if (p.y() > max.y()) max = max.withY(p.y());
                        if (p.z() > max.z()) max = max.withZ(p.z());
                        if (p.x() < min.x()) min = min.withX(p.x());
                        if (p.y() < min.y()) min = min.withY(p.y());
                        if (p.z() < min.z()) min = min.withZ(p.z());
                    } while (heRef !== heStartRef && heRef !== rightHalfRef);
                    const leftDistance = Vector3Dd.distance(min, max);

                    // Estimate the size of semiloop starting at e.rightHalf
                    min = new Vector3Dd(minmax[3]!, minmax[4]!, minmax[5]!);
                    max = new Vector3Dd(minmax[0]!, minmax[1]!, minmax[2]!);
                    heStartRef = rightHalfRef;
                    heRef = heStartRef;
                    do {
                        heRef = heRef!.next();
                        if (heRef === null) {
                            // Loop is not closed!
                            break;
                        }
                        p = heRef.getStartingVertex().getPosition();
                        if (p.x() > max.x()) max = max.withX(p.x());
                        if (p.y() > max.y()) max = max.withY(p.y());
                        if (p.z() > max.z()) max = max.withZ(p.z());
                        if (p.x() < min.x()) min = min.withX(p.x());
                        if (p.y() < min.y()) min = min.withY(p.y());
                        if (p.z() < min.z()) min = min.withZ(p.z());
                    } while (heRef !== heStartRef && heRef !== leftHalfRef);
                    const rightDistance = Vector3Dd.distance(min, max);

                    // Determine outer loop acording to major extent
                    /// BORROW: `leftHalfRef`, `rightHalfRef`; valid in this function
                    let heOuterRef: _PolyhedralBoundedSolidHalfEdge;
                    /// BORROW: `rightHalfRef`, `leftHalfRef`; valid in this function
                    let heInnerRef: _PolyhedralBoundedSolidHalfEdge;

                    if (leftDistance > rightDistance) {
                        heOuterRef = leftHalfRef;
                        heInnerRef = rightHalfRef;
                    } else {
                        heOuterRef = rightHalfRef;
                        heInnerRef = leftHalfRef;
                    }
                    PolyhedralBoundedSolidEulerOperators.lkemr(solidRef, heInnerRef, heOuterRef);
                    restart = true;
                    break;
                }
            }
            if (restart) {
                continue;
            }

            //- Merge coplanar overlapping faces when one lies entirely over
            //- another that already carries rings. This completes the
            //- "maximal face" reduction expected by [MANT1988].15.5.
            // Which faces have a plane is computed once per sweep: the sweep
            // restarts as soon as a reduction changes the solid.
            const hasPlane: boolean[] = new Array<boolean>(solidRef.getPolygonsList().size()).fill(false);
            for (i = 0; i < hasPlane.length; i++) {
                hasPlane[i] = solidRef.getPolygonsList().get(i)!.getContainingPlane() !== null;
            }
            for (i = 0; i < solidRef.getPolygonsList().size() && !restart; i++) {
                /// BORROW: result of `CircularArrayList.get`; valid in this function
                const faceARef = solidRef.getPolygonsList().get(i)!;
                if (!hasPlane[i]) {
                    continue;
                }
                for (j = i + 1; j < solidRef.getPolygonsList().size(); j++) {
                    /// BORROW: result of `CircularArrayList.get`; valid in this function
                    const faceBRef = solidRef.getPolygonsList().get(j)!;
                    if (!hasPlane[j]) {
                        continue;
                    }

                    if (
                        PolyhedralBoundedSolidTopologyEditing.reduceCoincidentSimpleFaceOnMultiLoopFace(
                            solidRef,
                            faceARef,
                            faceBRef,
                            numericContext,
                        ) ||
                        PolyhedralBoundedSolidTopologyEditing.reduceCoincidentSimpleFaceOnMultiLoopFace(
                            solidRef,
                            faceBRef,
                            faceARef,
                            numericContext,
                        )
                    ) {
                        restart = true;
                        break;
                    }
                }
            }
            if (restart) {
                continue;
            }

            //- Eliminate vertices between colinear edges -----------------
            /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.mirrorHalfEdge`; valid in this function
            let heMirrorRef: _PolyhedralBoundedSolidHalfEdge | null;
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            let vRef: _PolyhedralBoundedSolidVertex;
            let nedges: number;

            for (i = 0; i < solidRef.getVerticesList().size(); i++) {
                vRef = solidRef.getVerticesList().get(i)!;
                heStartRef = vRef.getEmanatingHalfEdge();
                if (heStartRef === null) {
                    continue;
                }
                heRef = heStartRef;
                nedges = 0;
                j = 0;
                do {
                    nedges++;
                    if (nedges > 2) break;

                    if (heRef === null) {
                        throw new VSDKFatalException("maximizeFaces: Inconsistent model! Null HalfEdge. Check.");
                    }

                    heMirrorRef = heRef!.mirrorHalfEdge();
                    if (heMirrorRef === null) {
                        nedges = 0;
                        continue;
                    }

                    heRef = heMirrorRef.next();
                    if (heRef === null) {
                        throw new VSDKFatalException(
                            "maximizeFaces: Inconsistent model! HalfEdge without next. Check.",
                        );
                    }
                    j++;
                } while (heRef !== heStartRef);

                if (nedges === 2) {
                    p0 = heStartRef.getStartingVertex().getPosition();
                    p1 = heStartRef.next()!.getStartingVertex().getPosition().subtract(p0);
                    p2 = heStartRef.previous()!.getStartingVertex().getPosition().subtract(p0);
                    if (PolyhedralBoundedSolidNumericPolicy.vectorsColinear(p1, p2, numericContext)) {
                        if (p1.dotProduct(p2) < 0) {
                            PolyhedralBoundedSolidEulerOperators.lkev(
                                solidRef,
                                heStartRef,
                                heStartRef.mirrorHalfEdge(),
                            );
                            restart = true;
                            break;
                        }
                    }
                }
            }
        }

        //- Eliminate rings with a single vertex --------------------------
        for (i = 0; i < solidRef.getPolygonsList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const faceRef = solidRef.getPolygonsList().get(i)!;

            // Any loop with edges will do: merging faces can leave the
            // single vertex first in the list
            j = 0;
            while (
                j < faceRef.getBoundariesList().size() - 1 &&
                faceRef.getBoundariesList().get(j)!.getHalfEdgesList().size() === 1
            ) {
                j++;
            }
            /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this function
            const outerloopheRef = faceRef.getBoundariesList().get(j)!.getBoundaryStartHalfEdge()!;

            // Backwards, because each ring found is removed from the list
            for (j = faceRef.getBoundariesList().size() - 1; j >= 0; j--) {
                /// BORROW: result of `CircularArrayList.get`; valid in this function
                const loopRef = faceRef.getBoundariesList().get(j)!;
                if (loopRef === outerloopheRef.getParentLoop()) {
                    continue;
                }
                heRef = loopRef.getBoundaryStartHalfEdge();
                if (heRef === null) {
                    throw new VSDKFatalException("maximizeFaces: Inconsistent model! Ring without half-edges. Check.");
                }
                if (heRef.getParentEdge() === null || loopRef.getHalfEdgesList().size() === 1) {
                    // Kill ring
                    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getStartingVertex`; valid in this function
                    const vtodeleteRef = heRef.getStartingVertex();
                    PolyhedralBoundedSolidEulerOperators.lmekr(solidRef, outerloopheRef, heRef);

                    // Kill edge and vertex
                    /// BORROW: `outerloopheRef`, result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this
                    /// function
                    let hejRef: _PolyhedralBoundedSolidHalfEdge | null;
                    hejRef = outerloopheRef;
                    do {
                        hejRef = hejRef!.next();
                        if (hejRef === null) {
                            // Loop is not closed!
                            break;
                        }
                        if (hejRef.getStartingVertex() === vtodeleteRef) {
                            PolyhedralBoundedSolidEulerOperators.lkev(solidRef, hejRef, hejRef.mirrorHalfEdge());
                            break;
                        }
                    } while (hejRef !== outerloopheRef);
                }
            }
        }
        // Here should be a code searching for faces inside faces ...
        PolyhedralBoundedSolidTopologyEditing.remakeEmanatingHalfedgesReferences(solidRef);
    }

    /**
    Removes edges whose two endpoints are geometrically coincident, merging
    the two vertices into one via {@code lkev}.  The repair is iterative:
    each pass restarts from the beginning of the edge list because {@code lkev}
    modifies the list.  Only edges where BOTH half-edge endpoints are within
    {@code context.bigEpsilon()} of each other are collapsed; the surviving
    vertex keeps the position of the half-edge's {@code startingVertex}.
    <p>
    This corresponds to the pre-processing step of [MANT1988].15 that ensures
    no geometrically degenerate edges exist before {@code setOpGenerate}.
    @param solidRef target solid instance.
    @param context tolerance context used to detect coincidence.
    @return number of edges collapsed.
    */
    /// BORROW: `solidRef`: valid during the call
    public static weldCoincidentVertices(solidRef: PolyhedralBoundedSolid, context: ToleranceContext): number {
        let weldCount: number;
        let found: boolean;
        let i: number;
        /// BORROW: result of `CircularArrayList.get`; valid in this function
        let edgeRef: _PolyhedralBoundedSolidEdge | null;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getStartingVertex`; valid in this function
        let v1Ref: _PolyhedralBoundedSolidVertex;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getStartingVertex`; valid in this function
        let v2Ref: _PolyhedralBoundedSolidVertex;

        weldCount = 0;
        do {
            found = false;
            for (i = 0; i < solidRef.getEdgesList().size(); i++) {
                edgeRef = solidRef.getEdgesList().get(i);
                if (
                    edgeRef === null ||
                    edgeRef.getRightHalf() === null ||
                    edgeRef.getLeftHalf() === null ||
                    edgeRef.getRightHalf()!.getStartingVertex() === null ||
                    edgeRef.getLeftHalf()!.getStartingVertex() === null
                ) {
                    continue;
                }
                v1Ref = edgeRef.getRightHalf()!.getStartingVertex();
                v2Ref = edgeRef.getLeftHalf()!.getStartingVertex();
                if (
                    PolyhedralBoundedSolidNumericPolicy.pointsCoincident(
                        v1Ref.getPosition(),
                        v2Ref.getPosition(),
                        context,
                    )
                ) {
                    PolyhedralBoundedSolidEulerOperators.lkev(
                        solidRef,
                        edgeRef.getRightHalf()!,
                        edgeRef.getLeftHalf()!,
                    );
                    weldCount++;
                    found = true;
                    break;
                }
            }
        } while (found);
        return weldCount;
    }
}

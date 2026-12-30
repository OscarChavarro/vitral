//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =
//= [.wMANT2008] Mantyla Martti. "Personal Home Page", <<shar>> archive     =
//=     containing the C programs from [MANT1988]. Available at             =
//=     http://www.cs.hut.fi/~mam . Last visited April 12 / 2008.           =

import { PolyhedralBoundedSolidStatistics } from "../../../../mathCore/statistics/PolyhedralBoundedSolidStatistics.js";
import { VSDK } from "../../../../common/VSDK.js";
import { VSDKFatalException } from "../../../../common/VSDKFatalException.js";
import { Logger } from "../../../../common/logging/Logger.js";
import type { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import { PolyhedralBoundedSolid } from "./PolyhedralBoundedSolid.js";
import { _PolyhedralBoundedSolidEdge } from "./nodes/_PolyhedralBoundedSolidEdge.js";
import { _PolyhedralBoundedSolidFace } from "./nodes/_PolyhedralBoundedSolidFace.js";
import { _PolyhedralBoundedSolidHalfEdge } from "./nodes/_PolyhedralBoundedSolidHalfEdge.js";
import { _PolyhedralBoundedSolidLoop } from "./nodes/_PolyhedralBoundedSolidLoop.js";
import { _PolyhedralBoundedSolidVertex } from "./nodes/_PolyhedralBoundedSolidVertex.js";

/**
Contains the implementation of Euler operators for
`PolyhedralBoundedSolid`, following [MANT1988] chapters 9 and 11.
*/
export class PolyhedralBoundedSolidEulerOperators {
    private static readonly FACE_MESSAGE = "Face ";
    private static readonly EDGE_MESSAGE = "Edge ";
    private static readonly NOT_FOUND_MESSAGE = " not found.";
    private static readonly EDGE_NOT_FOUND_IN_FACE_WILDCARD_MESSAGE = " - * not found in face ";
    private static readonly EDGE_NOT_FOUND_IN_FACE_MESSAGE = " not found in face ";
    private static readonly LRINGMV_MESSAGE = "lringmv";
    private static readonly ADDHE_MESSAGE = "addhe";
    private static readonly DOT = ".";

    private constructor() {}

    /// ARENA: `eRef`: edge of the solid's `edgesList`; released with the solid
    /// ARENA: `vRef`: vertex of the solid's `verticesList`; released with the solid
    /// ARENA: `whereRef`: half-edge of the `halfEdgesList` of its loop; released with the solid
    /// BORROW: `solidRef`: valid during the call
    private static addhe(
        solidRef: PolyhedralBoundedSolid,
        eRef: _PolyhedralBoundedSolidEdge | null,
        vRef: _PolyhedralBoundedSolidVertex,
        whereRef: _PolyhedralBoundedSolidHalfEdge | null,
        sign: number,
    ): _PolyhedralBoundedSolidHalfEdge | null {
        /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid
        let heRef: _PolyhedralBoundedSolidHalfEdge;

        if (whereRef === null) {
            Logger.reportMessage(
                solidRef,
                VSDK.WARNING,
                PolyhedralBoundedSolidEulerOperators.ADDHE_MESSAGE,
                "Cannot create a half-edge because the reference half-edge is null.",
            );
            return null;
        }
        if (whereRef.getParentLoop() === null) {
            Logger.reportMessage(
                solidRef,
                VSDK.WARNING,
                PolyhedralBoundedSolidEulerOperators.ADDHE_MESSAGE,
                "Cannot create a half-edge because the reference half-edge has no parent loop.",
            );
            return null;
        }
        if (whereRef.getParentLoop().getHalfEdgesList() === null) {
            Logger.reportMessage(
                solidRef,
                VSDK.WARNING,
                PolyhedralBoundedSolidEulerOperators.ADDHE_MESSAGE,
                "Cannot create a half-edge because the parent loop half-edge list is null.",
            );
            return null;
        }
        if (eRef === null) {
            Logger.reportMessage(
                solidRef,
                VSDK.WARNING,
                PolyhedralBoundedSolidEulerOperators.ADDHE_MESSAGE,
                "Cannot create a half-edge because the target edge is null.",
            );
            return null;
        }

        if (whereRef !== null && whereRef.getParentEdge() === null) {
            heRef = whereRef;
        } else {
            heRef = new _PolyhedralBoundedSolidHalfEdge(vRef, whereRef.getParentLoop(), solidRef);
            whereRef.getParentLoop().getHalfEdgesList().insertBefore(heRef, whereRef);
            heRef.setStartingVertex(vRef);
        }
        heRef.setParentEdge(eRef);
        heRef.setParentLoop(whereRef.getParentLoop());

        if (sign === PolyhedralBoundedSolid.PLUS) {
            eRef.setLeftHalf(heRef);
        } else {
            eRef.setRightHalf(heRef);
        }

        return heRef;
    }

    //= LOW LEVEL EULER OPERATIONS ====================================

    /**
    mvfs: MakeVertexFaceSolid.
    Operator mvfs creates a new solid representation that consist of
    one face and one vertex with coordinates specified in `p`. This
    operator has one single level of implementation (no "low level"
    or "high level versions") as other operator has.

    As described in sections [MANT1988].9.2.2, [MANT1988].11.3.1 and
    [MANT1988].11.5.1; and following the structure of sample program
    [MANT1988].11.5, this method should be used as part of every
    PolyhedralBoundedSolid constructor process, to yield to an empty
    skeletal boundary representation solid.

    Note that all correctly built solids are the result of a series of
    Euler operations over this generated skeleton, the "single skeletal
    plane model" ([MANT1988].9.2.2). The "solid" created here may not
    satisfy the intuitive notion of a solid object. Nevertheless, it is
    useful as the initial state of creating a boundary model with a sequence
    of Euler operations.
    @param solidRef target skeletal solid to clear.
    @param p position for the initial vertex.
    @param vertexId id assigned to the initial vertex.
    @param faceId id assigned to the initial face.
    */
    /// BORROW: `solidRef`: valid during the call
    public static mvfs(solidRef: PolyhedralBoundedSolid, p: Vector3Dd, vertexId: number, faceId: number): void {
        if (vertexId > solidRef.getMaxVertexId()) solidRef.setMaxVertexId(vertexId);
        if (faceId > solidRef.getMaxFaceId()) solidRef.setMaxFaceId(faceId);

        /// OWN: released at the end of this function
        const newFace = new _PolyhedralBoundedSolidFace(solidRef, faceId);
        /// OWN: released at the end of this function
        const newLoop = new _PolyhedralBoundedSolidLoop(newFace);
        /// OWN: released at the end of this function
        const newVertex = new _PolyhedralBoundedSolidVertex(solidRef, p, vertexId);
        /// OWN: released at the end of this function
        const newHalfEdge = new _PolyhedralBoundedSolidHalfEdge(newVertex, newLoop, solidRef);
        newLoop.getHalfEdgesList().add(newHalfEdge);
        newLoop.setBoundaryStartHalfEdge(newHalfEdge);
        // The lone vertex of an empty loop points at the loop's edge-less
        // half-edge, so every vertex has a live emanating half-edge.
        newVertex.setEmanatingHalfEdge(newHalfEdge);
    }

    /**
    kvfs: KillVertexFaceSolid.
    Operator kvfs is the inverse of mvfs, and removes the contents of
    current solid, given that it is the skeletal solid. The solid must
    consist of a single face and vertex only.

    As described in sections [MANT1988].9.2.2 and [MANT1988].11.5.1 method
    can be used as part of final PolyhedralBoundedSolid destructor process,
    starting from an empty skeletal boundary representation solid.

    Note that all correctly built solids can be destroyed with a series of
    Euler operations over yielding to the "single skeletal plane model"
    [MANT1988].9.2.2.
    */
    /// BORROW: `solidRef`: valid during the call
    public static kvfs(solidRef: PolyhedralBoundedSolid): void {
        if (solidRef.getPolygonsList().size() !== 1) {
            throw new VSDKFatalException("kvfs: Not skeletal solid, not having exactly one loop!");
        }
        if (solidRef.getEdgesList().size() !== 0) {
            throw new VSDKFatalException("kvfs: Not skeletal solid, having some edges!");
        }
        if (solidRef.getVerticesList().size() !== 1) {
            throw new VSDKFatalException("kvfs: Not skeletal solid, not having exactly one vertex !");
        }
        solidRef.getPolygonsList().remove(0);
        solidRef.getVerticesList().remove(0);
    }

    /**
    lmev: low level make edge vertex (vertex splitting operation).
    Operator lmev "splits" the vertex pointed at by `he1Ref` and `he2Ref`,
    and adds a new vertex and new edge between the resulting two vertices.
    The coordinates specified by `p` are assigned to the new vertex position.
    If `he1Ref` and `he2Ref` are the same half-edge, the operation creates the
    practical line-drawing strut needed for empty-loop construction, sweeps,
    and zero-length null edges.

    As described in sections [MANT1988].9.2.3, [MANT1988].11.3.2 and
    [MANT1988].11.5.1; and following the structure of sample program
    [MANT1988].11.6, this method has the effect of adding one new vertex
    and one new edge to the solid model.
    @param solidRef target solid instance.
    @param he1Ref first incident half-edge at the split vertex.
    @param he2Ref second incident half-edge at the split vertex.
    @param vertexId id assigned to the created vertex.
    @param p position for the created vertex.
    */
    /// ARENA: `he1Ref`, `he2Ref`: half-edge of the `halfEdgesList` of its loop; released with the solid
    /// BORROW: `solidRef`: valid during the call
    public static lmev(
        solidRef: PolyhedralBoundedSolid,
        he1Ref: _PolyhedralBoundedSolidHalfEdge | null,
        he2Ref: _PolyhedralBoundedSolidHalfEdge | null,
        vertexId: number,
        p: Vector3Dd,
    ): void {
        PolyhedralBoundedSolidStatistics.recordLmevCall();
        if (he1Ref === null || he2Ref === null) {
            PolyhedralBoundedSolidStatistics.recordInvalidHalfEdgeInputCase();
            PolyhedralBoundedSolidStatistics.recordOperationFailureCase();
            Logger.reportMessage(solidRef, VSDK.WARNING, "lmev", "Calling with empty half-edge!");
            return;
        }
        if (he1Ref.getStartingVertex() !== he2Ref.getStartingVertex()) {
            PolyhedralBoundedSolidStatistics.recordOperationFailureCase();
            throw new VSDKFatalException("lmev: Half-edges not starting at the same vertex. Not supported case!");
        }
        if (he1Ref === he2Ref) {
            PolyhedralBoundedSolidStatistics.recordHe1EqualsHe2Case();
            PolyhedralBoundedSolidEulerOperators.insertLineDrawingEdge(solidRef, he1Ref, vertexId, p);
            return;
        }
        PolyhedralBoundedSolidEulerOperators.splitVertexNeighborhood(solidRef, he1Ref, he2Ref, vertexId, p);
    }

    /// ARENA: `he1Ref`, `he2Ref`: half-edge of the `halfEdgesList` of its loop; released with the solid
    /// BORROW: `solidRef`: valid during the call
    private static splitVertexNeighborhood(
        solidRef: PolyhedralBoundedSolid,
        he1Ref: _PolyhedralBoundedSolidHalfEdge,
        he2Ref: _PolyhedralBoundedSolidHalfEdge,
        vertexId: number,
        p: Vector3Dd,
    ): void {
        /// BORROW: parameter `he1Ref`, result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
        let heRef: _PolyhedralBoundedSolidHalfEdge;

        if (vertexId > solidRef.getMaxVertexId()) solidRef.setMaxVertexId(vertexId);

        /// OWN: released at the end of this function
        const newEdge = new _PolyhedralBoundedSolidEdge(he1Ref.getParentLoop().getParentFace().getParentSolid());
        /// OWN: released at the end of this function
        const newVertex = new _PolyhedralBoundedSolidVertex(
            he1Ref.getParentLoop().getParentFace().getParentSolid(),
            p,
            vertexId,
        );

        //-----------------------------------------------------------------
        heRef = he1Ref;
        while (heRef !== he2Ref) {
            heRef.setStartingVertex(newVertex);
            heRef = heRef.mirrorHalfEdge()!.next()!;
        }

        //-----------------------------------------------------------------
        PolyhedralBoundedSolidEulerOperators.addhe(solidRef, newEdge, newVertex, he2Ref, PolyhedralBoundedSolid.PLUS);
        PolyhedralBoundedSolidEulerOperators.addhe(
            solidRef,
            newEdge,
            he2Ref.getStartingVertex(),
            he1Ref,
            PolyhedralBoundedSolid.MINUS,
        );

        //-----------------------------------------------------------------
        newVertex.setEmanatingHalfEdge(he2Ref.previous());
        he2Ref.getStartingVertex().setEmanatingHalfEdge(he2Ref);
    }

    /// ARENA: `heRef`: half-edge of the `halfEdgesList` of its loop; released with the solid
    /// BORROW: `solidRef`: valid during the call
    private static insertLineDrawingEdge(
        solidRef: PolyhedralBoundedSolid,
        heRef: _PolyhedralBoundedSolidHalfEdge,
        vertexId: number,
        p: Vector3Dd,
    ): void {
        if (vertexId > solidRef.getMaxVertexId()) solidRef.setMaxVertexId(vertexId);

        /// OWN: released at the end of this function
        const newEdge = new _PolyhedralBoundedSolidEdge(heRef.getParentLoop().getParentFace().getParentSolid());
        /// OWN: released at the end of this function
        const newVertex = new _PolyhedralBoundedSolidVertex(
            heRef.getParentLoop().getParentFace().getParentSolid(),
            p,
            vertexId,
        );
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getStartingVertex`; valid in this function
        const oldVertexRef = heRef.getStartingVertex();

        PolyhedralBoundedSolidEulerOperators.addhe(solidRef, newEdge, oldVertexRef, heRef, PolyhedralBoundedSolid.PLUS);
        PolyhedralBoundedSolidEulerOperators.addhe(solidRef, newEdge, newVertex, heRef, PolyhedralBoundedSolid.MINUS);

        newVertex.setEmanatingHalfEdge(heRef.previous());
        oldVertexRef.setEmanatingHalfEdge(heRef);
    }

    /**
    lkev: low level kill edge vertex (vertex joining operation).
    Operator lkev is the inverse of lmev. It removes the edge pointed at
    by `he1Ref` and `he2Ref`, and "joins" the two vertices `he1.startingVertex`
    and `he2.startingVertex` which must be distinct (but can, of course,
    correspond with geometrically identical points). Vertex
    `he1->startingVertex` is removed.

    As described in sections [MANT1988].9.2.3, [MANT1988].11.3.4 and
    [MANT1988].11.5.1 this method has the effect of removing one vertex
    and one edge from the solid model.

    Current implementation is not explained on [MANT1988], but leaved as
    problem [MANT1988].11.3.
    @param solidRef target solid instance.
    @param he1Ref first half-edge of the edge to remove.
    @param he2Ref opposite half-edge of the edge to remove.
    */
    /// ARENA: `he1Ref`: half-edge of the solid; retired here, it can be read until the solid is released
    /// ARENA: `he2Ref`: half-edge of the solid; retired here unless it stays in its loop; released with the solid
    /// BORROW: `solidRef`: valid during the call
    public static lkev(
        solidRef: PolyhedralBoundedSolid,
        he1Ref: _PolyhedralBoundedSolidHalfEdge | null,
        he2Ref: _PolyhedralBoundedSolidHalfEdge | null,
    ): void {
        PolyhedralBoundedSolidStatistics.recordLkevCall();
        //-----------------------------------------------------------------
        if (he1Ref === null || he2Ref === null) {
            PolyhedralBoundedSolidStatistics.recordInvalidHalfEdgeInputCase();
            PolyhedralBoundedSolidStatistics.recordOperationFailureCase();
            Logger.reportMessage(
                solidRef,
                VSDK.WARNING,
                "lkev",
                "Two half-edges are needed for this Euler operator two work!",
            );
            return;
        }

        if (he1Ref.getParentEdge() === null || he1Ref.getParentEdge() !== he2Ref.getParentEdge()) {
            PolyhedralBoundedSolidStatistics.recordOperationFailureCase();
            Logger.reportMessage(
                solidRef,
                VSDK.WARNING,
                "lkev",
                "Given half-edges must be the two halves of one edge!",
            );
            return;
        }

        if (he1Ref === he2Ref) {
            PolyhedralBoundedSolidStatistics.recordHe1EqualsHe2Case();
            PolyhedralBoundedSolidStatistics.recordOperationFailureCase();
            Logger.reportMessage(solidRef, VSDK.WARNING, "lkev", "Given half-edges must be different!");
            return;
        }

        //-----------------------------------------------------------------
        // Answer borrowed from [.wMANT2008]
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
        let heRef: _PolyhedralBoundedSolidHalfEdge;

        heRef = he2Ref.next()!;
        while (heRef !== he1Ref) {
            heRef.setStartingVertex(he2Ref.getStartingVertex());
            heRef = heRef.mirrorHalfEdge()!.next()!;
        }

        // The surviving vertex must keep a live emanating half-edge
        // (defect E-05): he1.next() starts at he2's vertex; when that is he2
        // itself (strut seen from the other side) use he2.next() instead.
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
        let he1nextRef: _PolyhedralBoundedSolidHalfEdge | null;
        he1nextRef = he1Ref.next();
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
        const he2nextRef = he2Ref.next();
        he1Ref.getParentLoop().unlistHalfEdge(he1Ref);
        he2Ref.getParentLoop().unlistHalfEdge(he2Ref);
        if (he1nextRef !== he1Ref && he1nextRef !== he2Ref) {
            he2Ref.getStartingVertex().setEmanatingHalfEdge(he1nextRef);
        } else if (he2nextRef !== he1Ref && he2nextRef !== he2Ref) {
            he2Ref.getStartingVertex().setEmanatingHalfEdge(he2nextRef);
        } else {
            // Loop becomes empty; he2 survives below as its edge-less
            // half-edge.
            he2Ref.getStartingVertex().setEmanatingHalfEdge(he2Ref);
        }

        solidRef.getEdgesList().locateWindowAtElem(he1Ref.getParentEdge()!);
        solidRef.getEdgesList().removeElemAtWindow();
        solidRef.getVerticesList().locateWindowAtElem(he1Ref.getStartingVertex());
        solidRef.getVerticesList().removeElemAtWindow();

        if (he2Ref.getParentLoop().getHalfEdgesList().size() <= 0) {
            he2Ref.setParentEdge(null);
            he2Ref.getParentLoop().getHalfEdgesList().add(he2Ref);
            he2Ref.getParentLoop().setBoundaryStartHalfEdge(he2Ref);
        }
    }

    /**
    lkef: Low Level Kill Edge Face
    Operator `lkef` is the inverse of `lmef`. It removes the edge of
    `he1Ref` and `he2Ref`, and "joins" the two adjacent faces by merging
    their loops. The face `he2.parentLoop.parentFace` is removed.
    `lkef` is applicable to the halves of an edge that occurs in two
    distinct faces. That is, it is assumed that:
      - `he1.parentEdge` == `he2.parentEdge`
      - `he1.parentLoop.parentFace` != `he2.parentLoop.parentFace`
    @param solidRef target solid instance.
    @param he1Ref first half-edge of the edge to remove.
    @param he2Ref opposite half-edge of the edge to remove.
    */
    /// ARENA: `he1Ref`, `he2Ref`: half-edge of the solid; retired here, it can be read until the solid is released
    /// BORROW: `solidRef`: valid during the call
    public static lkef(
        solidRef: PolyhedralBoundedSolid,
        he1Ref: _PolyhedralBoundedSolidHalfEdge,
        he2Ref: _PolyhedralBoundedSolidHalfEdge,
    ): void {
        PolyhedralBoundedSolidStatistics.recordLkefCall();
        if (he1Ref.getParentEdge() !== he2Ref.getParentEdge()) {
            PolyhedralBoundedSolidStatistics.recordOperationFailureCase();
            throw new VSDKFatalException("lkef: Given half-edges must lie over the same edge. Operation aborted.");
        }
        if (he1Ref.getParentLoop().getParentFace() === he2Ref.getParentLoop().getParentFace()) {
            PolyhedralBoundedSolidStatistics.recordOperationFailureCase();
            throw new VSDKFatalException("lkef: Given half-edges must belong to different faces. Operation aborted.");
        }

        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`, `heRef`; valid in this function
        let halfEdgePivotRef: _PolyhedralBoundedSolidHalfEdge | null;

        halfEdgePivotRef = he1Ref.next();
        /// BORROW: `halfEdgePivotRef`; valid in this function
        const he1nextBeforeKillRef = halfEdgePivotRef;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
        const he2nextBeforeKillRef = he2Ref.next();
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getParentEdge`; valid in this function
        const edgeToBeKilledRef = he1Ref.getParentEdge();
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getParentLoop`; valid in this function
        const loopToBeKilledRef = he2Ref.getParentLoop();
        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getParentFace`; valid in this function
        const faceToBeKilledRef = loopToBeKilledRef.getParentFace();

        const migratedHalfEdges: _PolyhedralBoundedSolidHalfEdge[] = [];

        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`, element of `migratedHalfEdges`; valid in this
        /// function
        let heRef: _PolyhedralBoundedSolidHalfEdge | null;
        heRef = he2Ref.next();
        const maxTraversal = he2Ref.getParentLoop().getHalfEdgesList().size() + 1;
        let traversed = 0;
        while (heRef !== he2Ref) {
            if (heRef === null || traversed > maxTraversal) {
                PolyhedralBoundedSolidStatistics.recordConsistencyWarningCase();
                Logger.reportMessage(
                    solidRef,
                    VSDK.WARNING,
                    "lkef",
                    "Detected inconsistent next-chain; falling back to halfEdgesList order.",
                );
                migratedHalfEdges.length = 0;
                let idx: number;
                for (idx = 0; idx < he2Ref.getParentLoop().getHalfEdgesList().size(); idx++) {
                    /// BORROW: result of `CircularArrayList.get`; valid in this function
                    const candidateRef = he2Ref.getParentLoop().getHalfEdgesList().get(idx)!;
                    if (candidateRef !== he2Ref) {
                        migratedHalfEdges.push(candidateRef);
                    }
                }
                break;
            }
            migratedHalfEdges.push(heRef);
            heRef = heRef.next();
            traversed++;
        }

        he1Ref.getParentLoop().unlistHalfEdge(he1Ref);
        he2Ref.getParentLoop().unlistHalfEdge(he2Ref);
        solidRef.getEdgesList().locateWindowAtElem(edgeToBeKilledRef!);
        solidRef.getEdgesList().removeElemAtWindow();

        faceToBeKilledRef.getBoundariesList().locateWindowAtElem(loopToBeKilledRef);
        faceToBeKilledRef.getBoundariesList().removeElemAtWindow();
        solidRef.getPolygonsList().locateWindowAtElem(faceToBeKilledRef);
        solidRef.getPolygonsList().removeElemAtWindow();

        let i: number;
        for (i = migratedHalfEdges.length - 1; i >= 0; i--) {
            heRef = migratedHalfEdges[i]!;
            heRef.setParentLoop(he1Ref.getParentLoop());
            he1Ref.getParentLoop().getHalfEdgesList().insertBefore(heRef, halfEdgePivotRef!);
            halfEdgePivotRef = heRef;
        }

        // If the killed face had additional loops (inner rings), transfer them
        // to the surviving face so their half-edges remain reachable.
        while (faceToBeKilledRef.getBoundariesList().size() > 0) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const orphanedLoopRef = faceToBeKilledRef.getBoundariesList().get(0)!;
            orphanedLoopRef.setParentFace(he1Ref.getParentLoop().getParentFace());
            faceToBeKilledRef.getBoundariesList().remove(0);
            he1Ref.getParentLoop().getParentFace().getBoundariesList().add(orphanedLoopRef);
        }

        // Redirect vertex back-pointers away from the killed half-edges:
        // he2.next() starts at he1's vertex and he1.next() at he2's.
        if (
            he1Ref.getStartingVertex().getEmanatingHalfEdge() === he1Ref ||
            he1Ref.getStartingVertex().getEmanatingHalfEdge() === he2Ref
        ) {
            he1Ref.getStartingVertex().setEmanatingHalfEdge(he2nextBeforeKillRef);
        }
        if (
            he2Ref.getStartingVertex().getEmanatingHalfEdge() === he1Ref ||
            he2Ref.getStartingVertex().getEmanatingHalfEdge() === he2Ref
        ) {
            he2Ref.getStartingVertex().setEmanatingHalfEdge(he1nextBeforeKillRef);
        }
    }

    /**
    lmef: low level make edge face (face splitting operator).
    Operator lmef adds a new edge between `he1.startingVertex` and
    `he2.startingVertex`, and "splits" their common face into two faces
    such that `he1Ref` will occur in the new face `newFaceId`, and `he2Ref`
    remains in the old face. The new edge is oriented from
    `he1.startingVertex` to `he2.startingVertex`.
    Half-edges `he1Ref` and `he2Ref` must belong to the same loop (i.e.
    he1.parentLoop == he2.parentLoop ). They may be equal, in which case
    a "circular" face with just one edge is created. A pointer to the new
    face is returned.

    As described in sections [MANT1988].9.2.3, [MANT1988].11.3.3 and
    [MANT1988].11.5.1; and following the structure of sample program
    [MANT1988].11.7, this method is the dual to lmev. Note that creates
    the half-edges as usual, and then swaps them.
    @param solidRef target solid instance.
    @param he1Ref first half-edge used to split the loop.
    @param he2Ref second half-edge used to split the loop.
    @param newFaceId id assigned to the created face.
    @return created face after the split.
    */
    /// ARENA: `he1Ref`, `he2Ref`: half-edge of the `halfEdgesList` of its loop; released with the solid
    /// BORROW: `solidRef`: solid of the caller, read or edited in place
    /// ARENA (return): new face of the solid's `polygonsList`; released with the solid
    public static lmef(
        solidRef: PolyhedralBoundedSolid,
        he1Ref: _PolyhedralBoundedSolidHalfEdge | null,
        he2Ref: _PolyhedralBoundedSolidHalfEdge | null,
        newFaceId: number,
    ): _PolyhedralBoundedSolidFace | null {
        PolyhedralBoundedSolidStatistics.recordLmefCall();
        /// BORROW: parameter `he1Ref`, result of `_PolyhedralBoundedSolidHalfEdge.next`, element of
        /// `migratedHalfEdges`; valid in this function
        let heRef: _PolyhedralBoundedSolidHalfEdge;

        if (he1Ref === null) {
            PolyhedralBoundedSolidStatistics.recordInvalidHalfEdgeInputCase();
            PolyhedralBoundedSolidStatistics.recordOperationFailureCase();
            Logger.reportMessage(solidRef, VSDK.WARNING, "lmef", "Cannot split face because first half-edge is null.");
            return null;
        }
        if (he2Ref === null) {
            PolyhedralBoundedSolidStatistics.recordInvalidHalfEdgeInputCase();
            PolyhedralBoundedSolidStatistics.recordOperationFailureCase();
            Logger.reportMessage(solidRef, VSDK.WARNING, "lmef", "Cannot split face because second half-edge is null.");
            return null;
        }
        if (he1Ref.getParentLoop() === null || he2Ref.getParentLoop() === null) {
            PolyhedralBoundedSolidStatistics.recordOperationFailureCase();
            Logger.reportMessage(
                solidRef,
                VSDK.WARNING,
                "lmef",
                "Cannot split face because one input half-edge has no parent loop.",
            );
            return null;
        }
        if (he1Ref.getStartingVertex() === null || he2Ref.getStartingVertex() === null) {
            PolyhedralBoundedSolidStatistics.recordOperationFailureCase();
            Logger.reportMessage(
                solidRef,
                VSDK.WARNING,
                "lmef",
                "Cannot split face because one input half-edge has null starting vertex.",
            );
            return null;
        }
        if (he1Ref.getParentLoop() !== he2Ref.getParentLoop()) {
            // [MANT1988] Sec. 11.3.3 precondition (defect E-06): rejected
            // before any change to the solid.
            PolyhedralBoundedSolidStatistics.recordOperationFailureCase();
            Logger.reportMessage(
                solidRef,
                VSDK.WARNING,
                "lmef",
                "Cannot split face because the half-edges belong to different loops.",
            );
            return null;
        }

        if (newFaceId > solidRef.getMaxFaceId()) solidRef.setMaxFaceId(newFaceId);

        if (he1Ref === he2Ref) {
            return PolyhedralBoundedSolidEulerOperators.lmefCircularFace(solidRef, he1Ref, newFaceId);
        }

        /// OWN: returned to the caller
        const newFace = new _PolyhedralBoundedSolidFace(
            he1Ref.getParentLoop().getParentFace().getParentSolid(),
            newFaceId,
        );
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getParentLoop`; valid in this function
        const oldLoopRef = he1Ref.getParentLoop();
        /// OWN: released at the end of this function
        const newLoop = new _PolyhedralBoundedSolidLoop(newFace);
        /// OWN: released at the end of this function
        const newEdge = new _PolyhedralBoundedSolidEdge(he1Ref.getParentLoop().getParentFace().getParentSolid());

        const migratedHalfEdges: _PolyhedralBoundedSolidHalfEdge[] = [];

        heRef = he1Ref;
        while (heRef !== he2Ref) {
            migratedHalfEdges.push(heRef);
            heRef = heRef.next()!;
            if (heRef === he1Ref) break;
        }

        let i: number;
        for (i = 0; i < migratedHalfEdges.length; i++) {
            heRef = migratedHalfEdges[i]!;
            heRef.setParentLoop(newLoop);
            oldLoopRef.unlistHalfEdge(heRef);
            newLoop.getHalfEdgesList().add(heRef);
        }

        /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid
        const nhe1Ref = PolyhedralBoundedSolidEulerOperators.addhe(
            solidRef,
            newEdge,
            he2Ref.getStartingVertex(),
            he1Ref,
            PolyhedralBoundedSolid.MINUS,
        );
        /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid
        const nhe2Ref = PolyhedralBoundedSolidEulerOperators.addhe(
            solidRef,
            newEdge,
            he1Ref.getStartingVertex(),
            he2Ref,
            PolyhedralBoundedSolid.PLUS,
        );
        if (nhe1Ref === null || nhe2Ref === null) {
            PolyhedralBoundedSolidStatistics.recordOperationFailureCase();
            Logger.reportMessage(
                solidRef,
                VSDK.WARNING,
                "lmef",
                "Cannot split face because one generated half-edge is null.",
            );
            return null;
        }

        newLoop.setBoundaryStartHalfEdge(nhe1Ref);
        he2Ref.getParentLoop().setBoundaryStartHalfEdge(nhe2Ref);

        return newFace;
    }

    /**
    `lmef(he, he)`: the "circular" face of Program 11.7 (defect E-04). The new
    edge starts and ends at `he.startingVertex`; one half lies alone in the
    new face's loop, the other is inserted before `heRef` in the old loop. When
    `heRef` is the edge-less half-edge of an empty loop it becomes the new
    face's half-edge, as `addhe` reuses it in the book.
    */
    /// ARENA: `heRef`: half-edge of the `halfEdgesList` of its loop; released with the solid
    /// BORROW: `solidRef`: solid of the caller, read or edited in place
    /// ARENA (return): new face of the solid's `polygonsList`; released with the solid
    private static lmefCircularFace(
        solidRef: PolyhedralBoundedSolid,
        heRef: _PolyhedralBoundedSolidHalfEdge,
        newFaceId: number,
    ): _PolyhedralBoundedSolidFace {
        /// OWN: returned to the caller
        let newFace: _PolyhedralBoundedSolidFace;
        /// OWN: released at the end of this function
        let newLoop: _PolyhedralBoundedSolidLoop;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getParentLoop`; valid in this function
        let oldLoopRef: _PolyhedralBoundedSolidLoop;
        /// OWN: released at the end of this function
        let newEdge: _PolyhedralBoundedSolidEdge;
        /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid
        let nhe1Ref: _PolyhedralBoundedSolidHalfEdge;
        /// OWN: released at the end of this function
        let nhe2: _PolyhedralBoundedSolidHalfEdge;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getStartingVertex`; valid in this function
        let vRef: _PolyhedralBoundedSolidVertex;

        oldLoopRef = heRef.getParentLoop();
        vRef = heRef.getStartingVertex();
        newFace = new _PolyhedralBoundedSolidFace(solidRef, newFaceId);
        newLoop = new _PolyhedralBoundedSolidLoop(newFace);
        newEdge = new _PolyhedralBoundedSolidEdge(solidRef);

        if (heRef.getParentEdge() === null) {
            oldLoopRef.unlistHalfEdge(heRef);
            nhe1Ref = heRef;
            nhe1Ref.setParentLoop(newLoop);
            newLoop.getHalfEdgesList().add(nhe1Ref);
            nhe2 = new _PolyhedralBoundedSolidHalfEdge(vRef, oldLoopRef, solidRef);
            oldLoopRef.getHalfEdgesList().add(nhe2);
        } else {
            nhe1Ref = new _PolyhedralBoundedSolidHalfEdge(vRef, newLoop, solidRef);
            newLoop.getHalfEdgesList().add(nhe1Ref);
            nhe2 = new _PolyhedralBoundedSolidHalfEdge(vRef, oldLoopRef, solidRef);
            oldLoopRef.getHalfEdgesList().insertBefore(nhe2, heRef);
        }
        nhe1Ref.setParentEdge(newEdge);
        nhe2.setParentEdge(newEdge);
        newEdge.setRightHalf(nhe1Ref);
        newEdge.setLeftHalf(nhe2);
        newLoop.setBoundaryStartHalfEdge(nhe1Ref);
        oldLoopRef.setBoundaryStartHalfEdge(nhe2);
        vRef.setEmanatingHalfEdge(nhe2);
        return newFace;
    }

    /**
    lkemr: low level kill edge make ring (loop splitting operator).
    Operator lkemr removes the edge of `he1Ref` and `he2Ref`, and divides their
    common loop into two components (i.e., it creates a new "ring").  If
    the original loop was "outer", the component of `he1.startingVertex`
    becomes the new "outer" loop. (If this default is inappropriate, you
    can simply swap the arguments of lkemr, or use lringmv to make the
    desired loop "outer").  It is assumed that
    he1.parentEdge == he2.parentEdge and
    he1.parentLoop == he2.parentLoop.

    As described in section [MANT1988].9.2.3, the operator splits a loop
    into two new ones by removing and edge that appears twice in it. Hence,
    the operator divides a connected bounding curve of a face into two
    bounding curves, and has the net effect of removing one edge and adding
    one ring to the PolyhedralBoundedSolid data structure. The special
    cases that one or both of the resulting loops are empty are also
    included. Note that current code follows section [MANT1988].11.3.4
    and the structure of sample program [MANT1988].11.8.
    @param solidRef target solid instance.
    @param he1Ref first half-edge of the bridge edge.
    @param he2Ref opposite half-edge of the bridge edge.
    @return true if the operation succeeds; false when the arguments are
    rejected, and then the solid is not modified.
    */
    /// ARENA: `he1Ref`, `he2Ref`: half-edge of the solid; retired here unless it stays in its loop; released with the
    /// solid
    /// BORROW: `solidRef`: valid during the call
    public static lkemr(
        solidRef: PolyhedralBoundedSolid,
        he1Ref: _PolyhedralBoundedSolidHalfEdge | null,
        he2Ref: _PolyhedralBoundedSolidHalfEdge | null,
    ): boolean {
        PolyhedralBoundedSolidStatistics.recordLkemrCall();
        //-----------------------------------------------------------------
        if (
            he1Ref === null ||
            he2Ref === null ||
            he1Ref === he2Ref ||
            he1Ref.getParentEdge() === null ||
            he1Ref.getParentEdge() !== he2Ref.getParentEdge() ||
            he1Ref.getParentLoop() !== he2Ref.getParentLoop()
        ) {
            PolyhedralBoundedSolidStatistics.recordOperationFailureCase();
            Logger.reportMessage(
                solidRef,
                VSDK.WARNING,
                "lkemr",
                "Given half-edges must be the two halves of one edge in one loop. " + "Operation aborted.",
            );
            return false;
        }

        //-----------------------------------------------------------------
        // Following Program 11.8: the loop he1, R, he2, O (R and O being the
        // half-edges strictly between he1 and he2, and between he2 and he1)
        // becomes the old loop {he1, O} and the new ring {he2, R}; then the
        // two halves of the bridge are deleted. A component that ends up
        // without half-edges keeps its bridge half as the edge-less
        // half-edge of an empty loop (the book's delhe), so both "one
        // resulting loop empty" cases of Sec. 11.3.4 are handled (defect
        // E-02). Every vertex keeps a live emanating half-edge (E-03).
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`, element of `ring`; valid in this function
        let heRef: _PolyhedralBoundedSolidHalfEdge;
        /// OWN: released at the end of this function
        let newLoop: _PolyhedralBoundedSolidLoop;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getParentLoop`; valid in this function
        let oldLoopRef: _PolyhedralBoundedSolidLoop;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getParentEdge`; valid in this function
        let killedEdgeRef: _PolyhedralBoundedSolidEdge | null;
        let ring: _PolyhedralBoundedSolidHalfEdge[];
        let i: number;

        oldLoopRef = he1Ref.getParentLoop();
        killedEdgeRef = he1Ref.getParentEdge()!;
        ring = [];
        for (heRef = he1Ref.next()!; heRef !== he2Ref; heRef = heRef.next()!) {
            ring.push(heRef);
        }
        newLoop = new _PolyhedralBoundedSolidLoop(oldLoopRef.getParentFace());

        for (i = 0; i < ring.length; i++) {
            heRef = ring[i]!;
            oldLoopRef.getHalfEdgesList().locateWindowAtElem(heRef);
            oldLoopRef.getHalfEdgesList().removeElemAtWindow();
            newLoop.getHalfEdgesList().add(heRef);
            heRef.setParentLoop(newLoop);
        }

        // he2 always leaves the old loop.
        oldLoopRef.getHalfEdgesList().locateWindowAtElem(he2Ref);
        oldLoopRef.getHalfEdgesList().removeElemAtWindow();
        if (ring.length === 0) {
            he2Ref.setParentEdge(null);
            he2Ref.setParentLoop(newLoop);
            newLoop.getHalfEdgesList().add(he2Ref);
        }
        newLoop.setBoundaryStartHalfEdge(newLoop.getHalfEdgesList().get(0));
        he2Ref.getStartingVertex().setEmanatingHalfEdge(newLoop.getBoundaryStartHalfEdge());

        if (oldLoopRef.getHalfEdgesList().size() <= 1) {
            // Only he1 is left: it becomes the edge-less half-edge.
            he1Ref.setParentEdge(null);
            oldLoopRef.setBoundaryStartHalfEdge(he1Ref);
            he1Ref.getStartingVertex().setEmanatingHalfEdge(he1Ref);
        } else {
            /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
            const he1nextRef = he1Ref.next();
            oldLoopRef.getHalfEdgesList().locateWindowAtElem(he1Ref);
            oldLoopRef.getHalfEdgesList().removeElemAtWindow();
            oldLoopRef.setBoundaryStartHalfEdge(he1nextRef);
            he1Ref.getStartingVertex().setEmanatingHalfEdge(he1nextRef);
        }

        solidRef.getEdgesList().locateWindowAtElem(killedEdgeRef!);
        solidRef.getEdgesList().removeElemAtWindow();
        return true;
    }

    /**
    lkfmrh: low level kill face make ring hole in same shell.
    Operator `lkfmrh` merges two faces `face1Ref` and `face2Ref` by making
    the loop of the latter a ring into the former. Face `face2Ref` is hence
    removed.
    PRE: It is assumed that `face2Ref` is simple, i.e., has just one loop.
    This method implements the low-level operator family from exercise
    [MANT1988].11.5, following the functional definition of section
    [MANT1988].11.5.1 for the same-shell case.
    @param solidRef target solid instance.
    @param face1Ref destination face that receives the ring.
    @param face2Ref source face whose loop becomes a ring.
    @return true if the operation succeeds; false when the arguments are
    rejected, and then the solid is not modified.
    */
    /// ARENA: `face1Ref`: face of the solid's `polygonsList`; released with the solid
    /// ARENA: `face2Ref`: face of the solid; retired here, it can be read until the solid is released
    /// BORROW: `solidRef`: valid during the call
    public static lkfmrh(
        solidRef: PolyhedralBoundedSolid,
        face1Ref: _PolyhedralBoundedSolidFace | null,
        face2Ref: _PolyhedralBoundedSolidFace | null,
    ): boolean {
        if (
            face1Ref === null ||
            face2Ref === null ||
            face1Ref === face2Ref ||
            face1Ref.getParentSolid() !== solidRef ||
            face2Ref.getParentSolid() !== solidRef
        ) {
            Logger.reportMessage(
                solidRef,
                VSDK.WARNING,
                "lkfmrh",
                "Faces must be two distinct faces of the given solid!",
            );
            return false;
        }
        if (face2Ref.getBoundariesList().size() > 1) {
            Logger.reportMessage(
                solidRef,
                VSDK.WARNING,
                "lkfmrh",
                "Internal face to form new loop must have just one boundary!",
            );
            return false;
        }

        /// BORROW: result of `CircularArrayList.get`; valid in this function
        let heRef: _PolyhedralBoundedSolidHalfEdge;
        let i: number;

        /// BORROW: result of `CircularArrayList.get`; valid in this function
        const oldLoopRef = face2Ref.getBoundariesList().get(0)!;
        /// OWN: released at the end of this function
        const newLoop = new _PolyhedralBoundedSolidLoop(face1Ref);

        for (i = 0; i < oldLoopRef.getHalfEdgesList().size(); i++) {
            heRef = oldLoopRef.getHalfEdgesList().get(i)!;
            heRef.setParentLoop(newLoop);
            newLoop.getHalfEdgesList().add(heRef);
        }
        newLoop.setBoundaryStartHalfEdge(newLoop.getHalfEdgesList().get(0));

        solidRef.getPolygonsList().locateWindowAtElem(face2Ref);
        solidRef.getPolygonsList().removeElemAtWindow();
        return true;
    }

    /**
    lmfkrh: low level make face kill ring hole.
    Operator `lmfkrh` is the inverse of `lkfmrh`. It makes the loop `lRef`
    the outer loop of a new face `newFaceId`. It is assumed that `lRef` is an
    inner loop of its parent face.
    This method implements the inverse operator of the low-level family from
    exercise [MANT1988].11.5, following section [MANT1988].11.5.1.
    @param solidRef target solid instance.
    @param lRef inner loop to promote as outer loop of a new face.
    @param newFaceId id assigned to the created face.
    @return created face containing the promoted loop.
    */
    /// ARENA: `lRef`: loop of the `boundariesList` of its face; released with the solid
    /// BORROW: `solidRef`: solid of the caller, read or edited in place
    /// ARENA (return): new face of the solid's `polygonsList`; released with the solid
    public static lmfkrh(
        solidRef: PolyhedralBoundedSolid,
        lRef: _PolyhedralBoundedSolidLoop,
        newFaceId: number,
    ): _PolyhedralBoundedSolidFace {
        /// OWN: returned to the caller
        const newFace = new _PolyhedralBoundedSolidFace(solidRef, newFaceId);

        if (newFaceId > solidRef.getMaxFaceId()) solidRef.setMaxFaceId(newFaceId);

        lRef.getParentFace().getBoundariesList().locateWindowAtElem(lRef);
        lRef.getParentFace().getBoundariesList().removeElemAtWindow();
        lRef.setParentFace(newFace);
        newFace.getBoundariesList().add(lRef);

        return newFace;
    }

    /**
    lkimrh: low level kill inner make ring hole.
    Naming alias for the [MANT1988].11.5 low-level operator family.
    Current Vitral codebase uses the `lkfmrh` name for the same semantics.
    @param solidRef target solid instance.
    @param face1Ref destination face that receives the ring.
    @param face2Ref source face whose loop becomes a ring.
    */
    /// ARENA: `face1Ref`: face of the solid's `polygonsList`; released with the solid
    /// ARENA: `face2Ref`: face of the solid; retired here, it can be read until the solid is released
    /// BORROW: `solidRef`: valid during the call
    public static lkimrh(
        solidRef: PolyhedralBoundedSolid,
        face1Ref: _PolyhedralBoundedSolidFace,
        face2Ref: _PolyhedralBoundedSolidFace,
    ): void {
        PolyhedralBoundedSolidEulerOperators.lkfmrh(solidRef, face1Ref, face2Ref);
    }

    /**
    lmikrh: low level make inner kill ring hole.
    Naming alias for the [MANT1988].11.5 low-level inverse operator family.
    Current Vitral codebase uses the `lmfkrh` name for the same semantics.
    @param solidRef target solid instance.
    @param lRef inner loop to promote as outer loop of a new face.
    @param newFaceId id assigned to the created face.
    @return created face containing the promoted loop.
    */
    /// ARENA: `lRef`: loop of the `boundariesList` of its face; released with the solid
    /// BORROW: `solidRef`: solid of the caller, read or edited in place
    /// ARENA (return): new face of the solid's `polygonsList`; released with the solid
    public static lmikrh(
        solidRef: PolyhedralBoundedSolid,
        lRef: _PolyhedralBoundedSolidLoop,
        newFaceId: number,
    ): _PolyhedralBoundedSolidFace {
        return PolyhedralBoundedSolidEulerOperators.lmfkrh(solidRef, lRef, newFaceId);
    }

    /// BORROW: `solidRef`: valid during the call
    private static failLringmv(solidRef: PolyhedralBoundedSolid, message: string): boolean {
        PolyhedralBoundedSolidStatistics.recordOperationFailureCase();
        Logger.reportMessage(solidRef, VSDK.WARNING, PolyhedralBoundedSolidEulerOperators.LRINGMV_MESSAGE, message);
        return false;
    }

    /// BORROW: `loopRef`, `destinationFaceRef`, `solidRef`: valid during the call
    /// ARENA (return): face of the solid's `polygonsList`; released with the solid
    private static validateLringmvInput(
        solidRef: PolyhedralBoundedSolid,
        loopRef: _PolyhedralBoundedSolidLoop | null,
        destinationFaceRef: _PolyhedralBoundedSolidFace | null,
    ): _PolyhedralBoundedSolidFace | null {
        if (loopRef === null || destinationFaceRef === null) {
            PolyhedralBoundedSolidEulerOperators.failLringmv(solidRef, "Null input loop or destination face.");
            return null;
        }

        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getParentFace`; valid in this function
        const sourceFaceRef = loopRef.getParentFace();
        if (sourceFaceRef === null) {
            PolyhedralBoundedSolidEulerOperators.failLringmv(solidRef, "Given loop does not have a parent face.");
            return null;
        }
        if (sourceFaceRef.getParentSolid() !== destinationFaceRef.getParentSolid()) {
            PolyhedralBoundedSolidEulerOperators.failLringmv(
                solidRef,
                "Loop move across different solids is not supported.",
            );
            return null;
        }
        return sourceFaceRef;
    }

    /// ARENA: `loopRef`: loop of the `boundariesList` of its face; released with the solid
    /// BORROW: `faceRef`, `solidRef`: valid during the call
    private static reorderLoopInSameFace(
        solidRef: PolyhedralBoundedSolid,
        loopRef: _PolyhedralBoundedSolidLoop,
        faceRef: _PolyhedralBoundedSolidFace,
        setAsOuterLoop: boolean,
    ): boolean {
        if (!faceRef.getBoundariesList().locateWindowAtElem(loopRef)) {
            return PolyhedralBoundedSolidEulerOperators.failLringmv(
                solidRef,
                "Given loop was not found in its parent face boundaries.",
            );
        }
        if (setAsOuterLoop) {
            PolyhedralBoundedSolidEulerOperators.promoteLoopAsOuter(faceRef, loopRef);
            return true;
        }
        return PolyhedralBoundedSolidEulerOperators.demoteLoopAsInner(solidRef, faceRef, loopRef);
    }

    /// ARENA: `loopRef`: loop of the `boundariesList` of its face; released with the solid
    /// BORROW: `faceRef`: valid during the call
    private static promoteLoopAsOuter(
        faceRef: _PolyhedralBoundedSolidFace,
        loopRef: _PolyhedralBoundedSolidLoop,
    ): void {
        const numberOfLoops = faceRef.getBoundariesList().size();
        if (numberOfLoops <= 0 || faceRef.getBoundariesList().get(0) === loopRef) {
            return;
        }
        faceRef.getBoundariesList().swapElements(loopRef, faceRef.getBoundariesList().get(0)!);
    }

    /// ARENA: `loopRef`: loop of the `boundariesList` of its face; released with the solid
    /// BORROW: `faceRef`, `solidRef`: valid during the call
    private static demoteLoopAsInner(
        solidRef: PolyhedralBoundedSolid,
        faceRef: _PolyhedralBoundedSolidFace,
        loopRef: _PolyhedralBoundedSolidLoop,
    ): boolean {
        const numberOfLoops = faceRef.getBoundariesList().size();
        if (numberOfLoops <= 1) {
            return PolyhedralBoundedSolidEulerOperators.failLringmv(
                solidRef,
                "Cannot mark the only boundary loop as inner.",
            );
        }
        if (faceRef.getBoundariesList().get(0) !== loopRef) {
            return true;
        }
        faceRef.getBoundariesList().swapElements(loopRef, faceRef.getBoundariesList().get(1)!);
        return true;
    }

    /// ARENA: `loopRef`: loop of the `boundariesList` of its face; released with the solid
    /// ARENA: `destinationFaceRef`: face of the solid's `polygonsList`; released with the solid
    /// BORROW: `sourceFaceRef`, `solidRef`: valid during the call
    private static moveLoopAcrossFaces(
        solidRef: PolyhedralBoundedSolid,
        loopRef: _PolyhedralBoundedSolidLoop,
        sourceFaceRef: _PolyhedralBoundedSolidFace,
        destinationFaceRef: _PolyhedralBoundedSolidFace,
        setAsOuterLoop: boolean,
    ): boolean {
        if (sourceFaceRef.getBoundariesList().size() <= 1) {
            return PolyhedralBoundedSolidEulerOperators.failLringmv(
                solidRef,
                "Cannot move the only boundary loop of a face.",
            );
        }
        if (!setAsOuterLoop && destinationFaceRef.getBoundariesList().size() <= 0) {
            return PolyhedralBoundedSolidEulerOperators.failLringmv(
                solidRef,
                "Cannot insert an inner loop into a face without outer loop.",
            );
        }
        if (!sourceFaceRef.getBoundariesList().locateWindowAtElem(loopRef)) {
            return PolyhedralBoundedSolidEulerOperators.failLringmv(
                solidRef,
                "Given loop was not found in source face boundaries.",
            );
        }

        sourceFaceRef.getBoundariesList().removeElemAtWindow();
        loopRef.setParentFace(destinationFaceRef);

        if (setAsOuterLoop) {
            destinationFaceRef.getBoundariesList().push(loopRef);
        } else {
            destinationFaceRef.getBoundariesList().add(loopRef);
        }
        return true;
    }

    /**
    Method `lringmv` moves the loop `lRef` from its parent face to face `toFaceRef`.
    If `setAsOuterLoop` is false, `lRef` becomes an "inner" loop of `toFaceRef`.
    Otherwise, `lRef` is positioned as the outer loop (first boundary) of
    `toFaceRef`.

    If `l.parentFace` == `toFaceRef`, no topological move is performed; only loop
    ordering is adjusted to satisfy the requested inner/outer role.

    Current implementation validates non-null arguments, same-solid movement,
    source face non-emptiness after move, and that an inner loop is not added
    to a face without an outer loop.

    Note that `lringmv` is an addendum to `lmef`, and not an Euler operator.
    It is part of the practical support required by the operator family of
    exercise [MANT1988].11.5, and follows section [MANT1988].11.5.1.
    @param solidRef target solid instance.
    @param lRef loop to move or reorder.
    @param toFaceRef destination face.
    @param setAsOuterLoop true to place `lRef` as outer loop; false for inner loop.
    @return true if the move/reorder succeeds; false otherwise.
    */
    /// ARENA: `lRef`: loop of the `boundariesList` of its face; released with the solid
    /// ARENA: `toFaceRef`: face of the solid's `polygonsList`; released with the solid
    /// BORROW: `solidRef`: valid during the call
    public static lringmv(
        solidRef: PolyhedralBoundedSolid,
        lRef: _PolyhedralBoundedSolidLoop | null,
        toFaceRef: _PolyhedralBoundedSolidFace | null,
        setAsOuterLoop: boolean,
    ): boolean {
        PolyhedralBoundedSolidStatistics.recordLringmvCall();
        /// BORROW: result of `PolyhedralBoundedSolidEulerOperators.validateLringmvInput`; valid in this function
        const fromFaceRef = PolyhedralBoundedSolidEulerOperators.validateLringmvInput(solidRef, lRef, toFaceRef);
        if (fromFaceRef === null) {
            return false;
        }
        if (fromFaceRef === toFaceRef) {
            return PolyhedralBoundedSolidEulerOperators.reorderLoopInSameFace(
                solidRef,
                lRef!,
                toFaceRef,
                setAsOuterLoop,
            );
        }
        return PolyhedralBoundedSolidEulerOperators.moveLoopAcrossFaces(
            solidRef,
            lRef!,
            fromFaceRef,
            toFaceRef!,
            setAsOuterLoop,
        );
    }

    /**
    lmekr: low level make edge kill ring.
    Operator `lmekr` is the inverse of `lkemr`. It inserts a new edge
    between the starting vertices of `he1Ref` and `he2Ref`, and merges the
    corresponding loops into one loop (i.e. removes a ring). The
    operator assumes that:
      - `he1.parentLoop` and `he2.parentLoop` are different, i.e.
        `he1Ref` and `he2Ref` belong to two distinct loops.
      - `he1.parentLoop.parentFace` and `he2.parentLoop.parentFace`
        are equal, i.e. they occur in a single face.
    Current implementation was programmed as an answer to exercise
    [MANT1988].11.4, and follows the signature from section
    [MANT1988].11.5.1.
    @param solidRef target solid instance.
    @param he1Ref half-edge on the loop to merge.
    @param he2Ref half-edge on the ring to merge.
    */
    /// ARENA: `he1Ref`: half-edge of the `halfEdgesList` of its loop; released with the solid
    /// ARENA: `he2Ref`: half-edge of the solid; retired here unless it stays in its loop; released with the solid
    /// BORROW: `solidRef`: valid during the call
    public static lmekr(
        solidRef: PolyhedralBoundedSolid,
        he1Ref: _PolyhedralBoundedSolidHalfEdge,
        he2Ref: _PolyhedralBoundedSolidHalfEdge,
    ): void {
        PolyhedralBoundedSolidStatistics.recordLmekrCall();
        //-----------------------------------------------------------------
        if (he1Ref.getParentLoop() === he2Ref.getParentLoop()) {
            PolyhedralBoundedSolidStatistics.recordOperationFailureCase();
            Logger.reportMessage(
                solidRef,
                VSDK.WARNING,
                "lmekr",
                "Given half-edges are on the same loop. Operation aborted.",
            );
            return;
        }
        if (he1Ref.getParentLoop().getParentFace() !== he2Ref.getParentLoop().getParentFace()) {
            PolyhedralBoundedSolidStatistics.recordOperationFailureCase();
            Logger.reportMessage(
                solidRef,
                VSDK.WARNING,
                "lmekr",
                "Given half-edges are not on the same face. Operation aborted.",
            );
            return;
        }

        //-----------------------------------------------------------------
        /// BORROW: parameter `he2Ref`, result of `_PolyhedralBoundedSolidHalfEdge.next`, element of
        /// `migratedHalfEdges`; valid in this function
        let heRef: _PolyhedralBoundedSolidHalfEdge;

        const migratedHalfEdges: _PolyhedralBoundedSolidHalfEdge[] = [];
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getParentLoop`; valid in this function
        const ringToKillRef = he2Ref.getParentLoop();

        heRef = he2Ref;
        do {
            migratedHalfEdges.push(heRef);
            heRef = heRef.next()!;
        } while (heRef !== he2Ref);

        //-----------------------------------------------------------------
        let i: number;

        // The loop of `he2Ref` is the one removed. When it is the outer loop of
        // the face (`he1Ref` is on a ring and `he2Ref` on the outer boundary), the
        // merged loop is the outer boundary from now on and must take its
        // place. It used to stay where the ring of `he1Ref` was, and whatever
        // other ring came first in the list was taken for the outer loop
        // (plan-stage11 Phase F).
        const killsOuterLoop = ringToKillRef.getParentFace().getBoundariesList().get(0) === ringToKillRef;

        ringToKillRef.getHalfEdgesList().clear();
        ringToKillRef.getParentFace().getBoundariesList().locateWindowAtElem(ringToKillRef);
        ringToKillRef.getParentFace().getBoundariesList().removeElemAtWindow();
        if (killsOuterLoop) {
            PolyhedralBoundedSolidEulerOperators.promoteLoopAsOuter(
                he1Ref.getParentLoop().getParentFace(),
                he1Ref.getParentLoop(),
            );
        }

        //-----------------------------------------------------------------
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getStartingVertex`; valid in this function
        const v1Ref = he1Ref.getStartingVertex();
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getStartingVertex`; valid in this function
        const v2Ref = he2Ref.getStartingVertex();

        /// OWN: released at the end of this function
        const newEdge = new _PolyhedralBoundedSolidEdge(he1Ref.getParentLoop().getParentFace().getParentSolid());

        /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid
        const heLastRef = PolyhedralBoundedSolidEulerOperators.addhe(
            solidRef,
            newEdge,
            v2Ref,
            he1Ref,
            PolyhedralBoundedSolid.MINUS,
        );
        newEdge.setRightHalf(
            PolyhedralBoundedSolidEulerOperators.addhe(
                solidRef,
                newEdge,
                v1Ref,
                heLastRef,
                PolyhedralBoundedSolid.MINUS,
            ),
        );
        newEdge.setLeftHalf(heLastRef);

        // Alas! This rare condition of not adding a migrated half edges
        // list of size 1 is to avoid adding an 0-length half-edge with no
        // parent edge and no mirror edge when loop is of size 1 vertex.
        for (i = 0; i < migratedHalfEdges.length && migratedHalfEdges.length > 1; i++) {
            heRef = migratedHalfEdges[i]!;
            heRef.setParentLoop(he1Ref.getParentLoop());
            he1Ref.getParentLoop().getHalfEdgesList().insertBefore(heRef, heLastRef!);
        }
        // heLast starts at v2 and is always in the merged loop; a lone ring
        // vertex had its edge-less half-edge dropped above (defect E-03).
        v2Ref.setEmanatingHalfEdge(heLastRef);
    }

    //= HIGH LEVEL EULER OPERATIONS ===================================

    /**
    smev: "Strut" or line-drawing "Simplified" version of mev operator.
    See mev method for a complete description.
    @param solidRef target solid instance.
    @param f1 face id where the strut is created.
    @param v1 start vertex id for the new strut.
    @param v4 id assigned to the created vertex.
    @param p position for the created vertex.
    @return true if the operation succeeds; false otherwise.
    */
    /// BORROW: `solidRef`: valid during the call
    public static smev(solidRef: PolyhedralBoundedSolid, f1: number, v1: number, v4: number, p: Vector3Dd): boolean {
        /// BORROW: result of `PolyhedralBoundedSolid.findFace`; valid in this function
        const oldFace1Ref = solidRef.findFace(f1);
        if (oldFace1Ref === null) {
            PolyhedralBoundedSolidStatistics.recordOperationFailureCase();
            Logger.reportMessage(
                solidRef,
                VSDK.WARNING,
                "mev",
                PolyhedralBoundedSolidEulerOperators.FACE_MESSAGE +
                    f1 +
                    PolyhedralBoundedSolidEulerOperators.NOT_FOUND_MESSAGE,
            );
            return false;
        }
        /// BORROW: result of `_PolyhedralBoundedSolidFace.findHalfEdge`; valid in this function
        const he1Ref = oldFace1Ref.findHalfEdge(v1);
        if (he1Ref === null) {
            PolyhedralBoundedSolidStatistics.recordOperationFailureCase();
            Logger.reportMessage(
                solidRef,
                VSDK.WARNING,
                "mev",
                PolyhedralBoundedSolidEulerOperators.EDGE_MESSAGE +
                    v1 +
                    PolyhedralBoundedSolidEulerOperators.EDGE_NOT_FOUND_IN_FACE_WILDCARD_MESSAGE +
                    f1 +
                    PolyhedralBoundedSolidEulerOperators.DOT,
            );
            return false;
        }
        PolyhedralBoundedSolidEulerOperators.lmev(solidRef, he1Ref, he1Ref, v4, p);
        return true;
    }

    /**
    mev: (high level version) make edge vertex (vertex splitting operation).
    Operator `mev` divides the cycle of edges around the vertex `v1` so
    that all edges from `v1` -> `v2` (inclusive) to `v1` -> `v3` (exclusive)
    will become adjacent to a new vertex `v4`.  The vertices `v1` and `v4`
    are joined with a new edge.  Coordinates defined in `p` are assigned
    to `v4`.
    Similarly to the corresponding low level operator `lmev`, various
    special cases are possible.  Of particular use is the "line-drawing"
    case that `f1` = `f2` and `v2` = `v3`.  In this case, a new edge to a
    new vertex will be added within the face. We shall call such "dangling"
    edges <I>struts</I>.  This case occurs so frequently that it is included
    a "convenience" procedure `smev` that performs this operation.  The
    procedure assumes that `v1` appears just once in `f1`; hence, the
    argument `v2` can be left out.
    @param solidRef target solid instance.
    @param f1 first face id used to locate `v1 -> v2`.
    @param f2 second face id used to locate `v1 -> v3`.
    @param v1 shared source vertex id.
    @param v2 target vertex id for the first half-edge.
    @param v3 target vertex id for the second half-edge.
    @param v4 id assigned to the created vertex.
    @param p position for the created vertex.
    @return true if the operation succeeds; false otherwise.
    */
    /// BORROW: `solidRef`: valid during the call
    public static mev(
        solidRef: PolyhedralBoundedSolid,
        f1: number,
        f2: number,
        v1: number,
        v2: number,
        v3: number,
        v4: number,
        p: Vector3Dd,
    ): boolean {
        /// BORROW: result of `PolyhedralBoundedSolid.findFace`; valid in this function
        const oldFace1Ref = solidRef.findFace(f1);
        if (oldFace1Ref === null) {
            PolyhedralBoundedSolidStatistics.recordOperationFailureCase();
            Logger.reportMessage(
                solidRef,
                VSDK.WARNING,
                "mev",
                PolyhedralBoundedSolidEulerOperators.FACE_MESSAGE +
                    f1 +
                    PolyhedralBoundedSolidEulerOperators.NOT_FOUND_MESSAGE,
            );
            return false;
        }
        /// BORROW: result of `PolyhedralBoundedSolid.findFace`; valid in this function
        const oldFace2Ref = solidRef.findFace(f2);
        if (oldFace2Ref === null) {
            PolyhedralBoundedSolidStatistics.recordOperationFailureCase();
            Logger.reportMessage(
                solidRef,
                VSDK.WARNING,
                "mev",
                PolyhedralBoundedSolidEulerOperators.FACE_MESSAGE +
                    f2 +
                    PolyhedralBoundedSolidEulerOperators.NOT_FOUND_MESSAGE,
            );
            return false;
        }
        /// BORROW: result of `_PolyhedralBoundedSolidFace.findHalfEdge`; valid in this function
        const he1Ref = oldFace1Ref.findHalfEdge(v1, v2);
        if (he1Ref === null) {
            PolyhedralBoundedSolidStatistics.recordOperationFailureCase();
            Logger.reportMessage(
                solidRef,
                VSDK.WARNING,
                "mev",
                PolyhedralBoundedSolidEulerOperators.EDGE_MESSAGE +
                    v1 +
                    " - " +
                    v2 +
                    PolyhedralBoundedSolidEulerOperators.EDGE_NOT_FOUND_IN_FACE_MESSAGE +
                    f1 +
                    PolyhedralBoundedSolidEulerOperators.DOT,
            );
            return false;
        }
        /// BORROW: result of `_PolyhedralBoundedSolidFace.findHalfEdge`; valid in this function
        const he2Ref = oldFace2Ref.findHalfEdge(v1, v3);
        if (he2Ref === null) {
            PolyhedralBoundedSolidStatistics.recordOperationFailureCase();
            Logger.reportMessage(
                solidRef,
                VSDK.WARNING,
                "mev",
                PolyhedralBoundedSolidEulerOperators.EDGE_MESSAGE +
                    v1 +
                    " - " +
                    v3 +
                    PolyhedralBoundedSolidEulerOperators.EDGE_NOT_FOUND_IN_FACE_MESSAGE +
                    f2 +
                    PolyhedralBoundedSolidEulerOperators.DOT,
            );
            return false;
        }
        PolyhedralBoundedSolidEulerOperators.lmev(solidRef, he1Ref, he2Ref, v4, p);
        return true;
    }

    /**
    smef: simplified version of mef operator.
    See mef method for a complete description.
    @param solidRef target solid instance.
    @param f1 face id that contains both reference vertices.
    @param v1 first vertex id used to find the first half-edge.
    @param v3 second vertex id used to find the second half-edge.
    @param newFaceId id assigned to the created face.
    @return true if the operation succeeds; false otherwise.
    */
    /// BORROW: `solidRef`: solid of the caller, read or edited in place
    public static smef(
        solidRef: PolyhedralBoundedSolid,
        f1: number,
        v1: number,
        v3: number,
        newFaceId: number,
    ): boolean {
        /// BORROW: result of `PolyhedralBoundedSolid.findFace`; valid in this function
        const oldFace1Ref = solidRef.findFace(f1);
        if (oldFace1Ref === null) {
            PolyhedralBoundedSolidStatistics.recordOperationFailureCase();
            Logger.reportMessage(
                solidRef,
                VSDK.WARNING,
                "smef",
                PolyhedralBoundedSolidEulerOperators.FACE_MESSAGE +
                    f1 +
                    PolyhedralBoundedSolidEulerOperators.NOT_FOUND_MESSAGE,
            );
            return false;
        }
        /// BORROW: result of `_PolyhedralBoundedSolidFace.findHalfEdge`; valid in this function
        const he1Ref = oldFace1Ref.findHalfEdge(v1);
        if (he1Ref === null) {
            PolyhedralBoundedSolidStatistics.recordOperationFailureCase();
            Logger.reportMessage(
                solidRef,
                VSDK.WARNING,
                "smef",
                PolyhedralBoundedSolidEulerOperators.EDGE_MESSAGE +
                    v1 +
                    PolyhedralBoundedSolidEulerOperators.EDGE_NOT_FOUND_IN_FACE_WILDCARD_MESSAGE +
                    f1 +
                    PolyhedralBoundedSolidEulerOperators.DOT,
            );
            return false;
        }
        /// BORROW: result of `_PolyhedralBoundedSolidFace.findHalfEdge`; valid in this function
        const he2Ref = oldFace1Ref.findHalfEdge(v3);
        if (he2Ref === null) {
            PolyhedralBoundedSolidStatistics.recordOperationFailureCase();
            Logger.reportMessage(
                solidRef,
                VSDK.WARNING,
                "smef",
                PolyhedralBoundedSolidEulerOperators.EDGE_MESSAGE +
                    v3 +
                    PolyhedralBoundedSolidEulerOperators.EDGE_NOT_FOUND_IN_FACE_WILDCARD_MESSAGE +
                    f1 +
                    PolyhedralBoundedSolidEulerOperators.DOT,
            );
            return false;
        }
        return PolyhedralBoundedSolidEulerOperators.lmef(solidRef, he1Ref, he2Ref, newFaceId) !== null;
    }

    /**
    mef: (high level version) make edge face (face splitting operation).
    Operator `mef` connects the vertices `v1` and `v3` of face `f1` with
    a new edge, and creates a new face `f2`. Similarly to method `smev`,
    there is included a convenience procedure `smef` that leaves the arguments
    `v1` and `v4` out; that method should be applied only if `v1` and `v3`
    are known to occur just once in the face.
    Executes a `lmef` in half-edges v1-v2, v3-v4 in respective faces `f1`
    and `f2`, and assigns to the new face the `newFaceId`.
    @param solidRef target solid instance.
    @param f1 first face id used to locate `v1 -> v2`.
    @param f2 second face id used to locate `v3 -> v4`.
    @param v1 first edge source vertex id.
    @param v2 first edge target vertex id.
    @param v3 second edge source vertex id.
    @param v4 second edge target vertex id.
    @param newFaceId id assigned to the created face.
    @return true if the operation succeeds; false otherwise.
    */
    /// BORROW: `solidRef`: solid of the caller, read or edited in place
    public static mef(
        solidRef: PolyhedralBoundedSolid,
        f1: number,
        f2: number,
        v1: number,
        v2: number,
        v3: number,
        v4: number,
        newFaceId: number,
    ): boolean {
        /// BORROW: result of `PolyhedralBoundedSolid.findFace`; valid in this function
        const oldFace1Ref = solidRef.findFace(f1);
        if (oldFace1Ref === null) {
            PolyhedralBoundedSolidStatistics.recordOperationFailureCase();
            Logger.reportMessage(
                solidRef,
                VSDK.WARNING,
                "mef",
                PolyhedralBoundedSolidEulerOperators.FACE_MESSAGE +
                    f1 +
                    PolyhedralBoundedSolidEulerOperators.NOT_FOUND_MESSAGE,
            );
            return false;
        }
        /// BORROW: result of `PolyhedralBoundedSolid.findFace`; valid in this function
        const oldFace2Ref = solidRef.findFace(f2);
        if (oldFace2Ref === null) {
            PolyhedralBoundedSolidStatistics.recordOperationFailureCase();
            Logger.reportMessage(
                solidRef,
                VSDK.WARNING,
                "mef",
                PolyhedralBoundedSolidEulerOperators.FACE_MESSAGE +
                    f2 +
                    PolyhedralBoundedSolidEulerOperators.NOT_FOUND_MESSAGE,
            );
            return false;
        }
        /// BORROW: result of `_PolyhedralBoundedSolidFace.findHalfEdge`; valid in this function
        const he1Ref = oldFace1Ref.findHalfEdge(v1, v2);
        if (he1Ref === null) {
            PolyhedralBoundedSolidStatistics.recordOperationFailureCase();
            Logger.reportMessage(
                solidRef,
                VSDK.WARNING,
                "mef",
                PolyhedralBoundedSolidEulerOperators.EDGE_MESSAGE +
                    v1 +
                    " - " +
                    v2 +
                    PolyhedralBoundedSolidEulerOperators.EDGE_NOT_FOUND_IN_FACE_MESSAGE +
                    f1 +
                    PolyhedralBoundedSolidEulerOperators.DOT,
            );
            return false;
        }
        /// BORROW: result of `_PolyhedralBoundedSolidFace.findHalfEdge`; valid in this function
        const he2Ref = oldFace2Ref.findHalfEdge(v3, v4);
        if (he2Ref === null) {
            PolyhedralBoundedSolidStatistics.recordOperationFailureCase();
            Logger.reportMessage(
                solidRef,
                VSDK.WARNING,
                "mef",
                PolyhedralBoundedSolidEulerOperators.EDGE_MESSAGE +
                    v3 +
                    " - " +
                    v4 +
                    PolyhedralBoundedSolidEulerOperators.EDGE_NOT_FOUND_IN_FACE_MESSAGE +
                    f2 +
                    PolyhedralBoundedSolidEulerOperators.DOT,
            );
            return false;
        }
        return PolyhedralBoundedSolidEulerOperators.lmef(solidRef, he1Ref, he2Ref, newFaceId) !== null;
    }

    /**
    kemr: (high level version) kill edge make ring (loop splitting operation).
    Executes a `lkemr` in half-edges v1-v2, v3-v4 in respective faces `f1`
    and `f2`.
    @param solidRef target solid instance.
    @param f1 first face id used to locate `v1 -> v2`.
    @param f2 second face id used to locate `v3 -> v4`.
    @param v1 first edge source vertex id.
    @param v2 first edge target vertex id.
    @param v3 second edge source vertex id.
    @param v4 second edge target vertex id.
    @return true if the operation succeeds; false otherwise.
    */
    /// BORROW: `solidRef`: valid during the call
    public static kemr(
        solidRef: PolyhedralBoundedSolid,
        f1: number,
        f2: number,
        v1: number,
        v2: number,
        v3: number,
        v4: number,
    ): boolean {
        /// BORROW: result of `PolyhedralBoundedSolid.findFace`; valid in this function
        const oldFace1Ref = solidRef.findFace(f1);
        if (oldFace1Ref === null) {
            PolyhedralBoundedSolidStatistics.recordOperationFailureCase();
            Logger.reportMessage(
                solidRef,
                VSDK.WARNING,
                "kemr",
                PolyhedralBoundedSolidEulerOperators.FACE_MESSAGE +
                    f1 +
                    PolyhedralBoundedSolidEulerOperators.NOT_FOUND_MESSAGE,
            );
            return false;
        }
        /// BORROW: result of `PolyhedralBoundedSolid.findFace`; valid in this function
        const oldFace2Ref = solidRef.findFace(f2);
        if (oldFace2Ref === null) {
            PolyhedralBoundedSolidStatistics.recordOperationFailureCase();
            Logger.reportMessage(
                solidRef,
                VSDK.WARNING,
                "kemr",
                PolyhedralBoundedSolidEulerOperators.FACE_MESSAGE +
                    f2 +
                    PolyhedralBoundedSolidEulerOperators.NOT_FOUND_MESSAGE,
            );
            return false;
        }
        /// BORROW: result of `_PolyhedralBoundedSolidFace.findHalfEdge`; valid in this function
        const he1Ref = oldFace1Ref.findHalfEdge(v1, v2);
        if (he1Ref === null) {
            PolyhedralBoundedSolidStatistics.recordOperationFailureCase();
            Logger.reportMessage(
                solidRef,
                VSDK.WARNING,
                "kemr",
                PolyhedralBoundedSolidEulerOperators.EDGE_MESSAGE +
                    v1 +
                    " - " +
                    v2 +
                    PolyhedralBoundedSolidEulerOperators.EDGE_NOT_FOUND_IN_FACE_MESSAGE +
                    f1 +
                    PolyhedralBoundedSolidEulerOperators.DOT,
            );
            return false;
        }
        /// BORROW: result of `_PolyhedralBoundedSolidFace.findHalfEdge`; valid in this function
        const he2Ref = oldFace2Ref.findHalfEdge(v3, v4);
        if (he2Ref === null) {
            PolyhedralBoundedSolidStatistics.recordOperationFailureCase();
            Logger.reportMessage(
                solidRef,
                VSDK.WARNING,
                "kemr",
                PolyhedralBoundedSolidEulerOperators.EDGE_MESSAGE +
                    v3 +
                    " - " +
                    v4 +
                    PolyhedralBoundedSolidEulerOperators.EDGE_NOT_FOUND_IN_FACE_MESSAGE +
                    f2 +
                    PolyhedralBoundedSolidEulerOperators.DOT,
            );
            return false;
        }
        return PolyhedralBoundedSolidEulerOperators.lkemr(solidRef, he1Ref, he2Ref);
    }

    /**
    kfmrh: (high level version) KillFaceMakeRingHole
    (connected sum topological operation, global manipulation).
    Operator `kfmrhSameShell` "merges" two faces `f1` and `f2` by making
    the latter an interior loop of the former. Face `f2` is removed.
    As noted in section [MANT1988].9.2.4, the name `kfmrh` is actually a
    misnomer, because the operator does not necessarily create a "hole".
    Actually, `kfmrh` creates a hole only if the two argument faces belong
    to the same shell.  This method implements that case, taking `this`
    solid as the only shell.
    This method is the high-level counterpart used in the [MANT1988].11.5
    operator family implementation for the same-shell case.
    @param solidRef target solid instance.
    @param f1 destination face id.
    @param f2 source face id to be merged as ring.
    @return true if the operation succeeds; false otherwise.
    */
    /// BORROW: `solidRef`: valid during the call
    public static kfmrh(solidRef: PolyhedralBoundedSolid, f1: number, f2: number): boolean {
        /// BORROW: result of `PolyhedralBoundedSolid.findFace`; valid in this function
        const oldFace1Ref = solidRef.findFace(f1);
        if (oldFace1Ref === null) {
            Logger.reportMessage(
                solidRef,
                VSDK.WARNING,
                "kfmrh",
                PolyhedralBoundedSolidEulerOperators.FACE_MESSAGE +
                    f1 +
                    PolyhedralBoundedSolidEulerOperators.NOT_FOUND_MESSAGE,
            );
            return false;
        }
        /// BORROW: result of `PolyhedralBoundedSolid.findFace`; valid in this function
        const oldFace2Ref = solidRef.findFace(f2);
        if (oldFace2Ref === null) {
            Logger.reportMessage(
                solidRef,
                VSDK.WARNING,
                "kfmrh",
                PolyhedralBoundedSolidEulerOperators.FACE_MESSAGE +
                    f2 +
                    PolyhedralBoundedSolidEulerOperators.NOT_FOUND_MESSAGE,
            );
            return false;
        }
        return PolyhedralBoundedSolidEulerOperators.lkfmrh(solidRef, oldFace1Ref, oldFace2Ref);
    }
}

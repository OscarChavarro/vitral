import { PolyhedralBoundedSolidEulerOperators } from "../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.js";

// Vitral classes
import { VSDK } from "../../../../common/VSDK.js";
import { VSDKFatalException } from "../../../../common/VSDKFatalException.js";
import { Logger } from "../../../../common/logging/Logger.js";
import { Matrix4x4d } from "../../../../mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import type { InfinitePlane } from "../../surface/InfinitePlane.js";
import { ParametricCurve } from "../../curve/ParametricCurve.js";
import { PolyhedralBoundedSolid } from "../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidNumericPolicy } from "../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.js";
import { PolyhedralBoundedSolidValidationEngine } from "../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.js";
import { PolyhedralBoundedSolidStructuralCopy } from "../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolidStructuralCopy.js";
import type { _PolyhedralBoundedSolidFace } from "../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.js";
import type { _PolyhedralBoundedSolidHalfEdge } from "../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.js";
import type { _PolyhedralBoundedSolidLoop } from "../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.js";
import type { _PolyhedralBoundedSolidVertex } from "../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.js";
import { ProcessingElement } from "../../../../processing/ProcessingElement.js";
import { PolyhedralBoundedSolidTopologyEditing } from "../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologyEditing.js";
import { _BoundaryRepresentationFromCurveBuildState } from "./construction/_BoundaryRepresentationFromCurveBuildState.js";
import { _PolyhedralBoundedSolidSplitter } from "./slicing/_PolyhedralBoundedSolidSplitter.js";
import { _PolyhedralBoundedSolidSetOperator } from "./booleans/_PolyhedralBoundedSolidSetOperator.js";
import { _PolyhedralBoundedSolidSetOperandAligner } from "./booleans/_PolyhedralBoundedSolidSetOperandAligner.js";
import { _PolyhedralBoundedSolidSetNonIntersectingClassifier } from "./booleans/classification/_PolyhedralBoundedSolidSetNonIntersectingClassifier.js";
import { SolidOperationFailedException } from "./SolidOperationFailedException.js";
import { PolyhedralBoundedSolidStatistics } from "../../../../mathCore/statistics/PolyhedralBoundedSolidStatistics.js";

/**
Utility class with static modeling and boolean operations specific to
`PolyhedralBoundedSolid`.

This class contains creation/sweep/split/set-op helpers and centralizes the
polyhedral B-Rep operations previously exposed through `GeometricModeler`.
*/
export class PolyhedralBoundedSolidModeler extends ProcessingElement {
    public static readonly UNION = 1;
    public static readonly INTERSECTION = 2;
    public static readonly SUBTRACT = 3;

    // Java serializes the public set operations and splits on a static
    // KERNEL_LOCK, because the kernel keeps per-call state in static fields
    // (Fable5.2Analysis.md Stage F step 3). A JavaScript realm runs one call
    // at a time and workers share no statics, so no lock is needed here.

    // Weld tolerance for glyph/poly-line simplification, expressed as a
    // fraction of the contour bounding-box diagonal.
    private static readonly GLYPH_WELD_RELATIVE_FACTOR = 1.0e-2;

    /** Java 17 `Math.toRadians(double)`: `angdeg * DEGREES_TO_RADIANS`. */
    private static readonly DEGREES_TO_RADIANS = 0.017453292519943295;

    /**
    Applies a transformation matrix to all vertices in the solid.
    @param solidRef target solid instance.
    @param transformation transformation matrix to apply.
    */
    /// BORROW: `solidRef`: valid during the call
    public static applyTransformation(solidRef: PolyhedralBoundedSolid, transformation: Matrix4x4d): void {
        let i: number;
        for (i = 0; i < solidRef.getVerticesList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const vertexRef = solidRef.getVerticesList().get(i)!;
            vertexRef.setPosition(transformation.multiply(vertexRef.getPosition()));
        }
    }

    /// BORROW: `solidRef`: valid during the call
    private static findWireSweepEnds(solidRef: PolyhedralBoundedSolid): _PolyhedralBoundedSolidHalfEdge[] {
        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`, result of
        /// `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
        let firstRef: _PolyhedralBoundedSolidHalfEdge;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
        let lastRef: _PolyhedralBoundedSolidHalfEdge;

        firstRef = solidRef.getPolygonsList().get(0)!.getBoundariesList().get(0)!.getBoundaryStartHalfEdge()!;
        while (firstRef.getParentEdge() !== firstRef.next()!.getParentEdge()) {
            firstRef = firstRef.next()!;
        }
        lastRef = firstRef.next()!;
        while (lastRef.getParentEdge() !== lastRef.next()!.getParentEdge()) {
            lastRef = lastRef.next()!;
        }
        return [firstRef, lastRef];
    }

    private static isOnXAxis(p: Vector3Dd, tolerance: number): boolean {
        return Math.abs(p.y()) <= tolerance && Math.abs(p.z()) <= tolerance;
    }

    /// BORROW: `faceRef`: valid during the call
    private static collapseFaceToAxisVertex(faceRef: _PolyhedralBoundedSolidFace | null, x: number): void {
        if (faceRef === null) {
            return;
        }

        let i: number;
        for (i = 0; i < faceRef.getBoundariesList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const loopRef = faceRef.getBoundariesList().get(i)!;
            /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this function
            const startRef = loopRef.getBoundaryStartHalfEdge();
            /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
            let heRef = startRef;
            if (heRef === null) {
                continue;
            }
            do {
                heRef!.getStartingVertex().setPosition(new Vector3Dd(x, 0.0, 0.0));
                heRef = heRef!.next();
            } while (heRef !== null && heRef !== startRef);
        }
    }

    /**
    Rotational sweep of an open wire profile around the X axis, following the
    construction style of [MANT1988] 12.2 and 12.5.

    PRE:
    - `solidRef` is a wire-like profile (single face, open loop)
    - profile lies on `z = 0`
    - `numberOfFaces >= 3`
    */
    /// BORROW: `solidRef`: solid of the caller, read or edited in place
    public static rotationalSweepExtrudeWireAroundXAxis(
        solidRef: PolyhedralBoundedSolid | null,
        numberOfFaces: number,
    ): void {
        if (solidRef === null || solidRef.getPolygonsList().size() < 1 || numberOfFaces < 3) {
            return;
        }

        const ends = PolyhedralBoundedSolidModeler.findWireSweepEnds(solidRef);
        /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid
        const firstRef = ends[0]!;
        /// BORROW: element of `ends`, `scanRef`; valid in this function
        let lastRef = ends[1]!;
        /// BORROW: result of `CircularArrayList.get`; valid in this function
        const headfRef = solidRef.getPolygonsList().get(0);

        const axisTolerance = VSDK.EPSILON * 100.0;
        const firstEndpointPosition = new Vector3Dd(firstRef.next()!.getStartingVertex().getPosition());
        const lastEndpointPosition = new Vector3Dd(lastRef.next()!.getStartingVertex().getPosition());
        const firstEndpointOnAxis = PolyhedralBoundedSolidModeler.isOnXAxis(firstEndpointPosition, axisTolerance);
        const lastEndpointOnAxis = PolyhedralBoundedSolidModeler.isOnXAxis(lastEndpointPosition, axisTolerance);

        /// BORROW: `firstRef`, result of `_PolyhedralBoundedSolidHalfEdge.mirrorHalfEdge`, result of
        /// `_PolyhedralBoundedSolidHalfEdge.previous`; valid in this function
        let cfirstRef: _PolyhedralBoundedSolidHalfEdge;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`, result of
        /// `_PolyhedralBoundedSolidHalfEdge.mirrorHalfEdge`; valid in this function
        let scanRef: _PolyhedralBoundedSolidHalfEdge | null = null;
        let v: Vector3Dd;
        let rotation: Matrix4x4d;

        cfirstRef = firstRef;
        rotation = new Matrix4x4d();
        rotation = rotation.axisRotation((2 * Math.PI) / numberOfFaces, 1, 0, 0);

        let i: number;
        for (i = 0; i < numberOfFaces - 1; i++) {
            v = rotation.multiply(cfirstRef.next()!.getStartingVertex().getPosition());
            PolyhedralBoundedSolidEulerOperators.lmev(
                solidRef,
                cfirstRef.next(),
                cfirstRef.next(),
                solidRef.getMaxVertexId() + 1,
                v,
            );
            scanRef = cfirstRef.next();

            while (scanRef !== lastRef.next()) {
                v = rotation.multiply(scanRef!.previous()!.getStartingVertex().getPosition());
                PolyhedralBoundedSolidEulerOperators.lmev(
                    solidRef,
                    scanRef!.previous(),
                    scanRef!.previous(),
                    solidRef.getMaxVertexId() + 1,
                    v,
                );
                PolyhedralBoundedSolidEulerOperators.lmef(
                    solidRef,
                    scanRef!.previous()!.previous(),
                    scanRef!.next(),
                    solidRef.getMaxFaceId() + 1,
                );
                scanRef = scanRef!.next()!.next()!.mirrorHalfEdge();
            }
            lastRef = scanRef!;
            cfirstRef = cfirstRef.next()!.next()!.mirrorHalfEdge()!;
        }

        /// ARENA: face of the solid's `polygonsList`; released with the solid
        const tailfRef = PolyhedralBoundedSolidEulerOperators.lmef(
            solidRef,
            cfirstRef.next(),
            firstRef.mirrorHalfEdge(),
            solidRef.getMaxFaceId() + 1,
        );
        while (cfirstRef !== scanRef) {
            PolyhedralBoundedSolidEulerOperators.lmef(
                solidRef,
                cfirstRef,
                cfirstRef.next()!.next()!.next(),
                solidRef.getMaxFaceId() + 1,
            );
            cfirstRef = cfirstRef.previous()!.mirrorHalfEdge()!.previous()!;
        }

        // [MANT1988] 12.2: if a profile endpoint lies on the rotation axis,
        // cap vertices collapse to a single pole instead of leaving a
        // degenerate ring of coincident points. The face of the wire becomes
        // the cap of its last endpoint, and the face that closes the sweep
        // the one of the first.
        if (firstEndpointOnAxis) {
            PolyhedralBoundedSolidModeler.collapseFaceToAxisVertex(tailfRef, firstEndpointPosition.x());
        }
        if (lastEndpointOnAxis) {
            PolyhedralBoundedSolidModeler.collapseFaceToAxisVertex(headfRef, lastEndpointPosition.x());
        }
        if (firstEndpointOnAxis || lastEndpointOnAxis) {
            PolyhedralBoundedSolidTopologyEditing.maximizeFaces(solidRef);
        }

        PolyhedralBoundedSolidValidationEngine.validateIntermediate(solidRef, false);
    }

    /// BORROW: `curveRef`: valid during the call
    private static isBreakMarker(curveRef: ParametricCurve, segmentIndex: number): boolean {
        return curveRef.getTypes()[segmentIndex] === ParametricCurve.BREAK;
    }

    /// BORROW: `curveRef`: valid during the call
    private static sampleCurveSegment(curveRef: ParametricCurve, segmentIndex: number): Vector3Dd[] {
        // Approximate one parametric segment as a polyLine.
        return curveRef.calculatePoints(segmentIndex, false);
    }

    private static startLoopWithSeedPoint(state: _BoundaryRepresentationFromCurveBuildState, point: Vector3Dd): void {
        state.setBeginningOfLoop(false);
        if (state.isFirstLoop()) {
            // [MANT1988] 12.2: first contour starts with MVFS.
            PolyhedralBoundedSolidEulerOperators.mvfs(
                state.getSolid(),
                new Vector3Dd(point),
                state.getNextVertexId(),
                state.getNextFaceId(),
            );
            state.setNextVertexId(state.getNextVertexId() + 1);
            state.setNextFaceId(state.getNextFaceId() + 1);
        } else {
            // Additional contours are connected and converted into rings.
            PolyhedralBoundedSolidEulerOperators.smev(
                state.getSolid(),
                1,
                state.getNextVertexId() - 1,
                state.getNextVertexId(),
                new Vector3Dd(point),
            );
            state.setNextVertexId(state.getNextVertexId() + 1);
            PolyhedralBoundedSolidEulerOperators.kemr(
                state.getSolid(),
                1,
                1,
                state.getNextVertexId() - 2,
                state.getNextVertexId() - 1,
                state.getNextVertexId() - 1,
                state.getNextVertexId() - 2,
            );
            state.setLastLoopStartVertexId(state.getNextVertexId() - 1);
        }

        state.setFirstPointInLoop(new Vector3Dd(point));
        state.setLastAcceptedPoint(new Vector3Dd(point));
        state.setVerticesInCurrentLoop(1);
    }

    private static shouldAcceptPolyLinePoint(
        state: _BoundaryRepresentationFromCurveBuildState,
        point: Vector3Dd,
    ): boolean {
        return (
            Vector3Dd.distance(point, state.getLastAcceptedPoint()!) > state.getWeldEpsilon() &&
            Vector3Dd.distance(point, state.getFirstPointInLoop()!) > state.getWeldEpsilon()
        );
    }

    private static appendPointToCurrentLoop(state: _BoundaryRepresentationFromCurveBuildState, point: Vector3Dd): void {
        PolyhedralBoundedSolidEulerOperators.smev(
            state.getSolid(),
            1,
            state.getNextVertexId() - 1,
            state.getNextVertexId(),
            new Vector3Dd(point),
        );
        state.setNextVertexId(state.getNextVertexId() + 1);
        state.setLastAcceptedPoint(new Vector3Dd(point));
        state.setVerticesInCurrentLoop(state.getVerticesInCurrentLoop() + 1);
    }

    private static processSampledSegment(
        state: _BoundaryRepresentationFromCurveBuildState,
        polyline: readonly Vector3Dd[],
    ): void {
        let j: number;
        for (j = 0; j < polyline.length; j++) {
            const point = polyline[j]!;
            if (state.isBeginningOfLoop()) {
                PolyhedralBoundedSolidModeler.startLoopWithSeedPoint(state, point);
            } else if (PolyhedralBoundedSolidModeler.shouldAcceptPolyLinePoint(state, point)) {
                PolyhedralBoundedSolidModeler.appendPointToCurrentLoop(state, point);
            }
        }
    }

    private static closeLoopWithMef(state: _BoundaryRepresentationFromCurveBuildState): void {
        if (state.getVerticesInCurrentLoop() < 3) {
            Logger.reportMessage(
                null,
                VSDK.WARNING,
                "closeLoopWithMef",
                "Degenerate glyph loop with " +
                    state.getVerticesInCurrentLoop() +
                    " distinct vertices after welding; result may be invalid.",
            );
        }

        // [MANT1988] 12.2: close current wire by creating the face boundary.
        PolyhedralBoundedSolidEulerOperators.mef(
            state.getSolid(),
            1,
            1,
            state.getLastLoopStartVertexId(),
            state.getLastLoopStartVertexId() + 1,
            state.getNextVertexId() - 1,
            state.getNextVertexId() - 2,
            state.getNextFaceId(),
        );
        state.setNextFaceId(state.getNextFaceId() + 1);

        if (!state.isFirstLoop()) {
            // For inner contours, merge ring into the first face.
            PolyhedralBoundedSolidEulerOperators.kfmrh(state.getSolid(), 2, state.getNextFaceId() - 1);
        }
        state.setFirstLoop(false);
        state.setBeginningOfLoop(true);
        state.setLastAcceptedPoint(null);
        state.setVerticesInCurrentLoop(0);
    }

    /// BORROW: `curveRef`: valid during the call
    /// OWN (return): new solid; the caller owns it
    public static createBrepFromParametricCurve(curveRef: ParametricCurve): PolyhedralBoundedSolid {
        let i: number;
        const state = new _BoundaryRepresentationFromCurveBuildState();
        /// OWN: released at the end of this function
        const minMax = curveRef.getMinMax();
        let dx: number;
        let dy: number;
        let dz: number;
        let bboxDiagonal: number;

        if (minMax === null || minMax.length < 6) {
            Logger.reportMessage(
                null,
                VSDK.WARNING,
                "createBrepFromParametricCurve",
                "Glyph bbox unavailable, falling back to BREP_BIG_EPSILON weld.",
            );
        } else {
            dx = minMax[3]! - minMax[0]!;
            dy = minMax[4]! - minMax[1]!;
            dz = minMax[5]! - minMax[2]!;
            bboxDiagonal = Math.sqrt(dx * dx + dy * dy + dz * dz);
            if (Number.isFinite(bboxDiagonal) && bboxDiagonal > 0.0) {
                state.setWeldEpsilon(
                    Math.max(
                        PolyhedralBoundedSolidNumericPolicy.BREP_BIG_EPSILON,
                        PolyhedralBoundedSolidModeler.GLYPH_WELD_RELATIVE_FACTOR * bboxDiagonal,
                    ),
                );
            } else {
                Logger.reportMessage(
                    null,
                    VSDK.WARNING,
                    "createBrepFromParametricCurve",
                    "Glyph bbox degenerate, falling back to BREP_BIG_EPSILON weld.",
                );
            }
        }

        for (i = 1; i < curveRef.getTypes().length; i++) {
            if (PolyhedralBoundedSolidModeler.isBreakMarker(curveRef, i)) {
                i++;
                PolyhedralBoundedSolidModeler.closeLoopWithMef(state);
                continue;
            }
            PolyhedralBoundedSolidModeler.processSampledSegment(
                state,
                PolyhedralBoundedSolidModeler.sampleCurveSegment(curveRef, i),
            );
        }

        PolyhedralBoundedSolidModeler.closeLoopWithMef(state);

        PolyhedralBoundedSolidValidationEngine.validateIntermediate(state.getSolid(), false);
        return state.getSolid();
    }

    /**
    Convenience wrapper over `_PolyhedralBoundedSolidSplitter.split`.

    Splits `inSolidRef` by `inSplittingPlane` and appends resulting pieces to
    `outSolidsAbove` and `outSolidsBelow`.
    */
    /// BORROW: `inSolidRef`: valid during the call
    public static split(
        inSolidRef: PolyhedralBoundedSolid,
        inSplittingPlane: InfinitePlane,
        outSolidsAbove: PolyhedralBoundedSolid[],
        outSolidsBelow: PolyhedralBoundedSolid[],
    ): void {
        try {
            _PolyhedralBoundedSolidSplitter.split(inSolidRef, inSplittingPlane, outSolidsAbove, outSolidsBelow);
        } catch (e) {
            if (e instanceof VSDKFatalException) {
                throw new SolidOperationFailedException("Split failed: " + (e.getMessage() ?? "null"), e);
            }
            throw e;
        }
    }

    /**
    Regularized set operation ([MANT1988] Ch. 15) with configurable strict
    result validation. Java declares four overloads (`op`; `op, withDebug`;
    `op, withDebug, maximizeResultFaces`; and the full form); the shorter
    ones enable final face maximization and strict validation.

    <p>The operands are not modified: the operation runs on structural
    copies of them ([MANT1988] Sec. 15.8, `scopy`). Use
    {@link #setOpDestructive} to skip the copies when the operands are no
    longer needed; it consumes them as the book's algorithm does.</p>

    <p>Strict validation performs global shell/Euler analysis and an
    all-face-pairs intersection scan. It is enabled by default by the shorter
    overloads; callers can pass `false` here for an explicit
    performance/legacy-compatibility opt-out.</p>

    <p>Empty results. A solid with no faces is returned when the regularized
    result is empty (A \ A, the intersection of disjoint or touching
    solids, A \ B with A inside B); {@link #isEmptyResult} tells it apart.
    When the operands prove that the result cannot be empty (a union of
    non-empty solids, an intersection of solids whose interiors overlap,
    A \ B with a point of A strictly outside B) and the pipeline returned
    nothing, {@link SolidOperationFailedException} is raised instead of
    silently returning an empty solid.</p>

    <p>The public operations of this class are serialized on one lock in
    Java: the kernel still keeps per-call state in static fields, so
    concurrent calls from several threads run one after the other.</p>

    @throws NonManifoldBooleanResultException when the result would be
        non-manifold (a union of solids touching only along edges or at
        vertices); raised even when `doStrictValidation` is false
    @throws InvalidSolidResultException when a completed boolean result
        fails the strict B-Rep postcondition
    @throws SolidOperationFailedException when the operation fails or lost
        the solid
    */
    /// BORROW: `inSolidARef`, `inSolidBRef`: valid during the call
    /// OWN (return): new solid; the caller owns it
    public static setOp(
        inSolidARef: PolyhedralBoundedSolid,
        inSolidBRef: PolyhedralBoundedSolid,
        op: number,
        withDebug = false,
        maximizeResultFaces = true,
        doStrictValidation = true,
    ): PolyhedralBoundedSolid {
        /// OWN: new solid; returned to the caller, or released here when it is empty and can not be
        let result: PolyhedralBoundedSolid;

        PolyhedralBoundedSolidStatistics.recordSetOpCall(op);
        result = PolyhedralBoundedSolidModeler.runSetOp(
            PolyhedralBoundedSolidStructuralCopy.copy(inSolidARef),
            PolyhedralBoundedSolidStructuralCopy.copy(inSolidBRef),
            op,
            withDebug,
            maximizeResultFaces,
            doStrictValidation,
        );
        if (
            PolyhedralBoundedSolidModeler.isEmptyResult(result) &&
            PolyhedralBoundedSolidModeler.resultCannotBeEmpty(inSolidARef, inSolidBRef, op)
        ) {
            throw new SolidOperationFailedException(
                "Boolean operation lost the solid: op=" +
                    PolyhedralBoundedSolidModeler.operationName(op) +
                    " returned an empty solid but " +
                    "the operands prove the result is not empty (path=" +
                    PolyhedralBoundedSolidModeler.getLastSetOpResultPath() +
                    ")",
            );
        }
        return result;
    }

    /**
    Destructive form of {@link #setOp}: no copies are
    made and the operands are consumed ([MANT1988] Sec. 15.8: "the parts of
    A and B not required in the final result will remain in the original
    solids"). After the call the operands hold fragments and must not be
    used. The empty-result witness check is not done, since it needs intact
    operands.
    */
    /// BORROW: `inSolidARef`, `inSolidBRef`: operand of the caller, used up: only pieces are left in it; the caller
    /// still owns it
    /// OWN (return): new solid; the caller owns it
    public static setOpDestructive(
        inSolidARef: PolyhedralBoundedSolid,
        inSolidBRef: PolyhedralBoundedSolid,
        op: number,
        withDebug: boolean,
        maximizeResultFaces: boolean,
        doStrictValidation: boolean,
    ): PolyhedralBoundedSolid {
        PolyhedralBoundedSolidStatistics.recordSetOpCall(op);
        return PolyhedralBoundedSolidModeler.runSetOp(
            inSolidARef,
            inSolidBRef,
            op,
            withDebug,
            maximizeResultFaces,
            doStrictValidation,
        );
    }

    /**
    True for the empty solid a set operation or a split returns when the
    regularized result is empty: no faces at all.
    */
    /// BORROW: `resultRef`: valid during the call
    public static isEmptyResult(resultRef: PolyhedralBoundedSolid | null): boolean {
        return resultRef !== null && resultRef.getPolygonsList().size() === 0;
    }

    /// BORROW: `inSolidARef`, `inSolidBRef`: operand of the caller, used up: only pieces are left in it; the caller
    /// still owns it
    /// OWN (return): new solid; the caller owns it
    private static runSetOp(
        inSolidARef: PolyhedralBoundedSolid,
        inSolidBRef: PolyhedralBoundedSolid,
        op: number,
        withDebug: boolean,
        maximizeResultFaces: boolean,
        doStrictValidation: boolean,
    ): PolyhedralBoundedSolid {
        try {
            return _PolyhedralBoundedSolidSetOperator.setOp(
                inSolidARef,
                inSolidBRef,
                op,
                withDebug,
                maximizeResultFaces,
                doStrictValidation,
            );
        } catch (e) {
            if (e instanceof VSDKFatalException) {
                throw new SolidOperationFailedException(
                    "Boolean operation failed: op=" +
                        PolyhedralBoundedSolidModeler.operationName(op) +
                        " (path=" +
                        PolyhedralBoundedSolidModeler.getLastSetOpResultPath() +
                        "): " +
                        (e.getMessage() ?? "null"),
                    e,
                );
            }
            throw e;
        }
    }

    /**
    Witnesses that the regularized result of `op` on the intact operands
    is not empty. Only sufficient conditions are used, so false means
    "could be empty", never "is empty".
    */
    /// BORROW: `inSolidARef`, `inSolidBRef`: valid during the call
    private static resultCannotBeEmpty(
        inSolidARef: PolyhedralBoundedSolid | null,
        inSolidBRef: PolyhedralBoundedSolid | null,
        op: number,
    ): boolean {
        const emptyA = inSolidARef === null || PolyhedralBoundedSolidModeler.isEmptyResult(inSolidARef);
        const emptyB = inSolidBRef === null || PolyhedralBoundedSolidModeler.isEmptyResult(inSolidBRef);

        if (op === PolyhedralBoundedSolidModeler.UNION) {
            return !emptyA || !emptyB;
        }
        if (emptyA || (emptyB && op === PolyhedralBoundedSolidModeler.INTERSECTION)) {
            return false;
        }
        if (!emptyB) {
            // The operation aligned B with A inside the tolerance band
            // before deciding anything; the witnesses are looked for in
            // the same operands, on copies. Judged on the operands as
            // given, a solid that sticks out of the other by one tolerance
            // "proved" that an empty difference was wrong.
            inSolidARef = PolyhedralBoundedSolidStructuralCopy.copy(inSolidARef);
            inSolidBRef = PolyhedralBoundedSolidStructuralCopy.copy(inSolidBRef);
            _PolyhedralBoundedSolidSetOperandAligner.align(inSolidARef!, inSolidBRef!);
        }
        if (op === PolyhedralBoundedSolidModeler.INTERSECTION) {
            return _PolyhedralBoundedSolidSetNonIntersectingClassifier.interiorsOverlap(inSolidARef!, inSolidBRef!);
        }
        if (op === PolyhedralBoundedSolidModeler.SUBTRACT) {
            return (
                emptyB ||
                _PolyhedralBoundedSolidSetNonIntersectingClassifier.hasBoundaryPointOutside(inSolidARef!, inSolidBRef!)
            );
        }
        return false;
    }

    private static operationName(op: number): string {
        switch (op) {
            case PolyhedralBoundedSolidModeler.UNION:
                return "UNION";
            case PolyhedralBoundedSolidModeler.INTERSECTION:
                return "INTERSECTION";
            case PolyhedralBoundedSolidModeler.SUBTRACT:
                return "SUBTRACT";
            default:
                return "op#" + op;
        }
    }

    /**
    Reports which path produced the last `setOp` result on the calling
    thread: "normal-pipeline" when the [MANT1988] Ch. 15 pipeline answered,
    "no-intersection-after-classify" when the boundaries do not cross.
    Returns null before the first call or when the last call failed before
    producing a result.
    */
    public static getLastSetOpResultPath(): string | null {
        return _PolyhedralBoundedSolidSetOperator.getLastResultPath();
    }
}

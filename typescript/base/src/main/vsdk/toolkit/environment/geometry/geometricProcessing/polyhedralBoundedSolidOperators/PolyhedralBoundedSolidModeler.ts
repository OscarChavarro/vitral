import { PolyhedralBoundedSolidEulerOperators } from "../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.js";

// Vitral classes
import { VSDK } from "../../../../common/VSDK.js";
import { VSDKFatalException } from "../../../../common/VSDKFatalException.js";
import { Logger } from "../../../../common/logging/Logger.js";
import { Matrix4x4d } from "../../../../common/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "../../../../common/linealAlgebra/Vector3Dd.js";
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
import { PolyhedralBoundedSolidStatistics } from "../../../../common/statistics/PolyhedralBoundedSolidStatistics.js";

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
    @param solid target solid instance.
    @param transformation transformation matrix to apply.
    */
    public static applyTransformation(solid: PolyhedralBoundedSolid, transformation: Matrix4x4d): void {
        let i: number;
        for (i = 0; i < solid.getVerticesList().size(); i++) {
            const vertex = solid.getVerticesList().get(i)!;
            vertex.setPosition(transformation.multiply(vertex.getPosition()));
        }
    }

    private static findWireSweepEnds(solid: PolyhedralBoundedSolid): _PolyhedralBoundedSolidHalfEdge[] {
        let first: _PolyhedralBoundedSolidHalfEdge;
        let last: _PolyhedralBoundedSolidHalfEdge;

        first = solid.getPolygonsList().get(0)!.getBoundariesList().get(0)!.getBoundaryStartHalfEdge()!;
        while (first.getParentEdge() !== first.next()!.getParentEdge()) {
            first = first.next()!;
        }
        last = first.next()!;
        while (last.getParentEdge() !== last.next()!.getParentEdge()) {
            last = last.next()!;
        }
        return [first, last];
    }

    private static isOnXAxis(p: Vector3Dd, tolerance: number): boolean {
        return Math.abs(p.y()) <= tolerance && Math.abs(p.z()) <= tolerance;
    }

    private static collapseFaceToAxisVertex(face: _PolyhedralBoundedSolidFace | null, x: number): void {
        if (face === null) {
            return;
        }

        let i: number;
        for (i = 0; i < face.getBoundariesList().size(); i++) {
            const loop = face.getBoundariesList().get(i)!;
            const start = loop.getBoundaryStartHalfEdge();
            let he = start;
            if (he === null) {
                continue;
            }
            do {
                he!.getStartingVertex().setPosition(new Vector3Dd(x, 0.0, 0.0));
                he = he!.next();
            } while (he !== null && he !== start);
        }
    }

    /**
    Rotational sweep of an open wire profile around the X axis, following the
    construction style of [MANT1988] 12.2 and 12.5.

    PRE:
    - `solid` is a wire-like profile (single face, open loop)
    - profile lies on `z = 0`
    - `numberOfFaces >= 3`
    */
    public static rotationalSweepExtrudeWireAroundXAxis(
        solid: PolyhedralBoundedSolid | null,
        numberOfFaces: number,
    ): void {
        if (solid === null || solid.getPolygonsList().size() < 1 || numberOfFaces < 3) {
            return;
        }

        const ends = PolyhedralBoundedSolidModeler.findWireSweepEnds(solid);
        const first = ends[0]!;
        let last = ends[1]!;
        const headf = solid.getPolygonsList().get(0);

        const axisTolerance = VSDK.EPSILON * 100.0;
        const firstEndpointPosition = new Vector3Dd(first.next()!.getStartingVertex().getPosition());
        const lastEndpointPosition = new Vector3Dd(last.next()!.getStartingVertex().getPosition());
        const firstEndpointOnAxis = PolyhedralBoundedSolidModeler.isOnXAxis(firstEndpointPosition, axisTolerance);
        const lastEndpointOnAxis = PolyhedralBoundedSolidModeler.isOnXAxis(lastEndpointPosition, axisTolerance);

        let cfirst: _PolyhedralBoundedSolidHalfEdge;
        let scan: _PolyhedralBoundedSolidHalfEdge | null = null;
        let v: Vector3Dd;
        let rotation: Matrix4x4d;

        cfirst = first;
        rotation = new Matrix4x4d();
        rotation = rotation.axisRotation((2 * Math.PI) / numberOfFaces, 1, 0, 0);

        let i: number;
        for (i = 0; i < numberOfFaces - 1; i++) {
            v = rotation.multiply(cfirst.next()!.getStartingVertex().getPosition());
            PolyhedralBoundedSolidEulerOperators.lmev(
                solid,
                cfirst.next(),
                cfirst.next(),
                solid.getMaxVertexId() + 1,
                v,
            );
            scan = cfirst.next();

            while (scan !== last.next()) {
                v = rotation.multiply(scan!.previous()!.getStartingVertex().getPosition());
                PolyhedralBoundedSolidEulerOperators.lmev(
                    solid,
                    scan!.previous(),
                    scan!.previous(),
                    solid.getMaxVertexId() + 1,
                    v,
                );
                PolyhedralBoundedSolidEulerOperators.lmef(
                    solid,
                    scan!.previous()!.previous(),
                    scan!.next(),
                    solid.getMaxFaceId() + 1,
                );
                scan = scan!.next()!.next()!.mirrorHalfEdge();
            }
            last = scan!;
            cfirst = cfirst.next()!.next()!.mirrorHalfEdge()!;
        }

        const tailf = PolyhedralBoundedSolidEulerOperators.lmef(
            solid,
            cfirst.next(),
            first.mirrorHalfEdge(),
            solid.getMaxFaceId() + 1,
        );
        while (cfirst !== scan) {
            PolyhedralBoundedSolidEulerOperators.lmef(
                solid,
                cfirst,
                cfirst.next()!.next()!.next(),
                solid.getMaxFaceId() + 1,
            );
            cfirst = cfirst.previous()!.mirrorHalfEdge()!.previous()!;
        }

        // [MANT1988] 12.2: if a profile endpoint lies on the rotation axis,
        // cap vertices collapse to a single pole instead of leaving a
        // degenerate ring of coincident points. The face of the wire becomes
        // the cap of its last endpoint, and the face that closes the sweep
        // the one of the first.
        if (firstEndpointOnAxis) {
            PolyhedralBoundedSolidModeler.collapseFaceToAxisVertex(tailf, firstEndpointPosition.x());
        }
        if (lastEndpointOnAxis) {
            PolyhedralBoundedSolidModeler.collapseFaceToAxisVertex(headf, lastEndpointPosition.x());
        }
        if (firstEndpointOnAxis || lastEndpointOnAxis) {
            PolyhedralBoundedSolidTopologyEditing.maximizeFaces(solid);
        }

        PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid, false);
    }

    private static isBreakMarker(curve: ParametricCurve, segmentIndex: number): boolean {
        return curve.getTypes()[segmentIndex] === ParametricCurve.BREAK;
    }

    private static sampleCurveSegment(curve: ParametricCurve, segmentIndex: number): Vector3Dd[] {
        // Approximate one parametric segment as a polyLine.
        return curve.calculatePoints(segmentIndex, false);
    }

    private static startLoopWithSeedPoint(state: _BoundaryRepresentationFromCurveBuildState, point: Vector3Dd): void {
        state.beginningOfLoop = false;
        if (state.firstLoop) {
            // [MANT1988] 12.2: first contour starts with MVFS.
            PolyhedralBoundedSolidEulerOperators.mvfs(
                state.solid,
                new Vector3Dd(point),
                state.nextVertexId,
                state.nextFaceId,
            );
            state.nextVertexId++;
            state.nextFaceId++;
        } else {
            // Additional contours are connected and converted into rings.
            PolyhedralBoundedSolidEulerOperators.smev(
                state.solid,
                1,
                state.nextVertexId - 1,
                state.nextVertexId,
                new Vector3Dd(point),
            );
            state.nextVertexId++;
            PolyhedralBoundedSolidEulerOperators.kemr(
                state.solid,
                1,
                1,
                state.nextVertexId - 2,
                state.nextVertexId - 1,
                state.nextVertexId - 1,
                state.nextVertexId - 2,
            );
            state.lastLoopStartVertexId = state.nextVertexId - 1;
        }

        state.firstPointInLoop = new Vector3Dd(point);
        state.lastAcceptedPoint = new Vector3Dd(point);
        state.verticesInCurrentLoop = 1;
    }

    private static shouldAcceptPolyLinePoint(
        state: _BoundaryRepresentationFromCurveBuildState,
        point: Vector3Dd,
    ): boolean {
        return (
            Vector3Dd.distance(point, state.lastAcceptedPoint!) > state.weldEpsilon &&
            Vector3Dd.distance(point, state.firstPointInLoop!) > state.weldEpsilon
        );
    }

    private static appendPointToCurrentLoop(state: _BoundaryRepresentationFromCurveBuildState, point: Vector3Dd): void {
        PolyhedralBoundedSolidEulerOperators.smev(
            state.solid,
            1,
            state.nextVertexId - 1,
            state.nextVertexId,
            new Vector3Dd(point),
        );
        state.nextVertexId++;
        state.lastAcceptedPoint = new Vector3Dd(point);
        state.verticesInCurrentLoop++;
    }

    private static processSampledSegment(
        state: _BoundaryRepresentationFromCurveBuildState,
        polyline: readonly Vector3Dd[],
    ): void {
        let j: number;
        for (j = 0; j < polyline.length; j++) {
            const point = polyline[j]!;
            if (state.beginningOfLoop) {
                PolyhedralBoundedSolidModeler.startLoopWithSeedPoint(state, point);
            } else if (PolyhedralBoundedSolidModeler.shouldAcceptPolyLinePoint(state, point)) {
                PolyhedralBoundedSolidModeler.appendPointToCurrentLoop(state, point);
            }
        }
    }

    private static closeLoopWithMef(state: _BoundaryRepresentationFromCurveBuildState): void {
        if (state.verticesInCurrentLoop < 3) {
            Logger.reportMessage(
                null,
                VSDK.WARNING,
                "closeLoopWithMef",
                "Degenerate glyph loop with " +
                    state.verticesInCurrentLoop +
                    " distinct vertices after welding; result may be invalid.",
            );
        }

        // [MANT1988] 12.2: close current wire by creating the face boundary.
        PolyhedralBoundedSolidEulerOperators.mef(
            state.solid,
            1,
            1,
            state.lastLoopStartVertexId,
            state.lastLoopStartVertexId + 1,
            state.nextVertexId - 1,
            state.nextVertexId - 2,
            state.nextFaceId,
        );
        state.nextFaceId++;

        if (!state.firstLoop) {
            // For inner contours, merge ring into the first face.
            PolyhedralBoundedSolidEulerOperators.kfmrh(state.solid, 2, state.nextFaceId - 1);
        }
        state.firstLoop = false;
        state.beginningOfLoop = true;
        state.lastAcceptedPoint = null;
        state.verticesInCurrentLoop = 0;
    }

    public static createBrepFromParametricCurve(curve: ParametricCurve): PolyhedralBoundedSolid {
        let i: number;
        const state = new _BoundaryRepresentationFromCurveBuildState();
        const minMax = curve.getMinMax();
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
                state.weldEpsilon = Math.max(
                    PolyhedralBoundedSolidNumericPolicy.BREP_BIG_EPSILON,
                    PolyhedralBoundedSolidModeler.GLYPH_WELD_RELATIVE_FACTOR * bboxDiagonal,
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

        for (i = 1; i < curve.getTypes().length; i++) {
            if (PolyhedralBoundedSolidModeler.isBreakMarker(curve, i)) {
                i++;
                PolyhedralBoundedSolidModeler.closeLoopWithMef(state);
                continue;
            }
            PolyhedralBoundedSolidModeler.processSampledSegment(
                state,
                PolyhedralBoundedSolidModeler.sampleCurveSegment(curve, i),
            );
        }

        PolyhedralBoundedSolidModeler.closeLoopWithMef(state);

        PolyhedralBoundedSolidValidationEngine.validateIntermediate(state.solid, false);
        return state.solid;
    }

    /**
    Convenience wrapper over `_PolyhedralBoundedSolidSplitter.split`.

    Splits `inSolid` by `inSplittingPlane` and appends resulting pieces to
    `outSolidsAbove` and `outSolidsBelow`.
    */
    public static split(
        inSolid: PolyhedralBoundedSolid,
        inSplittingPlane: InfinitePlane,
        outSolidsAbove: PolyhedralBoundedSolid[],
        outSolidsBelow: PolyhedralBoundedSolid[],
    ): void {
        try {
            _PolyhedralBoundedSolidSplitter.split(inSolid, inSplittingPlane, outSolidsAbove, outSolidsBelow);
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
    public static setOp(
        inSolidA: PolyhedralBoundedSolid,
        inSolidB: PolyhedralBoundedSolid,
        op: number,
        withDebug = false,
        maximizeResultFaces = true,
        doStrictValidation = true,
    ): PolyhedralBoundedSolid {
        let result: PolyhedralBoundedSolid;

        PolyhedralBoundedSolidStatistics.recordSetOpCall(op);
        result = PolyhedralBoundedSolidModeler.runSetOp(
            PolyhedralBoundedSolidStructuralCopy.copy(inSolidA),
            PolyhedralBoundedSolidStructuralCopy.copy(inSolidB),
            op,
            withDebug,
            maximizeResultFaces,
            doStrictValidation,
        );
        if (
            PolyhedralBoundedSolidModeler.isEmptyResult(result) &&
            PolyhedralBoundedSolidModeler.resultCannotBeEmpty(inSolidA, inSolidB, op)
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
    public static setOpDestructive(
        inSolidA: PolyhedralBoundedSolid,
        inSolidB: PolyhedralBoundedSolid,
        op: number,
        withDebug: boolean,
        maximizeResultFaces: boolean,
        doStrictValidation: boolean,
    ): PolyhedralBoundedSolid {
        PolyhedralBoundedSolidStatistics.recordSetOpCall(op);
        return PolyhedralBoundedSolidModeler.runSetOp(
            inSolidA,
            inSolidB,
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
    public static isEmptyResult(result: PolyhedralBoundedSolid | null): boolean {
        return result !== null && result.getPolygonsList().size() === 0;
    }

    private static runSetOp(
        inSolidA: PolyhedralBoundedSolid,
        inSolidB: PolyhedralBoundedSolid,
        op: number,
        withDebug: boolean,
        maximizeResultFaces: boolean,
        doStrictValidation: boolean,
    ): PolyhedralBoundedSolid {
        try {
            return _PolyhedralBoundedSolidSetOperator.setOp(
                inSolidA,
                inSolidB,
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
    private static resultCannotBeEmpty(
        inSolidA: PolyhedralBoundedSolid | null,
        inSolidB: PolyhedralBoundedSolid | null,
        op: number,
    ): boolean {
        const emptyA = inSolidA === null || PolyhedralBoundedSolidModeler.isEmptyResult(inSolidA);
        const emptyB = inSolidB === null || PolyhedralBoundedSolidModeler.isEmptyResult(inSolidB);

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
            inSolidA = PolyhedralBoundedSolidStructuralCopy.copy(inSolidA);
            inSolidB = PolyhedralBoundedSolidStructuralCopy.copy(inSolidB);
            _PolyhedralBoundedSolidSetOperandAligner.align(inSolidA!, inSolidB!);
        }
        if (op === PolyhedralBoundedSolidModeler.INTERSECTION) {
            return _PolyhedralBoundedSolidSetNonIntersectingClassifier.interiorsOverlap(inSolidA!, inSolidB!);
        }
        if (op === PolyhedralBoundedSolidModeler.SUBTRACT) {
            return (
                emptyB ||
                _PolyhedralBoundedSolidSetNonIntersectingClassifier.hasBoundaryPointOutside(inSolidA!, inSolidB!)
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

package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidEulerOperators;

// Java classes

// Vitral classes
import java.util.List;
import vsdk.toolkit.mathCore.statistics.PolyhedralBoundedSolidStatistics;
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.VSDKFatalException;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;
import vsdk.toolkit.environment.geometry.curve.ParametricCurve;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidNumericPolicy;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidValidationEngine;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidStructuralCopy;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidLoop;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidVertex;
import vsdk.toolkit.processing.ProcessingElement;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidTopologyEditing;

/**
Utility class with static modeling and boolean operations specific to
`PolyhedralBoundedSolid`.

This class contains creation/sweep/split/set-op helpers and centralizes the
polyhedral B-Rep operations previously exposed through `GeometricModeler`.
*/
public class PolyhedralBoundedSolidModeler extends ProcessingElement
{
    public static final int UNION = 1;
    public static final int INTERSECTION = 2;
    public static final int SUBTRACT = 3;

    /**
    Serializes the public set operations and splits: the kernel keeps
    per-call state in static fields (Fable5.2Analysis.md Stage F step 3).
    */
    /// OWN: created at program start and never released; lets one thread at a time use the
    /// operators.
    private static final Object KERNEL_LOCK = new Object();

    // Weld tolerance for glyph/poly-line simplification, expressed as a
    // fraction of the contour bounding-box diagonal.
    private static final double GLYPH_WELD_RELATIVE_FACTOR = 1.0e-2;

    /**
    Applies a transformation matrix to all vertices in the solid.
    @param solidRef target solid instance.
    @param transformation transformation matrix to apply.
    */
    /// BORROW: `solidRef`: valid during the call.
    public static void applyTransformation(
        PolyhedralBoundedSolid solidRef,
        Matrix4x4d transformation
    )
    {
        int i;
        for ( i = 0; i < solidRef.getVerticesList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidVertex vertexRef = solidRef.getVerticesList().get(i);
            vertexRef.setPosition(transformation.multiply(vertexRef.getPosition()));
        }
    }

    /// BORROW: `solidRef`: valid during the call.
    private static _PolyhedralBoundedSolidHalfEdge[] findWireSweepEnds(
        PolyhedralBoundedSolid solidRef)
    {
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`, result of
        /// `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this method.
        _PolyhedralBoundedSolidHalfEdge firstRef;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this method.
        _PolyhedralBoundedSolidHalfEdge lastRef;

        firstRef = solidRef.getPolygonsList().get(0).getBoundariesList().get(0)
            .getBoundaryStartHalfEdge();
        while ( firstRef.getParentEdge() != firstRef.next().getParentEdge() ) {
            firstRef = firstRef.next();
        }
        lastRef = firstRef.next();
        while ( lastRef.getParentEdge() != lastRef.next().getParentEdge() ) {
            lastRef = lastRef.next();
        }
        return new _PolyhedralBoundedSolidHalfEdge[] { firstRef, lastRef  };
    }

    private static boolean isOnXAxis(Vector3Dd p, double tolerance)
    {
        return Math.abs(p.y()) <= tolerance && Math.abs(p.z()) <= tolerance;
    }

    /// BORROW: `faceRef`: valid during the call.
    private static void collapseFaceToAxisVertex(
        _PolyhedralBoundedSolidFace faceRef, double x)
    {
        if ( faceRef == null ) {
            return;
        }

        int i;
        for ( i = 0; i < faceRef.getBoundariesList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidLoop loopRef = faceRef.getBoundariesList().get(i);
            /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in
            /// this method.
            _PolyhedralBoundedSolidHalfEdge startRef = loopRef.getBoundaryStartHalfEdge();
            /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this
            /// method.
            _PolyhedralBoundedSolidHalfEdge heRef = startRef;
            if ( heRef == null ) {
                continue;
            }
            do {
                heRef.getStartingVertex().setPosition(new Vector3Dd(x, 0.0, 0.0));
                heRef = heRef.next();
            } while ( heRef != null && heRef != startRef );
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
    /// BORROW: `solidRef`: solid of the caller, read or edited in place.
    public static void rotationalSweepExtrudeWireAroundXAxis(
        PolyhedralBoundedSolid solidRef, int numberOfFaces)
    {
        if ( solidRef == null || solidRef.getPolygonsList().size() < 1 || numberOfFaces < 3 ) {
            return;
        }

        _PolyhedralBoundedSolidHalfEdge[] ends = findWireSweepEnds(solidRef);
        /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
        _PolyhedralBoundedSolidHalfEdge firstRef = ends[0];
        /// BORROW: `scanRef`; valid in this method.
        _PolyhedralBoundedSolidHalfEdge lastRef = ends[1];
        /// BORROW: result of `CircularArrayList.get`; valid in this method.
        _PolyhedralBoundedSolidFace headfRef = solidRef.getPolygonsList().get(0);

        double axisTolerance = VSDK.EPSILON * 100.0;
        Vector3Dd firstEndpointPosition = new Vector3Dd(
            firstRef.next().getStartingVertex().getPosition());
        Vector3Dd lastEndpointPosition = new Vector3Dd(
            lastRef.next().getStartingVertex().getPosition());
        boolean firstEndpointOnAxis = isOnXAxis(firstEndpointPosition,
            axisTolerance);
        boolean lastEndpointOnAxis = isOnXAxis(lastEndpointPosition,
            axisTolerance);

        /// BORROW: `firstRef`, result of `_PolyhedralBoundedSolidHalfEdge.previous`, result of
        /// `_PolyhedralBoundedSolidHalfEdge.mirrorHalfEdge`; valid in this method.
        _PolyhedralBoundedSolidHalfEdge cfirstRef;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`, result of
        /// `_PolyhedralBoundedSolidHalfEdge.mirrorHalfEdge`; valid in this method.
        _PolyhedralBoundedSolidHalfEdge scanRef = null;
        /// ARENA: face of the solid's `polygonsList`; released with the solid.
        _PolyhedralBoundedSolidFace tailfRef;
        Vector3Dd v;
        Matrix4x4d rotation;

        cfirstRef = firstRef;
        rotation = new Matrix4x4d();
        rotation = rotation.axisRotation((2*Math.PI) / numberOfFaces, 1, 0, 0);

        int i;
        for ( i = 0; i < numberOfFaces-1; i++ ) {
            v = rotation.multiply(cfirstRef.next().getStartingVertex().getPosition());
            PolyhedralBoundedSolidEulerOperators.lmev(solidRef, cfirstRef.next(), cfirstRef.next(), solidRef.getMaxVertexId()+1,
                v);
            scanRef = cfirstRef.next();

            while ( scanRef != lastRef.next() ) {
                v = rotation.multiply(scanRef.previous().getStartingVertex().getPosition());
                PolyhedralBoundedSolidEulerOperators.lmev(solidRef, scanRef.previous(), scanRef.previous(),
                    solidRef.getMaxVertexId()+1, v);
                PolyhedralBoundedSolidEulerOperators.lmef(solidRef, scanRef.previous().previous(), scanRef.next(),
                    solidRef.getMaxFaceId()+1);
                scanRef = (scanRef.next().next()).mirrorHalfEdge();
            }
            lastRef = scanRef;
            cfirstRef = (cfirstRef.next().next()).mirrorHalfEdge();
        }

        tailfRef = PolyhedralBoundedSolidEulerOperators.lmef(solidRef, cfirstRef.next(), firstRef.mirrorHalfEdge(),
            solidRef.getMaxFaceId()+1);
        while ( cfirstRef != scanRef ) {
            PolyhedralBoundedSolidEulerOperators.lmef(solidRef, cfirstRef, cfirstRef.next().next().next(),
                solidRef.getMaxFaceId()+1);
            cfirstRef = (cfirstRef.previous()).mirrorHalfEdge().previous();
        }

        // [MANT1988] 12.2: if a profile endpoint lies on the rotation axis,
        // cap vertices collapse to a single pole instead of leaving a
        // degenerate ring of coincident points. The face of the wire becomes
        // the cap of its last endpoint, and the face that closes the sweep
        // the one of the first.
        if ( firstEndpointOnAxis ) {
            collapseFaceToAxisVertex(tailfRef, firstEndpointPosition.x());
        }
        if ( lastEndpointOnAxis ) {
            collapseFaceToAxisVertex(headfRef, lastEndpointPosition.x());
        }
        if ( firstEndpointOnAxis || lastEndpointOnAxis ) {
            PolyhedralBoundedSolidTopologyEditing.maximizeFaces(solidRef);
        }

        PolyhedralBoundedSolidValidationEngine.validateIntermediate(solidRef, false);
    }

    /// BORROW: `curveRef`: valid during the call.
    private static boolean isBreakMarker(ParametricCurve curveRef, int segmentIndex)
    {
        return curveRef.getTypes().get(segmentIndex) == ParametricCurve.BREAK;
    }

    /// BORROW: `curveRef`: valid during the call.
    private static List<Vector3Dd> sampleCurveSegment(ParametricCurve curveRef,
                                                     int segmentIndex)
    {
        // Approximate one parametric segment as a polyLine.
        return curveRef.calculatePoints(segmentIndex, false);
    }

    private static void startLoopWithSeedPoint(_BoundaryRepresentationFromCurveBuildState state,
                                               Vector3Dd point)
    {
        state.setBeginningOfLoop(false);
        if ( state.isFirstLoop() ) {
            // [MANT1988] 12.2: first contour starts with MVFS.
            PolyhedralBoundedSolidEulerOperators.mvfs(state.getSolid(), new Vector3Dd(point), state.getNextVertexId(),
                state.getNextFaceId());
            state.setNextVertexId(state.getNextVertexId() + 1);
            state.setNextFaceId(state.getNextFaceId() + 1);
        }
        else {
            // Additional contours are connected and converted into rings.
            PolyhedralBoundedSolidEulerOperators.smev(state.getSolid(), 1, state.getNextVertexId()-1, state.getNextVertexId(),
                new Vector3Dd(point));
            state.setNextVertexId(state.getNextVertexId() + 1);
            PolyhedralBoundedSolidEulerOperators.kemr(state.getSolid(), 1, 1, state.getNextVertexId()-2, state.getNextVertexId()-1,
                state.getNextVertexId()-1, state.getNextVertexId()-2);
            state.setLastLoopStartVertexId(state.getNextVertexId()-1);
        }

        state.setFirstPointInLoop(new Vector3Dd(point));
        state.setLastAcceptedPoint(new Vector3Dd(point));
        state.setVerticesInCurrentLoop(1);
    }

    private static boolean shouldAcceptPolyLinePoint(_BoundaryRepresentationFromCurveBuildState state,
                                                     Vector3Dd point)
    {
        return Vector3Dd.distance(point, state.getLastAcceptedPoint()) >
            state.getWeldEpsilon() &&
            Vector3Dd.distance(point, state.getFirstPointInLoop()) >
            state.getWeldEpsilon();
    }

    private static void appendPointToCurrentLoop(_BoundaryRepresentationFromCurveBuildState state,
                                                 Vector3Dd point)
    {
        PolyhedralBoundedSolidEulerOperators.smev(state.getSolid(), 1, state.getNextVertexId()-1, state.getNextVertexId(),
            new Vector3Dd(point));
        state.setNextVertexId(state.getNextVertexId() + 1);
        state.setLastAcceptedPoint(new Vector3Dd(point));
        state.setVerticesInCurrentLoop(state.getVerticesInCurrentLoop() + 1);
    }

    private static void processSampledSegment(_BoundaryRepresentationFromCurveBuildState state,
                                              List<Vector3Dd> polyline)
    {
        int j;
        for ( j = 0; j < polyline.size(); j++ ) {
            Vector3Dd point = polyline.get(j);
            if ( state.isBeginningOfLoop() ) {
                startLoopWithSeedPoint(state, point);
            }
            else if ( shouldAcceptPolyLinePoint(state, point) ) {
                appendPointToCurrentLoop(state, point);
            }
        }
    }

    private static void closeLoopWithMef(_BoundaryRepresentationFromCurveBuildState state)
    {
        if ( state.getVerticesInCurrentLoop() < 3 ) {
            Logger.reportMessage(null, VSDK.WARNING, "closeLoopWithMef",
                "Degenerate glyph loop with " + state.getVerticesInCurrentLoop() +
                " distinct vertices after welding; result may be invalid.");
        }

        // [MANT1988] 12.2: close current wire by creating the face boundary.
        PolyhedralBoundedSolidEulerOperators.mef(state.getSolid(), 1, 1,
            state.getLastLoopStartVertexId(), state.getLastLoopStartVertexId()+1,
            state.getNextVertexId()-1, state.getNextVertexId()-2, state.getNextFaceId());
        state.setNextFaceId(state.getNextFaceId() + 1);

        if ( !state.isFirstLoop() ) {
            // For inner contours, merge ring into the first face.
            PolyhedralBoundedSolidEulerOperators.kfmrh(state.getSolid(), 2, state.getNextFaceId()-1);
        }
        state.setFirstLoop(false);
        state.setBeginningOfLoop(true);
        state.setLastAcceptedPoint(null);
        state.setVerticesInCurrentLoop(0);
    }

    /// BORROW: `curveRef`: valid during the call.
    /// OWN (return): new solid; the caller holds it.
    public static PolyhedralBoundedSolid createBrepFromParametricCurve(
        ParametricCurve curveRef)
    {
        int i;
        _BoundaryRepresentationFromCurveBuildState state = new _BoundaryRepresentationFromCurveBuildState();
        /// OWN: used only in this method; released at its end.
        double[] minMax = curveRef.getMinMax();
        double dx;
        double dy;
        double dz;
        double bboxDiagonal;

        if ( minMax == null || minMax.length < 6 ) {
            Logger.reportMessage(null, VSDK.WARNING,
                "createBrepFromParametricCurve",
                "Glyph bbox unavailable, falling back to BREP_BIG_EPSILON weld.");
        }
        else {
            dx = minMax[3] - minMax[0];
            dy = minMax[4] - minMax[1];
            dz = minMax[5] - minMax[2];
            bboxDiagonal = Math.sqrt(dx * dx + dy * dy + dz * dz);
            if ( Double.isFinite(bboxDiagonal) && bboxDiagonal > 0.0 ) {
                state.setWeldEpsilon(Math.max(
                    PolyhedralBoundedSolidNumericPolicy.BREP_BIG_EPSILON,
                    GLYPH_WELD_RELATIVE_FACTOR * bboxDiagonal));
            }
            else {
                Logger.reportMessage(null, VSDK.WARNING,
                    "createBrepFromParametricCurve",
                    "Glyph bbox degenerate, falling back to BREP_BIG_EPSILON weld.");
            }
        }

        for ( i = 1; i < curveRef.getTypes().size(); i++ ) {
            if ( isBreakMarker(curveRef, i) ) {
                i++;
                closeLoopWithMef(state);
                continue;
            }
            processSampledSegment(state, sampleCurveSegment(curveRef, i));
        }

        closeLoopWithMef(state);

        PolyhedralBoundedSolidValidationEngine.validateIntermediate(
            state.getSolid(), false);
        return state.getSolid();
    }

    /**
    Convenience wrapper over `_PolyhedralBoundedSolidSplitter.split`.

    Splits `inSolidRef` by `inSplittingPlane` and appends resulting pieces to
    `outSolidsAbove` and `outSolidsBelow`.
    */
    /// BORROW: `inSolidRef`: valid during the call.
    public static void split(
        PolyhedralBoundedSolid inSolidRef,
        InfinitePlane inSplittingPlane,
        List<PolyhedralBoundedSolid> outSolidsAbove,
        List<PolyhedralBoundedSolid> outSolidsBelow)
    {
        synchronized ( KERNEL_LOCK ) {
            try {
                _PolyhedralBoundedSolidSplitter.split(inSolidRef,
                    inSplittingPlane, outSolidsAbove, outSolidsBelow);
            }
            catch ( VSDKFatalException e ) {
                throw new SolidOperationFailedException(
                    "Split failed: " + e.getMessage(), e);
            }
        }
    }

    /**
    Convenience wrapper over `_PolyhedralBoundedSolidSetOperator.setOp`.
    Strict result validation is enabled by default.
    */
    /// BORROW: `inSolidARef`, `inSolidBRef`: valid during the call.
    /// OWN (return): new solid; the caller holds it.
    public static PolyhedralBoundedSolid setOp(
        PolyhedralBoundedSolid inSolidARef,
        PolyhedralBoundedSolid inSolidBRef,
        int op)
    {
        return setOp(inSolidARef, inSolidBRef, op, false, true, true);
    }

    /**
    Convenience wrapper over `_PolyhedralBoundedSolidSetOperator.setOp`
    including debug mode. Strict result validation is enabled by default.
    */
    /// BORROW: `inSolidARef`, `inSolidBRef`: valid during the call.
    /// OWN (return): new solid; the caller holds it.
    public static PolyhedralBoundedSolid setOp(
        PolyhedralBoundedSolid inSolidARef,
        PolyhedralBoundedSolid inSolidBRef,
        int op,
        boolean withDebug)
    {
        return setOp(inSolidARef, inSolidBRef, op, withDebug, true, true);
    }

    /**
    Convenience wrapper over `_PolyhedralBoundedSolidSetOperator.setOp`
    including debug mode and optional final face maximization. Strict result
    validation is enabled by default.
    */
    /// BORROW: `inSolidARef`, `inSolidBRef`: valid during the call.
    /// OWN (return): new solid; the caller holds it.
    public static PolyhedralBoundedSolid setOp(
        PolyhedralBoundedSolid inSolidARef,
        PolyhedralBoundedSolid inSolidBRef,
        int op,
        boolean withDebug,
        boolean maximizeResultFaces)
    {
        return setOp(inSolidARef, inSolidBRef, op, withDebug,
            maximizeResultFaces, true);
    }

    /**
    Regularized set operation ([MANT1988] Ch. 15) with configurable strict
    result validation.

    <p>The operands are not modified: the operation runs on structural
    copies of them ([MANT1988] Sec. 15.8, `scopy`). Use
    {@link #setOpDestructive} to skip the copies when the operands are no
    longer needed; it consumes them as the book's algorithm does.</p>

    <p>Strict validation performs global shell/Euler analysis and an
    all-face-pairs intersection scan. It is enabled by default by the shorter
    overloads; callers can pass {@code false} here for an explicit
    performance/legacy-compatibility opt-out.</p>

    <p>Empty results. A solid with no faces is returned when the regularized
    result is empty (A \ A, the intersection of disjoint or touching
    solids, A \ B with A inside B); {@link #isEmptyResult} tells it apart.
    When the operands prove that the result cannot be empty (a union of
    non-empty solids, an intersection of solids whose interiors overlap,
    A \ B with a point of A strictly outside B) and the pipeline returned
    nothing, {@link SolidOperationFailedException} is raised instead of
    silently returning an empty solid.</p>

    <p>The public operations of this class are serialized on one lock: the
    kernel still keeps per-call state in static fields, so concurrent calls
    from several threads run one after the other.</p>

    @throws NonManifoldBooleanResultException when the result would be
        non-manifold (a union of solids touching only along edges or at
        vertices); raised even when {@code doStrictValidation} is false
    @throws InvalidSolidResultException when a completed boolean result
        fails the strict B-Rep postcondition
    @throws SolidOperationFailedException when the operation fails or lost
        the solid
    */
    /// BORROW: `inSolidARef`, `inSolidBRef`: valid during the call.
    /// OWN (return): new solid; the caller holds it.
    public static PolyhedralBoundedSolid setOp(
        PolyhedralBoundedSolid inSolidARef,
        PolyhedralBoundedSolid inSolidBRef,
        int op,
        boolean withDebug,
        boolean maximizeResultFaces,
        boolean doStrictValidation)
    {
        synchronized ( KERNEL_LOCK ) {
            /// OWN: new solid; returned to the caller, or released here when it is empty and can
            /// not be.
            PolyhedralBoundedSolid result;

            PolyhedralBoundedSolidStatistics.recordSetOpCall(op);
            result = runSetOp(
                PolyhedralBoundedSolidStructuralCopy.copy(inSolidARef),
                PolyhedralBoundedSolidStructuralCopy.copy(inSolidBRef),
                op, withDebug, maximizeResultFaces, doStrictValidation);
            if ( isEmptyResult(result) &&
                 resultCannotBeEmpty(inSolidARef, inSolidBRef, op) ) {
                throw new SolidOperationFailedException(
                    "Boolean operation lost the solid: op=" +
                    operationName(op) + " returned an empty solid but " +
                    "the operands prove the result is not empty (path=" +
                    getLastSetOpResultPath() + ")");
            }
            return result;
        }
    }

    /**
    Destructive form of {@link #setOp(PolyhedralBoundedSolid,
    PolyhedralBoundedSolid, int, boolean, boolean, boolean)}: no copies are
    made and the operands are consumed ([MANT1988] Sec. 15.8: "the parts of
    A and B not required in the final result will remain in the original
    solids"). After the call the operands hold fragments and must not be
    used. The empty-result witness check is not done, since it needs intact
    operands.
    */
    /// BORROW: `inSolidARef`, `inSolidBRef`: operand of the caller, used up: only pieces are left
    /// in it; the caller still holds it.
    /// OWN (return): new solid; the caller holds it.
    public static PolyhedralBoundedSolid setOpDestructive(
        PolyhedralBoundedSolid inSolidARef,
        PolyhedralBoundedSolid inSolidBRef,
        int op,
        boolean withDebug,
        boolean maximizeResultFaces,
        boolean doStrictValidation)
    {
        synchronized ( KERNEL_LOCK ) {
            PolyhedralBoundedSolidStatistics.recordSetOpCall(op);
            return runSetOp(inSolidARef, inSolidBRef, op, withDebug,
                maximizeResultFaces, doStrictValidation);
        }
    }

    /**
    True for the empty solid a set operation or a split returns when the
    regularized result is empty: no faces at all.
    */
    /// BORROW: `resultRef`: valid during the call.
    public static boolean isEmptyResult(PolyhedralBoundedSolid resultRef)
    {
        return resultRef != null && resultRef.getPolygonsList().size() == 0;
    }

    /// BORROW: `inSolidARef`, `inSolidBRef`: operand of the caller, used up: only pieces are left
    /// in it; the caller still holds it.
    /// OWN (return): new solid; the caller holds it.
    private static PolyhedralBoundedSolid runSetOp(
        PolyhedralBoundedSolid inSolidARef,
        PolyhedralBoundedSolid inSolidBRef,
        int op,
        boolean withDebug,
        boolean maximizeResultFaces,
        boolean doStrictValidation)
    {
        try {
            return _PolyhedralBoundedSolidSetOperator.setOp(inSolidARef,
                inSolidBRef, op, withDebug, maximizeResultFaces,
                doStrictValidation);
        }
        catch ( VSDKFatalException e ) {
            throw new SolidOperationFailedException(
                "Boolean operation failed: op=" + operationName(op) +
                " (path=" + getLastSetOpResultPath() + "): " +
                e.getMessage(), e);
        }
    }

    /**
    Witnesses that the regularized result of `op` on the intact operands
    is not empty. Only sufficient conditions are used, so false means
    "could be empty", never "is empty".
    */
    /// BORROW: `inSolidARef`, `inSolidBRef`: valid during the call.
    private static boolean resultCannotBeEmpty(
        PolyhedralBoundedSolid inSolidARef,
        PolyhedralBoundedSolid inSolidBRef,
        int op)
    {
        boolean emptyA = inSolidARef == null || isEmptyResult(inSolidARef);
        boolean emptyB = inSolidBRef == null || isEmptyResult(inSolidBRef);

        if ( op == UNION ) {
            return !emptyA || !emptyB;
        }
        if ( emptyA || (emptyB && op == INTERSECTION) ) {
            return false;
        }
        if ( !emptyB ) {
            // The operation aligned B with A inside the tolerance band
            // before deciding anything; the witnesses are looked for in
            // the same operands, on copies. Judged on the operands as
            // given, a solid that sticks out of the other by one tolerance
            // "proved" that an empty difference was wrong.
            inSolidARef = PolyhedralBoundedSolidStructuralCopy.copy(inSolidARef);
            inSolidBRef = PolyhedralBoundedSolidStructuralCopy.copy(inSolidBRef);
            _PolyhedralBoundedSolidSetOperandAligner.align(inSolidARef,
                inSolidBRef);
        }
        if ( op == INTERSECTION ) {
            return _PolyhedralBoundedSolidSetNonIntersectingClassifier
                .interiorsOverlap(inSolidARef, inSolidBRef);
        }
        if ( op == SUBTRACT ) {
            return emptyB ||
                _PolyhedralBoundedSolidSetNonIntersectingClassifier
                    .hasBoundaryPointOutside(inSolidARef, inSolidBRef);
        }
        return false;
    }

    private static String operationName(int op)
    {
        switch ( op ) {
          case UNION: return "UNION";
          case INTERSECTION: return "INTERSECTION";
          case SUBTRACT: return "SUBTRACT";
          default: return "op#" + op;
        }
    }

    /**
    Reports which path produced the last `setOp` result on the calling
    thread: "normal-pipeline" when the [MANT1988] Ch. 15 pipeline answered,
    "no-intersection-after-classify" when the boundaries do not cross.
    Returns null before the first call or when the last call failed before
    producing a result.
    */
    public static String getLastSetOpResultPath()
    {
        return _PolyhedralBoundedSolidSetOperator.getLastResultPath();
    }
}

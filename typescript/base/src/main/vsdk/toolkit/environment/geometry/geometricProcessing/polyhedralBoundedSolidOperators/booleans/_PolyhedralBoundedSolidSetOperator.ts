//= References:                                                             =
//= [MANT1986] Mantyla Martti. "Boolean Operations of 2-Manifolds through   =
//=     Vertex Neighborhood Classification". ACM Transactions on Graphics,  =
//=     Vol. 5, No. 1, January 1986, pp. 1-29.                              =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =
//= [.wMANT2008] Mantyla Martti. "Personal Home Page", <<shar>> archive     =
//=     containing the C programs from [MANT1988]. Available at             =
//=     http://www.cs.hut.fi/~mam . Last visited April 12 / 2008.           =

import { Double } from "../../../../../../../java/lang/Double.js";
import { StringBuilder } from "../../../../../../../java/lang/StringBuilder.js";
import { ArrayList } from "../../../../../../../java/util/ArrayList.js";
import { VSDK } from "../../../../../common/VSDK.js";
import { Vector3Dd } from "../../../../../mathCore/linealAlgebra/Vector3Dd.js";
import { Logger } from "../../../../../common/logging/Logger.js";
import { PolyhedralBoundedSolid } from "../../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidGeometricValidator } from "../../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolidGeometricValidator.js";
import { PolyhedralBoundedSolidNumericPolicy } from "../../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.js";
import { PolyhedralBoundedSolidStructuralCopy } from "../../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolidStructuralCopy.js";
import { PolyhedralBoundedSolidTopologyEditing } from "../../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologyEditing.js";
import { PolyhedralBoundedSolidTopologySummary } from "../../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologySummary.js";
import { PolyhedralBoundedSolidValidationEngine } from "../../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.js";
import { _PolyhedralBoundedSolidEdge } from "../../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.js";
import { _PolyhedralBoundedSolidFace } from "../../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.js";
import { _PolyhedralBoundedSolidHalfEdge } from "../../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.js";
import { _PolyhedralBoundedSolidLoop } from "../../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.js";
import { _PolyhedralBoundedSolidVertex } from "../../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.js";
import { InvalidOperandException } from "../InvalidOperandException.js";
import { InvalidSolidResultException } from "../InvalidSolidResultException.js";
import { NonManifoldBooleanResultException } from "../NonManifoldBooleanResultException.js";
import { PolyhedralBoundedSolidOperationException } from "../PolyhedralBoundedSolidOperationException.js";
import { SolidOperationFailedException } from "../SolidOperationFailedException.js";
import { _PolyhedralBoundedSolidOperator } from "../_PolyhedralBoundedSolidOperator.js";
import { _PolyhedralBoundedSolidIdNamespace } from "../fallbacks/_PolyhedralBoundedSolidIdNamespace.js";
import { _PolyhedralBoundedSolidSetOperandAligner } from "./_PolyhedralBoundedSolidSetOperandAligner.js";
import { _SetOperationContext } from "./_SetOperationContext.js";
import { _SetOperationTrace } from "./_SetOperationTrace.js";
import { _PolyhedralBoundedSolidSetNeighborhoodClassifier } from "./classification/_PolyhedralBoundedSolidSetNeighborhoodClassifier.js";
import { _PolyhedralBoundedSolidSetNonIntersectingClassifier } from "./classification/_PolyhedralBoundedSolidSetNonIntersectingClassifier.js";
import { _PolyhedralBoundedSolidSetIntersector } from "./intersection/_PolyhedralBoundedSolidSetIntersector.js";
import { _PolyhedralBoundedSolidSetFinisher } from "./topology/_PolyhedralBoundedSolidSetFinisher.js";
import { _PolyhedralBoundedSolidSetNullEdgesConnector } from "./topology/_PolyhedralBoundedSolidSetNullEdgesConnector.js";

/**
This class encapsulates the set operations algorithms for boundary
representation solids in VitralSDK. Basically, this class implements the
original algorithm published in the paper [MANT1986] and in the second
part of the book [MANT1988].
The algorithm is structured in 5 big phases:
  0. Calculate vertex/face and vertex/vertex crossings.
  1. Classify and split for vertex/face cases.
  2. Classify and split for vertex/vertex cases.
  3. Connect.
  4. Finish.
Note that each big phase is controlled in a method (mark as "big phase" in
its documentation).
*/
export class _PolyhedralBoundedSolidSetOperator extends _PolyhedralBoundedSolidOperator {
    /**
    Procedure `updmaxnames` functionality is described on section
    [MANT1988].15.4. This method increments the face and vertex
    identifiers of `solidToUpdateRef` so that they do not overlap with
    `referenceSolidRef` identifiers.
    */
    /// BORROW: `solidToUpdateRef`, `referenceSolidRef`: valid during the call
    public static updmaxnames(
        solidToUpdateRef: PolyhedralBoundedSolid,
        referenceSolidRef: PolyhedralBoundedSolid,
    ): void {
        _PolyhedralBoundedSolidIdNamespace.updmaxnames(solidToUpdateRef, referenceSolidRef);
    }

    /**
    Initial vertex intersection detector for the set operations algorithm
    (big phase 0).
    Following program [MANT1988].15.2.
    */
    /// BORROW: `inSolidARef`, `inSolidBRef`: operand of the caller, used up: only pieces are left in it; the caller
    /// still owns it
    private static setOpGenerate(
        ctx: _SetOperationContext,
        inSolidARef: PolyhedralBoundedSolid,
        inSolidBRef: PolyhedralBoundedSolid,
    ): void {
        const generation = _PolyhedralBoundedSolidSetIntersector.setOpGenerate(
            inSolidARef,
            inSolidBRef,
            ctx.getReachFactor(),
        );
        ctx.setSonvv(generation.sonvv());
        ctx.setSonva(generation.sonva());
        ctx.setSonvb(generation.sonvb());
    }

    /// BORROW: `solidRef`: valid during the call
    private static weldCoincidentVerticesOfOperand(solidRef: PolyhedralBoundedSolid, name: string): void {
        const context = PolyhedralBoundedSolidNumericPolicy.forSolid(solidRef);

        if (
            PolyhedralBoundedSolidGeometricValidator.validateNoCoincidentVertices(
                solidRef,
                context,
                new StringBuilder(),
            )
        ) {
            return;
        }
        const welded = PolyhedralBoundedSolidTopologyEditing.weldCoincidentVertices(solidRef, context);
        _SetOperationTrace.tracePipelineSummary(
            "setOp operand " + name + " had coincident vertices; welded " + welded + " pair(s)",
        );
    }

    /// BORROW: `solidRef`: valid during the call
    private static debugSolid(solidRef: PolyhedralBoundedSolid, pattern: string): void {
        console.log("**** DEBUGGING SOLID INFORMATION WRITEN TO FILES " + pattern + " ****");
        // Runtime boundary: the Java version also writes `pattern + ".txt"`
        // with `FilePersistenceElement.writeAsciiLine`. The base TypeScript
        // package has no filesystem port.
    }

    /**
    Following program [MANT1988].15.1.
    */
    /// BORROW: `resRef`: solid of the caller, read or edited in place
    private static postProcessResult(resRef: PolyhedralBoundedSolid, maximizeResultFaces: boolean): void {
        PolyhedralBoundedSolidValidationEngine.validateIntermediate(resRef, false);
        PolyhedralBoundedSolidTopologyEditing.compactIds(resRef);
        if (maximizeResultFaces) {
            PolyhedralBoundedSolidTopologyEditing.maximizeFaces(resRef);
            _PolyhedralBoundedSolidSetFinisher.triangulateNonPlanarFaces(resRef);
            PolyhedralBoundedSolidTopologyEditing.compactIds(resRef);
        }
        PolyhedralBoundedSolidValidationEngine.validateIntermediate(resRef, false);
    }

    /**
    Result path recorded when the operation is rejected with
    {@link NonManifoldBooleanResultException}.
    */
    public static readonly REJECTED_NON_MANIFOLD_PATH = "rejected-non-manifold-union";

    /** Parts of the usual reach with which an operation is tried. */
    private static readonly REACH_FACTORS: number[] = [1.0, 0.1, 0.01];

    /**
    Name of the path that produced the last setOp result on the calling
    thread (Java keeps it in a `ThreadLocal`; this runtime is
    single-threaded): "normal-pipeline" for the [MANT1988] Ch. 15 pipeline, or the name
    of the case that answered instead. Recorded before the
    strict postcondition runs, so it is also available after a strict
    validation failure. Fable5.2Analysis.md Stage A step 4.
    */
    private static lastResultPath: string | null = null;

    public static getLastResultPath(): string | null {
        return _PolyhedralBoundedSolidSetOperator.lastResultPath;
    }

    /**
    Violations of the post-connect invariant found on the last setOp of the
    calling thread that reached connect (empty list: none; null: connect was
    not reached). See {@link #checkConnectInvariant}.
    */
    private static lastConnectInvariantViolations: ArrayList<string> | null = null;

    /** @internal Java package-private. */
    /// BORROW (return): attribute `lastConnectInvariantViolations`
    public static getLastConnectInvariantViolations(): ArrayList<string> | null {
        return _PolyhedralBoundedSolidSetOperator.lastConnectInvariantViolations;
    }

    /**
    Post-connect invariant ([MANT1988] Sec. 14.7 and 15.7; Fable5.2Analysis.md
    Stage C step 1), checked when connect left no loose ends:
    <ul>
    <li>every null face recorded for finish (sonfa, sonfb) has exactly two
        loops, the two copies of its section curve;</li>
    <li>no other face carries two loops that coincide vertex by vertex. A
        section ring strictly inside a face must leave that face with the
        ring as a hole and the disk as a separate face; two coincident
        loops in one face mean the hole was moved into the disk (B-01).</li>
    </ul>
    */
    /// BORROW: `inSolidARef`, `inSolidBRef`: valid during the call
    private static checkConnectInvariant(
        inSolidARef: PolyhedralBoundedSolid,
        inSolidBRef: PolyhedralBoundedSolid,
        ctx: _SetOperationContext,
    ): ArrayList<string> {
        let violations: ArrayList<string> = new ArrayList<string>();

        if (ctx.getSonfa() === null) {
            return violations;
        }
        _PolyhedralBoundedSolidSetOperator.collectNullFaceViolations("A", ctx.getSonfa()!, violations);
        _PolyhedralBoundedSolidSetOperator.collectNullFaceViolations("B", ctx.getSonfb(), violations);
        _PolyhedralBoundedSolidSetOperator.collectCoincidentLoopViolations(
            "A",
            inSolidARef,
            ctx.getSonfa()!,
            violations,
        );
        _PolyhedralBoundedSolidSetOperator.collectCoincidentLoopViolations(
            "B",
            inSolidBRef,
            ctx.getSonfb(),
            violations,
        );
        return violations;
    }

    private static collectNullFaceViolations(
        label: string,
        nullFaces: ArrayList<_PolyhedralBoundedSolidFace> | null,
        violations: ArrayList<string>,
    ): void {
        let i: number;

        if (nullFaces === null) {
            return;
        }
        for (i = 0; i < nullFaces.size(); i++) {
            /// BORROW: element of `nullFaces`; valid in this function
            const fRef = nullFaces.get(i);
            // A null face collapsed to a single point (only zero-length
            // strut rings, left where the section curve runs straight
            // through a vertex of one face) bounds no section and is
            // discarded by finish; it is not a section-curve face.
            if (fRef.getBoundariesList().size() !== 2 && !_PolyhedralBoundedSolidSetOperator.isPointLikeFace(fRef)) {
                violations.add(
                    label +
                        ": null face " +
                        fRef.getId() +
                        " has " +
                        fRef.getBoundariesList().size() +
                        " loops instead of 2",
                );
            }
        }
    }

    /// BORROW: `fRef`: valid during the call
    private static isPointLikeFace(fRef: _PolyhedralBoundedSolidFace): boolean {
        let first: Vector3Dd | null = null;
        let i: number;

        for (i = 0; i < fRef.getBoundariesList().size(); i++) {
            /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this function
            const startRef = fRef.getBoundariesList().get(i)!.getBoundaryStartHalfEdge();
            /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
            let heRef = startRef;
            if (startRef === null) {
                continue;
            }
            do {
                const p = heRef!.getStartingVertex().getPosition();
                if (first === null) {
                    first = p;
                } else if (Vector3Dd.distance(first, p) > _PolyhedralBoundedSolidOperator.numericContext.bigEpsilon()) {
                    return false;
                }
                heRef = heRef!.next();
            } while (heRef !== startRef);
        }
        return true;
    }

    /// BORROW: `solidRef`: valid during the call
    private static collectCoincidentLoopViolations(
        label: string,
        solidRef: PolyhedralBoundedSolid,
        nullFaces: ArrayList<_PolyhedralBoundedSolidFace> | null,
        violations: ArrayList<string>,
    ): void {
        let i: number;
        let j: number;
        let k: number;

        for (i = 0; i < solidRef.getPolygonsList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const fRef = solidRef.getPolygonsList().get(i)!;
            if (fRef.getBoundariesList().size() < 2 || (nullFaces !== null && nullFaces.contains(fRef))) {
                continue;
            }
            for (j = 0; j < fRef.getBoundariesList().size(); j++) {
                for (k = j + 1; k < fRef.getBoundariesList().size(); k++) {
                    if (
                        _PolyhedralBoundedSolidSetOperator.loopsCoincide(
                            fRef.getBoundariesList().get(j)!,
                            fRef.getBoundariesList().get(k)!,
                        )
                    ) {
                        violations.add(label + ": face " + fRef.getId() + " has coincident loops " + j + " and " + k);
                    }
                }
            }
        }
    }

    /// BORROW: `aRef`, `bRef`: valid during the call
    private static loopsCoincide(aRef: _PolyhedralBoundedSolidLoop, bRef: _PolyhedralBoundedSolidLoop): boolean {
        let i: number;
        let j: number;

        if (aRef.getHalfEdgesList().size() !== bRef.getHalfEdgesList().size() || aRef.getHalfEdgesList().size() < 3) {
            return false;
        }
        for (i = 0; i < aRef.getHalfEdgesList().size(); i++) {
            const p = aRef.getHalfEdgesList().get(i)!.getStartingVertex().getPosition();
            let found = false;
            for (j = 0; j < bRef.getHalfEdgesList().size() && !found; j++) {
                found = PolyhedralBoundedSolidNumericPolicy.pointsCoincident(
                    p,
                    bRef.getHalfEdgesList().get(j)!.getStartingVertex().getPosition(),
                    _PolyhedralBoundedSolidOperator.numericContext,
                );
            }
            if (!found) {
                return false;
            }
        }
        return true;
    }

    /**
    Detects result pieces that touch only along an edge or at a vertex: two
    distinct vertices at the same point, or two distinct edges joining the
    same two points. A manifold boundary has neither. Both solids have the
    same position at a contact, so a small tolerance is enough, and details
    as small as the usual one are not taken for contacts. Returns a short
    description of the first contact found, or null.
    */
    /// BORROW: `resultRef`: valid during the call
    public static findNonManifoldContact(resultRef: PolyhedralBoundedSolid): string | null {
        let tolerance = _PolyhedralBoundedSolidOperator.numericContext.epsilon();
        let nv = resultRef.getVerticesList().size();
        let ne = resultRef.getEdgesList().size();
        let i: number;
        let j: number;

        for (i = 0; i < nv; i++) {
            let p: Vector3Dd = resultRef.getVerticesList().get(i)!.getPosition();
            for (j = i + 1; j < nv; j++) {
                if (Vector3Dd.distance(p, resultRef.getVerticesList().get(j)!.getPosition()) <= tolerance) {
                    return (
                        "vertices " +
                        resultRef.getVerticesList().get(i)!.getId() +
                        " and " +
                        resultRef.getVerticesList().get(j)!.getId() +
                        " coincide at " +
                        p
                    );
                }
            }
        }
        for (i = 0; i < ne; i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            let eRef: _PolyhedralBoundedSolidEdge = resultRef.getEdgesList().get(i)!;
            for (j = i + 1; j < ne; j++) {
                /// BORROW: result of `CircularArrayList.get`; valid in this function
                let fRef: _PolyhedralBoundedSolidEdge = resultRef.getEdgesList().get(j)!;
                if (_PolyhedralBoundedSolidSetOperator.sameEndpoints(eRef, fRef)) {
                    return (
                        "edges " +
                        eRef.getId() +
                        " and " +
                        fRef.getId() +
                        " join the same points " +
                        eRef.getRightHalf()!.getStartingVertex().getPosition() +
                        " - " +
                        eRef.getLeftHalf()!.getStartingVertex().getPosition()
                    );
                }
            }
        }
        return null;
    }

    /// BORROW: `eRef`, `fRef`: valid during the call
    private static sameEndpoints(eRef: _PolyhedralBoundedSolidEdge, fRef: _PolyhedralBoundedSolidEdge): boolean {
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getStartingVertex`; valid in this function
        const e1Ref = eRef.getRightHalf()!.getStartingVertex();
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getStartingVertex`; valid in this function
        const e2Ref = eRef.getLeftHalf()!.getStartingVertex();
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getStartingVertex`; valid in this function
        const f1Ref = fRef.getRightHalf()!.getStartingVertex();
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getStartingVertex`; valid in this function
        const f2Ref = fRef.getLeftHalf()!.getStartingVertex();

        return (e1Ref === f1Ref && e2Ref === f2Ref) || (e1Ref === f2Ref && e2Ref === f1Ref);
    }

    /// OWN: `result`: result of the operation; returned, or released here when it is rejected with an exception
    /// OWN (return): the solid of `result`; the caller owns it
    private static completeSetOpResult(
        result: PolyhedralBoundedSolid | null,
        operandADiagnostics: string,
        operandBDiagnostics: string,
        op: number,
        resultPath: string,
        maximizeResultFaces: boolean,
        doStrictValidation: boolean,
    ): PolyhedralBoundedSolid {
        _PolyhedralBoundedSolidSetOperator.lastResultPath = resultPath;
        if (result === null) {
            throw new SolidOperationFailedException(
                "Boolean operation returned null: op=" +
                    _PolyhedralBoundedSolidSetOperator.operationName(op) +
                    ", path=" +
                    resultPath,
            );
        }
        if (result.getPolygonsList().size() > 0) {
            _PolyhedralBoundedSolidSetOperator.postProcessResult(result, maximizeResultFaces);
        }
        const contact = _PolyhedralBoundedSolidSetOperator.findNonManifoldContact(result);
        if (contact !== null) {
            // Same policy as B-04: pieces of the result that touch only
            // along an edge or at a vertex form a non-manifold solid.
            throw new NonManifoldBooleanResultException(
                _PolyhedralBoundedSolidSetOperator.operationName(op) +
                    " result is non-manifold (" +
                    contact +
                    "); rejected (path=" +
                    resultPath +
                    ")",
            );
        }
        if (doStrictValidation) {
            const strictMessage = new StringBuilder();
            if (!PolyhedralBoundedSolidValidationEngine.validateStrict(result, strictMessage)) {
                const topology = PolyhedralBoundedSolidTopologySummary.from(result);
                throw new InvalidSolidResultException(
                    "Strict boolean result validation failed: op=" +
                        _PolyhedralBoundedSolidSetOperator.operationName(op) +
                        ", path=" +
                        resultPath +
                        ", operandA=" +
                        operandADiagnostics +
                        ", operandB=" +
                        operandBDiagnostics +
                        ", result=" +
                        _PolyhedralBoundedSolidSetOperator.cardinalitiesAndBounds(result) +
                        ", " +
                        topology +
                        "\n" +
                        strictMessage,
                );
            }
        }
        return result;
    }

    private static operationName(op: number): string {
        if (op === _PolyhedralBoundedSolidOperator.UNION) {
            return "UNION";
        }
        if (op === _PolyhedralBoundedSolidOperator.INTERSECTION) {
            return "INTERSECTION";
        }
        if (op === _PolyhedralBoundedSolidOperator.SUBTRACT) {
            return "SUBTRACT";
        }
        return "UNKNOWN(" + op + ")";
    }

    /// BORROW: `solidRef`: valid during the call
    private static cardinalitiesAndBounds(solidRef: PolyhedralBoundedSolid | null): string {
        if (solidRef === null) {
            return "null";
        }
        return (
            "{faces=" +
            solidRef.getPolygonsList().size() +
            ", edges=" +
            solidRef.getEdgesList().size() +
            ", vertices=" +
            solidRef.getVerticesList().size() +
            ", bounds=" +
            // Java's `Arrays.toString(double[])`, whose elements go through
            // `String.valueOf(double)`.
            "[" +
            Array.from(solidRef.getMinMax(), (value) => Double.toString(value)).join(", ") +
            "]" +
            "}"
        );
    }

    /**
    Following program [MANT1988].15.1. Java overloads `setOp(a, b, op)`,
    `setOp(a, b, op, withDebug)`, `setOp(a, b, op, withDebug,
    maximizeResultFaces)` and `setOp(a, b, op, withDebug,
    maximizeResultFaces, doStrictValidation)`; the shorter forms enable
    face maximization and strict validation by default.
    *
    * @throws IllegalStateException when `doStrictValidation` is true
    *     and the completed result fails strict validation
    */
    /// BORROW: `inSolidARef`, `inSolidBRef`: operand of the caller, used up: only pieces are left in it; the caller
    /// still owns it
    /// OWN (return): new solid; the caller owns it
    public static setOp(
        inSolidARef: PolyhedralBoundedSolid,
        inSolidBRef: PolyhedralBoundedSolid,
        op: number,
        withDebug = false,
        maximizeResultFaces = true,
        doStrictValidation = true,
    ): PolyhedralBoundedSolid {
        _PolyhedralBoundedSolidSetOperator.lastResultPath = null;
        _PolyhedralBoundedSolidSetOperator.lastConnectInvariantViolations = null;
        _PolyhedralBoundedSolidOperator.setNumericContext(
            PolyhedralBoundedSolidNumericPolicy.forSolids(inSolidARef, inSolidBRef),
        );

        if (withDebug) {
            console.log(
                "= [START OF SETOP REPORT] =================================================================================================================================",
            );
            console.log("Dumping debug log for _PolyhedralBoundedSolidSetOperator.setOp.");
            console.log("The algorithm structure is:");
            console.log("  0. Calculate vertex/face and vertex/vertex crossings.");
            console.log("  1. Classify and split for vertex/face cases.");
            console.log("  2. Classify and split for vertex/vertex cases.");
            console.log("  3. Connect.");
            console.log("  4. Finish.");
        }

        //-----------------------------------------------------------------
        let operandADiagnostics: string;
        let operandBDiagnostics: string;
        let failurePath: string | null = null;
        let i: number;

        operandADiagnostics = _PolyhedralBoundedSolidSetOperator.cardinalitiesAndBounds(inSolidARef);
        operandBDiagnostics = _PolyhedralBoundedSolidSetOperator.cardinalitiesAndBounds(inSolidBRef);

        //-----------------------------------------------------------------
        if (withDebug) {
            _PolyhedralBoundedSolidSetOperator.debugSolid(inSolidARef, "outputA_stage00");
            _PolyhedralBoundedSolidSetOperator.debugSolid(inSolidBRef, "outputB_stage00");
        }

        PolyhedralBoundedSolidTopologyEditing.compactIds(inSolidARef);
        PolyhedralBoundedSolidTopologyEditing.compactIds(inSolidBRef);
        PolyhedralBoundedSolidTopologyEditing.maximizeFaces(inSolidARef);
        PolyhedralBoundedSolidTopologyEditing.maximizeFaces(inSolidBRef);
        PolyhedralBoundedSolidTopologyEditing.compactIds(inSolidARef);
        PolyhedralBoundedSolidTopologyEditing.compactIds(inSolidBRef);
        // Operand preparation, on the copies this operation owns: edges
        // shorter than the tolerance are collapsed, so that generate does
        // not meet two vertices at one point. Validation, below, only
        // reads (plan-stage11 Phase C).
        _PolyhedralBoundedSolidSetOperator.weldCoincidentVerticesOfOperand(inSolidARef, "A");
        _PolyhedralBoundedSolidSetOperator.weldCoincidentVerticesOfOperand(inSolidBRef, "B");
        // Faces of B inside the tolerance band of a parallel face of A are
        // put on its plane, so that every stage below takes the same
        // decision about them (see the aligner).
        let alignment = _PolyhedralBoundedSolidSetOperandAligner.align(inSolidARef, inSolidBRef);
        if (alignment !== null) {
            _SetOperationTrace.tracePipelineSummary(
                "setOp operand B moved by " + alignment + " to align faces inside the tolerance band",
            );
        }
        let booleanInputMsg: StringBuilder = new StringBuilder();
        let validInputs = PolyhedralBoundedSolidValidationEngine.validateBooleanInputs(
            inSolidARef,
            inSolidBRef,
            booleanInputMsg,
        );
        if (!validInputs) {
            throw new InvalidOperandException("Boolean operands are not valid solids:\n" + booleanInputMsg);
        }
        if (booleanInputMsg.length() > 0) {
            Logger.reportMessage(null, VSDK.DEBUG, "setOp", "Boolean input pre-processing:\n" + booleanInputMsg);
        }
        PolyhedralBoundedSolidTopologyEditing.compactIds(inSolidARef);
        PolyhedralBoundedSolidTopologyEditing.compactIds(inSolidBRef);
        _PolyhedralBoundedSolidSetOperator.updmaxnames(inSolidBRef, inSolidARef);
        if (withDebug) {
            _PolyhedralBoundedSolidSetOperator.debugSolid(inSolidARef, "outputA_stage01");
            _PolyhedralBoundedSolidSetOperator.debugSolid(inSolidBRef, "outputB_stage01");
        }

        // Generate and classify edit the operands (vertices on edges and
        // faces, null edges), so there is a copy of them for what needs
        // them as they are now.
        /// OWN: copy of an operand before any change; released at the end of this function
        let untouchedA: PolyhedralBoundedSolid = PolyhedralBoundedSolidStructuralCopy.copy(inSolidARef);
        /// OWN: copy of an operand before any change; released at the end of this function
        let untouchedB: PolyhedralBoundedSolid = PolyhedralBoundedSolidStructuralCopy.copy(inSolidBRef);

        // When the operands are almost, but not quite, in contact over some
        // area, a part of its corners can be inside the reach and the rest
        // outside, and no intersection curve agrees with that. Such a
        // contact is settled with a shorter reach.
        let failure: PolyhedralBoundedSolidOperationException | null = null;
        for (i = 0; i < _PolyhedralBoundedSolidSetOperator.REACH_FACTORS.length; i++) {
            try {
                return _PolyhedralBoundedSolidSetOperator.runPipeline(
                    i === 0 ? inSolidARef : PolyhedralBoundedSolidStructuralCopy.copy(untouchedA),
                    i === 0 ? inSolidBRef : PolyhedralBoundedSolidStructuralCopy.copy(untouchedB),
                    untouchedA,
                    untouchedB,
                    op,
                    _PolyhedralBoundedSolidSetOperator.REACH_FACTORS[i]!,
                    operandADiagnostics,
                    operandBDiagnostics,
                    withDebug,
                    maximizeResultFaces,
                    doStrictValidation,
                );
            } catch (e) {
                if (!(e instanceof PolyhedralBoundedSolidOperationException)) {
                    throw e;
                }
                _SetOperationTrace.tracePipelineSummary(
                    "setOp failed with the reach factor " +
                        Double.toString(_PolyhedralBoundedSolidSetOperator.REACH_FACTORS[i]!) +
                        ": " +
                        e.getMessage(),
                );
                if (failure === null) {
                    failure = e;
                    failurePath = _PolyhedralBoundedSolidSetOperator.lastResultPath;
                }
            }
        }
        _PolyhedralBoundedSolidSetOperator.lastResultPath = failurePath;
        throw failure!;
    }

    /** One attempt, with one reach. It uses up the two operands. */
    /// BORROW: `inSolidARef`, `inSolidBRef`: operand of the caller, used up: only pieces are left in it; the caller
    /// still owns it
    /// BORROW: `untouchedARef`, `untouchedBRef`: untouched copy owned by `setOp`; valid during the call
    /// OWN (return): new solid; the caller owns it
    private static runPipeline(
        inSolidARef: PolyhedralBoundedSolid,
        inSolidBRef: PolyhedralBoundedSolid,
        untouchedARef: PolyhedralBoundedSolid,
        untouchedBRef: PolyhedralBoundedSolid,
        op: number,
        reachFactor: number,
        operandADiagnostics: string,
        operandBDiagnostics: string,
        withDebug: boolean,
        maximizeResultFaces: boolean,
        doStrictValidation: boolean,
    ): PolyhedralBoundedSolid {
        /// OWN: new solid; returned to the caller
        let res: PolyhedralBoundedSolid = new PolyhedralBoundedSolid();
        let resultPath = "normal-pipeline";
        let ctx: _SetOperationContext = new _SetOperationContext(reachFactor);

        ctx.setSonea(new ArrayList<_PolyhedralBoundedSolidEdge>());
        ctx.setSoneb(new ArrayList<_PolyhedralBoundedSolidEdge>());
        _PolyhedralBoundedSolidOperator.setIdNamespace(
            new _PolyhedralBoundedSolidIdNamespace(inSolidARef, inSolidBRef),
        );
        _PolyhedralBoundedSolidOperator.setNumericContext(
            PolyhedralBoundedSolidNumericPolicy.forSolids(inSolidARef, inSolidBRef),
        );

        _PolyhedralBoundedSolidSetOperator.lastResultPath = resultPath;
        _PolyhedralBoundedSolidSetOperator.setOpGenerate(ctx, inSolidARef, inSolidBRef);

        if (withDebug) {
            _PolyhedralBoundedSolidSetOperator.debugSolid(inSolidARef, "outputA_stage02");
            _PolyhedralBoundedSolidSetOperator.debugSolid(inSolidBRef, "outputB_stage02");
        }

        // Big phases 1 and 2 ([MANT1988] Sec. 15.5 and 15.6)
        try {
            _PolyhedralBoundedSolidSetNeighborhoodClassifier.classify(op, inSolidARef, inSolidBRef, ctx);
        } catch (e) {
            if (!(e instanceof NonManifoldBooleanResultException)) {
                throw e;
            }
            _PolyhedralBoundedSolidSetOperator.lastResultPath =
                _PolyhedralBoundedSolidSetOperator.REJECTED_NON_MANIFOLD_PATH;
            throw e;
        }

        if (withDebug) {
            _PolyhedralBoundedSolidSetOperator.debugSolid(inSolidARef, "outputA_stage03");
            _PolyhedralBoundedSolidSetOperator.debugSolid(inSolidBRef, "outputB_stage03");
        }

        // [MANT1988] Sec. 15.4: without null edges the surfaces do not cross
        // and there is nothing to connect. The result has whole shells of
        // the operands, or none.
        if (ctx.getSonea()!.isEmpty()) {
            _PolyhedralBoundedSolidSetOperator.lastResultPath = "no-intersection-after-classify";
            _PolyhedralBoundedSolidSetFinisher.finishWithoutCurve(
                PolyhedralBoundedSolidStructuralCopy.copy(untouchedARef),
                PolyhedralBoundedSolidStructuralCopy.copy(untouchedBRef),
                res,
                op,
            );
            if (op === _PolyhedralBoundedSolidOperator.INTERSECTION && res.getPolygonsList().size() === 0) {
                _PolyhedralBoundedSolidSetNonIntersectingClassifier.appendContactLaminae(
                    untouchedARef,
                    untouchedBRef,
                    res,
                );
            }
            return _PolyhedralBoundedSolidSetOperator.completeSetOpResult(
                res,
                operandADiagnostics,
                operandBDiagnostics,
                op,
                "no-intersection-after-classify",
                maximizeResultFaces,
                doStrictValidation,
            );
        }

        // Big phase 3 ([MANT1988] Sec. 15.7)
        _PolyhedralBoundedSolidSetNullEdgesConnector.connect(ctx);
        _PolyhedralBoundedSolidSetOperator.lastConnectInvariantViolations =
            _PolyhedralBoundedSolidSetOperator.checkConnectInvariant(inSolidARef, inSolidBRef, ctx);

        if (withDebug) {
            _PolyhedralBoundedSolidSetOperator.debugSolid(inSolidARef, "outputA_stage05");
            _PolyhedralBoundedSolidSetOperator.debugSolid(inSolidBRef, "outputB_stage05");
        }

        // [MANT1988] Sec. 15.8: finish builds the result from the null
        // faces. Every answer comes from this pipeline; there is no
        // shape-specific fallback behind it.
        _PolyhedralBoundedSolidSetFinisher.finish(inSolidARef, inSolidBRef, untouchedARef, untouchedBRef, res, op, ctx);

        if (withDebug) {
            _PolyhedralBoundedSolidSetOperator.debugSolid(inSolidARef, "outputA_stage06");
            _PolyhedralBoundedSolidSetOperator.debugSolid(inSolidBRef, "outputB_stage06");
            _PolyhedralBoundedSolidSetOperator.debugSolid(res, "outputR_stage06");
        }

        res = _PolyhedralBoundedSolidSetOperator.completeSetOpResult(
            res,
            operandADiagnostics,
            operandBDiagnostics,
            op,
            resultPath,
            maximizeResultFaces,
            doStrictValidation,
        );

        if (withDebug) {
            _PolyhedralBoundedSolidSetOperator.debugSolid(res, "outputR_stage07");
        }

        if (withDebug) {
            console.log(
                "= [END OF SETOP REPORT] ===================================================================================================================================",
            );
        }

        return res;
    }
}

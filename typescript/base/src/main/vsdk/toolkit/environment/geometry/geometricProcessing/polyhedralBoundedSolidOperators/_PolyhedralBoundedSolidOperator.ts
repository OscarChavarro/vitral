//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

// VitralSDK classes
import { Boolean as JavaBoolean } from "../../../../../../java/lang/Boolean.js";
import { Double } from "../../../../../../java/lang/Double.js";
import type { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import type { InfinitePlane } from "../../surface/InfinitePlane.js";
import type { CircularArrayList } from "../../../../common/dataStructures/CircularArrayList.js";
import { PolyhedralBoundedSolidStatistics } from "../../../../mathCore/statistics/PolyhedralBoundedSolidStatistics.js";
import { VSDK } from "../../../../common/VSDK.js";
import type { PolyhedralBoundedSolid } from "../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import {
    PolyhedralBoundedSolidNumericPolicy,
    type ToleranceContext,
} from "../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.js";
import type { _PolyhedralBoundedSolidFace } from "../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.js";
import type { _PolyhedralBoundedSolidLoop } from "../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.js";
import type { _PolyhedralBoundedSolidEdge } from "../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.js";
import type { _PolyhedralBoundedSolidHalfEdge } from "../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.js";
import type { _PolyhedralBoundedSolidVertex } from "../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.js";
import { PolyhedralBoundedSolidEulerOperators } from "../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.js";
import { ProcessingElement } from "../../../../processing/ProcessingElement.js";
import type { _PolyhedralBoundedSolidIdNamespace } from "./fallbacks/_PolyhedralBoundedSolidIdNamespace.js";

/**
Shared low-level services for B-Rep operators. This class is not intended to
be used directly; it provides common behavior for slicing and boolean
operators.
*/
export class _PolyhedralBoundedSolidOperator extends ProcessingElement {
    // Java initializes these from `PolyhedralBoundedSolidModeler.UNION`,
    // `INTERSECTION` and `SUBTRACT` (1, 2 and 3). The literal values avoid a
    // module initialization cycle, since the modeler imports the splitter
    // subclass of this class.
    public static readonly UNION = 1;
    public static readonly INTERSECTION = 2;
    public static readonly SUBTRACT = 3;
    public static readonly DIFFERENCE = _PolyhedralBoundedSolidOperator.SUBTRACT;

    protected static numericContext: ToleranceContext = PolyhedralBoundedSolidNumericPolicy.defaultContext();

    /// BORROW: `contextRef`: kept in attribute `numericContext` until the next call
    protected static setNumericContext(contextRef: ToleranceContext | null): void {
        if (contextRef === null) {
            _PolyhedralBoundedSolidOperator.numericContext = PolyhedralBoundedSolidNumericPolicy.defaultContext();
        } else {
            _PolyhedralBoundedSolidOperator.numericContext = contextRef;
        }
    }

    /// BORROW: namespace of the latest set operation, or null before the first one; held only here, until the next one
    /// replaces it
    protected static idNamespaceRef: _PolyhedralBoundedSolidIdNamespace | null = null;

    /// BORROW: `nsRef`: kept in attribute `idNamespaceRef`
    protected static setIdNamespace(nsRef: _PolyhedralBoundedSolidIdNamespace | null): void {
        _PolyhedralBoundedSolidOperator.idNamespaceRef = nsRef;
    }

    /// BORROW: `eRef`: valid during the call
    private static searchForEdge(
        l: CircularArrayList<_PolyhedralBoundedSolidEdge>,
        eRef: _PolyhedralBoundedSolidEdge | null,
    ): boolean {
        let i: number;

        for (i = 0; i < l.size(); i++) {
            if (l.get(i) === eRef) return true;
        }
        return false;
    }

    /// BORROW: `vRef`: valid during the call
    private static searchForVertex(
        l: CircularArrayList<_PolyhedralBoundedSolidVertex>,
        vRef: _PolyhedralBoundedSolidVertex,
    ): boolean {
        let i: number;

        for (i = 0; i < l.size(); i++) {
            if (l.get(i) === vRef) return true;
        }
        return false;
    }

    /**
    Following section [MANT1988].14.7.1 and program [MANT1988].14.8.
    */
    /// BORROW: `h1Ref`, `h2Ref`: valid during the call
    protected static neighbor(h1Ref: _PolyhedralBoundedSolidHalfEdge, h2Ref: _PolyhedralBoundedSolidHalfEdge): boolean {
        return (
            h1Ref.getParentLoop().getParentFace() === h2Ref.getParentLoop().getParentFace() &&
            ((h1Ref === h1Ref.getParentEdge()!.getRightHalf() && h2Ref === h2Ref.getParentEdge()!.getLeftHalf()) ||
                (h1Ref === h1Ref.getParentEdge()!.getLeftHalf() && h2Ref === h2Ref.getParentEdge()!.getRightHalf()))
        );
    }

    /**
    This is the answer to problem [MANT1988].14.2.

    \todo  Check for consistency of `emanatingHalfEdge` pointers for vertices.
    */
    /// BORROW: `sRef`: valid during the call
    protected static cleanup(sRef: PolyhedralBoundedSolid): void {
        let i: number;
        let j: number;
        /// BORROW: result of `CircularArrayList.get`; valid in this function
        let fRef: _PolyhedralBoundedSolidFace;
        /// BORROW: result of `CircularArrayList.get`; valid in this function
        let lRef: _PolyhedralBoundedSolidLoop;
        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`, result of
        /// `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
        let heRef: _PolyhedralBoundedSolidHalfEdge;

        for (i = 0; i < sRef.getPolygonsList().size(); i++) {
            fRef = sRef.getPolygonsList().get(i)!;
            for (j = 0; j < fRef.getBoundariesList().size(); j++) {
                lRef = fRef.getBoundariesList().get(j)!;
                heRef = lRef.getBoundaryStartHalfEdge()!;
                do {
                    //
                    if (!_PolyhedralBoundedSolidOperator.searchForEdge(sRef.getEdgesList(), heRef.getParentEdge())) {
                        sRef.getEdgesList().add(heRef.getParentEdge()!);
                    }
                    if (
                        !_PolyhedralBoundedSolidOperator.searchForVertex(
                            sRef.getVerticesList(),
                            heRef.getStartingVertex(),
                        )
                    ) {
                        sRef.getVerticesList().add(heRef.getStartingVertex());
                        heRef.getStartingVertex().setEmanatingHalfEdge(heRef);
                    }
                    //
                    heRef = heRef.next()!;
                } while (heRef !== lRef.getBoundaryStartHalfEdge());
            }
        }
    }

    /**
    Following section [MANT1988].14.8. and program [MANT1988].14.12.
    */
    /// ARENA: `fRef`: face moved to `sRef`, which owns it from then on
    /// BORROW: `sRef`: solid of the caller that receives the faces and will own them
    protected static movefac(fRef: _PolyhedralBoundedSolidFace, sRef: PolyhedralBoundedSolid): void {
        /// BORROW: result of `CircularArrayList.get`; valid in this function
        let lRef: _PolyhedralBoundedSolidLoop;
        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`, result of
        /// `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
        let heRef: _PolyhedralBoundedSolidHalfEdge;
        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getParentFace`; valid in this function
        let f2Ref: _PolyhedralBoundedSolidFace;
        let i: number;

        if (!_PolyhedralBoundedSolidOperator.canMoveFace(fRef)) {
            return;
        }

        fRef.getParentSolid().getPolygonsList().locateWindowAtElem(fRef);
        fRef.getParentSolid().getPolygonsList().removeElemAtWindow();
        sRef.getPolygonsList().add(fRef);
        fRef.setParentSolid(sRef);

        for (i = 0; i < fRef.getBoundariesList().size(); i++) {
            lRef = fRef.getBoundariesList().get(i)!;
            heRef = lRef.getBoundaryStartHalfEdge()!;
            do {
                /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.mirrorHalfEdge`; valid in this function
                const mirrorRef = heRef.mirrorHalfEdge();
                if (
                    mirrorRef === null ||
                    mirrorRef.getParentLoop() === null ||
                    mirrorRef.getParentLoop().getParentFace() === null
                ) {
                    heRef = heRef.next()!;
                    continue;
                }
                f2Ref = mirrorRef.getParentLoop().getParentFace();
                if (f2Ref.getParentSolid() !== sRef && _PolyhedralBoundedSolidOperator.canMoveFace(f2Ref)) {
                    _PolyhedralBoundedSolidOperator.movefac(f2Ref, sRef);
                }
                heRef = heRef.next()!;
            } while (heRef !== lRef.getBoundaryStartHalfEdge());
        }
    }

    /// BORROW: `fRef`: valid during the call
    private static canMoveFace(fRef: _PolyhedralBoundedSolidFace | null): boolean {
        let i: number;

        if (fRef === null || fRef.getBoundariesList() === null) {
            return false;
        }
        for (i = 0; i < fRef.getBoundariesList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const lRef = fRef.getBoundariesList().get(i);
            /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
            let heRef: _PolyhedralBoundedSolidHalfEdge | null;
            let guard: number;

            if (lRef === null || lRef.getBoundaryStartHalfEdge() === null || lRef.getHalfEdgesList() === null) {
                return false;
            }
            /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this function
            const startRef = lRef.getBoundaryStartHalfEdge()!;
            heRef = startRef;
            guard = 0;
            do {
                if (
                    heRef === null ||
                    heRef.getParentEdge() === null ||
                    heRef.getParentLoop() === null ||
                    heRef.getStartingVertex() === null ||
                    heRef.mirrorHalfEdge() === null ||
                    heRef.next() === null
                ) {
                    return false;
                }
                heRef = heRef.next();
                guard++;
            } while (heRef !== startRef && guard <= lRef.getHalfEdgesList().size() + 1);
            if (heRef !== startRef) {
                return false;
            }
        }
        return true;
    }

    /**
    Moves those rings of `f1Ref` that do not lie within its outer loop to
    `f2Ref`.
    This procedure is used on the splitter and set operator algorithms to
    ensure that after a face has been divided by a MEF, all loops will end up
    in the correct halves.
    This is an answer to problem [MANT1988].13.5. Its use in the context of
    the splitter algorithm is briefly described on section [MANT1988].14.7.2.
    */
    /// ARENA: `f1Ref`, `f2Ref`: face of the solid's `polygonsList`; released with the solid
    private static laringmv(f1Ref: _PolyhedralBoundedSolidFace, f2Ref: _PolyhedralBoundedSolidFace): void;
    /**
    As {@link #laringmv(_PolyhedralBoundedSolidFace, _PolyhedralBoundedSolidFace)}
    but never moves `keepRef`. `join` passes the remainder of an inner ring it
    has just divided: that remainder is the hole the section polygon leaves
    in `f1Ref`, while the divided-off part became the outer loop of `f2Ref` (the
    disk). Both coincide geometrically, so no containment test can tell them
    apart; topology does (Fable5.2Analysis.md defect B-01).
    */
    /// ARENA: `f1Ref`, `f2Ref`: face of the solid's `polygonsList`; released with the solid
    /// BORROW: `keepRef`: valid during the call
    private static laringmv(
        f1Ref: _PolyhedralBoundedSolidFace,
        f2Ref: _PolyhedralBoundedSolidFace,
        keepRef: _PolyhedralBoundedSolidLoop | null,
    ): void;
    private static laringmv(
        f1Ref: _PolyhedralBoundedSolidFace,
        f2Ref: _PolyhedralBoundedSolidFace,
        keepRef: _PolyhedralBoundedSolidLoop | null = null,
    ): void {
        /// BORROW: result of `CircularArrayList.get`; valid in this function
        let lRef: _PolyhedralBoundedSolidLoop;
        let i: number;

        // [MANT1988].13.5 moves the rings that are not inside the outer loop
        // of `f1Ref`. A ring clearly inside `f1Ref` only (_RingSideTest) stays;
        // every other ring follows the legacy rule and moves to `f2Ref`. A
        // containment test for every ring was tried (mythosPlan Phase 3) and
        // regressed reference flows: mid-connect loops are not simple
        // regions and pending strut rings usually sit on the dividing chord,
        // so only unambiguous geometry overrides the legacy rule.
        const sides = new _RingSideTest(f1Ref, f2Ref);
        for (i = 1; i < f1Ref.getBoundariesList().size(); i++) {
            lRef = f1Ref.getBoundariesList().get(i)!;
            if (lRef === keepRef) {
                continue;
            }
            if (JavaBoolean.getBoolean("vsdk.setop.tracePipelineSummary")) {
                _PolyhedralBoundedSolidOperator.traceRingMoveShadowDecision(
                    f1Ref,
                    f2Ref,
                    lRef,
                    "laringmv MOVE wouldMove=" +
                        _PolyhedralBoundedSolidOperator.ringBelongsToOtherHalf(f1Ref, f2Ref, lRef),
                );
            }
            if (sides.side(lRef) === 1) {
                continue;
            }
            if (PolyhedralBoundedSolidEulerOperators.lringmv(f1Ref.getParentSolid(), lRef, f2Ref, false)) {
                i--;
            }
        }
    }

    /**
    Decides on which side of a face division a pending ring belongs
    ([MANT1988].13.5, completed): after a {@code lmef} divides a face into
    `f1Ref` (keeping the old outer loop side) and `f2Ref`, a ring belongs to the
    half whose region geometrically contains its representative point.
    Containment is evaluated by 2D parity against each half's outer loop on
    the dominant projection plane. The three observed regimes (mythosPlan
    Phase 3 shadow study):
    <ul>
    <li>Chord division (regions disjoint): exactly one parity test is true
        — the ring follows it. This keeps cusp-region strut rings with
        their junction partners instead of stranding them.</li>
    <li>Interior closed curve (one region nested in the other): both tests
        are true for rings in the nested region; the nested half wins
        (decided by testing one vertex of f2's outer loop against f1's).</li>
    <li>Ring on the dividing boundary (zero clearance: the common
        single-chord pending strut): both tests are unreliable/false —
        the legacy behavior (move to `f2Ref`) is preserved.</li>
    </ul>
    @param f1Ref face that kept the original outer loop side
    @param f2Ref face created by the division
    @param lRef pending ring currently parented by {@code f1}
    @return true when the ring must move to {@code f2}
    */
    /// BORROW: `f1Ref`, `f2Ref`, `lRef`: valid during the call
    private static ringBelongsToOtherHalf(
        f1Ref: _PolyhedralBoundedSolidFace | null,
        f2Ref: _PolyhedralBoundedSolidFace | null,
        lRef: _PolyhedralBoundedSolidLoop | null,
    ): boolean {
        if (
            f1Ref === null ||
            f2Ref === null ||
            lRef === null ||
            lRef.getBoundaryStartHalfEdge() === null ||
            lRef.getBoundaryStartHalfEdge()!.getStartingVertex() === null
        ) {
            return true;
        }
        const point = lRef.getBoundaryStartHalfEdge()!.getStartingVertex().getPosition();
        const insideF1 = _PolyhedralBoundedSolidOperator.outerLoopParityContains(f1Ref, point);
        const insideF2 = _PolyhedralBoundedSolidOperator.outerLoopParityContains(f2Ref, point);
        if (insideF1 === null || insideF2 === null) {
            return true;
        }
        if (insideF1 !== insideF2) {
            return insideF2;
        }
        if (insideF1) {
            // Nested halves: the ring belongs to the inner region. Decide
            // which outer loop is nested by testing a representative vertex
            // of f2's outer loop against f1's outer loop.
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const f2OuterRef = f2Ref.getBoundariesList().size() > 0 ? f2Ref.getBoundariesList().get(0) : null;
            if (
                f2OuterRef === null ||
                f2OuterRef.getBoundaryStartHalfEdge() === null ||
                f2OuterRef.getBoundaryStartHalfEdge()!.getStartingVertex() === null
            ) {
                return true;
            }
            const f2NestedInF1 = _PolyhedralBoundedSolidOperator.outerLoopParityContains(
                f1Ref,
                f2OuterRef.getBoundaryStartHalfEdge()!.getStartingVertex().getPosition(),
            );
            if (f2NestedInF1 === null) {
                return true;
            }
            return f2NestedInF1;
        }
        // Outside both (on the dividing boundary or degenerate): legacy.
        return true;
    }

    /**
    2D parity (ray crossing) containment of a point against the outer loop
    of a face, on the dominant projection plane of the face normal.
    @param fRef face whose outer loop is tested
    @param point point to classify
    @return TRUE/FALSE parity result, or null when not computable
    */
    /// BORROW: `fRef`: valid during the call
    private static outerLoopParityContains(
        fRef: _PolyhedralBoundedSolidFace | null,
        point: Vector3Dd | null,
    ): boolean | null {
        if (
            fRef === null ||
            point === null ||
            fRef.getBoundariesList().size() === 0 ||
            fRef.getContainingPlane() === null
        ) {
            return null;
        }
        /// BORROW: result of `CircularArrayList.get`; valid in this function
        const outerLoopRef = fRef.getBoundariesList().get(0);
        if (outerLoopRef === null || outerLoopRef.getBoundaryStartHalfEdge() === null) {
            return null;
        }

        const normal = fRef.getContainingPlane()!.getNormal();
        const ax = Math.abs(normal.x());
        const ay = Math.abs(normal.y());
        const az = Math.abs(normal.z());
        let dropAxis: number;
        if (ax >= ay && ax >= az) {
            dropAxis = 0;
        } else if (ay >= ax && ay >= az) {
            dropAxis = 1;
        } else {
            dropAxis = 2;
        }

        const pu = _PolyhedralBoundedSolidOperator.shadowProjectedU(point, dropAxis);
        const pv = _PolyhedralBoundedSolidOperator.shadowProjectedV(point, dropAxis);
        let inside = false;
        let guard = 0;
        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this function
        const startRef = outerLoopRef.getBoundaryStartHalfEdge()!;
        /// BORROW: `startRef`, `nextRef`; valid in this function
        let heRef: _PolyhedralBoundedSolidHalfEdge = startRef;
        do {
            /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
            const nextRef: _PolyhedralBoundedSolidHalfEdge | null = heRef.next();
            if (nextRef === null || heRef.getStartingVertex() === null || nextRef.getStartingVertex() === null) {
                return null;
            }
            const au = _PolyhedralBoundedSolidOperator.shadowProjectedU(
                heRef.getStartingVertex().getPosition(),
                dropAxis,
            );
            const av = _PolyhedralBoundedSolidOperator.shadowProjectedV(
                heRef.getStartingVertex().getPosition(),
                dropAxis,
            );
            const bu = _PolyhedralBoundedSolidOperator.shadowProjectedU(
                nextRef.getStartingVertex().getPosition(),
                dropAxis,
            );
            const bv = _PolyhedralBoundedSolidOperator.shadowProjectedV(
                nextRef.getStartingVertex().getPosition(),
                dropAxis,
            );
            if (av > pv !== bv > pv) {
                const crossingU = ((bu - au) * (pv - av)) / (bv - av) + au;
                if (pu < crossingU) {
                    inside = !inside;
                }
            }
            heRef = nextRef;
            guard++;
        } while (heRef !== startRef && guard < 100000);
        return inside;
    }

    /**
    Diagnostic shadow for the ring redistribution decision (mythosPlan
    Phase 3): computes — without changing behavior — whether the ring's
    representative point lies inside `f1Ref`'s outer loop (2D parity on the
    dominant projection plane) and its clearance from the outer-loop edges,
    then logs one line when the pipeline trace property is set. The legacy
    behavior (move every ring to `f2Ref`) is preserved by the caller; this
    trace exists to map where that behavior is load-bearing versus where it
    mis-parents pending null-edge strut rings (crescent-cusp faces).
    @param f1Ref face whose rings are being redistributed
    @param f2Ref destination face of the legacy unconditional move
    @param lRef ring about to be moved
    */
    /// BORROW: `f1Ref`, `f2Ref`, `lRef`: valid during the call
    private static traceRingMoveShadowDecision(
        f1Ref: _PolyhedralBoundedSolidFace | null,
        f2Ref: _PolyhedralBoundedSolidFace | null,
        lRef: _PolyhedralBoundedSolidLoop | null,
        site: string,
    ): void {
        if (!JavaBoolean.getBoolean("vsdk.setop.tracePipelineSummary")) {
            return;
        }
        if (
            f1Ref === null ||
            f2Ref === null ||
            lRef === null ||
            f1Ref.getBoundariesList().size() === 0 ||
            lRef.getBoundaryStartHalfEdge() === null ||
            lRef.getBoundaryStartHalfEdge()!.getStartingVertex() === null ||
            f1Ref.getContainingPlane() === null
        ) {
            console.log(
                "[LARINGMV] f1=" +
                    (f1Ref === null ? "?" : f1Ref.getId()) +
                    " f2=" +
                    (f2Ref === null ? "?" : f2Ref.getId()) +
                    " ring=untestable site=" +
                    site,
            );
            return;
        }
        /// BORROW: result of `CircularArrayList.get`; valid in this function
        const outerLoopRef = f1Ref.getBoundariesList().get(0)!;
        if (outerLoopRef === lRef || outerLoopRef.getBoundaryStartHalfEdge() === null) {
            console.log("[LARINGMV] f1=" + f1Ref.getId() + " f2=" + f2Ref.getId() + " ring=outer? site=" + site);
            return;
        }

        const normal = f1Ref.getContainingPlane()!.getNormal();
        const ax = Math.abs(normal.x());
        const ay = Math.abs(normal.y());
        const az = Math.abs(normal.z());
        let dropAxis: number;
        if (ax >= ay && ax >= az) {
            dropAxis = 0;
        } else if (ay >= ax && ay >= az) {
            dropAxis = 1;
        } else {
            dropAxis = 2;
        }

        const point = lRef.getBoundaryStartHalfEdge()!.getStartingVertex().getPosition();
        const pu = _PolyhedralBoundedSolidOperator.shadowProjectedU(point, dropAxis);
        const pv = _PolyhedralBoundedSolidOperator.shadowProjectedV(point, dropAxis);

        let inside = false;
        let minClearance = Number.MAX_VALUE;
        let outerSize = 0;
        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this function
        const startRef = outerLoopRef.getBoundaryStartHalfEdge()!;
        /// BORROW: `startRef`, `nextRef`; valid in this function
        let heRef: _PolyhedralBoundedSolidHalfEdge = startRef;
        let walkable = true;
        do {
            /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
            const nextRef: _PolyhedralBoundedSolidHalfEdge | null = heRef.next();
            if (nextRef === null || heRef.getStartingVertex() === null || nextRef.getStartingVertex() === null) {
                walkable = false;
                break;
            }
            const au = _PolyhedralBoundedSolidOperator.shadowProjectedU(
                heRef.getStartingVertex().getPosition(),
                dropAxis,
            );
            const av = _PolyhedralBoundedSolidOperator.shadowProjectedV(
                heRef.getStartingVertex().getPosition(),
                dropAxis,
            );
            const bu = _PolyhedralBoundedSolidOperator.shadowProjectedU(
                nextRef.getStartingVertex().getPosition(),
                dropAxis,
            );
            const bv = _PolyhedralBoundedSolidOperator.shadowProjectedV(
                nextRef.getStartingVertex().getPosition(),
                dropAxis,
            );

            const eu = bu - au;
            const ev = bv - av;
            const lenSq = eu * eu + ev * ev;
            let t = 0.0;
            if (lenSq > 0.0) {
                t = ((pu - au) * eu + (pv - av) * ev) / lenSq;
                if (t < 0.0) {
                    t = 0.0;
                } else if (t > 1.0) {
                    t = 1.0;
                }
            }
            const du = pu - (au + eu * t);
            const dv = pv - (av + ev * t);
            const clearance = Math.sqrt(du * du + dv * dv);
            if (clearance < minClearance) {
                minClearance = clearance;
            }

            if (av > pv !== bv > pv) {
                const crossingU = ((bu - au) * (pv - av)) / (bv - av) + au;
                if (pu < crossingU) {
                    inside = !inside;
                }
            }
            outerSize++;
            heRef = nextRef;
        } while (heRef !== startRef && outerSize < 100000);

        const ringSize = lRef.getHalfEdgesList() === null ? -1 : lRef.getHalfEdgesList().size();
        console.log(
            "[LARINGMV] f1=" +
                f1Ref.getId() +
                " f2=" +
                f2Ref.getId() +
                " ringV=" +
                lRef.getBoundaryStartHalfEdge()!.getStartingVertex().getId() +
                " ringSize=" +
                ringSize +
                " outerSize=" +
                outerSize +
                " walkable=" +
                walkable +
                " inside=" +
                inside +
                " clearance=" +
                minClearance.toFixed(6) +
                " p=" +
                point +
                " site=" +
                site,
        );
    }

    /** @internal Private in Java; read by the nested `_OuterLoopShadow`. */
    public static shadowProjectedU(p: Vector3Dd, dropAxis: number): number {
        if (dropAxis === 0) {
            return p.y();
        }
        return p.x();
    }

    /** @internal Private in Java; read by the nested `_OuterLoopShadow`. */
    public static shadowProjectedV(p: Vector3Dd, dropAxis: number): number {
        if (dropAxis === 1 || dropAxis === 0) {
            return p.z();
        }
        return p.y();
    }

    /**
    After `join` divides an inner ring of `oldfRef` with `lmef`, one of the two
    coincident copies of the section polygon must stay in `oldfRef` as its hole
    and the other must be the outer loop of `newfRef` (the disk). `lmef` puts
    the h1 side in `newfRef` whatever its winding, so when the remainder left in
    `oldfRef` is wound as a disk and `newfRef`'s outer loop is wound as a hole, the
    two loops are exchanged. Returns the loop that is now the hole of `oldfRef`
    (and must not be moved by laringmv), or null when the division does not
    have that shape (Fable5.2Analysis.md defect B-01).
    */
    /// ARENA: `oldfRef`, `newfRef`: face of the solid's `polygonsList`; released with the solid
    /// ARENA: `dividedInnerRingRef`: loop of the `boundariesList` of its face; released with the solid
    private static holeLeftByDividedRing(
        oldfRef: _PolyhedralBoundedSolidFace,
        newfRef: _PolyhedralBoundedSolidFace | null,
        dividedInnerRingRef: _PolyhedralBoundedSolidLoop | null,
    ): _PolyhedralBoundedSolidLoop | null {
        if (
            dividedInnerRingRef === null ||
            newfRef === null ||
            dividedInnerRingRef.getParentFace() !== oldfRef ||
            newfRef.getBoundariesList().size() < 1
        ) {
            return null;
        }
        /// BORROW: result of `CircularArrayList.get`; valid in this function
        const newOuterRef = newfRef.getBoundariesList().get(0)!;
        if (JavaBoolean.getBoolean("vsdk.setop.tracePipelineSummary")) {
            console.log(
                "[RINGDIV] oldf=" +
                    oldfRef.getId() +
                    " newf=" +
                    newfRef.getId() +
                    " remainder=" +
                    dividedInnerRingRef.getHalfEdgesList().size() +
                    " dot=" +
                    Double.toString(_PolyhedralBoundedSolidOperator.windingDot(dividedInnerRingRef, oldfRef)) +
                    " newfLoops=" +
                    newfRef.getBoundariesList().size() +
                    " newOuter=" +
                    newOuterRef.getHalfEdgesList().size() +
                    " dotVsOldf=" +
                    Double.toString(_PolyhedralBoundedSolidOperator.windingDot(newOuterRef, oldfRef)),
            );
        }
        if (_PolyhedralBoundedSolidOperator.isWoundAsHole(dividedInnerRingRef, oldfRef)) {
            return dividedInnerRingRef;
        }
        // Both copies are measured against oldf's normal: newf's own plane
        // follows whatever winding its outer loop got, so it cannot tell.
        if (
            newfRef.getBoundariesList().size() !== 1 ||
            !_PolyhedralBoundedSolidOperator.isWoundAsHole(newOuterRef, oldfRef) ||
            !_PolyhedralBoundedSolidOperator.isWoundAsDisk(dividedInnerRingRef, oldfRef)
        ) {
            return null;
        }
        /// BORROW: result of `_PolyhedralBoundedSolidFace.getParentSolid`; valid in this function
        const sRef = oldfRef.getParentSolid();
        // newf keeps one loop only while the exchange happens: first move the
        // disk in as outer loop, then send the hole piece to oldf.
        if (!PolyhedralBoundedSolidEulerOperators.lringmv(sRef, dividedInnerRingRef, newfRef, true)) {
            return null;
        }
        if (!PolyhedralBoundedSolidEulerOperators.lringmv(sRef, newOuterRef, oldfRef, false)) {
            return null;
        }
        return newOuterRef;
    }

    /// BORROW: `loopRef`, `faceRef`: valid during the call
    private static isWoundAsDisk(loopRef: _PolyhedralBoundedSolidLoop, faceRef: _PolyhedralBoundedSolidFace): boolean {
        return _PolyhedralBoundedSolidOperator.windingDot(loopRef, faceRef) > VSDK.EPSILON * VSDK.EPSILON;
    }

    /**
    True when `loopRef` is a loop of `faceRef` whose winding (Newell normal) is
    opposite to the face normal, i.e. it is wound as a hole. A loop with no
    measurable area answers false.
    */
    /// BORROW: `loopRef`, `faceRef`: valid during the call
    private static isWoundAsHole(loopRef: _PolyhedralBoundedSolidLoop, faceRef: _PolyhedralBoundedSolidFace): boolean {
        return _PolyhedralBoundedSolidOperator.windingDot(loopRef, faceRef) < -VSDK.EPSILON * VSDK.EPSILON;
    }

    /** Newell normal of `loopRef` dotted with `faceRef`'s normal (0 if unknown). */
    /// BORROW: `loopRef`, `faceRef`: valid during the call
    private static windingDot(
        loopRef: _PolyhedralBoundedSolidLoop | null,
        faceRef: _PolyhedralBoundedSolidFace | null,
    ): number {
        if (
            loopRef === null ||
            faceRef === null ||
            faceRef.getContainingPlane() === null ||
            loopRef.getHalfEdgesList().size() < 3
        ) {
            return 0.0;
        }
        let nx = 0.0;
        let ny = 0.0;
        let nz = 0.0;
        let i: number;
        const n = loopRef.getHalfEdgesList().size();
        for (i = 0; i < n; i++) {
            const a = loopRef.getHalfEdgesList().get(i)!.getStartingVertex().getPosition();
            const b = loopRef
                .getHalfEdgesList()
                .get((i + 1) % n)!
                .getStartingVertex()
                .getPosition();
            nx += (a.y() - b.y()) * (a.z() + b.z());
            ny += (a.z() - b.z()) * (a.x() + b.x());
            nz += (a.x() - b.x()) * (a.y() + b.y());
        }
        const normal = faceRef.getContainingPlane()!.getNormal();
        return nx * normal.x() + ny * normal.y() + nz * normal.z();
    }

    /**
    Following section [MANT1988].14.7.2. and program [MANT1988].14.10.
    */
    /// ARENA: `h1Ref`, `h2Ref`: half-edge of the `halfEdgesList` of its loop; released with the solid
    protected static join(
        h1Ref: _PolyhedralBoundedSolidHalfEdge,
        h2Ref: _PolyhedralBoundedSolidHalfEdge,
        withDebug: boolean,
    ): void {
        PolyhedralBoundedSolidStatistics.recordJoinCall();
        /// ARENA: new face of the solid's `polygonsList`; released with the solid
        let newfRef: _PolyhedralBoundedSolidFace | null;

        if (withDebug) {
            console.log("       -> JOIN:");
            console.log("          . H1: " + h1Ref);
            console.log("          . H2: " + h2Ref);
        }

        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getParentFace`; valid in this function
        const oldfRef = h1Ref.getParentLoop().getParentFace();
        newfRef = null;
        /// BORROW: result of `_PolyhedralBoundedSolidFace.getParentSolid`; valid in this function
        const sRef = oldfRef.getParentSolid();
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getParentLoop`; valid in this function
        let dividedInnerRingRef: _PolyhedralBoundedSolidLoop | null = null;
        if (h1Ref.getParentLoop() === h2Ref.getParentLoop()) {
            if (
                oldfRef.getBoundariesList().size() > 1 &&
                oldfRef.getBoundariesList().get(0) !== h1Ref.getParentLoop()
            ) {
                dividedInnerRingRef = h1Ref.getParentLoop();
            }
            if (h1Ref.previous()!.previous() !== h2Ref) {
                const fid1 =
                    _PolyhedralBoundedSolidOperator.idNamespaceRef !== null
                        ? _PolyhedralBoundedSolidOperator.idNamespaceRef.nextFaceId(sRef)
                        : sRef.getMaxFaceId() + 1;
                newfRef = PolyhedralBoundedSolidEulerOperators.lmef(sRef, h1Ref, h2Ref.next(), fid1);
                if (withDebug) {
                    //h1.next().parentEdge.debugColor = new ColorRgb(1, 0, 0);
                }
            }
        } else {
            PolyhedralBoundedSolidEulerOperators.lmekr(sRef, h1Ref, h2Ref.next()!);
            if (withDebug) {
                //h1.next().parentEdge.debugColor = new ColorRgb(0, 1, 0);
            }
        }

        if (h1Ref.next()!.next() !== h2Ref) {
            const fid2 =
                _PolyhedralBoundedSolidOperator.idNamespaceRef !== null
                    ? _PolyhedralBoundedSolidOperator.idNamespaceRef.nextFaceId(sRef)
                    : sRef.getMaxFaceId() + 1;
            // The second division used to leave every ring in the face it
            // splits. That stranded strut rings far from their junction
            // partners, which the connector then had to rescue (pending item
            // 3 of Fable5.2Analysis.md). Moving every ring regressed
            // MOON_BLOCK; moving only rings that clearly lie in the new half
            // (below) removed every rescue of the reference corpus and the
            // box fuzz.
            /// BORROW: result of `_PolyhedralBoundedSolidLoop.getParentFace`; valid in this function
            const splitFace2Ref = h2Ref.getParentLoop().getParentFace();
            /// ARENA: new face of the solid's `polygonsList`; released with the solid
            const newFace2Ref = PolyhedralBoundedSolidEulerOperators.lmef(sRef, h2Ref, h1Ref.next(), fid2);
            if (withDebug) {
                //h2.next().parentEdge.debugColor = new ColorRgb(0, 0, 1);
            }
            if (
                JavaBoolean.getBoolean("vsdk.setop.tracePipelineSummary") &&
                splitFace2Ref !== null &&
                splitFace2Ref.getBoundariesList().size() >= 2
            ) {
                let shadowI: number;
                for (shadowI = 1; shadowI < splitFace2Ref.getBoundariesList().size(); shadowI++) {
                    _PolyhedralBoundedSolidOperator.traceRingMoveShadowDecision(
                        splitFace2Ref,
                        newFace2Ref,
                        splitFace2Ref.getBoundariesList().get(shadowI),
                        "lmef2 KEEP wouldMove=" +
                            _PolyhedralBoundedSolidOperator.ringBelongsToOtherHalf(
                                splitFace2Ref,
                                newFace2Ref,
                                splitFace2Ref.getBoundariesList().get(shadowI),
                            ),
                    );
                }
            }
            // Rings of the face divided by the second lmef that clearly lie
            // in the new half follow it ([MANT1988].13.5).
            if (splitFace2Ref !== null && newFace2Ref !== null) {
                let k: number;
                const sides = new _RingSideTest(splitFace2Ref, newFace2Ref);
                for (k = 1; k < splitFace2Ref.getBoundariesList().size(); k++) {
                    /// BORROW: result of `CircularArrayList.get`; valid in this function
                    const ringRef = splitFace2Ref.getBoundariesList().get(k)!;
                    if (
                        sides.side(ringRef) === 2 &&
                        PolyhedralBoundedSolidEulerOperators.lringmv(sRef, ringRef, newFace2Ref, false)
                    ) {
                        k--;
                    }
                }
            }
            if (newfRef !== null && oldfRef.getBoundariesList().size() >= 2) {
                // Rings are redistributed on both solids and for every
                // operation. Connect used to skip this on solid A unless
                // the operation was an intersection; the rings that then
                // stayed in the wrong half were what the ring rescue of
                // connect moved back later, and a hole already cut by
                // another curve was never moved back (plan-stage11 Phase
                // F).
                _PolyhedralBoundedSolidOperator.laringmv(
                    oldfRef,
                    newfRef,
                    _PolyhedralBoundedSolidOperator.holeLeftByDividedRing(oldfRef, newfRef, dividedInnerRingRef),
                );
            }
        }
    }
}

/**
The outer loop of a face as {@link _RingSideTest} needs it: its
vertices in order and the coordinate dropped to project it. Built once
per face, so that testing many rings against the same division walks
the loop and computes the plane once (performance.md P-04). The answers
    are those of {@link #outerLoopParityContains}, and the distance from a
    point to the outer loop (3D segments).
*/
class _OuterLoopShadow {
    /** False when the loop has no start half-edge or is not closed. */
    private readonly walkable: boolean;
    /** False when the face has no plane. */
    private readonly planar: boolean;
    private readonly dropAxis: number;
    /// OWN: part of this object; released with it
    private readonly points: Vector3Dd[];
    /// OWN: part of this object; released with it
    private readonly u: number[];
    /// OWN: part of this object; released with it
    private readonly v: number[];

    /// BORROW: `fRef`: valid during the call
    public constructor(fRef: _PolyhedralBoundedSolidFace) {
        const found: Vector3Dd[] = [];
        /// BORROW: result of `CircularArrayList.get`; valid in this function
        const outerRef = fRef.getBoundariesList().get(0);
        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this function
        const startRef = outerRef === null ? null : outerRef.getBoundaryStartHalfEdge();
        /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
        let heRef = startRef;
        let closed = startRef !== null;
        let guard = 0;

        while (closed) {
            if (heRef!.getStartingVertex() === null) {
                closed = false;
                break;
            }
            found.push(heRef!.getStartingVertex().getPosition());
            heRef = heRef!.next();
            guard++;
            if (heRef === null) {
                closed = false;
            } else if (heRef === startRef || guard >= 100000) {
                break;
            }
        }
        this.walkable = closed;
        this.points = found.slice();
        /// OWN: released at the end of this function
        const plane: InfinitePlane | null = fRef.getContainingPlane();
        this.planar = plane !== null;
        let axis = 2;
        if (this.planar) {
            const normal = plane!.getNormal();
            const ax = Math.abs(normal.x());
            const ay = Math.abs(normal.y());
            const az = Math.abs(normal.z());
            if (ax >= ay && ax >= az) {
                axis = 0;
            } else if (ay >= ax && ay >= az) {
                axis = 1;
            }
        }
        this.dropAxis = axis;
        this.u = new Array<number>(this.points.length).fill(0.0);
        this.v = new Array<number>(this.points.length).fill(0.0);
        for (guard = 0; guard < this.points.length; guard++) {
            this.u[guard] = _PolyhedralBoundedSolidOperator.shadowProjectedU(this.points[guard]!, this.dropAxis);
            this.v[guard] = _PolyhedralBoundedSolidOperator.shadowProjectedV(this.points[guard]!, this.dropAxis);
        }
    }

    /**
    Distance from `point` to the outer loop (3D segments), on plain
    numbers: no vector is allocated per segment.
    */
    public clearance(point: Vector3Dd): number {
        let best = Double.MAX_VALUE;
        const px = point.x();
        const py = point.y();
        const pz = point.z();
        let i: number;

        if (!this.walkable) {
            return 0.0;
        }
        for (i = 0; i < this.points.length; i++) {
            const a = this.points[i]!;
            const b = this.points[(i + 1) % this.points.length]!;
            const abx = b.x() - a.x();
            const aby = b.y() - a.y();
            const abz = b.z() - a.z();
            const len2 = abx * abx + aby * aby + abz * abz;
            let t = len2 > 0.0 ? ((px - a.x()) * abx + (py - a.y()) * aby + (pz - a.z()) * abz) / len2 : 0.0;
            t = Math.max(0.0, Math.min(1.0, t));
            const dx = px - (a.x() + abx * t);
            const dy = py - (a.y() + aby * t);
            const dz = pz - (a.z() + abz * t);
            best = Math.min(best, Math.sqrt(dx * dx + dy * dy + dz * dz));
        }
        return best;
    }

    /** As {@link #outerLoopParityContains}. */
    public contains(point: Vector3Dd | null): boolean | null {
        let pu: number;
        let pv: number;
        let inside = false;
        let i: number;

        if (!this.planar || !this.walkable || point === null) {
            return null;
        }
        pu = _PolyhedralBoundedSolidOperator.shadowProjectedU(point, this.dropAxis);
        pv = _PolyhedralBoundedSolidOperator.shadowProjectedV(point, this.dropAxis);
        for (i = 0; i < this.points.length; i++) {
            const next = (i + 1) % this.points.length;
            if (this.v[i]! > pv !== this.v[next]! > pv) {
                const crossingU =
                    ((this.u[next]! - this.u[i]!) * (pv - this.v[i]!)) / (this.v[next]! - this.v[i]!) + this.u[i]!;
                if (pu < crossingU) {
                    inside = !inside;
                }
            }
        }
        return inside;
    }
}

/**
Side of a face division on which a ring clearly lies, for many rings of
    the same division: the two
outer loops and the tolerance are prepared once. Moving a ring from one
face to the other does not change their outer loops, so one instance
serves a whole pass over the rings.
*/
class _RingSideTest {
    /// ARENA: face of the solid's `polygonsList`; released with the solid
    private readonly firstFaceRef: _PolyhedralBoundedSolidFace;
    /// ARENA: face of the solid's `polygonsList`; released with the solid
    private readonly secondFaceRef: _PolyhedralBoundedSolidFace;
    /// OWN: part of this object; released with it
    private shadow1: _OuterLoopShadow | null = null;
    /// OWN: part of this object; released with it
    private shadow2: _OuterLoopShadow | null = null;
    private tolerance = 0.0;

    /// ARENA: `f1Ref`, `f2Ref`: face of the solid's `polygonsList`; released with the solid
    public constructor(f1Ref: _PolyhedralBoundedSolidFace, f2Ref: _PolyhedralBoundedSolidFace) {
        this.firstFaceRef = f1Ref;
        this.secondFaceRef = f2Ref;
    }

    /**
    1 when the representative point of `lRef` is inside the outer loop of
    the first face only, 2 when inside that of the second face only, both
    times farther than the tolerance from either outer loop; 0 otherwise
    (ambiguous: the caller keeps its legacy rule). A ring clearly inside one
    region cannot belong to the other, whatever the shape of the loops in
    the middle of the connect stage.
    */
    /// BORROW: `lRef`: valid during the call
    public side(lRef: _PolyhedralBoundedSolidLoop | null): number {
        if (
            lRef === null ||
            lRef.getBoundaryStartHalfEdge() === null ||
            lRef.getBoundaryStartHalfEdge()!.getStartingVertex() === null ||
            this.firstFaceRef.getBoundariesList().size() === 0 ||
            this.secondFaceRef.getBoundariesList().size() === 0 ||
            this.firstFaceRef.getBoundariesList().get(0) === lRef ||
            this.secondFaceRef.getBoundariesList().get(0) === lRef
        ) {
            return 0;
        }
        if (this.shadow1 === null) {
            this.shadow1 = new _OuterLoopShadow(this.firstFaceRef);
            this.shadow2 = new _OuterLoopShadow(this.secondFaceRef);
            this.tolerance = PolyhedralBoundedSolidNumericPolicy.forSolid(
                this.firstFaceRef.getParentSolid(),
            ).bigEpsilon();
        }
        const point = lRef.getBoundaryStartHalfEdge()!.getStartingVertex().getPosition();
        if (this.shadow1.clearance(point) <= this.tolerance || this.shadow2!.clearance(point) <= this.tolerance) {
            return 0;
        }
        const in1 = this.shadow1.contains(point);
        const in2 = this.shadow2!.contains(point);
        if (in1 === null || in2 === null || in1 === in2) {
            return 0;
        }
        return in1 ? 1 : 2;
    }
}

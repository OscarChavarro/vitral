import { ArrayList } from "../../../../../../../java/util/ArrayList.js";
import { _PolyhedralBoundedSolidEdge } from "../../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.js";
import { _PolyhedralBoundedSolidFace } from "../../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.js";
import { _PolyhedralBoundedSolidVertex } from "../../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.js";
import { _PolyhedralBoundedSolidSetOperatorVertexFace } from "./classification/_PolyhedralBoundedSolidSetOperatorVertexFace.js";
import { _PolyhedralBoundedSolidSetOperatorVertexVertex } from "./classification/_PolyhedralBoundedSolidSetOperatorVertexVertex.js";
import { _SetOperationCurveRay } from "./classification/_SetOperationCurveRay.js";

/**
Per-invocation mutable state for one boolean set-operation: the Mantyla
"son*" globals from program [MANT1988].15.1 (sonvv, sonva, sonvb, sonea,
soneb, sonfa, sonfb). Stage 7 R5 threads one instance of this object explicitly
through the pipeline (generate -> classify -> connect -> finish) so the lists
are no longer shared static fields. This removes the cross-invocation state
leak that made the operator non-re-entrant.

<p>The numeric tolerance context and the id namespace are intentionally left as
managed static state in {@link _PolyhedralBoundedSolidOperator}; only the
per-operation list state is carried here.</p>
 */
export class _SetOperationContext {
    /** Part of the usual reach with which contacts are looked for. */
    private readonly reachFactor: number;

    /** Following variable `sonvv` from program [MANT1988].15.1. */
    private sonvv: ArrayList<_PolyhedralBoundedSolidSetOperatorVertexVertex> | null = null;

    /** Following variable `sonva` from program [MANT1988].15.1. */
    private sonva: ArrayList<_PolyhedralBoundedSolidSetOperatorVertexFace> | null = null;

    /** Following variable `sonvb` from program [MANT1988].15.1. */
    private sonvb: ArrayList<_PolyhedralBoundedSolidSetOperatorVertexFace> | null = null;

    /** Following variable `sonea` from program [MANT1988].15.1. */
    /// ARENA: edges of the operand A; released with that solid
    private sonea: ArrayList<_PolyhedralBoundedSolidEdge> | null = null;

    /** Following variable `soneb` from program [MANT1988].15.1. */
    /// ARENA: edges of the operand B; released with that solid
    private soneb: ArrayList<_PolyhedralBoundedSolidEdge> | null = null;

    /** Following variable `sonfa` from program [MANT1988].15.1. */
    /// ARENA: faces of the operand A; released with that solid
    private sonfa: ArrayList<_PolyhedralBoundedSolidFace> | null = null;

    /** Following variable `sonfb` from program [MANT1988].15.1. */
    /// ARENA: faces of the operand B; released with that solid
    private sonfb: ArrayList<_PolyhedralBoundedSolidFace> | null = null;

    /** Rays of the intersection curve: 2 i and 2 i + 1 are those of the null
    edges `sonea[i]` and `soneb[i]`. */
    /// ARENA: ray of the set operation; released with this context
    private readonly rays: ArrayList<_SetOperationCurveRay> = new ArrayList<_SetOperationCurveRay>();

    /** Side of the other solid for every vertex at the ends of a null edge. */
    private readonly insideByVertex: Map<_PolyhedralBoundedSolidVertex, boolean> = new Map<
        _PolyhedralBoundedSolidVertex,
        boolean
    >();

    public constructor(reachFactor: number) {
        this.reachFactor = reachFactor;
    }

    public getReachFactor(): number {
        return this.reachFactor;
    }

    public getSonvv(): ArrayList<_PolyhedralBoundedSolidSetOperatorVertexVertex> | null {
        return this.sonvv;
    }

    public setSonvv(value: ArrayList<_PolyhedralBoundedSolidSetOperatorVertexVertex> | null): void {
        this.sonvv = value;
    }

    public getSonva(): ArrayList<_PolyhedralBoundedSolidSetOperatorVertexFace> | null {
        return this.sonva;
    }

    public setSonva(value: ArrayList<_PolyhedralBoundedSolidSetOperatorVertexFace> | null): void {
        this.sonva = value;
    }

    public getSonvb(): ArrayList<_PolyhedralBoundedSolidSetOperatorVertexFace> | null {
        return this.sonvb;
    }

    public setSonvb(value: ArrayList<_PolyhedralBoundedSolidSetOperatorVertexFace> | null): void {
        this.sonvb = value;
    }

    public getSonea(): ArrayList<_PolyhedralBoundedSolidEdge> | null {
        return this.sonea;
    }

    public setSonea(value: ArrayList<_PolyhedralBoundedSolidEdge> | null): void {
        this.sonea = value;
    }

    public getSoneb(): ArrayList<_PolyhedralBoundedSolidEdge> | null {
        return this.soneb;
    }

    public setSoneb(value: ArrayList<_PolyhedralBoundedSolidEdge> | null): void {
        this.soneb = value;
    }

    public getSonfa(): ArrayList<_PolyhedralBoundedSolidFace> | null {
        return this.sonfa;
    }

    public setSonfa(value: ArrayList<_PolyhedralBoundedSolidFace> | null): void {
        this.sonfa = value;
    }

    public getSonfb(): ArrayList<_PolyhedralBoundedSolidFace> | null {
        return this.sonfb;
    }

    public setSonfb(value: ArrayList<_PolyhedralBoundedSolidFace> | null): void {
        this.sonfb = value;
    }

    public getRays(): ArrayList<_SetOperationCurveRay> {
        return this.rays;
    }

    public getInsideByVertex(): Map<_PolyhedralBoundedSolidVertex, boolean> {
        return this.insideByVertex;
    }
}

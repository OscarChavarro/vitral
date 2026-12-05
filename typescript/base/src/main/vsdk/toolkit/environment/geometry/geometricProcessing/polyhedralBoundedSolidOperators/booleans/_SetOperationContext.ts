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
    public readonly reachFactor: number;

    /** Following variable `sonvv` from program [MANT1988].15.1. */
    public sonvv: ArrayList<_PolyhedralBoundedSolidSetOperatorVertexVertex> | null = null;

    /** Following variable `sonva` from program [MANT1988].15.1. */
    public sonva: ArrayList<_PolyhedralBoundedSolidSetOperatorVertexFace> | null = null;

    /** Following variable `sonvb` from program [MANT1988].15.1. */
    public sonvb: ArrayList<_PolyhedralBoundedSolidSetOperatorVertexFace> | null = null;

    /** Following variable `sonea` from program [MANT1988].15.1. */
    public sonea: ArrayList<_PolyhedralBoundedSolidEdge> | null = null;

    /** Following variable `soneb` from program [MANT1988].15.1. */
    public soneb: ArrayList<_PolyhedralBoundedSolidEdge> | null = null;

    /** Following variable `sonfa` from program [MANT1988].15.1. */
    public sonfa: ArrayList<_PolyhedralBoundedSolidFace> | null = null;

    /** Following variable `sonfb` from program [MANT1988].15.1. */
    public sonfb: ArrayList<_PolyhedralBoundedSolidFace> | null = null;

    /** Rays of the intersection curve: 2 i and 2 i + 1 are those of the null
    edges `sonea[i]` and `soneb[i]`. */
    public readonly rays: ArrayList<_SetOperationCurveRay> = new ArrayList<_SetOperationCurveRay>();

    /** Side of the other solid for every vertex at the ends of a null edge. */
    public readonly insideByVertex: Map<_PolyhedralBoundedSolidVertex, boolean> = new Map<
        _PolyhedralBoundedSolidVertex,
        boolean
    >();

    public constructor(reachFactor: number) {
        this.reachFactor = reachFactor;
    }
}

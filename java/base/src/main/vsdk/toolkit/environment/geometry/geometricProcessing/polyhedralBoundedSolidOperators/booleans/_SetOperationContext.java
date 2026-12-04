package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

import java.util.ArrayList;
import java.util.IdentityHashMap;

import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidVertex;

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
final class _SetOperationContext
{
    /** Part of the usual reach with which contacts are looked for. */
    final double reachFactor;

    /** Following variable `sonvv` from program [MANT1988].15.1. */
    ArrayList<_PolyhedralBoundedSolidSetOperatorVertexVertex> sonvv;

    /** Following variable `sonva` from program [MANT1988].15.1. */
    ArrayList<_PolyhedralBoundedSolidSetOperatorVertexFace> sonva;

    /** Following variable `sonvb` from program [MANT1988].15.1. */
    ArrayList<_PolyhedralBoundedSolidSetOperatorVertexFace> sonvb;

    /** Following variable `sonea` from program [MANT1988].15.1. */
    ArrayList<_PolyhedralBoundedSolidEdge> sonea;

    /** Following variable `soneb` from program [MANT1988].15.1. */
    ArrayList<_PolyhedralBoundedSolidEdge> soneb;

    /** Following variable `sonfa` from program [MANT1988].15.1. */
    ArrayList<_PolyhedralBoundedSolidFace> sonfa;

    /** Following variable `sonfb` from program [MANT1988].15.1. */
    ArrayList<_PolyhedralBoundedSolidFace> sonfb;

    /** Rays of the intersection curve: 2 i and 2 i + 1 are those of the null
    edges `sonea[i]` and `soneb[i]`. */
    final ArrayList<_SetOperationCurveRay> rays =
        new ArrayList<_SetOperationCurveRay>();

    /** Side of the other solid for every vertex at the ends of a null edge. */
    final IdentityHashMap<_PolyhedralBoundedSolidVertex, Boolean>
        insideByVertex =
            new IdentityHashMap<_PolyhedralBoundedSolidVertex, Boolean>();

    _SetOperationContext(double reachFactor)
    {
        this.reachFactor = reachFactor;
    }
}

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
    private final double reachFactor;

    /** Following variable `sonvv` from program [MANT1988].15.1. */
    private ArrayList<_PolyhedralBoundedSolidSetOperatorVertexVertex> sonvv;

    /** Following variable `sonva` from program [MANT1988].15.1. */
    private ArrayList<_PolyhedralBoundedSolidSetOperatorVertexFace> sonva;

    /** Following variable `sonvb` from program [MANT1988].15.1. */
    private ArrayList<_PolyhedralBoundedSolidSetOperatorVertexFace> sonvb;

    /** Following variable `sonea` from program [MANT1988].15.1. */
    /// ARENA: edges of the operand A; released with that solid.
    private ArrayList<_PolyhedralBoundedSolidEdge> sonea;

    /** Following variable `soneb` from program [MANT1988].15.1. */
    /// ARENA: edges of the operand B; released with that solid.
    private ArrayList<_PolyhedralBoundedSolidEdge> soneb;

    /** Following variable `sonfa` from program [MANT1988].15.1. */
    /// ARENA: faces of the operand A; released with that solid.
    private ArrayList<_PolyhedralBoundedSolidFace> sonfa;

    /** Following variable `sonfb` from program [MANT1988].15.1. */
    /// ARENA: faces of the operand B; released with that solid.
    private ArrayList<_PolyhedralBoundedSolidFace> sonfb;

    /** Rays of the intersection curve: 2 i and 2 i + 1 are those of the null
    edges `sonea[i]` and `soneb[i]`. */
    /// OWN: the rays belong to this context; released with it.
    private final ArrayList<_SetOperationCurveRay> rays =
        new ArrayList<_SetOperationCurveRay>();

    /** Side of the other solid for every vertex at the ends of a null edge. */
    /// ARENA: the keys are vertices of the operand solids; released with their solid.
    private final IdentityHashMap<_PolyhedralBoundedSolidVertex, Boolean>
        insideByVertex =
            new IdentityHashMap<_PolyhedralBoundedSolidVertex, Boolean>();

    _SetOperationContext(double reachFactor)
    {
        this.reachFactor = reachFactor;
    }

    public double getReachFactor() {
        return reachFactor;
    }

    public ArrayList<_PolyhedralBoundedSolidSetOperatorVertexVertex> getSonvv() {
        return sonvv;
    }

    public void setSonvv(ArrayList<_PolyhedralBoundedSolidSetOperatorVertexVertex> value) {
        sonvv = value;
    }

    public ArrayList<_PolyhedralBoundedSolidSetOperatorVertexFace> getSonva() {
        return sonva;
    }

    public void setSonva(ArrayList<_PolyhedralBoundedSolidSetOperatorVertexFace> value) {
        sonva = value;
    }

    public ArrayList<_PolyhedralBoundedSolidSetOperatorVertexFace> getSonvb() {
        return sonvb;
    }

    public void setSonvb(ArrayList<_PolyhedralBoundedSolidSetOperatorVertexFace> value) {
        sonvb = value;
    }

    public ArrayList<_PolyhedralBoundedSolidEdge> getSonea() {
        return sonea;
    }

    public void setSonea(ArrayList<_PolyhedralBoundedSolidEdge> value) {
        sonea = value;
    }

    public ArrayList<_PolyhedralBoundedSolidEdge> getSoneb() {
        return soneb;
    }

    public void setSoneb(ArrayList<_PolyhedralBoundedSolidEdge> value) {
        soneb = value;
    }

    public ArrayList<_PolyhedralBoundedSolidFace> getSonfa() {
        return sonfa;
    }

    public void setSonfa(ArrayList<_PolyhedralBoundedSolidFace> value) {
        sonfa = value;
    }

    public ArrayList<_PolyhedralBoundedSolidFace> getSonfb() {
        return sonfb;
    }

    public void setSonfb(ArrayList<_PolyhedralBoundedSolidFace> value) {
        sonfb = value;
    }

    public ArrayList<_SetOperationCurveRay> getRays() {
        return rays;
    }

    public IdentityHashMap<_PolyhedralBoundedSolidVertex, Boolean> getInsideByVertex() {
        return insideByVertex;
    }
}

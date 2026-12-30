#ifndef ___SET_OPERATION_CONTEXT__
#define ___SET_OPERATION_CONTEXT__

#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetOperatorVertexFace.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetOperatorVertexVertex.h"

class Vector3Dd;
class _PolyhedralBoundedSolidEdge;
class _PolyhedralBoundedSolidFace;
class _PolyhedralBoundedSolidVertex;
class _SetOperationCurveRay;

/**
Per-invocation mutable state for one boolean set-operation: the Mantyla
"son*" globals from program [MANT1988].15.1 (sonvv, sonva, sonvb, sonea,
soneb, sonfa, sonfb). One instance is threaded explicitly through the
pipeline (generate -> classify -> connect -> finish) so the lists are not
shared static fields.

The numeric tolerance context and the identifier range are intentionally left as
managed static state in `_PolyhedralBoundedSolidOperator`; only the
per-operation list state is carried here.

C++ counterpart of Java's `_SetOperationContext`.
*/
class _SetOperationContext {
private:
    /** Part of the usual reach with which contacts are looked for. */
    double reachFactor;

    /** Following variable `sonvv` from program [MANT1988].15.1. */
    ArrayList<_PolyhedralBoundedSolidSetOperatorVertexVertex> sonvv;

    /** Following variable `sonva` from program [MANT1988].15.1. */
    ArrayList<_PolyhedralBoundedSolidSetOperatorVertexFace> sonva;

    /** Following variable `sonvb` from program [MANT1988].15.1. */
    ArrayList<_PolyhedralBoundedSolidSetOperatorVertexFace> sonvb;

    /** Following variable `sonea` from program [MANT1988].15.1. */
    /// ARENA: edges of the operand A; deleted with that solid.
    ArrayList<_PolyhedralBoundedSolidEdge*> sonea;

    /** Following variable `soneb` from program [MANT1988].15.1. */
    /// ARENA: edges of the operand B; deleted with that solid.
    ArrayList<_PolyhedralBoundedSolidEdge*> soneb;

    /** Following variable `sonfa` from program [MANT1988].15.1. */
    /// ARENA: faces of the operand A; deleted with that solid.
    ArrayList<_PolyhedralBoundedSolidFace*> sonfa;

    /** Following variable `sonfb` from program [MANT1988].15.1. */
    /// ARENA: faces of the operand B; deleted with that solid.
    ArrayList<_PolyhedralBoundedSolidFace*> sonfb;

    /** Rays of the intersection curve: 2 i and 2 i + 1 are those of the null
    edges `sonea[i]` and `soneb[i]`. */
    /// ARENA: ray of `ownedRays`; deleted with this context.
    ArrayList<_SetOperationCurveRay*> rays;

    /** Side of the other solid for every vertex at the ends of a null edge. */
    /// ARENA: vertices of the `verticesList` of the solids of the operation; deleted with them.
    HashMap<_PolyhedralBoundedSolidVertex*, BOOLEAN> insideByVertex;

public:
    explicit _SetOperationContext(double reachFactor);
    ~_SetOperationContext();

    /**
    C++ port note: creates a ray that lives as long as this context (Java
    leaves the rays to the garbage collector).
    */
    /// ARENA (return): ray of `ownedRays`; deleted with this context.
    _SetOperationCurveRay* newRay(const Vector3Dd& position,
        const Vector3Dd& direction);

private:
    /// OWN: elements deleted in `_SetOperationContext::~_SetOperationContext`.
    ArrayList<_SetOperationCurveRay*> ownedRays;

    _SetOperationContext(const _SetOperationContext& other);
    _SetOperationContext& operator=(const _SetOperationContext& other);

public:
    double getReachFactor() const { return reachFactor; }
    const ArrayList<_PolyhedralBoundedSolidSetOperatorVertexVertex> &getSonvv() const { return sonvv; }
    ArrayList<_PolyhedralBoundedSolidSetOperatorVertexVertex> &getSonvv() { return sonvv; }
    void setSonvv(const ArrayList<_PolyhedralBoundedSolidSetOperatorVertexVertex> &value) { sonvv = value; }
    const ArrayList<_PolyhedralBoundedSolidSetOperatorVertexFace> &getSonva() const { return sonva; }
    ArrayList<_PolyhedralBoundedSolidSetOperatorVertexFace> &getSonva() { return sonva; }
    void setSonva(const ArrayList<_PolyhedralBoundedSolidSetOperatorVertexFace> &value) { sonva = value; }
    const ArrayList<_PolyhedralBoundedSolidSetOperatorVertexFace> &getSonvb() const { return sonvb; }
    ArrayList<_PolyhedralBoundedSolidSetOperatorVertexFace> &getSonvb() { return sonvb; }
    void setSonvb(const ArrayList<_PolyhedralBoundedSolidSetOperatorVertexFace> &value) { sonvb = value; }
    const ArrayList<_PolyhedralBoundedSolidEdge*> &getSonea() const { return sonea; }
    ArrayList<_PolyhedralBoundedSolidEdge*> &getSonea() { return sonea; }
    const ArrayList<_PolyhedralBoundedSolidEdge*> &getSoneb() const { return soneb; }
    ArrayList<_PolyhedralBoundedSolidEdge*> &getSoneb() { return soneb; }
    const ArrayList<_PolyhedralBoundedSolidFace*> &getSonfa() const { return sonfa; }
    ArrayList<_PolyhedralBoundedSolidFace*> &getSonfa() { return sonfa; }
    const ArrayList<_PolyhedralBoundedSolidFace*> &getSonfb() const { return sonfb; }
    ArrayList<_PolyhedralBoundedSolidFace*> &getSonfb() { return sonfb; }
    const ArrayList<_SetOperationCurveRay*> &getRays() const { return rays; }
    ArrayList<_SetOperationCurveRay*> &getRays() { return rays; }
    const HashMap<_PolyhedralBoundedSolidVertex*, BOOLEAN> &getInsideByVertex() const { return insideByVertex; }
    HashMap<_PolyhedralBoundedSolidVertex*, BOOLEAN> &getInsideByVertex() { return insideByVertex; }
};

#endif

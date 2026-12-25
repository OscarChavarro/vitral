//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#ifndef ___PLYHDRL_BNDD_SLD_ID_NMSPC__
#define ___PLYHDRL_BNDD_SLD_ID_NMSPC__

class PolyhedralBoundedSolid;

/**
Centralizes face-ID and vertex-ID allocation for the duration of a single
boolean set-operation.  Replaces the scattered ad-hoc pattern
`max(A.getMaxVertexId(), B.getMaxVertexId()) + 1` used by the
intersector and the connector, which produced duplicate IDs when called
multiple times without updating both solids' stored maxima.

Usage: construct once per `setOp` call after `updmaxnames`, then inject
into the Intersector and Finisher so that every vertex or face created
during the pipeline consumes a globally unique ID.

Traceability: [MANT1988] §13.1 `getmaxnames` / `updmaxnames`.

C++ counterpart of Java's `_PolyhedralBoundedSolidIdNamespace`.
*/
class _PolyhedralBoundedSolidIdNamespace {
private:
    int nextVertexIdValue;
    int nextFaceIdValue;

public:
    /** A namespace without operands: its identifiers start at 0 */
    _PolyhedralBoundedSolidIdNamespace();

    /**
    Initialises the identifier range from the current maxima of both operands.
    Must be called after `updmaxnames` so that the IDs of solidB have
    already been offset past solidA.
    @param solidARef first boolean operand.
    @param solidBRef second boolean operand (IDs already offset by updmaxnames).
    */
    /// BORROW: `solidARef`, `solidBRef`: valid during the call; never deleted here.
    _PolyhedralBoundedSolidIdNamespace(PolyhedralBoundedSolid* solidARef,
                                       PolyhedralBoundedSolid* solidBRef);

    /**
    Returns the next available vertex ID and advances the counter.
    Also updates both solids' stored maximum so that any subsequent Euler
    operator call sees a consistent state.
    @param solidARef first operand to keep in sync.
    @param solidBRef second operand to keep in sync.
    @return a vertex ID that is unique within this pipeline invocation.
    */
    /// BORROW: `solidARef`, `solidBRef`: valid during the call; never deleted here.
    int nextVertexId(PolyhedralBoundedSolid* solidARef,
                     PolyhedralBoundedSolid* solidBRef);

    /**
    Returns the next available face ID and advances the counter.
    Also updates both solids' stored maximum.
    @param solidARef first operand to keep in sync.
    @param solidBRef second operand to keep in sync.
    @return a face ID that is unique within this pipeline invocation.
    */
    /// BORROW: `solidARef`, `solidBRef`: valid during the call; never deleted here.
    int nextFaceId(PolyhedralBoundedSolid* solidARef,
                   PolyhedralBoundedSolid* solidBRef);

    /**
    Returns the next available face ID using only one solid's context — for
    use in the Finisher where the result solid is independent of the two
    original operands.
    @param solidRef the result solid to keep in sync.
    @return a face ID unique within this pipeline invocation.
    */
    /// BORROW: `solidRef`: valid during the call; never deleted here.
    int nextFaceId(PolyhedralBoundedSolid* solidRef);

    /**
    @return the ID that the next `nextVertexId(...)` call would return.
    */
    int peekNextVertexId() const;

    /**
    @return the ID that the next `nextFaceId(...)` call would return.
    */
    int peekNextFaceId() const;

    /**
    Procedure `updmaxnames` functionality is described on section
    [MANT1988].15.4. Increments the face and vertex identifiers of
    `solidToUpdateRef` so that they do not overlap with `referenceSolidRef`
    identifiers.
    @param solidToUpdateRef solid whose IDs are offset past the reference.
    @param referenceSolidRef solid whose maxima define the offset.
    */
    /// BORROW: `solidToUpdateRef`, `referenceSolidRef`: valid during the call; never deleted here.
    static void updmaxnames(PolyhedralBoundedSolid* solidToUpdateRef,
                            PolyhedralBoundedSolid* referenceSolidRef);

    /**
    Resolves the next vertex ID through the given identifier range when available,
    falling back to the legacy `max(maxVertexId)+1` policy when no
    identifier range is active.
    @param currentRef first operand.
    @param otherRef second operand.
    @param nsRef active identifier range, or null to use the fallback.
    @return a vertex ID unique within the current pipeline invocation.
    */
    /// BORROW: `currentRef`, `otherRef`, `nsRef`: valid during the call; never deleted here.
    static int nextVertexId(PolyhedralBoundedSolid* currentRef,
                            PolyhedralBoundedSolid* otherRef,
                            _PolyhedralBoundedSolidIdNamespace* nsRef);
};

#endif

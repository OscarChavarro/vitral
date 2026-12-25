//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidVertex;

/**
Centralizes face-ID and vertex-ID allocation for the duration of a single
boolean set-operation.  Replaces the scattered ad-hoc pattern
{@code max(A.getMaxVertexId(), B.getMaxVertexId()) + 1} used by the
intersector and the connector, which produced duplicate IDs when called
multiple times without updating both solids' stored maxima.

<p>Usage: construct once per {@code setOp} call after {@code updmaxnames},
then inject into the Intersector and Finisher so that every vertex or face
created during the pipeline consumes a globally unique ID.</p>

<p>Traceability: [MANT1988] §13.1 {@code getmaxnames} / {@code updmaxnames}.</p>
*/
class _PolyhedralBoundedSolidIdNamespace
{
    private int nextVertexId;
    private int nextFaceId;

    /**
    Initialises the namespace from the current maxima of both operands.
    Must be called <em>after</em> {@code updmaxnames} so that the IDs of
    solidB have already been offset past solidA.
    @param solidARef first boolean operand.
    @param solidBRef second boolean operand (IDs already offset by updmaxnames).
    */
    /// BORROW: `solidARef`, `solidBRef`: valid during the call.
    _PolyhedralBoundedSolidIdNamespace(PolyhedralBoundedSolid solidARef,
                                       PolyhedralBoundedSolid solidBRef)
    {
        int maxV;
        int maxF;

        maxV = solidARef.getMaxVertexId();
        if ( solidBRef.getMaxVertexId() > maxV ) {
            maxV = solidBRef.getMaxVertexId();
        }
        maxF = solidARef.getMaxFaceId();
        if ( solidBRef.getMaxFaceId() > maxF ) {
            maxF = solidBRef.getMaxFaceId();
        }

        nextVertexId = maxV + 1;
        nextFaceId   = maxF + 1;
    }

    /**
    Returns the next available vertex ID and advances the counter.
    Also updates both solids' stored maximum so that any subsequent Euler
    operator call sees a consistent state.
    @param solidARef first operand to keep in sync.
    @param solidBRef second operand to keep in sync.
    @return a vertex ID that is unique within this pipeline invocation.
    */
    /// BORROW: `solidARef`, `solidBRef`: valid during the call.
    int nextVertexId(PolyhedralBoundedSolid solidARef,
                     PolyhedralBoundedSolid solidBRef)
    {
        int id;

        id = nextVertexId;
        nextVertexId++;

        if ( id > solidARef.getMaxVertexId() ) {
            solidARef.setMaxVertexId(id);
        }
        if ( id > solidBRef.getMaxVertexId() ) {
            solidBRef.setMaxVertexId(id);
        }

        return id;
    }

    /**
    Returns the next available face ID and advances the counter.
    Also updates both solids' stored maximum.
    @param solidARef first operand to keep in sync.
    @param solidBRef second operand to keep in sync.
    @return a face ID that is unique within this pipeline invocation.
    */
    /// BORROW: `solidARef`, `solidBRef`: valid during the call.
    int nextFaceId(PolyhedralBoundedSolid solidARef,
                   PolyhedralBoundedSolid solidBRef)
    {
        int id;

        id = nextFaceId;
        nextFaceId++;

        if ( id > solidARef.getMaxFaceId() ) {
            solidARef.setMaxFaceId(id);
        }
        if ( id > solidBRef.getMaxFaceId() ) {
            solidBRef.setMaxFaceId(id);
        }

        return id;
    }

    /**
    Returns the next available face ID using only one solid's context — for
    use in the Finisher where the result solid is independent of the two
    original operands.
    @param solidRef the result solid to keep in sync.
    @return a face ID unique within this pipeline invocation.
    */
    /// BORROW: `solidRef`: valid during the call.
    int nextFaceId(PolyhedralBoundedSolid solidRef)
    {
        int id;

        id = nextFaceId;
        nextFaceId++;

        if ( id > solidRef.getMaxFaceId() ) {
            solidRef.setMaxFaceId(id);
        }

        return id;
    }

    /**
    Peek at the next vertex ID without consuming it.  Useful for assertions.
    @return the ID that the next {@code nextVertexId(...)} call would return.
    */
    int peekNextVertexId()
    {
        return nextVertexId;
    }

    /**
    Peek at the next face ID without consuming it.  Useful for assertions.
    @return the ID that the next {@code nextFaceId(...)} call would return.
    */
    int peekNextFaceId()
    {
        return nextFaceId;
    }

    /**
    Procedure `updmaxnames` functionality is described on section
    [MANT1988].15.4. Increments the face and vertex identifiers of
    `solidToUpdateRef` so that they do not overlap with `referenceSolidRef`
    identifiers. Centralized here in Stage 7 R3 so the ID-renaming policy
    lives in one place; {@link _PolyhedralBoundedSolidSetOperator#updmaxnames}
    delegates to this method.
    @param solidToUpdateRef solid whose IDs are offset past the reference.
    @param referenceSolidRef solid whose maxima define the offset.
    */
    /// BORROW: `solidToUpdateRef`, `referenceSolidRef`: valid during the call.
    static void updmaxnames(PolyhedralBoundedSolid solidToUpdateRef,
                            PolyhedralBoundedSolid referenceSolidRef)
    {
        /// BORROW: result of `CircularArrayList.get`; valid in this method.
        _PolyhedralBoundedSolidVertex vRef;
        /// BORROW: result of `CircularArrayList.get`; valid in this method.
        _PolyhedralBoundedSolidFace fRef;
        int i;

        for ( i = 0; i < solidToUpdateRef.getVerticesList().size(); i++ ) {
            vRef = solidToUpdateRef.getVerticesList().get(i);
            vRef.setId(vRef.getId() + referenceSolidRef.getMaxVertexId());
            if ( vRef.getId() > solidToUpdateRef.getMaxVertexId() ) {
                solidToUpdateRef.setMaxVertexId(vRef.getId());
            }
        }

        for ( i = 0; i < solidToUpdateRef.getPolygonsList().size(); i++ ) {
            fRef = solidToUpdateRef.getPolygonsList().get(i);
            fRef.setId(fRef.getId() + referenceSolidRef.getMaxFaceId());
            if ( fRef.getId() > solidToUpdateRef.getMaxFaceId() ) {
                solidToUpdateRef.setMaxFaceId(fRef.getId());
            }
        }
    }

    /**
    Resolves the next vertex ID through the given namespace when available,
    falling back to the legacy {@code max(maxVertexId)+1} policy when no
    namespace is active. Centralizes the null-namespace fallback that used
    to live inline in {@link _PolyhedralBoundedSolidSetOperator}.
    @param currentRef first operand.
    @param otherRef second operand.
    @param namespaceRef active namespace, or {@code null} to use the fallback.
    @return a vertex ID unique within the current pipeline invocation.
    */
    /// BORROW: `currentRef`, `otherRef`, `namespaceRef`: valid during the call.
    static int nextVertexId(PolyhedralBoundedSolid currentRef,
                            PolyhedralBoundedSolid otherRef,
                            _PolyhedralBoundedSolidIdNamespace namespaceRef)
    {
        int a;
        int b;

        if ( namespaceRef != null ) {
            return namespaceRef.nextVertexId(currentRef, otherRef);
        }
        a = currentRef.getMaxVertexId();
        b = otherRef.getMaxVertexId();
        return (b > a ? b : a) + 1;
    }
}

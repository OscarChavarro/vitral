//= References:                                                             =
//= [MANT1986] Mantyla Martti. "Boolean Operations of 2-Manifolds through   =
//=     Vertex Neighborhood Classification". ACM Transactions on Graphics,  =
//=     Vol. 5, No. 1, January 1986, pp. 1-29.                              =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =
//= [.wMANT2008] Mantyla Martti. "Personal Home Page", <<shar>> archive     =
//=     containing the C programs from [MANT1988]. Available at             =
//=     http://www.cs.hut.fi/~mam . Last visited April 12 / 2008.           =

#ifndef ___PBS_ST_OPRTR__
#define ___PBS_ST_OPRTR__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/IllegalStateException.h"
#include "java/util/ArrayList.h"

#include "java/lang/String.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/_PolyhedralBoundedSolidOperator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fallbacks/_PolyhedralBoundedSolidIdNamespace.h"

class PolyhedralBoundedSolid;
class _PolyhedralBoundedSolidEdge;
class _PolyhedralBoundedSolidFace;
class _PolyhedralBoundedSolidLoop;
class _SetOperationContext;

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

C++ port notes:
- `setOp` returns a new solid owned by the caller. As in Java the operands
  are consumed (they are modified and parts of them are moved into the
  result), but before returning, every node used by the result is unlisted
  from the operands, so the caller can delete the operands and the result
  independently.
- When an operation fails the partial result is deleted (Java leaves it to
  the garbage collector).
- Java's per-thread (ThreadLocal) diagnostics are single static values.
- A failed operation is tried again with a shorter reach, which needs
  exceptions: with VSDK_WITHOUT_EXCEPTIONS (Turbo C++ 3.0) the first failure
  ends the program, as any other exception does.

C++ counterpart of Java's `_PolyhedralBoundedSolidSetOperator`.
*/
class _PolyhedralBoundedSolidSetOperator : public _PolyhedralBoundedSolidOperator {
public:
    /**
    Procedure `updmaxnames` functionality is described on section
    [MANT1988].15.4. This method increments the face and vertex
    identifiers of `solidToUpdateRef` so that they do not overlap with
    `referenceSolidRef` identifiers.
    */
    /// BORROW: `solidToUpdateRef`, `referenceSolidRef`: valid during the call; never deleted here.
    static void updmaxnames(PolyhedralBoundedSolid* solidToUpdateRef,
        PolyhedralBoundedSolid* referenceSolidRef);

    /**
    Result path recorded when the operation is rejected with
    NonManifoldBooleanResultException.
    */
    /// BORROW: string constant; never deleted.
    static const char* const REJECTED_NON_MANIFOLD_PATH;

    /**
    Name of the path that produced the last setOp result
    ("normal-pipeline" or the case that answered instead).
    @return the path, or NULL (Java null) when none was recorded
    */
    /// BORROW (return): address of `lastResultPath`; never deleted by the caller.
    static const String* getLastResultPath();

    /**
    Violations of the post-connect invariant found on the last setOp that
    reached connect.
    @return the violations (empty: none), or NULL (Java null) when connect
    was not reached
    */
    /// BORROW (return): address of `lastConnectInvariantViolations`; never deleted by the caller.
    static const ArrayList<String>* getLastConnectInvariantViolations();

    /**
    Detects result pieces that touch only along an edge or at a vertex.
    @return true, with a short description in `outContact`, when found
    (Java returns the description or null)
    */
    /// BORROW: `resultRef`: valid during the call; never deleted here.
    static BOOLEAN findNonManifoldContact(PolyhedralBoundedSolid* resultRef,
        String& outContact);

    /**
    Following program [MANT1988].15.1.
    @param inSolidARef first operand (consumed)
    @param inSolidBRef second operand (consumed)
    @param op UNION, INTERSECTION or SUBTRACT
    @param withDebug true to dump the pipeline state to files and stdout
    @param maximizeResultFaces true to maximize the faces of the result
    @param doStrictValidation true to enforce strict validation of the result
    @return the result solid, owned by the caller
    @throws InvalidOperandException when the operands are not valid solids
    @throws SolidOperationFailedException when the intersection curve can
    not be closed
    @throws NonManifoldBooleanResultException for a non-manifold result
    @throws InvalidSolidResultException when `doStrictValidation` is true
    and the result fails strict validation
    */
    /// BORROW: `inSolidARef`, `inSolidBRef`: operand of the caller, used up: only pieces are left
    /// in it; the caller still deletes it.
    /// OWN (return): new solid; the caller deletes it.
    static PolyhedralBoundedSolid* setOp(
        PolyhedralBoundedSolid* inSolidARef,
        PolyhedralBoundedSolid* inSolidBRef,
        int op,
        BOOLEAN withDebug = FALSE,
        BOOLEAN maximizeResultFaces = TRUE,
        BOOLEAN doStrictValidation = TRUE);

private:
    /**
    Identifiers of the most recent operation; `idNamespaceRef` points to it
    since the first one. Thread safety: guarded by
    `PolyhedralBoundedSolidModeler::kernelLock`, which every operation takes.
    */
    static _PolyhedralBoundedSolidIdNamespace currentNamespace;

    /** Each value, and whether it is set (Java null). */
    static String lastResultPath;
    static BOOLEAN hasLastResultPath;
    static ArrayList<String> lastConnectInvariantViolations;
    static BOOLEAN hasLastConnectInvariantViolations;

    /// BORROW: `pathRef`: valid during the call; never deleted here.
    static void setLastResultPath(const char* pathRef);
    /// BORROW: `solidRef`, `nameRef`: valid during the call; never deleted here.
    static void weldCoincidentVerticesOfOperand(PolyhedralBoundedSolid* solidRef,
        const char* nameRef);
    /// BORROW: `inSolidARef`, `inSolidBRef`: valid during the call; never deleted here.
    static void checkConnectInvariant(PolyhedralBoundedSolid* inSolidARef,
        PolyhedralBoundedSolid* inSolidBRef, _SetOperationContext& ctx,
        ArrayList<String>& violations);
    /// BORROW: `labelRef`: valid during the call; never deleted here.
    static void collectNullFaceViolations(const char* labelRef,
        const ArrayList<_PolyhedralBoundedSolidFace*>& nullFaces,
        ArrayList<String>& violations);
    /// BORROW: `fRef`: valid during the call; never deleted here.
    static BOOLEAN isPointLikeFace(_PolyhedralBoundedSolidFace* fRef);
    /// BORROW: `labelRef`, `solidRef`: valid during the call; never deleted here.
    static void collectCoincidentLoopViolations(const char* labelRef,
        PolyhedralBoundedSolid* solidRef,
        const ArrayList<_PolyhedralBoundedSolidFace*>& nullFaces,
        ArrayList<String>& violations);
    /// BORROW: `aRef`, `bRef`: valid during the call; never deleted here.
    static BOOLEAN loopsCoincide(_PolyhedralBoundedSolidLoop* aRef,
        _PolyhedralBoundedSolidLoop* bRef);
    /// BORROW: `eRef`, `fRef`: valid during the call; never deleted here.
    static BOOLEAN sameEndpoints(_PolyhedralBoundedSolidEdge* eRef,
        _PolyhedralBoundedSolidEdge* fRef);

    /// BORROW: `inSolidARef`, `inSolidBRef`: operand of the caller, used up: only pieces are left
    /// in it; the caller still deletes it.
    static void setOpGenerate(_SetOperationContext& ctx,
        PolyhedralBoundedSolid* inSolidARef, PolyhedralBoundedSolid* inSolidBRef);
    /// BORROW: `solidRef`, `patternRef`: valid during the call; never deleted here.
    static void debugSolid(PolyhedralBoundedSolid* solidRef, const char* patternRef);
    /// BORROW: `resRef`: solid of the caller, read or edited in place; never deleted here.
    static void postProcessResult(PolyhedralBoundedSolid* resRef,
        BOOLEAN maximizeResultFaces);
    /// OWN: `result`: result of the operation; returned, or deleted here when it is rejected with
    /// an exception.
    /// BORROW: `resultPathRef`: valid during the call; never deleted here.
    /// OWN (return): the solid of `result`; the caller deletes it.
    static PolyhedralBoundedSolid* completeSetOpResult(
        PolyhedralBoundedSolid* result,
        const String& operandADiagnostics,
        const String& operandBDiagnostics,
        int op,
        const char* resultPathRef,
        BOOLEAN maximizeResultFaces,
        BOOLEAN doStrictValidation);
    static String operationName(int op);
    /// BORROW: `solidRef`: valid during the call; never deleted here.
    static String cardinalitiesAndBounds(PolyhedralBoundedSolid* solidRef);
    /// BORROW: `inSolidARef`, `inSolidBRef`: operand of the caller, used up: only pieces are left
    /// in it; the caller still deletes it.
    /// BORROW: `untouchedARef`, `untouchedBRef`: untouched copy owned by `setOp`; valid during the
    /// call; never deleted here.
    /// OWN (return): new solid; the caller deletes it.
    static PolyhedralBoundedSolid* runPipeline(
        PolyhedralBoundedSolid* inSolidARef,
        PolyhedralBoundedSolid* inSolidBRef,
        PolyhedralBoundedSolid* untouchedARef,
        PolyhedralBoundedSolid* untouchedBRef,
        int op,
        double reachFactor,
        const String& operandADiagnostics,
        const String& operandBDiagnostics,
        BOOLEAN withDebug,
        BOOLEAN maximizeResultFaces,
        BOOLEAN doStrictValidation);
    /// BORROW: `inSolidARef`, `inSolidBRef`: operand of the caller, used up: only pieces are left
    /// in it; the caller still deletes it.
    /// BORROW: `untouchedARef`, `untouchedBRef`: untouched copy owned by `setOp`; valid during the
    /// call; never deleted here.
    /// BORROW: `resRef`: solid of the caller, read or edited in place; never deleted here.
    /// BORROW (return): string constant; never deleted by the caller.
    static const char* buildResult(
        PolyhedralBoundedSolid* inSolidARef,
        PolyhedralBoundedSolid* inSolidBRef,
        PolyhedralBoundedSolid* untouchedARef,
        PolyhedralBoundedSolid* untouchedBRef,
        PolyhedralBoundedSolid* resRef,
        int op,
        double reachFactor,
        BOOLEAN withDebug);

    /**
    C++ ownership helper: removes from the lists of `fromRef` every face, edge
    and vertex that is also listed by `referenceRef`.
    */
    /// BORROW: `fromRef`, `referenceRef`: valid during the call; never deleted here.
    static void unlistSharedNodes(PolyhedralBoundedSolid* fromRef,
        PolyhedralBoundedSolid* referenceRef);

    /**
    C++ ownership helper: deletes a structural copy of an operand, after
    unlisting the nodes the result took from it.
    */
    /// OWN: `copy`: deleted by the callee.
    /// BORROW: `resultRef`: valid during the call; never deleted here.
    static void releaseCopy(PolyhedralBoundedSolid* copy,
        PolyhedralBoundedSolid* resultRef);
};

#endif

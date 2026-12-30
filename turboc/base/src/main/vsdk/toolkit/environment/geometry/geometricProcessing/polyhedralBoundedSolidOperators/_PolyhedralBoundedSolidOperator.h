//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#ifndef ___PLYHDRL_BNDD_SLD_OPRTR__
#define ___PLYHDRL_BNDD_SLD_OPRTR__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.h"
#include "vsdk/toolkit/processing/ProcessingElement.h"

class PolyhedralBoundedSolid;
class _PolyhedralBoundedSolidFace;
class _PolyhedralBoundedSolidHalfEdge;
class _PolyhedralBoundedSolidIdNamespace;
class _PolyhedralBoundedSolidLoop;

/**
Shared low-level services for B-Rep operators. This class is not intended to
be used directly; it provides common behavior for slicing and boolean
operators.

C++ counterpart of Java's `_PolyhedralBoundedSolidOperator`.
*/
class _PolyhedralBoundedSolidOperator : public ProcessingElement {
public:
    enum {
        UNION = 1,
        INTERSECTION = 2,
        SUBTRACT = 3,
        DIFFERENCE = SUBTRACT
    };

#ifdef __TURBOC__
// Turbo C++ 3.0 does not let the nested classes of the subclasses use protected
// members
public:
#else
protected:
#endif
    static PolyhedralBoundedSolidNumericPolicy::ToleranceContext numericContext;

    /**
    @param contextRef tolerances of the current operation, or null for the
    default ones
    */
    /// BORROW: `contextRef`: valid during the call; never deleted here.
    static void setNumericContext(
        const PolyhedralBoundedSolidNumericPolicy::ToleranceContext* contextRef);

    /** Identifiers of the current set operation, or null (referenced) */
    /// Thread safety: guarded by `PolyhedralBoundedSolidModeler::kernelLock`.
    /// BORROW: address of the static `_PolyhedralBoundedSolidSetOperator::currentNamespace`, or null
    /// before the first operation; never deleted here.
    static _PolyhedralBoundedSolidIdNamespace* idNamespaceRef;

    /// BORROW: `nsRef`: kept in attribute `idNamespaceRef` (see its owner); never deleted here.
    static void setIdNamespace(_PolyhedralBoundedSolidIdNamespace* nsRef);

    /**
    Following section [MANT1988].14.7.1 and program [MANT1988].14.8.
    */
    /// BORROW: `h1Ref`, `h2Ref`: valid during the call; never deleted here.
    static BOOLEAN neighbor(_PolyhedralBoundedSolidHalfEdge* h1Ref,
                         _PolyhedralBoundedSolidHalfEdge* h2Ref);

    /**
    This is the answer to problem [MANT1988].14.2.

    \todo  Check for consistency of `emanatingHalfEdge` pointers for vertices.
    */
    /// BORROW: `sRef`: valid during the call; never deleted here.
    static void cleanup(PolyhedralBoundedSolid* sRef);

    /**
    Following section [MANT1988].14.8. and program [MANT1988].14.12.
    */
    /// ARENA: `fRef`: face moved to `sRef`, which deletes it from then on.
    /// BORROW: `sRef`: solid of the caller that receives the faces and will delete them.
    static void movefac(_PolyhedralBoundedSolidFace* fRef,
                        PolyhedralBoundedSolid* sRef);

    /**
    Following section [MANT1988].14.7.2. and program [MANT1988].14.10.
    */
    /// ARENA: `h1Ref`, `h2Ref`: half-edge of the `halfEdgesList` of its loop; deleted with the
    /// solid.
    static void join(_PolyhedralBoundedSolidHalfEdge* h1Ref,
                     _PolyhedralBoundedSolidHalfEdge* h2Ref, BOOLEAN withDebug);

    /**
    C++ port note: a point as Java's `Vector3Dd.toString()` gives it, for
    the messages.
    */
    static String positionText(const Vector3Dd& point);

private:

    /// BORROW: `fRef`: valid during the call; never deleted here.
    static BOOLEAN canMoveFace(_PolyhedralBoundedSolidFace* fRef);
    /// ARENA: `f1Ref`, `f2Ref`: face of the solid's `polygonsList`; deleted with the solid.
    static void laringmv(_PolyhedralBoundedSolidFace* f1Ref,
                         _PolyhedralBoundedSolidFace* f2Ref);
    /// ARENA: `f1Ref`, `f2Ref`: face of the solid's `polygonsList`; deleted with the solid.
    /// BORROW: `keepRef`: valid during the call; never deleted here.
    static void laringmv(_PolyhedralBoundedSolidFace* f1Ref,
                         _PolyhedralBoundedSolidFace* f2Ref,
                         _PolyhedralBoundedSolidLoop* keepRef);
    /// ARENA: `oldfRef`, `newfRef`: face of the solid's `polygonsList`; deleted with the solid.
    /// ARENA: `dividedInnerRingRef`: loop of the `boundariesList` of its face; deleted with the
    /// solid.
    /// ARENA (return): loop of the `boundariesList` of its face; deleted with the solid.
    static _PolyhedralBoundedSolidLoop* holeLeftByDividedRing(
        _PolyhedralBoundedSolidFace* oldfRef,
        _PolyhedralBoundedSolidFace* newfRef,
        _PolyhedralBoundedSolidLoop* dividedInnerRingRef);
    /// BORROW: `loopRef`, `faceRef`: valid during the call; never deleted here.
    static BOOLEAN isWoundAsDisk(_PolyhedralBoundedSolidLoop* loopRef,
                                 _PolyhedralBoundedSolidFace* faceRef);
    /// BORROW: `loopRef`, `faceRef`: valid during the call; never deleted here.
    static BOOLEAN isWoundAsHole(_PolyhedralBoundedSolidLoop* loopRef,
                                 _PolyhedralBoundedSolidFace* faceRef);
    /// BORROW: `loopRef`, `faceRef`: valid during the call; never deleted here.
    static double windingDot(_PolyhedralBoundedSolidLoop* loopRef,
                             _PolyhedralBoundedSolidFace* faceRef);
    /// BORROW: `f1Ref`, `f2Ref`, `lRef`: valid during the call; never deleted here.
    static BOOLEAN ringBelongsToOtherHalf(_PolyhedralBoundedSolidFace* f1Ref,
                                       _PolyhedralBoundedSolidFace* f2Ref,
                                       _PolyhedralBoundedSolidLoop* lRef);
    /// BORROW: `fRef`: valid during the call; never deleted here.
    static int outerLoopParityContains(_PolyhedralBoundedSolidFace* fRef,
                                       const Vector3Dd& point);
    /// BORROW: `f1Ref`, `f2Ref`, `lRef`: valid during the call; never deleted here.
    static void traceRingMoveShadowDecision(_PolyhedralBoundedSolidFace* f1Ref,
                                            _PolyhedralBoundedSolidFace* f2Ref,
                                            _PolyhedralBoundedSolidLoop* lRef,
                                            const String& site);

public:
    // C++ port note: public for the top level helpers _OuterLoopShadow and
    // _RingSideTest of the .cpp (nested classes in the cpp port, which Turbo
    // C++ 3.0 does not let read private members of the enclosing class).
    static double shadowProjectedU(const Vector3Dd& p, int dropAxis);
    static double shadowProjectedV(const Vector3Dd& p, int dropAxis);
};

#endif

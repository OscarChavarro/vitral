//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#ifndef ___POLYHEDRAL_BOUNDED_SOLID_OPERATOR__
#define ___POLYHEDRAL_BOUNDED_SOLID_OPERATOR__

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
    static const int UNION = 1;
    static const int INTERSECTION = 2;
    static const int SUBTRACT = 3;
    static const int DIFFERENCE = SUBTRACT;

protected:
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
    static bool neighbor(_PolyhedralBoundedSolidHalfEdge* h1Ref,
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
    /// ARENA: `fRef`: face moved to `s`, which deletes it from then on.
    /// BORROW: `sRef`: solid of the caller that receives the faces and will delete them.
    static void movefac(_PolyhedralBoundedSolidFace* fRef,
                        PolyhedralBoundedSolid* sRef);

    /**
    Following section [MANT1988].14.7.2. and program [MANT1988].14.10.
    */
    /// ARENA: `h1Ref`, `h2Ref`: half-edge of the `halfEdgesList` of its loop; deleted with the
    /// solid.
    static void join(_PolyhedralBoundedSolidHalfEdge* h1Ref,
                     _PolyhedralBoundedSolidHalfEdge* h2Ref, bool withDebug);

    /**
    C++ port note: a point as Java's `Vector3Dd.toString()` gives it, for
    the messages.
    */
    static java::String positionText(const Vector3Dd& point);

private:
    /**
    The outer loop of a face as `_RingSideTest` needs it: its vertices in
    order and the coordinate dropped to project it. Built once per face, so
    that testing many rings against the same division walks the loop and
    computes the plane once (performance.md P-04). The answers are those of
    `outerLoopParityContains`, and the distance from a point to the outer
    loop (3D segments).
    */
    class _OuterLoopShadow
    {
      private:
        /** False when the loop has no start half-edge or is not closed. */
        bool walkable;
        /** False when the face has no plane. */
        bool planar;
        int dropAxis;
        /// OWN: deleted in `_OuterLoopShadow::~_OuterLoopShadow`.
        Vector3Dd* points;
        int pointsLength;
        /// OWN: deleted in `_OuterLoopShadow::~_OuterLoopShadow`.
        double* u;
        /// OWN: deleted in `_OuterLoopShadow::~_OuterLoopShadow`.
        double* v;
        _OuterLoopShadow(const _OuterLoopShadow& other);
        _OuterLoopShadow& operator=(const _OuterLoopShadow& other);
      public:
        /// BORROW: `fRef`: valid during the call; never deleted here.
        explicit _OuterLoopShadow(_PolyhedralBoundedSolidFace* fRef);
        ~_OuterLoopShadow();
        double clearance(const Vector3Dd& point) const;
        int contains(const Vector3Dd& point) const;
    };

    /**
    Side of a face division on which a ring clearly lies, for many rings of
    the same division: the two outer
    loops and the tolerance are prepared once. Moving a ring from one face
    to the other does not change their outer loops, so one instance serves
    a whole pass over the rings.
    */
    class _RingSideTest
    {
      private:
        /// ARENA: face of the solid's `polygonsList`; deleted with the solid.
        _PolyhedralBoundedSolidFace* firstFaceRef;
        /// ARENA: face of the solid's `polygonsList`; deleted with the solid.
        _PolyhedralBoundedSolidFace* secondFaceRef;
        /// OWN: deleted in `_RingSideTest::~_RingSideTest`.
        _OuterLoopShadow* shadow1;
        /// OWN: deleted in `_RingSideTest::~_RingSideTest`.
        _OuterLoopShadow* shadow2;
        double tolerance;
        _RingSideTest(const _RingSideTest& other);
        _RingSideTest& operator=(const _RingSideTest& other);
      public:
        /// ARENA: `f1Ref`, `f2Ref`: face of the solid's `polygonsList`; deleted with the solid.
        _RingSideTest(_PolyhedralBoundedSolidFace* f1Ref,
                      _PolyhedralBoundedSolidFace* f2Ref);
        ~_RingSideTest();
        /// BORROW: `lRef`: valid during the call; never deleted here.
        int side(_PolyhedralBoundedSolidLoop* lRef);
    };

    /// BORROW: `fRef`: valid during the call; never deleted here.
    static bool canMoveFace(_PolyhedralBoundedSolidFace* fRef);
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
    static bool isWoundAsDisk(_PolyhedralBoundedSolidLoop* loopRef,
                              _PolyhedralBoundedSolidFace* faceRef);
    /// BORROW: `loopRef`, `faceRef`: valid during the call; never deleted here.
    static bool isWoundAsHole(_PolyhedralBoundedSolidLoop* loopRef,
                              _PolyhedralBoundedSolidFace* faceRef);
    /// BORROW: `loopRef`, `faceRef`: valid during the call; never deleted here.
    static double windingDot(_PolyhedralBoundedSolidLoop* loopRef,
                             _PolyhedralBoundedSolidFace* faceRef);
    /// BORROW: `f1Ref`, `f2Ref`, `lRef`: valid during the call; never deleted here.
    static bool ringBelongsToOtherHalf(_PolyhedralBoundedSolidFace* f1Ref,
                                       _PolyhedralBoundedSolidFace* f2Ref,
                                       _PolyhedralBoundedSolidLoop* lRef);
    /// BORROW: `fRef`: valid during the call; never deleted here.
    static int outerLoopParityContains(_PolyhedralBoundedSolidFace* fRef,
                                       const Vector3Dd& point);
    /// BORROW: `f1Ref`, `f2Ref`, `lRef`: valid during the call; never deleted here.
    static void traceRingMoveShadowDecision(_PolyhedralBoundedSolidFace* f1Ref,
                                            _PolyhedralBoundedSolidFace* f2Ref,
                                            _PolyhedralBoundedSolidLoop* lRef,
                                            const java::String& site);
    static double shadowProjectedU(const Vector3Dd& p, int dropAxis);
    static double shadowProjectedV(const Vector3Dd& p, int dropAxis);
};

#endif

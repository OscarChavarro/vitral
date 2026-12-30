#ifndef __STL_SOLID_VALIDATOR__
#define __STL_SOLID_VALIDATOR__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.h"

class PolyhedralBoundedSolid;
class _PolyhedralBoundedSolidFace;
class _PolyhedralBoundedSolidLoop;

/**
Checks that a solid can be exported to STL. Internal collaborator of
`StlWriter`.
@throws java::IllegalStateException when it cannot
*/
class _StlSolidValidator {
public:
    /// BORROW: `solidRef`: valid during the call; never deleted here.
    static void validate(PolyhedralBoundedSolid* solidRef);

private:
    _StlSolidValidator() {}

    /// BORROW: `solidRef`: valid during the call; never deleted here.
    static void validateNoDegenerateEdges(
        PolyhedralBoundedSolid* solidRef,
        const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext);
    /// BORROW: `solidRef`: valid during the call; never deleted here.
    static void validateFacesHaveTriangulableLoops(
        PolyhedralBoundedSolid* solidRef,
        const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext);
    /// BORROW: `faceRef`: valid during the call; never deleted here.
    static void validateFaceLoops(
        _PolyhedralBoundedSolidFace* faceRef,
        const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext);
    /// BORROW: `faceRef`, `loopRef`: valid during the call; never deleted here.
    static java::ArrayList<Vector3Dd> collectLoopPoints(
        _PolyhedralBoundedSolidFace* faceRef,
        _PolyhedralBoundedSolidLoop* loopRef,
        int loopIndex);
    /// BORROW: `faceRef`: valid during the call; never deleted here.
    static double projectedLoopAreaMagnitude(
        const java::ArrayList<Vector3Dd>& points,
        _PolyhedralBoundedSolidFace* faceRef);
    static Vector3Dd chooseReferenceAxis(const Vector3Dd& normal);
    /// BORROW: `faceRef`, `loopRef`: valid during the call; never deleted here.
    static java::String buildLoopDiagnostics(
        _PolyhedralBoundedSolidFace* faceRef,
        _PolyhedralBoundedSolidLoop* loopRef,
        int loopIndex,
        double projectedArea,
        double areaTolerance);
};

#endif

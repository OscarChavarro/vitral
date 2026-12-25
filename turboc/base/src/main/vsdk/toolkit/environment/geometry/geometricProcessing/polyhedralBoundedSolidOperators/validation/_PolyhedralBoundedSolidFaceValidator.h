#ifndef __PBS_FACE_VALIDATOR__
#define __PBS_FACE_VALIDATOR__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.h"

class _PolyhedralBoundedSolidFace;

/**
Geometric checks of single faces of a `PolyhedralBoundedSolid`, used to
detect faces that can not be presented as a surface (i.e. by the renderers).

C++ counterpart of Java's `_PolyhedralBoundedSolidFaceValidator`.
*/
class _PolyhedralBoundedSolidFaceValidator {
public:
    /**
    @param faceRef face to check
    @return true if the face is not planar, has no area, or has two
    non-adjacent edges closer than the tolerance of the face
    */
    /// BORROW: `faceRef`: valid during the call; never deleted here.
    static BOOLEAN isSurfaceDegenerate(_PolyhedralBoundedSolidFace* faceRef);

    /**
    @param faceRef face to measure
    @return the sum of the areas of the loops of the face
    */
    /// BORROW: `faceRef`: valid during the call; never deleted here.
    static double faceArea(_PolyhedralBoundedSolidFace* faceRef);

    /**
    @param faceRef face to check
    @param numericContext tolerances of the face
    @return true if two edges of the face that do not share an end point are
    closer than the tolerance
    */
    /// BORROW: `faceRef`: valid during the call; never deleted here.
    static BOOLEAN hasCloseNonAdjacentEdges(
        _PolyhedralBoundedSolidFace* faceRef,
        const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext);

private:
    _PolyhedralBoundedSolidFaceValidator() {}
};

#endif

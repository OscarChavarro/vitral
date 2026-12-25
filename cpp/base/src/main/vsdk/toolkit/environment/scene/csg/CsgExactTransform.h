#ifndef __CSG_EXACT_TRANSFORM__
#define __CSG_EXACT_TRANSFORM__
class Matrix4x4d;
// Homogeneous inverse numerator det(A) * [A^-1, -A^-1 t; 0, 1].
class CsgExactTransform {
public:
    /// BORROW: `aRef`, `bRef`: valid during the call; never deleted here.
    static bool exactSum(const double* aRef, const double* bRef, int count, double& result);
    /// BORROW: `resultRef`: valid during the call; never deleted here.
    static bool inverseNumerator(const Matrix4x4d& forward, double resultRef[4][4]);
};
#endif

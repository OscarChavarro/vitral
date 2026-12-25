#ifndef __CSG_EXACT_TRANSFORM__
#define __CSG_EXACT_TRANSFORM__

#include "vsdk/toolkit/common/VSDK.h"
class Matrix4x4d;
// Homogeneous inverse numerator det(A) * [A^-1, -A^-1 t; 0, 1].
class CsgExactTransform {
public:
    /// BORROW: `aRef`, `bRef`: valid during the call; never deleted here.
    static BOOLEAN exactSum(const double* aRef, const double* bRef, int count, double& result);
    /// BORROW: `resultRef`: valid during the call; never deleted here.
    static BOOLEAN inverseNumerator(const Matrix4x4d& forward, double resultRef[4][4]);
};
#endif

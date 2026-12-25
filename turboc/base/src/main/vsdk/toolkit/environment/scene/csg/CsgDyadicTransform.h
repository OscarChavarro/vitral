#ifndef __CSG_DYADIC_TRANSFORM__
#define __CSG_DYADIC_TRANSFORM__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/scene/csg/CsgDyadic.h"
class Matrix4x4d;
// Exact homogeneous inverse numerator; no intermediate binary64 rounding.
class CsgDyadicTransform {
public:
    /// BORROW: `aRef`, `bRef`: valid during the call; never deleted here.
    static BOOLEAN dot(const CsgDyadic* aRef, const CsgDyadic* bRef, int count, CsgDyadic& result);
    /// BORROW: `resultRef`: valid during the call; never deleted here.
    static BOOLEAN inverseNumerator(const Matrix4x4d& forward, CsgDyadic resultRef[4][4]);
};
#endif

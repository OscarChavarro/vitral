#ifndef __CSG_EXACT_QUADRIC__
#define __CSG_EXACT_QUADRIC__
class Matrix4x4d;
// Coefficient order: xx, yy, zz, xy, xz, yz, x, y, z, constant.
class CsgExactQuadric {
public:
    /// BORROW: `localRef`, `resultRef`: valid during the call; never deleted here.
    static bool world(const double* localRef, const Matrix4x4d& forward, double* resultRef);
};
#endif

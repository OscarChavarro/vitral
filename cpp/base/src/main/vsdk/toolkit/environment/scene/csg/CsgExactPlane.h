#ifndef __CSG_EXACT_PLANE__
#define __CSG_EXACT_PLANE__
class Matrix4x4d;
// Exact sufficient conversion of a local oriented plane to world coefficients.
// Returns false when any binary64 intermediate is not exactly representable.
class CsgExactPlane {
public:
    /// BORROW: `localRef`, `resultRef`: valid during the call; never deleted here.
    static bool world(const double* localRef, const Matrix4x4d& forward, double* resultRef);
};
#endif

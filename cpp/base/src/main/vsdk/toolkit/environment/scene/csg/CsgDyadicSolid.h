#ifndef __CSG_DYADIC_SOLID__
#define __CSG_DYADIC_SOLID__
#include "vsdk/toolkit/environment/scene/csg/CsgDyadic.h"
class Matrix4x4d;
// Exact sufficient certificates; failure never establishes non-equivalence.
class CsgDyadicSolid {
private:
    /// BORROW: `aRef`, `bRef`: valid during the call; never deleted here.
    static bool proportional(const CsgDyadic* aRef, const CsgDyadic* bRef, int count);
    /// BORROW: `localRef`, `resultRef`: valid during the call; never deleted here.
    static bool planeWorld(const double* localRef, const Matrix4x4d& forward, CsgDyadic* resultRef);
    /// BORROW: `localRef`, `resultRef`: valid during the call; never deleted here.
    static bool quadricWorld(const CsgDyadic* localRef, const Matrix4x4d& forward, CsgDyadic* resultRef);
    /// BORROW: `localRef`, `resultRef`: valid during the call; never deleted here.
    static bool quadricLocal(const double* localRef, CsgDyadic* resultRef);
public:
    /// BORROW: `aRef`, `bRef`: valid during the call; never deleted here.
    static bool samePlanes(const double* aRef, const Matrix4x4d& pa, const double* bRef, const Matrix4x4d& pb);
    /// BORROW: `aRef`, `bRef`: valid during the call; never deleted here.
    static bool sameQuadrics(const double* aRef, const Matrix4x4d& pa, const double* bRef, const Matrix4x4d& pb);
    /// BORROW: `qRef`: valid during the call; never deleted here.
    static bool sphereQuadric(double radius, const Matrix4x4d& ps, const double* qRef, const Matrix4x4d& pq);
    static bool sameEllipsoids(double ra, const Matrix4x4d& pa, double rb, const Matrix4x4d& pb);
};
#endif

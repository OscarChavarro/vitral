#ifndef __CSG_SOLID_EQUIVALENCE__
#define __CSG_SOLID_EQUIVALENCE__
class SceneSolid;
class Matrix4x4d;
class Vector3Dd;
class Box;
class Sphere;
class PlanarHalfSpace;
class QuadricSurface;
// Conservative, exact sufficient conditions for equality of toolkit solids.
class CsgSolidEquivalence {
private:
    static bool sameEllipsoidLinear(const Matrix4x4d& a, double radiusA,
        const Matrix4x4d& b, double radiusB);
    static bool sameTranslation(const Matrix4x4d& a, const Matrix4x4d& b);
    /// BORROW: `axesRef`, `signsRef`: valid during the call; never deleted here.
    static bool signedPermutation(const Matrix4x4d& a, const Matrix4x4d& b,
        int* axesRef, int* signsRef);
    /// BORROW: `aRef`, `bRef`: valid during the call; never deleted here.
    static bool proportional(const double* aRef, const double* bRef, int count);
    static bool sameBox(const Box& a, const Matrix4x4d& pa, const Box& b, const Matrix4x4d& pb);
    /// BORROW: `coefficientsRef`: valid during the call; never deleted here.
    static bool axisPlane(const double* coefficientsRef, const Matrix4x4d& placement,
        int& axis, double& scale, double& offset, double& root, bool& positive);
    /// BORROW: `aRef`, `bRef`: valid during the call; never deleted here.
    static bool sameOrientedPlane(const double* aRef, const Matrix4x4d& pa,
        const double* bRef, const Matrix4x4d& pb);
    static bool sameHalfSpace(const PlanarHalfSpace& a, const Matrix4x4d& pa,
        const PlanarHalfSpace& b, const Matrix4x4d& pb);
    static bool sphereQuadric(const Sphere& sphere, const Matrix4x4d& ps,
        const QuadricSurface& quadric, const Matrix4x4d& pq);
    static bool halfSpaceQuadric(const PlanarHalfSpace& plane, const Matrix4x4d& pp,
        const QuadricSurface& quadric, const Matrix4x4d& pq);
    /// BORROW: `resultRef`: valid during the call; never deleted here.
    static bool worldQuadric(const QuadricSurface& quadric, const Matrix4x4d& placement, double* resultRef);
    static bool sameQuadric(const QuadricSurface& a, const Matrix4x4d& pa,
        const QuadricSurface& b, const Matrix4x4d& pb);
public:
    static bool same(const SceneSolid& a, const SceneSolid& b);
};
#endif

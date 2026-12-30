#ifndef __RAY_PICK_INTERVALS__
#define __RAY_PICK_INTERVALS__

#include "vsdk/toolkit/common/VSDK.h"

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/RayFirstHitStatus.h"
class Ray;
class RayCrossingQuery;

/**
Where the line of a ray is inside a union of convex pick volumes (the
spheres around points, the capsules around segments) that give curves and
points a thickness for ray queries. Each volume meets the line in one
interval of its parameter; the boundaries of their union are the points
where the line enters or leaves the union, each one owned by the volume
whose interval ends there.

Package-internal helper of the curve and point geometries.
*/
class _RayPickIntervals {
private:
    ArrayList<double> starts;
    ArrayList<double> ends;
    ArrayList<int> owners;
    ArrayList<double> boundaries;
    ArrayList<int> boundaryOwners;

public:
    _RayPickIntervals();

    /**
    Interval of the line of the ray inside the sphere.
    @return false when the line misses it
    */
    /// BORROW: `startRef`, `endRef`: valid during the call; never deleted here.
    static BOOLEAN sphere(const Ray& ray, const Vector3Dd& center, double radius,
        double* startRef, double* endRef);

    /**
    Interval of the line of the ray inside the capsule of the given radius
    around segment a-b (a cylinder and two half spheres; a sphere when the
    segment has no length).
    @return false when the line misses it
    */
    /// BORROW: `startRef`, `endRef`: valid during the call; never deleted here.
    static BOOLEAN capsule(const Ray& ray, const Vector3Dd& a, const Vector3Dd& b,
        double radius, double* startRef, double* endRef);

    /**
    @return `Hit` when the query can be answered, else why not
    */
    static RayFirstHitStatus::Value validate(const Ray& ray, const RayCrossingQuery& query);

    /** Adds the interval of volume `owner`. */
    void add(int owner, double start, double end);

    /** Computes the boundaries of the union of the intervals added. */
    void merge();

    int getBoundaryCount() const;
    double getBoundary(int index) const;
    int getBoundaryOwner(int index) const;
};

#endif

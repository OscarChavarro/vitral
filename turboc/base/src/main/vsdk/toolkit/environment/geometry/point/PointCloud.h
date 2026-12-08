#ifndef __POINT_CLOUD__
#define __POINT_CLOUD__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Class.h"

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/element/_RayPickVolumes.h"
class PolyhedralBoundedSolid;

/**
A set of points, with a color each or none, as the VRML 97 `PointSet`
(6.36).

A point has no size: for ray queries each one is the sphere of radius
`pickRadius` around it. A ray hits the boundary of the union of the
spheres, with the normal of the sphere it hits; the surface index of a hit
is the index of its point. The bounds include the spheres.

The boundary representation has one shell per point, each one a single
vertex (`mvfs`). The cloud is immutable.
*/
class PointCloud : public Geometry, private _RayPickVolumes {
private:
    ArrayList<Vector3Dd> points;
    ArrayList<ColorRgb> colors;
    double pickRadius;
    BOOLEAN valid;
    Vector3Dd minimum;
    Vector3Dd maximum;

    virtual int getPickVolumeCount() const;
    virtual BOOLEAN pickInterval(int index, const Ray& ray, double* start, double* end) const;
    virtual Vector3Dd pickNormal(int index, const Vector3Dd& p) const;
    virtual BOOLEAN isPickable() const;

public:
    static const Class CLASS;
    virtual const Class *getClass() const;

    /**
    @param colors one per point, or empty for none
    @param pickRadius size of the points for ray queries, positive
    */
    PointCloud(const ArrayList<Vector3Dd>& points,
        const ArrayList<ColorRgb>& colors, double pickRadius);
    virtual ~PointCloud() {}

    const ArrayList<Vector3Dd>& getPoints() const;
    const ArrayList<ColorRgb>& getColors() const;
    double getPickRadius() const;

    /**
    @return false when the cloud has no points, a point is not finite, the
    colors do not match or the pick radius is not positive; then its bounds
    are indeterminate and it has no hits
    */
    BOOLEAN isValid() const;

    virtual BOOLEAN doIntersectionFirstHit(const Ray& inRay, RayHit* outHit) const;
    virtual void doExtraInformation(const Ray& inRay, double inT, RayHit* outHit) const;
    virtual RayCrossingSupport::Value emitRayCrossings(const Ray& ray,
        const RayCrossingQuery& query, RayCrossingSink& sink) const;
    virtual RayFirstHitStatus::Value queryFirstHit(const Ray& ray,
        const RayCrossingQuery& query, RayHit* result,
        RayBoundary* boundary = NULL) const;
    virtual RayFirstHitStatus::Value querySurfaceDetail(const Ray& ray,
        const RayBoundary& boundary, RayHit* hit) const;
    virtual void getBounds(GeometryBounds& result) const;
    virtual double* getMinMax() const;
    virtual Geometry* copyGeometry() const;

    /**
    @return the boundary representation (see the class), owned by the
    caller, or nullptr when the cloud is not valid
    */
    PolyhedralBoundedSolid* exportToPolyhedralBoundedSolid() const;
};

#endif

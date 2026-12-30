#ifndef __POLYLINE_SET__
#define __POLYLINE_SET__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Class.h"

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/curve/Curve.h"
#include "vsdk/toolkit/environment/geometry/element/_RayPickVolumes.h"
class PolyhedralBoundedSolid;

/**
A set of polylines over shared points, as the VRML 97 `IndexedLineSet`
(6.24). Each polyline is a list of point indexes; it is closed when its
last index is its first one. Colors are given per point or per polyline,
or not at all.

A line has no thickness: for ray queries each segment is the capsule of
radius `pickRadius` around it (a polyline of one point is a sphere). A ray
hits the boundary of the union of the capsules, with the normal of the
capsule it hits; the surface index of a hit is the index of its segment,
counting the segments of the polylines in order. The bounds include the
capsules.

The boundary representation is a wire: each polyline is a shell of its own,
its points joined by edges (`mvfs` and `smev`); a closed polyline also
closes its loop (`smef`). The set is immutable.
*/
class PolylineSet : public Curve, private _RayPickVolumes {
private:
    ArrayList<Vector3Dd> points;
    ArrayList<ArrayList<int> > polylines;
    ArrayList<ColorRgb> colors;
    BOOLEAN colorPerVertex;
    double pickRadius;
    BOOLEAN valid;
    ArrayList<int> segmentStarts;
    ArrayList<int> segmentEnds;
    Vector3Dd minimum;
    Vector3Dd maximum;

    static BOOLEAN isValid(const ArrayList<Vector3Dd>& points,
        const ArrayList<ArrayList<int> >& polylines,
        const ArrayList<ColorRgb>& colors, BOOLEAN colorPerVertex,
        double pickRadius);

    virtual int getPickVolumeCount() const;
    /// BORROW: `startRef`, `endRef`: valid during the call; never deleted here.
    virtual BOOLEAN pickInterval(int index, const Ray& ray, double* startRef, double* endRef) const;
    virtual Vector3Dd pickNormal(int index, const Vector3Dd& p) const;
    virtual BOOLEAN isPickable() const;

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    /**
    @param colors one per point when `colorPerVertex`, else one per
    polyline; empty for none
    @param pickRadius thickness of the lines for ray queries, positive
    */
    PolylineSet(const ArrayList<Vector3Dd>& points,
        const ArrayList<ArrayList<int> >& polylines,
        const ArrayList<ColorRgb>& colors, BOOLEAN colorPerVertex,
        double pickRadius);
    virtual ~PolylineSet() {}

    const ArrayList<Vector3Dd>& getPoints() const;
    const ArrayList<ArrayList<int> >& getPolylines() const;
    const ArrayList<ColorRgb>& getColors() const;
    BOOLEAN isColorPerVertex() const;
    double getPickRadius() const;
    int getSegmentCount() const;

    /**
    @return false when an index is out of range, a polyline is empty, the
    colors do not match or the pick radius is not positive; then the set
    has no segments and its bounds are indeterminate
    */
    BOOLEAN isValid() const;

    using Curve::doIntersectionFirstHit;
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    virtual BOOLEAN doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef) const;
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    virtual void doExtraInformation(const Ray& inRay, double inT, RayHit* outHitRef) const;
    virtual RayCrossingSupport::Value emitRayCrossings(const Ray& ray,
        const RayCrossingQuery& query, RayCrossingSink& sink) const;
    /// BORROW: `resultRef`, `boundaryRef`: valid during the call; never deleted here.
    virtual RayFirstHitStatus::Value queryFirstHit(const Ray& ray,
        const RayCrossingQuery& query, RayHit* resultRef,
        RayBoundary* boundaryRef = NULL) const;
    /// BORROW: `hitRef`: valid during the call; never deleted here.
    virtual RayFirstHitStatus::Value querySurfaceDetail(const Ray& ray,
        const RayBoundary& boundary, RayHit* hitRef) const;
    virtual void getBounds(GeometryBounds& result) const;
    /// OWN (return): new object; the caller deletes it.
    virtual double* getMinMax() const;
    /// OWN (return): new object; the caller deletes it.
    virtual Geometry* copyGeometry() const;
    /// OWN (return): new object; the caller deletes it.
    virtual Calligraphic3DBuffer* exportToCalligraphic3DBuffer();

    /**
    @return the wire boundary representation (see the class), owned by the
    caller, or nullptr when the set is not valid
    */
    /// OWN (return): new solid, null when it can not be built; the caller deletes it.
    PolyhedralBoundedSolid* exportToPolyhedralBoundedSolid() const;
};

#endif

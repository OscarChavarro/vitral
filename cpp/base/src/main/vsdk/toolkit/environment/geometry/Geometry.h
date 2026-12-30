//= References:                                                             =
//= [HART1996a] Hart, John C. "Sphere Tracing: A Geometric Method for the   =
//=     Antialiased Ray Tracing of Implicit Surfaces", The Visual           =
//=     Computer 12, 1996.                                                  =
//=     PDF: doc/references/[HART1996a]_*.pdf                               =
//= [GALI2020] Galin, Eric, Guerin, Eric, Paris, Axel and Peytavie, Adrien. =
//=     "Segment Tracing Using Local Lipschitz Bounds", Computer Graphics   =
//=     Forum 39(2), Eurographics 2020, 2020.                               =
//=     PDF: doc/references/[GALI2020]_*.pdf                                =

#ifndef __GEOMETRY__
#define __GEOMETRY__

#include "vsdk/toolkit/common/Entity.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/processing/Containment.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingSink.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingSupport.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidQueryStatus.h"
#include "vsdk/toolkit/environment/geometry/element/RayFirstHitStatus.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryContainment.h"
#include "vsdk/toolkit/environment/geometry/element/SignedDistanceQuality.h"
class IntervalField;
class LipschitzField;
class VoxelDistanceField;
class GeometryBounds;
class RayQueryWorkspace;
class RayBoundary;
class RaySolidClassification;
class Ray;
class RayHit;

class Geometry : public Entity {
public:
    static constexpr int INSIDE = static_cast<int>(Containment::INSIDE);
    static constexpr int LIMIT = static_cast<int>(Containment::LIMIT);
    static constexpr int OUTSIDE = static_cast<int>(Containment::OUTSIDE);

    virtual ~Geometry() {}

    // An independent mathematical copy, or nullptr when copying is unsupported.
    /// OWN (return): new object; the caller deletes it.
    virtual Geometry* copyGeometry() const { return nullptr; }

    // Unsupported is distinct from an empty sequence of crossings.
    virtual RayCrossingSupport emitRayCrossings(
        const Ray&, const RayCrossingQuery&, RayCrossingSink&) const
    { return RayCrossingSupport::Unsupported; }

    // Full solid membership over the query interval; never infer interior from
    // surface hits alone. Unsupported geometries leave result empty.
    virtual RaySolidQueryStatus classifyRay(const Ray&, const RayCrossingQuery&,
        RaySolidClassification& result) const;

    // Inclusive explicit interval; unsupported implementations clear output.
    /// BORROW: `boundaryRef`: valid during the call; never deleted here.
    virtual RayFirstHitStatus queryFirstHit(const Ray&, const RayCrossingQuery&, RayHit*,
        RayBoundary* boundaryRef = nullptr) const;

    // Resolve detail for a boundary in this geometry's local coordinates.
    // Hit means evaluated; unsupported and numerical failures remain explicit.
    virtual RayFirstHitStatus querySurfaceDetail(const Ray&, const RayBoundary&, RayHit*) const;

    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    virtual bool doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef) const = 0;
    // doIntersectionFirstHit with the scratch of the calling thread: a
    // geometry whose query needs working storage (traversal stacks) takes it
    // from the workspace, so concurrent queries over one geometry only read
    // it. The default ignores the workspace; nullptr means temporary scratch
    // (cold callers).
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    /// BORROW: `workspaceRef`: kept in attribute `workspaceRef` (see its owner); never deleted
    /// here.
    virtual bool doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef,
        RayQueryWorkspace* workspaceRef) const;
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    virtual void doExtraInformation(const Ray& inRay, double inT, RayHit* outHitRef) const;
    virtual int computeQuantitativeInvisibility(const Vector3Dd& origin, const Vector3Dd& p);
    // Unsupported is explicit; legacy getMinMax remains available.
    virtual void getBounds(GeometryBounds& result) const;
    /// OWN (return): new object; the caller deletes it.
    virtual double* getMinMax() const = 0;
    // Typed containment; unsupported is explicit here.
    virtual GeometryContainment classifyPoint(const Vector3Dd&, double distanceTolerance) const;
    // Certified local-space classification of the closed ball of radius
    // distanceTolerance around the point. Inside/Outside: the whole ball lies
    // strictly in the interior/exterior. Boundary: a boundary point lies within
    // the ball. Anything not proven, including at zero tolerance, is Indeterminate.
    virtual GeometryContainment classifyPointCertified(const Vector3Dd&, double distanceTolerance) const;
    // Certified classification of the closed axis-aligned local box
    // center +/- halfWidths: Inside/Outside only when the whole box lies strictly
    // in the interior/exterior; never Boundary. Other results are Indeterminate.
    virtual GeometryContainment classifyBoxCertified(const Vector3Dd& center, const Vector3Dd& halfWidths) const;
    /**
    @return what `signedDistance` gives for this geometry with its current
    parameters: `Unsupported` unless a class says otherwise
    */
    virtual SignedDistanceQuality getSignedDistanceQuality() const;
    /**
    Signed distance from a point to the surface, in local coordinates:
    negative inside, zero on the surface and positive outside. Its magnitude
    never exceeds the distance to the surface, so a ray can advance by it
    without crossing the surface; with quality `Exact` it is that distance.
    It writes nothing in the geometry: several threads can call it.
    @return NaN when the quality is `Unsupported`
    */
    virtual double signedDistance(const Vector3Dd& point) const;
    /**
    How far `signedDistance` is from a function that changes by no more than
    the distance between two points: at least 1. There is one of these functions
    with the same sides, and with values that are not smaller than those of
    `signedDistance`, nor larger by more than this factor.
    @return 1 by default, for the distances that are such a function
    */
    virtual double getSignedDistanceSpread() const;
    /**
    Computes what `signedDistance` needs, if the geometry changed since the
    last time. The geometries that need it are `Unsupported` until then. It
    writes in the geometry: it is called before the threads that render.
    */
    virtual void prepareSignedDistance();
    /**
    Surface data where `signedDistance` is zero, as `doExtraInformation`: the
    same data, unless the distance describes another surface.
    */
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    virtual void doSignedDistanceInformation(const Ray& ray, double t, RayHit* outHitRef) const;
    /**
    @return true if `signedDistance` is a convex function: along any line, its
    slope never decreases. Then a ray that no longer approaches the surface
    will not reach it ([HART1996a], section 2.6.5)
    */
    virtual bool isSignedDistanceConvex() const;
    /**
    How far a ray may advance from a position without crossing the surface,
    looking only at the segment in front of it ([GALI2020], section 3.2): with a
    field, its value divided by the slope towards the surface; otherwise the
    distance or, towards a convex solid, up to its tangent plane.
    @param ray in local coordinates, with a direction of any length
    @param t position of the ray
    @param length of the segment, in units of t; the result is never larger
    @return a length in units of t, negative when the position is inside
    */
    virtual double signedAdvance(const Ray& ray, double t, double length) const;
    /**
    @return the field of this geometry in local coordinates, when it has one
    with known bounds, or null
    */
    /// BORROW (return): this geometry; never deleted by the caller.
    virtual const LipschitzField* getLipschitzField() const { return nullptr; }
    /** @return the same field, when it can be evaluated with intervals, or null */
    /// BORROW (return): this geometry; never deleted by the caller.
    virtual const IntervalField* getIntervalField() const { return nullptr; }
    /** @return the sampled distances of a prepared volume of voxels, or null */
    /// BORROW (return): of this geometry; never deleted by the caller.
    virtual const VoxelDistanceField* getVoxelDistanceField() const { return nullptr; }
    // Legacy integer predicate kept for parity with the Java port. It is not
    // the typed contract: its tolerance band is family specific, the default
    // reports OUTSIDE for unsupported geometries, and surfaces report LIMIT only
    // on the surface. Typed scene and CSG queries never consult it. Adapters for
    // solids introduced with the typed contract raise when a typed result has
    // no integer representation.
    virtual int doContainmentTest(const Vector3Dd& p, double distanceTolerance);
};

#endif

#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/element/LipschitzField.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidClassification.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"

// Definitions needed by C++11 when the constants are bound to references
// (i.e. by the comparisons of the tests)
constexpr int Geometry::INSIDE;
constexpr int Geometry::LIMIT;
constexpr int Geometry::OUTSIDE;

/** Relative error of the difference of two distances */
static const double DISTANCE_ROUNDING = 1e-15;

void Geometry::doExtraInformation(const Ray&, double, RayHit*) const {}
bool Geometry::doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef, RayQueryWorkspace*) const
{
    return doIntersectionFirstHit(inRay, outHitRef);
}
int Geometry::computeQuantitativeInvisibility(const Vector3Dd&, const Vector3Dd&) { return 0; }
int Geometry::doContainmentTest(const Vector3Dd&, double) { return OUTSIDE; }


RaySolidQueryStatus Geometry::classifyRay(const Ray&, const RayCrossingQuery&,
    RaySolidClassification& result) const
{
    result.clear();
    return RaySolidQueryStatus::Unsupported;
}

void Geometry::getBounds(GeometryBounds& result) const { result.setUnsupported(); }

RayFirstHitStatus Geometry::queryFirstHit(const Ray&, const RayCrossingQuery&, RayHit* resultRef,
    RayBoundary* boundaryRef) const
{
    if (resultRef) resultRef->clear();
    if (boundaryRef) *boundaryRef = RayBoundary();
    return RayFirstHitStatus::Unsupported;
}

RayFirstHitStatus Geometry::querySurfaceDetail(const Ray&, const RayBoundary&, RayHit* resultRef) const
{
    if (resultRef) resultRef->clear();
    return RayFirstHitStatus::Unsupported;
}

GeometryContainment Geometry::classifyPointCertified(const Vector3Dd&, double) const
{
    return GeometryContainment::Unsupported;
}

GeometryContainment Geometry::classifyBoxCertified(const Vector3Dd&, const Vector3Dd&) const
{
    return GeometryContainment::Unsupported;
}

GeometryContainment Geometry::classifyPoint(const Vector3Dd&, double) const
{ return GeometryContainment::Unsupported; }

SignedDistanceQuality Geometry::getSignedDistanceQuality() const { return SignedDistanceQuality::Unsupported; }

double Geometry::signedDistance(const Vector3Dd&) const { return java::Double::NaN; }

double Geometry::getSignedDistanceSpread() const { return 1; }

void Geometry::prepareSignedDistance() {}

void Geometry::doSignedDistanceInformation(const Ray& ray, double t, RayHit* outHitRef) const
{
    doExtraInformation(ray, t, outHitRef);
}

bool Geometry::isSignedDistanceConvex() const { return false; }

double Geometry::signedAdvance(const Ray& ray, double t, double length) const
{
    double value;
    double advance;
    /// BORROW: this geometry; valid in this function; never deleted here.
    const LipschitzField* fieldRef = getLipschitzField();
    if ( fieldRef != nullptr ) {
        double lowest;
        double highest;
        fieldRef->sampleSegment(ray.getOrigin(), ray.getDirection(), t, length, value, lowest, highest);
        const double towardsSurface = value > 0 ? -lowest : highest;
        const double magnitude = java::Math::abs(value);
        advance = towardsSurface * length > magnitude ? magnitude / towardsSurface : length;
        return value < 0 ? -advance : value > 0 ? advance : 0;
    }

    const Vector3Dd point = ray.getOrigin().add(ray.getDirection().multiply(t));
    value = signedDistance(point);
    advance = java::Math::abs(value) / ray.getDirection().length();
    if ( value > 0 && isSignedDistanceConvex() ) {
        // The slope of a convex function never decreases: that since a position behind is a bound of the
        // next ones ([HART1996a], section 2.6.5). On the surface it is only rounding, which is added
        const double rounding = DISTANCE_ROUNDING * (java::Math::abs(point.x()) + java::Math::abs(point.y()) +
            java::Math::abs(point.z()) + value);
        const double decrease =
            signedDistance(ray.getOrigin().add(ray.getDirection().multiply(t - advance))) - value + rounding;
        advance = decrease * length > value * advance ? java::Math::max(advance, value * advance / decrease) : length;
    }
    advance = java::Math::min(advance, length);
    return value < 0 ? -advance : advance;
}

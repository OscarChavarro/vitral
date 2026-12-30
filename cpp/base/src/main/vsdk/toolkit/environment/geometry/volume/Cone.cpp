//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =
//= [ROTH1982] Roth Scott D. "Ray Casting for Modeling Solids", Computer    =
//=     Graphics and Image Processing 18(2), 1982.                          =
//= [HART1996a] Hart, John C. "Sphere Tracing: A Geometric Method for the   =
//=     Antialiased Ray Tracing of Implicit Surfaces", The Visual           =
//=     Computer 12, 1996.                                                  =
//=     PDF: doc/references/[HART1996a]_*.pdf                               =

#include <cmath>

#include "vsdk/toolkit/environment/geometry/volume/PlanarDistance.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidClassification.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/volume/Tube.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "java/lang/Double.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerConstructions.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
// Larger than any valid distance
static const double NO_HIT = 1e308;

Cone::Cone(double bottomRadius, double topRadius, double height) :
    Cone(bottomRadius, topRadius, height, true, true, true) {
}

Cone::Cone(double bottomRadius, double topRadius, double height,
    bool withSide, bool withBottom, bool withTop) :
    bottomRadius(bottomRadius), topRadius(topRadius), height(height),
    withSide(withSide), withBottom(withBottom), withTop(withTop) {
    addControlSpecification("double;bottomRadius;(0, INFINITE)",
        &Cone::getBottomRadius, &Cone::setBottomRadius);
    addControlSpecification("double;topRadius;[0, INFINITE)",
        &Cone::getTopRadius, &Cone::setTopRadius);
    addControlSpecification("double;height;(0, INFINITE)",
        &Cone::getHeight, &Cone::setHeight);
}

double Cone::sq(double v){ return v*v; }

double Cone::getBottomRadius() const { return bottomRadius; }
double Cone::getTopRadius() const { return topRadius; }
double Cone::getHeight() const { return height; }
void Cone::setBottomRadius(double value) { bottomRadius = value; }
void Cone::setTopRadius(double value) { topRadius = value; }
void Cone::setHeight(double value) { height = value; }
bool Cone::hasSide() const { return withSide; }
bool Cone::hasBottom() const { return withBottom; }
bool Cone::hasTop() const { return withTop; }

bool Cone::isClosed() const {
    return withSide && (withBottom || !(bottomRadius > 0)) &&
        (withTop || !(topRadius > 0));
}

bool Cone::hasValidParameters() const {
    return java::Double::isFinite(bottomRadius) &&
        java::Double::isFinite(topRadius) && java::Double::isFinite(height) &&
        height > 0 && bottomRadius >= 0 && topRadius >= 0 &&
        (bottomRadius > 0 || topRadius > 0);
}

double Cone::lateralSurfaceDistance(const Ray& ray, double afterT) const {
    double ox = ray.getOrigin().x(), oy = ray.getOrigin().y(), oz = ray.getOrigin().z();
    double dx = ray.getDirection().x(), dy = ray.getDirection().y(), dz = ray.getDirection().z();
    double slope = (topRadius - bottomRadius) / height;
    double radiusAtOrigin = bottomRadius + slope*oz;
    double radiusChange = slope*dz;

    // A*t^2 + 2*B*t + C = 0
    double A = sq(dx) + sq(dy) - sq(radiusChange);
    double B = dx*ox + dy*oy - radiusChange*radiusAtOrigin;
    double C = sq(ox) + sq(oy) - sq(radiusAtOrigin);
    double discriminant = sq(B) - A*C;
    if (!(discriminant >= 0)) return NO_HIT;

    // This form has no cancellation, and the second root is still right
    // when A is 0 (a ray parallel to a line of the surface)
    double root = std::sqrt(discriminant);
    double q = B > 0 ? -B - root : root - B;
    if (q == 0) return NO_HIT;
    double t0 = A != 0 ? q / A : NO_HIT;
    double t1 = C / q;
    double nearT = t0 < t1 ? t0 : t1;
    double farT = t0 < t1 ? t1 : t0;
    if (isOnLateralSurface(oz, dz, nearT, afterT)) return nearT;
    return isOnLateralSurface(oz, dz, farT, afterT) ? farT : NO_HIT;
}

bool Cone::isOnLateralSurface(double oz, double dz, double t, double afterT) const {
    if (!(t > afterT) || t >= NO_HIT) return false;
    double z = oz + dz*t;
    return z >= 0 && z <= height;
}

double Cone::capDistance(const Ray& ray, double z, double radius,
    double afterT) {
    double dz = ray.getDirection().z();
    if (dz == 0 || !(radius > 0)) return NO_HIT;
    double t = (z - ray.getOrigin().z()) / dz;
    if (!(t > afterT)) return NO_HIT;
    double x = ray.getOrigin().x() + ray.getDirection().x()*t;
    double y = ray.getOrigin().y() + ray.getDirection().y()*t;
    return sq(x) + sq(y) <= sq(radius) ? t : NO_HIT;
}

Ray* Cone::doIntersectionFirstHit(const Ray& inOutRay) const {
    RayHit hit;
    if (doIntersectionFirstHit(inOutRay, &hit) && hit.getRay() != nullptr) {
        return new Ray(*hit.getRay());
    }
    return nullptr;
}

double Cone::firstSurfaceHit(const Ray& ray, double afterT, int& part) const {
    double lateralT = withSide ? lateralSurfaceDistance(ray, afterT) : NO_HIT;
    double bottomT = withBottom ? capDistance(ray, 0, bottomRadius, afterT) : NO_HIT;
    double topT = withTop ? capDistance(ray, height, topRadius, afterT) : NO_HIT;
    double t = lateralT;
    if (bottomT < t) t = bottomT;
    if (topT < t) t = topT;

    // On a tie the disks win, as their normal is exact
    if (t >= NO_HIT) part = PART_NONE;
    else if (t == bottomT) part = PART_BOTTOM;
    else if (t == topT) part = PART_TOP;
    else part = PART_SIDE;
    return t;
}

bool Cone::doIntersectionFirstHit(const Ray& inOutRay, RayHit* outHitRef) const {
    if (!(height > 0) || !(bottomRadius >= 0) || !(topRadius >= 0)) return false;

    int part = PART_NONE;
    double t = firstSurfaceHit(inOutRay, VSDK::EPSILON, part);

    if (t >= NO_HIT) return false;
    if (outHitRef == nullptr) return true;
    if (!outHitRef->needsAnySurfaceData() && !outHitRef->shouldStoreRay()) {
        outHitRef->setHitDistance(t);
        return true;
    }
    outHitRef->setRay(inOutRay.withT(t));
    if (outHitRef->needsAnySurfaceData()) setHitData(inOutRay, t, part, outHitRef);
    return true;
}

void Cone::setHitData(const Ray& ray, double t, int part, RayHit* outHitRef) const {
    double x = ray.getOrigin().x() + ray.getDirection().x()*t;
    double y = ray.getOrigin().y() + ray.getDirection().y()*t;
    double z = ray.getOrigin().z() + ray.getDirection().z()*t;
    if (part == PART_BOTTOM) {
        outHitRef->setPoint(Vector3Dd(x, y, 0));
        outHitRef->setNormal(Vector3Dd(0, 0, -1));
    }
    else if (part == PART_TOP) {
        outHitRef->setPoint(Vector3Dd(x, y, height));
        outHitRef->setNormal(Vector3Dd(0, 0, 1));
    }
    else {
        double slope = (topRadius - bottomRadius) / height;
        outHitRef->setPoint(Vector3Dd(x, y, z));
        outHitRef->setNormal(Vector3Dd(x, y, -slope*(bottomRadius + slope*z)).normalized());
    }
    outHitRef->setTangent(Vector3Dd(0, 0, 0));
    outHitRef->setU(0);
    outHitRef->setV(0);
    outHitRef->setMaterialIndex(-1);
}

double Cone::nearestPart(const Vector3Dd& p, int& part) const {
    part = PART_NONE;
    if (!(height > 0) || !(bottomRadius >= 0) || !(topRadius >= 0)) return NO_HIT;

    double radius = std::sqrt(sq(p.x()) + sq(p.y()));
    double slope = (topRadius - bottomRadius) / height;
    double bottomDistance = withBottom && bottomRadius > 0 ?
        std::fabs(p.z()) + java::Math::max(0.0, radius - bottomRadius) : NO_HIT;
    double topDistance = withTop && topRadius > 0 ?
        std::fabs(p.z() - height) + java::Math::max(0.0, radius - topRadius) : NO_HIT;
    double sideDistance = withSide ?
        std::fabs(radius - (bottomRadius + slope*p.z())) / std::sqrt(1 + sq(slope)) +
        java::Math::max(0.0, java::Math::max(-p.z(), p.z() - height)) : NO_HIT;

    // On a tie the disks win, as in firstSurfaceHit
    if (bottomDistance < NO_HIT && bottomDistance <= topDistance && bottomDistance <= sideDistance) {
        part = PART_BOTTOM;
        return bottomDistance;
    }
    if (topDistance < NO_HIT && topDistance <= sideDistance) {
        part = PART_TOP;
        return topDistance;
    }
    if (sideDistance < NO_HIT) part = PART_SIDE;
    return sideDistance;
}

double Cone::distanceToSurface(const Vector3Dd& p) const {
    int part = PART_NONE;
    return nearestPart(p, part);
}

void Cone::doExtraInformation(const Ray& inRay, double inT, RayHit* outDataRef) const {
    if (outDataRef == nullptr) return;
    // The distance may be that of any surface that the ray crosses, not only
    // the first one: it depends on the solid that the cone is part of
    int part = PART_NONE;
    nearestPart(inRay.getOrigin().add(inRay.getDirection().multiply(inT)), part);
    if (part == PART_NONE) return;
    RayHit hit;
    hit.setRay(inRay.withT(inT));
    setHitData(inRay, inT, part, &hit);
    outDataRef->clone(hit);
}

/**
Check the general interface contract in superclass method
Geometry.doContainmentTest. The cone (or truncated cone, or cylinder)
has its axis along Z, its base of radius `bottomRadius` at z = 0 and its
top of radius `topRadius` at z = `height`. The distance to the side is
measured perpendicular to the side, so the tolerance is the same for the
side and for the caps.
@param p point to classify, in the space of the cone
@param distanceTolerance distance to the surface of the cone under which
the point is classified as `LIMIT`
@return INSIDE, OUTSIDE or LIMIT constant value
*/
int Cone::doContainmentTest(const Vector3Dd& p, double distanceTolerance)
{
    if ( height <= 0 ) {
        return OUTSIDE;
    }
    double z = p.z();
    double radialDistance = std::sqrt(p.x() * p.x() + p.y() * p.y());
    double radiusAtZ = bottomRadius + (topRadius - bottomRadius) * (z / height);
    double radiusChange = bottomRadius - topRadius;
    double sideCosine = height / std::sqrt(height * height + radiusChange * radiusChange);
    double sideDistance = (radialDistance - radiusAtZ) * sideCosine;

    if ( !isClosed() ) {
        bool nearSide = withSide && z >= -distanceTolerance &&
            z <= height + distanceTolerance &&
            std::fabs(sideDistance) <= distanceTolerance;
        bool nearBottom = withBottom && bottomRadius > 0 &&
            std::fabs(z) <= distanceTolerance &&
            radialDistance <= bottomRadius + distanceTolerance;
        bool nearTop = withTop && topRadius > 0 &&
            std::fabs(z - height) <= distanceTolerance &&
            radialDistance <= topRadius + distanceTolerance;
        return nearSide || nearBottom || nearTop ? LIMIT : OUTSIDE;
    }
    if ( z < -distanceTolerance || z > height + distanceTolerance ||
         sideDistance > distanceTolerance ) {
        return OUTSIDE;
    }
    if ( z > distanceTolerance && z < height - distanceTolerance &&
         sideDistance < -distanceTolerance ) {
        return INSIDE;
    }
    return LIMIT;
}

//= Ray crossing and classification interface ============================

void Cone::fillSurfaceData(const Ray& ray, double t, int part, RayHit* hitRef) const {
    hitRef->beginDetailEvaluation();
    Vector3Dd p = ray.getOrigin().add(ray.getDirection().multiply(t));
    Vector3Dd normal;
    if (part == PART_BOTTOM) {
        p = Vector3Dd(p.x(), p.y(), 0);
        normal = Vector3Dd(0, 0, -1);
    }
    else if (part == PART_TOP) {
        p = Vector3Dd(p.x(), p.y(), height);
        normal = Vector3Dd(0, 0, 1);
    }
    else {
        double slope = (topRadius - bottomRadius) / height;
        normal = Vector3Dd(p.x(), p.y(), -slope*(bottomRadius + slope*p.z()));
    }
    if (hitRef->needsPoint()) {
        hitRef->setPoint(p);
        hitRef->markDetailAvailable(RayHit::DETAIL_POINT);
    }
    // The apex has no normal
    if (hitRef->needsNormal() && normal.length() > 0) {
        hitRef->setNormal(normal.normalized());
        hitRef->markDetailAvailable(RayHit::DETAIL_NORMAL);
    }
}

bool Cone::validateQuery(const Ray& ray, const RayCrossingQuery& query,
    RayFirstHitStatus& failure) const {
    if (java::Double::isNaN(query.getMinT()) || java::Double::isNaN(query.getMaxT()) ||
        query.getMinT() > query.getMaxT() ||
        !java::Double::isFinite(query.getMinimumChordSquared()) ||
        query.getMinimumChordSquared() < 0 ||
        java::Double::isNaN(query.getMinimumExteriorApproach())) {
        failure = RayFirstHitStatus::InvalidInput;
        return true;
    }
    if (query.getMinimumChordSquared() != 0 ||
        query.getMinimumExteriorApproach() != java::Double::NEGATIVE_INFINITY) {
        failure = RayFirstHitStatus::Unsupported;
        return true;
    }
    Vector3Dd o = ray.getOrigin();
    Vector3Dd d = ray.getDirection();
    if (!java::Double::isFinite(o.x()) || !java::Double::isFinite(o.y()) ||
        !java::Double::isFinite(o.z()) || !java::Double::isFinite(d.x()) ||
        !java::Double::isFinite(d.y()) || !java::Double::isFinite(d.z()) ||
        (d.x() == 0 && d.y() == 0 && d.z() == 0) || !hasValidParameters()) {
        failure = RayFirstHitStatus::InvalidInput;
        return true;
    }
    return false;
}

bool Cone::interiorInterval(const Ray& ray, double* startRef, double* endRef) const {
    const double infinity = java::Double::POSITIVE_INFINITY;
    double ox = ray.getOrigin().x(), oy = ray.getOrigin().y(), oz = ray.getOrigin().z();
    double dx = ray.getDirection().x(), dy = ray.getDirection().y(), dz = ray.getDirection().z();

    // Slab 0 <= z <= height
    double slabStart = -infinity;
    double slabEnd = infinity;
    if (dz == 0) {
        if (oz < 0 || oz > height) return false;
    }
    else {
        double t0 = -oz / dz;
        double t1 = (height - oz) / dz;
        slabStart = t0 < t1 ? t0 : t1;
        slabEnd = t0 < t1 ? t1 : t0;
    }

    // Inside the quadric of the side: A*t^2 + 2*B*t + C <= 0. Between both
    // caps the radius is not negative, so only the nappe of the cone is there
    double slope = (topRadius - bottomRadius) / height;
    double radiusAtOrigin = bottomRadius + slope*oz;
    double radiusChange = slope*dz;
    double A = sq(dx) + sq(dy) - sq(radiusChange);
    double B = dx*ox + dy*oy - radiusChange*radiusAtOrigin;
    double C = sq(ox) + sq(oy) - sq(radiusAtOrigin);
    double pieces[2][2];
    int count = 1;
    pieces[0][0] = -infinity;
    pieces[0][1] = infinity;
    if (A == 0) {
        if (B == 0) {
            if (C > 0) return false;
        }
        else if (B > 0) {
            pieces[0][1] = -C / (2*B);
        }
        else {
            pieces[0][0] = -C / (2*B);
        }
    }
    else {
        double discriminant = sq(B) - A*C;
        if (!(discriminant >= 0)) {
            if (A > 0) return false;
        }
        else {
            double root = std::sqrt(discriminant);
            double q = B > 0 ? -B - root : root - B;
            double r0 = q / A;
            double r1 = q != 0 ? C / q : r0;
            double low = r0 < r1 ? r0 : r1;
            double high = r0 < r1 ? r1 : r0;
            if (A > 0) {
                pieces[0][0] = low;
                pieces[0][1] = high;
            }
            else {
                pieces[0][1] = low;
                pieces[1][0] = high;
                pieces[1][1] = infinity;
                count = 2;
            }
        }
    }

    // The cone is convex: of the two pieces outside a steep line's roots,
    // only one keeps a length inside the slab
    bool found = false;
    for (int i = 0; i < count; i++) {
        double s = pieces[i][0] > slabStart ? pieces[i][0] : slabStart;
        double e = pieces[i][1] < slabEnd ? pieces[i][1] : slabEnd;
        if (!(s <= e)) continue;
        if (!found || e - s > *endRef - *startRef) {
            *startRef = s;
            *endRef = e;
            found = true;
        }
    }
    return found;
}

int Cone::surfaceHits(const Ray& ray, double hitsRef[4]) const {
    const double infinity = java::Double::POSITIVE_INFINITY;
    double oz = ray.getOrigin().z();
    double dz = ray.getDirection().z();
    int count = 0;

    if (withSide) {
        double ox = ray.getOrigin().x(), oy = ray.getOrigin().y();
        double dx = ray.getDirection().x(), dy = ray.getDirection().y();
        double slope = (topRadius - bottomRadius) / height;
        double radiusAtOrigin = bottomRadius + slope*oz;
        double radiusChange = slope*dz;
        double A = sq(dx) + sq(dy) - sq(radiusChange);
        double B = dx*ox + dy*oy - radiusChange*radiusAtOrigin;
        double C = sq(ox) + sq(oy) - sq(radiusAtOrigin);
        double roots[2];
        int rootCount = 0;
        if (A == 0) {
            if (B != 0) roots[rootCount++] = -C / (2*B);
        }
        else {
            double discriminant = sq(B) - A*C;
            if (discriminant >= 0) {
                double root = std::sqrt(discriminant);
                double q = B > 0 ? -B - root : root - B;
                roots[rootCount++] = q / A;
                if (q != 0) roots[rootCount++] = C / q;
            }
        }
        for (int i = 0; i < rootCount; i++) {
            double z = oz + dz*roots[i];
            if (z >= 0 && z <= height && roots[i] > -infinity && roots[i] < infinity) {
                hitsRef[count++] = roots[i];
            }
        }
    }
    double caps[2][3] = {
        { withBottom ? 1.0 : 0.0, 0.0, bottomRadius },
        { withTop ? 1.0 : 0.0, height, topRadius }
    };
    for (int i = 0; i < 2; i++) {
        if (caps[i][0] == 0 || dz == 0 || !(caps[i][2] > 0)) continue;
        double t = (caps[i][1] - oz) / dz;
        double x = ray.getOrigin().x() + ray.getDirection().x()*t;
        double y = ray.getOrigin().y() + ray.getDirection().y()*t;
        if (sq(x) + sq(y) <= sq(caps[i][2])) hitsRef[count++] = t;
    }

    // Insertion sort, dropping repeated parameters (a rim hit twice)
    int unique = 0;
    for (int i = 0; i < count; i++) {
        double t = hitsRef[i];
        int j = unique;
        bool repeated = false;
        for (int k = 0; k < unique; k++) {
            if (hitsRef[k] == t) repeated = true;
        }
        if (repeated) continue;
        while (j > 0 && hitsRef[j - 1] > t) {
            hitsRef[j] = hitsRef[j - 1];
            j--;
        }
        hitsRef[j] = t;
        unique++;
    }
    return unique;
}

RayCrossingSupport Cone::emitRayCrossings(const Ray& ray,
    const RayCrossingQuery& query, RayCrossingSink& sink) const {
    RayFirstHitStatus invalid;
    if (validateQuery(ray, query, invalid)) {
        return invalid == RayFirstHitStatus::Unsupported ?
            RayCrossingSupport::Unsupported : RayCrossingSupport::InvalidInput;
    }
    if (isClosed()) {
        double start = 0;
        double end = 0;
        if (!interiorInterval(ray, &start, &end)) {
            return RayCrossingSupport::Supported;
        }
        if (!java::Double::isFinite(start) || !java::Double::isFinite(end)) {
            return RayCrossingSupport::Indeterminate;
        }
        if (start == end) {
            if (start >= query.getMinT() && start <= query.getMaxT()) {
                sink.crossing(RayCrossing(start, this, RayCrossingKind::Tangent));
            }
            return RayCrossingSupport::Supported;
        }
        if (start >= query.getMinT() && start <= query.getMaxT()) {
            sink.crossing(RayCrossing(start, this, RayCrossingKind::Entering));
        }
        if (end >= query.getMinT() && end <= query.getMaxT()) {
            sink.crossing(RayCrossing(end, this, RayCrossingKind::Leaving));
        }
        return RayCrossingSupport::Supported;
    }

    double hits[4];
    int count = surfaceHits(ray, hits);
    for (int i = 0; i < count; i++) {
        if (!java::Double::isFinite(hits[i])) return RayCrossingSupport::Indeterminate;
    }
    for (int i = 0; i < count; i++) {
        if (hits[i] >= query.getMinT() && hits[i] <= query.getMaxT()) {
            sink.crossing(RayCrossing(hits[i], this, RayCrossingKind::Tangent));
        }
    }
    return RayCrossingSupport::Supported;
}

RayFirstHitStatus Cone::queryFirstHit(const Ray& ray,
    const RayCrossingQuery& query, RayHit* resultRef, RayBoundary* boundaryRef) const {
    if (resultRef != nullptr) resultRef->clear();
    if (boundaryRef != nullptr) *boundaryRef = RayBoundary();
    RayFirstHitStatus invalid;
    if (validateQuery(ray, query, invalid)) return invalid;

    // The first hit at or after minT: searched strictly after the parameter
    // just below minT
    int part = PART_NONE;
    double t = firstSurfaceHit(ray,
        java::Math::nextAfter(query.getMinT(), java::Double::NEGATIVE_INFINITY), part);
    if (t >= NO_HIT || t > query.getMaxT()) return RayFirstHitStatus::Miss;
    if (boundaryRef != nullptr) *boundaryRef = RayBoundary(t, this);
    if (resultRef != nullptr) {
        resultRef->setHitDistance(t);
        if (resultRef->shouldStoreRay()) resultRef->setRay(ray.withT(t));
        if (resultRef->needsAnySurfaceData()) fillSurfaceData(ray, t, part, resultRef);
    }
    return RayFirstHitStatus::Hit;
}

RayFirstHitStatus Cone::querySurfaceDetail(const Ray& ray,
    const RayBoundary& boundary, RayHit* hitRef) const {
    if (hitRef != nullptr) hitRef->clear();
    if (hitRef == nullptr || boundary.getGeometry() != this ||
        !java::Double::isFinite(boundary.getT())) {
        return RayFirstHitStatus::InvalidInput;
    }
    if (boundary.getInstanceCount() != 0) return RayFirstHitStatus::Unsupported;
    RayFirstHitStatus invalid;
    if (validateQuery(ray, RayCrossingQuery(boundary.getT(), boundary.getT()), invalid)) {
        return invalid;
    }
    int part = PART_NONE;
    double t = firstSurfaceHit(ray,
        java::Math::nextAfter(boundary.getT(), java::Double::NEGATIVE_INFINITY), part);
    if (t != boundary.getT()) return RayFirstHitStatus::Miss;
    hitRef->setHitDistance(t);
    if (hitRef->shouldStoreRay()) hitRef->setRay(ray.withT(t));
    fillSurfaceData(ray, t, part, hitRef);
    if (boundary.isNormalReversed() && hitRef->needsNormal() &&
        (hitRef->getAvailableDetailMask() & RayHit::DETAIL_NORMAL) != 0) {
        hitRef->setNormal(hitRef->getNormal().multiply(-1));
    }
    return RayFirstHitStatus::Hit;
}

RaySolidQueryStatus Cone::classifyRay(const Ray& ray,
    const RayCrossingQuery& query, RaySolidClassification& result) const {
    result.clear();
    if (query.getMinT() >= query.getMaxT()) return RaySolidQueryStatus::InvalidInput;
    RayFirstHitStatus invalid;
    if (validateQuery(ray, query, invalid)) {
        return invalid == RayFirstHitStatus::Unsupported ?
            RaySolidQueryStatus::Unsupported : RaySolidQueryStatus::InvalidInput;
    }
    // An open cone bounds no volume: no interior is guessed
    if (!isClosed()) return RaySolidQueryStatus::Unsupported;

    double start = 0;
    double end = 0;
    // A line that only touches the cone has no interior along it
    bool crosses = interiorInterval(ray, &start, &end) && start < end;
    if (crosses && (!java::Double::isFinite(start) || !java::Double::isFinite(end))) {
        return RaySolidQueryStatus::Indeterminate;
    }
    result.getInsideSegments().add(crosses && query.getMinT() > start && query.getMinT() <= end);
    if (crosses && start >= query.getMinT() && start <= query.getMaxT()) {
        result.getBoundaries().add(RaySolidBoundary(start, this));
        result.getInsideSegments().add(true);
    }
    if (crosses && end >= query.getMinT() && end <= query.getMaxT()) {
        result.getBoundaries().add(RaySolidBoundary(end, this));
        result.getInsideSegments().add(false);
    }
    return RaySolidQueryStatus::Supported;
}

GeometryContainment Cone::classifyPoint(const Vector3Dd& p,
    double distanceTolerance) const {
    if (!java::Double::isFinite(distanceTolerance) || distanceTolerance < 0 ||
        !java::Double::isFinite(p.x()) || !java::Double::isFinite(p.y()) ||
        !java::Double::isFinite(p.z()) || !hasValidParameters()) {
        return GeometryContainment::InvalidInput;
    }
    if (!isClosed()) return GeometryContainment::Unsupported;
    int c = const_cast<Cone*>(this)->doContainmentTest(p, distanceTolerance);
    if (c == INSIDE) return GeometryContainment::Inside;
    if (c == LIMIT) return GeometryContainment::Boundary;
    return GeometryContainment::Outside;
}

void Cone::getBounds(GeometryBounds& result) const {
    const double r = (bottomRadius > topRadius) ? bottomRadius : topRadius;
    if (!java::Double::isFinite(r) || !java::Double::isFinite(height) || height <= 0 ||
        bottomRadius < 0 || topRadius < 0) { result.setIndeterminate(); return; }
    result.setFinite(Vector3Dd(-r,-r,0), Vector3Dd(r,r,height));
}

double* Cone::getMinMax() const {
    /// OWN: returned to the caller.
    double* m = new double[6];
    double r = (bottomRadius > topRadius) ? bottomRadius : topRadius;
    m[0]=-r; m[1]=-r; m[2]=0; m[3]=r; m[4]=r; m[5]=height;
    return m;
}

PolyhedralBoundedSolid* Cone::exportToPolyhedralBoundedSolid()
{
    return exportToPolyhedralBoundedSolid(DEFAULT_CIRCUMFERENCE_DIVISIONS,
        DEFAULT_HEIGHT_DIVISIONS, true);
}

PolyhedralBoundedSolid* Cone::exportToPolyhedralBoundedSolid(
    int circumferenceDivisions, int heightDivisions, bool withCaps)
{
    int normalizedCircumferenceDivisions =
        circumferenceDivisions > MIN_CIRCUMFERENCE_DIVISIONS ?
        circumferenceDivisions : MIN_CIRCUMFERENCE_DIVISIONS;
    int normalizedHeightDivisions =
        heightDivisions > MIN_HEIGHT_DIVISIONS ?
        heightDivisions : MIN_HEIGHT_DIVISIONS;

    bool bottomDisk = withCaps && withBottom && bottomRadius > VSDK::EPSILON;
    bool topDisk = withCaps && withTop && topRadius > VSDK::EPSILON;

    if ( !withSide ) {
        return buildDiskLaminae(normalizedCircumferenceDivisions, bottomDisk,
            topDisk);
    }
    if ( (bottomDisk || bottomRadius <= VSDK::EPSILON) &&
         (topDisk || topRadius <= VSDK::EPSILON) ) {
        return buildPolyhedralBoundedSolid(normalizedCircumferenceDivisions,
            normalizedHeightDivisions);
    }
    if ( !bottomDisk && !topDisk ) {
        return buildOpenLamina(normalizedCircumferenceDivisions);
    }
    return buildCupLamina(normalizedCircumferenceDivisions, bottomDisk);
}

void Cone::closeFaceToApex(PolyhedralBoundedSolid* solidRef, int faceId,
    double apexZ)
{
    Tube::splitFaceIntoFan(solidRef, faceId, Vector3Dd(0.0, 0.0, apexZ));
}

/**
Current implementation of the cylinder follows the idea suggested on
section [MANT1988].12.3.1 and program [MANT1988].12.4, where the
cylinder is built upon a circular lamina base and an extrusion
(translational sweep) operation. The cone case is done manually.
*/
PolyhedralBoundedSolid* Cone::buildPolyhedralBoundedSolid(int nsides,
    int heightDivisions)
{
    bool apexIsBelow = bottomRadius <= VSDK::EPSILON;
    bool apexIsAbove = topRadius <= VSDK::EPSILON;
    bool hasApex = apexIsBelow != apexIsAbove;
    // The only disk of a cone with its apex below is the one at the top
    double diskRadius = hasApex && apexIsBelow ? topRadius : bottomRadius;
    double diskZ = hasApex && apexIsBelow ? height : 0.0;
    /// OWN: new solid; returned to the caller.
    PolyhedralBoundedSolid* solid;
    Matrix4x4d T;
    Matrix4x4d S;
    Matrix4x4d M;

    solid = PolyhedralBoundedSolidEulerConstructions::createCircularLamina(
        0.0, 0.0, diskRadius, diskZ, nsides);

    if ( topRadius > VSDK::EPSILON && bottomRadius > VSDK::EPSILON ) {
        double prevRadius = bottomRadius;
        double zStep = height / ((double)heightDivisions);
        int i;
        for ( i = 1; i <= heightDivisions; i++ ) {
            double nextRadius = bottomRadius + (topRadius - bottomRadius) *
                (((double)i) / ((double)heightDivisions));
            double f = nextRadius / prevRadius;
            T = Matrix4x4d();
            T = T.translation(0.0, 0.0, zStep);
            S = Matrix4x4d();
            S = S.scale(f, f, 1.0);
            M = T.multiply(S);
            PolyhedralBoundedSolidEulerConstructions::translationalSweepExtrudeFacePlanar(
                solid, solid->findFace(1), M);
            prevRadius = nextRadius;
        }
    }
    else if ( hasApex ) {
        // Cone case, with optional vertical subdivisions. Face 1
        // of the disk looks at +Z and face 2 at -Z.
        int apexFace = apexIsBelow ? 2 : 1;
        double prevRadius = diskRadius;
        double zStep = (apexIsBelow ? -height : height) / ((double)heightDivisions);
        int i;
        for ( i = 1; i < heightDivisions; i++ ) {
            double nextRadius = diskRadius *
                (1.0 - (((double)i) / ((double)heightDivisions)));
            double f = nextRadius / prevRadius;
            T = Matrix4x4d();
            T = T.translation(0.0, 0.0, zStep);
            S = Matrix4x4d();
            S = S.scale(f, f, 1.0);
            M = T.multiply(S);
            PolyhedralBoundedSolidEulerConstructions::translationalSweepExtrudeFacePlanar(
                solid, solid->findFace(apexFace), M);
            prevRadius = nextRadius;
        }
        closeFaceToApex(solid, apexFace, apexIsBelow ? 0.0 : height);
    }
    return solid;
}

PolyhedralBoundedSolid* Cone::buildOpenLamina(int nsides)
{
    /// OWN: new solid; returned to the caller.
    PolyhedralBoundedSolid* solid;
    int k;

    if ( topRadius <= VSDK::EPSILON || bottomRadius <= VSDK::EPSILON ) {
        bool apexIsBelow = bottomRadius <= VSDK::EPSILON;
        double diskZ = apexIsBelow ? height : 0.0;
        double apexZ = apexIsBelow ? 0.0 : height;
        //- Cone with apex: both faces of a disk as fans, center moved ----
        // The fans of faces 1 and 2 end at the vertices n+1 and n+2
        solid = Tube::createWasherLamina(0.0,
            apexIsBelow ? topRadius : bottomRadius, diskZ, nsides,
            true);
        solid->findVertex(nsides + 1)->setPosition(Vector3Dd(0.0, 0.0, apexZ));
        solid->findVertex(nsides + 2)->setPosition(Vector3Dd(0.0, 0.0, apexZ));
        PolyhedralBoundedSolidValidationEngine::validateIntermediate(solid, false);
        return solid;
    }

    //- Washer split in quadrilaterals, internal circle lifted ----------
    // The external circle has the vertices 1..n at z = 0; the internal
    // vertex at the angle of the external vertex k+1 is
    // n+1+((n-k) mod n). Each one is placed above its external pair,
    // scaled to the top radius, so both have exactly the same longitude
    // and the quadrilaterals between them are planar.
    solid = Tube::createWasherLamina(0.5 * bottomRadius, bottomRadius, 0.0,
        nsides, true);
    double scale = topRadius / bottomRadius;
    for ( k = 0; k < nsides; k++ ) {
        /// BORROW: result of `PolyhedralBoundedSolid::findVertex`; valid in this function; never
        /// deleted here.
        _PolyhedralBoundedSolidVertex* bottomRef = solid->findVertex(k + 1);
        /// BORROW: result of `PolyhedralBoundedSolid::findVertex`; valid in this function; never
        /// deleted here.
        _PolyhedralBoundedSolidVertex* topRef =
            solid->findVertex(nsides + 1 + ((nsides - k) % nsides));
        topRef->setPosition(Vector3Dd(bottomRef->getPosition().x() * scale,
            bottomRef->getPosition().y() * scale, height));
    }
    PolyhedralBoundedSolidValidationEngine::validateIntermediate(solid, false);
    return solid;
}

PolyhedralBoundedSolid* Cone::buildCupLamina(int nsides, bool bottomDisk)
{
    double rimRadius = bottomDisk ? topRadius : bottomRadius;
    double rimZ = bottomDisk ? height : 0.0;
    double diskRadius = bottomDisk ? bottomRadius : topRadius;
    /// OWN: new solid; returned to the caller.
    PolyhedralBoundedSolid* solid =
        PolyhedralBoundedSolidEulerConstructions::createCircularLamina(
            0.0, 0.0, rimRadius, rimZ, nsides);
    Matrix4x4d T;
    Matrix4x4d S;
    T = T.translation(0.0, 0.0, bottomDisk ? -height : height);
    S = S.scale(diskRadius / rimRadius, diskRadius / rimRadius, 1.0);
    Matrix4x4d M = T.multiply(S);

    // Face 1 of the rim lamina looks at +Z and face 2 at -Z. The face that
    // looks at the disk is swept first: its sweep is the outer sheet (side
    // and disk looking out); the sweep of the other face, against its
    // normal, is the inner sheet on the same places
    int outerFace = bottomDisk ? 2 : 1;
    PolyhedralBoundedSolidEulerConstructions::translationalSweepExtrudeFacePlanar(
        solid, solid->findFace(outerFace), M);
    PolyhedralBoundedSolidEulerConstructions::translationalSweepExtrudeFacePlanar(
        solid, solid->findFace(3 - outerFace), M);
    return solid;
}

PolyhedralBoundedSolid* Cone::buildDiskLaminae(int nsides, bool bottomDisk,
    bool topDisk)
{
    if ( !bottomDisk && !topDisk ) {
        return new PolyhedralBoundedSolid();
    }
    /// OWN: new solid; returned to the caller.
    PolyhedralBoundedSolid* solid =
        PolyhedralBoundedSolidEulerConstructions::createCircularLamina(
            0.0, 0.0, bottomDisk ? bottomRadius : topRadius,
            bottomDisk ? 0.0 : height, nsides);
    if ( bottomDisk && topDisk ) {
        //- Second shell, built as the first one: vertices n+1..2n, faces 3, 4
        PolyhedralBoundedSolidEulerOperators::mvfs(solid,
            Vector3Dd(topRadius, 0.0, height), nsides + 1, 3);
        PolyhedralBoundedSolidEulerConstructions::addArcToExistingFace(solid,
            3, nsides + 1, 0.0, 0.0, topRadius, height, 0.0,
            (nsides - 1) * 360.0 / nsides, nsides - 1);
        PolyhedralBoundedSolidEulerOperators::smef(solid, 3, 2 * nsides,
            nsides + 1, 4);
        PolyhedralBoundedSolidValidationEngine::validateIntermediate(solid, false);
    }
    return solid;
}

// An open cone encloses nothing, so it has no inside
SignedDistanceQuality Cone::getSignedDistanceQuality() const
{
    return hasValidParameters() && isClosed() ? SignedDistanceQuality::Exact : SignedDistanceQuality::Unsupported;
}

/**
[HART1996a], appendix A, measures an infinite cone in the plane of the axis and
the point (figure 14). The same plane gives the exact distance to a closed
cone: that to its profile, a segment for the side and one for each disk.
*/
double Cone::signedDistance(const Vector3Dd& point) const
{
    const double z = point.z();
    const double rho = java::Math::sqrt(point.x() * point.x() + point.y() * point.y());
    double distance = PlanarDistance::toSegment(rho, z, bottomRadius, 0, topRadius, height);
    if ( bottomRadius > 0 ) {
        distance = java::Math::min(distance, PlanarDistance::toSegment(rho, z, 0, 0, bottomRadius, 0));
    }
    if ( topRadius > 0 ) {
        distance = java::Math::min(distance, PlanarDistance::toSegment(rho, z, 0, height, topRadius, height));
    }
    const bool inside = z > 0 && z < height && rho < bottomRadius + (topRadius - bottomRadius) * z / height;
    return inside ? -distance : distance;
}

bool Cone::isSignedDistanceConvex() const { return true; }

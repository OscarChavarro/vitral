#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/lang/IllegalStateException.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidClassification.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/volume/QuadricSurface.h"
#include "vsdk/toolkit/environment/geometry/volume/ImplicitSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidFieldConstructions.h"

// C++ port note: `new double[6]{...}` of the cpp version
/// OWN (return): new object; the caller deletes it.
static double*
newMinMax6(double x0, double y0, double z0, double x1, double y1, double z1)
{
    /// OWN: returned to the caller.
    double* minMax = new double[6];
    minMax[0] = x0; minMax[1] = y0; minMax[2] = z0;
    minMax[3] = x1; minMax[4] = y1; minMax[5] = z1;
    return minMax;
}

QuadricSurface::QuadricSurface(const Vector3Dd& s, const Vector3Dd& m,
    const Vector3Dd& l, double c) : square(s), mixed(m), linear(l), constant(c)
{
    addControlSpecifications();
}

void QuadricSurface::addControlSpecifications()
{
    // C++ port note: one accessor pair per coefficient, as there is no
    // reflection to find them from the names
    // Turbo C++ 3.0 crashes with the new of a template class as an argument
    /// OWN: handed to list `controlAccessors`.
    MemberEntityControlAccessor<QuadricSurface, double> *accessor;
    accessor = new MemberEntityControlAccessor<QuadricSurface, double>(
        &QuadricSurface::getSquareX, &QuadricSurface::setSquareX);
    addControlSpecification("double;squareX;(-INFINITE, INFINITE)", accessor);
    accessor = new MemberEntityControlAccessor<QuadricSurface, double>(
        &QuadricSurface::getSquareY, &QuadricSurface::setSquareY);
    addControlSpecification("double;squareY;(-INFINITE, INFINITE)", accessor);
    accessor = new MemberEntityControlAccessor<QuadricSurface, double>(
        &QuadricSurface::getSquareZ, &QuadricSurface::setSquareZ);
    addControlSpecification("double;squareZ;(-INFINITE, INFINITE)", accessor);
    accessor = new MemberEntityControlAccessor<QuadricSurface, double>(
        &QuadricSurface::getMixedXY, &QuadricSurface::setMixedXY);
    addControlSpecification("double;mixedXY;(-INFINITE, INFINITE)", accessor);
    accessor = new MemberEntityControlAccessor<QuadricSurface, double>(
        &QuadricSurface::getMixedXZ, &QuadricSurface::setMixedXZ);
    addControlSpecification("double;mixedXZ;(-INFINITE, INFINITE)", accessor);
    accessor = new MemberEntityControlAccessor<QuadricSurface, double>(
        &QuadricSurface::getMixedYZ, &QuadricSurface::setMixedYZ);
    addControlSpecification("double;mixedYZ;(-INFINITE, INFINITE)", accessor);
    accessor = new MemberEntityControlAccessor<QuadricSurface, double>(
        &QuadricSurface::getLinearX, &QuadricSurface::setLinearX);
    addControlSpecification("double;linearX;(-INFINITE, INFINITE)", accessor);
    accessor = new MemberEntityControlAccessor<QuadricSurface, double>(
        &QuadricSurface::getLinearY, &QuadricSurface::setLinearY);
    addControlSpecification("double;linearY;(-INFINITE, INFINITE)", accessor);
    accessor = new MemberEntityControlAccessor<QuadricSurface, double>(
        &QuadricSurface::getLinearZ, &QuadricSurface::setLinearZ);
    addControlSpecification("double;linearZ;(-INFINITE, INFINITE)", accessor);
    accessor = new MemberEntityControlAccessor<QuadricSurface, double>(
        &QuadricSurface::getConstant, &QuadricSurface::setConstant);
    addControlSpecification("double;constant;(-INFINITE, INFINITE)", accessor);
}
Geometry* QuadricSurface::copyGeometry() const { return new QuadricSurface(*this); }

RayFirstHitStatus::Value QuadricSurface::roots(const Ray& ray, const RayCrossingQuery& query,
    double& first, double& second) const {
    const Vector3Dd& o = ray.getOrigin();
    const Vector3Dd& d = ray.getDirection();
    if (!Double::isFinite(o.x()) || !Double::isFinite(o.y()) || !Double::isFinite(o.z()) ||
        !Double::isFinite(d.x()) || !Double::isFinite(d.y()) || !Double::isFinite(d.z()) ||
        (d.x()==0 && d.y()==0 && d.z()==0) || Double::isNaN(query.getMinT()) ||
        Double::isNaN(query.getMaxT()) || query.getMinT() > query.getMaxT()) return RayFirstHitStatus::InvalidInput;
    if (query.getMinimumChordSquared() != 0 || query.getMinimumExteriorApproach() != Double::NEGATIVE_INFINITY)
        return RayFirstHitStatus::Unsupported;
    const double a = square.x()*d.x()*d.x() + square.y()*d.y()*d.y() + square.z()*d.z()*d.z() +
        mixed.x()*d.x()*d.y() + mixed.y()*d.x()*d.z() + mixed.z()*d.y()*d.z();
    const double b = gradient(o).dotProduct(d);
    const double c = evaluate(o);
    if (!Double::isFinite(a) || !Double::isFinite(b) || !Double::isFinite(c))
        return RayFirstHitStatus::Indeterminate;
    if (a==0 && b==0 && c==0) return RayFirstHitStatus::Indeterminate;
    if (a != 0 && !Double::isFinite(b*b - 4.0*a*c)) return RayFirstHitStatus::Indeterminate;
    if (!solve(a,b,c,first,second)) return RayFirstHitStatus::Miss;
    if (!Double::isFinite(first) || !Double::isFinite(second)) return RayFirstHitStatus::Indeterminate;
    if (first > second) { const double tmp=first; first=second; second=tmp; }
    return RayFirstHitStatus::Hit;
}
void QuadricSurface::getBounds(GeometryBounds& result) const
{
    if (!Double::isFinite(square.x()) || !Double::isFinite(square.y()) ||
        !Double::isFinite(square.z()) || !Double::isFinite(mixed.x()) ||
        !Double::isFinite(mixed.y()) || !Double::isFinite(mixed.z()) ||
        !Double::isFinite(linear.x()) || !Double::isFinite(linear.y()) ||
        !Double::isFinite(linear.z()) || !Double::isFinite(constant)) {
        result.setIndeterminate(); return;
    }
    // POV's positive-definite ellipsoid bound. Other signs and singular or
    // poorly conditioned matrices remain conservatively unbounded.
    const double a11 = square.x(), a22 = square.y(), a33 = square.z();
    const double a12 = mixed.x()*0.5, a13 = mixed.y()*0.5, a23 = mixed.z()*0.5;
    const double minor1 = a11;
    const double minor2 = a11*a22 - a12*a12;
    const double det = a11*(a22*a33 - a23*a23) - a12*(a12*a33 - a23*a13) +
        a13*(a12*a23 - a22*a13);
    if (!Double::isFinite(minor2) || !Double::isFinite(det)) {
        result.setIndeterminate(); return;
    }
    if (minor1 <= 1e-12 || minor2 <= 1e-12 || det <= 1e-12) {
        result.setUnbounded(); return;
    }
    const double invDet = 1.0/det;
    const double inv11 = (a22*a33 - a23*a23)*invDet;
    const double inv12 = (a13*a23 - a12*a33)*invDet;
    const double inv13 = (a12*a23 - a13*a22)*invDet;
    const double inv22 = (a11*a33 - a13*a13)*invDet;
    const double inv23 = (a12*a13 - a11*a23)*invDet;
    const double inv33 = (a11*a22 - a12*a12)*invDet;
    if (!Double::isFinite(inv11) || !Double::isFinite(inv12) ||
        !Double::isFinite(inv13) || !Double::isFinite(inv22) ||
        !Double::isFinite(inv23) || !Double::isFinite(inv33)) {
        result.setIndeterminate(); return;
    }
    const Vector3Dd center(
        -0.5*(inv11*linear.x()+inv12*linear.y()+inv13*linear.z()),
        -0.5*(inv12*linear.x()+inv22*linear.y()+inv23*linear.z()),
        -0.5*(inv13*linear.x()+inv23*linear.y()+inv33*linear.z()));
    const Vector3Dd aCenter(
        a11*center.x()+a12*center.y()+a13*center.z(),
        a12*center.x()+a22*center.y()+a23*center.z(),
        a13*center.x()+a23*center.y()+a33*center.z());
    const double radiusSquared = center.dotProduct(aCenter)-constant;
    if (!Double::isFinite(radiusSquared)) { result.setIndeterminate(); return; }
    if (radiusSquared <= 1e-12 || inv11 <= 0 || inv22 <= 0 || inv33 <= 0) {
        result.setUnbounded(); return;
    }
    const Vector3Dd extent(Math::sqrt(radiusSquared*inv11),
        Math::sqrt(radiusSquared*inv22), Math::sqrt(radiusSquared*inv33));
    result.setFinite(center.subtract(extent), center.add(extent));
}
FloatingInterval QuadricSurface::enclose(const FloatingInterval& x, const FloatingInterval& y,
    const FloatingInterval& z) const
{
    FloatingInterval result = FloatingInterval::exact(constant);
    result = result.add(FloatingInterval::exact(linear.x()).multiply(x));
    result = result.add(FloatingInterval::exact(linear.y()).multiply(y));
    result = result.add(FloatingInterval::exact(linear.z()).multiply(z));
    result = result.add(FloatingInterval::exact(square.x()).multiply(x.square()));
    result = result.add(FloatingInterval::exact(square.y()).multiply(y.square()));
    result = result.add(FloatingInterval::exact(square.z()).multiply(z.square()));
    result = result.add(FloatingInterval::exact(mixed.x()).multiply(x.multiply(y)));
    result = result.add(FloatingInterval::exact(mixed.y()).multiply(x.multiply(z)));
    return result.add(FloatingInterval::exact(mixed.z()).multiply(y.multiply(z)));
}

GeometryContainment::Value QuadricSurface::classifyBoxCertified(const Vector3Dd& center,
    const Vector3Dd& halfWidths) const
{
    const double coefficients[10] = {square.x(), square.y(), square.z(), mixed.x(), mixed.y(),
        mixed.z(), linear.x(), linear.y(), linear.z(), constant};
    for (int i = 0; i < 10; ++i)
        if (!Double::isFinite(coefficients[i])) return GeometryContainment::InvalidInput;
    if (!FloatingInterval::isSupportedEnvironment()) return GeometryContainment::Unsupported;
    const FloatingInterval x = FloatingInterval::around(center.x(), halfWidths.x());
    const FloatingInterval y = FloatingInterval::around(center.y(), halfWidths.y());
    const FloatingInterval z = FloatingInterval::around(center.z(), halfWidths.z());
    if (!x.isValid() || !y.isValid() || !z.isValid()) return GeometryContainment::InvalidInput;
    const FloatingInterval range = enclose(x, y, z);
    if (!range.isValid()) return GeometryContainment::Indeterminate;
    if (range.getUpper() < 0) return GeometryContainment::Inside;
    if (range.getLower() > 0) return GeometryContainment::Outside;
    return GeometryContainment::Indeterminate;
}

GeometryContainment::Value QuadricSurface::classifyPointCertified(const Vector3Dd& point, double tolerance) const
{ int i;
    if (!Double::isFinite(tolerance) || tolerance < 0 || !Double::isFinite(point.x()) ||
        !Double::isFinite(point.y()) || !Double::isFinite(point.z()))
        return GeometryContainment::InvalidInput;
    const double coefficients[10] = {square.x(), square.y(), square.z(), mixed.x(), mixed.y(),
        mixed.z(), linear.x(), linear.y(), linear.z(), constant};
    for (i = 0; i < 10; ++i)
        if (!Double::isFinite(coefficients[i])) return GeometryContainment::InvalidInput;
    if (!FloatingInterval::isSupportedEnvironment()) return GeometryContainment::Unsupported;
    const double coordinates[3] = {point.x(), point.y(), point.z()};
    FloatingInterval box[3];
    for (i = 0; i < 3; ++i) {
        box[i] = FloatingInterval::around(coordinates[i], tolerance);
        if (!box[i].isValid()) return GeometryContainment::Indeterminate;
    }
    const FloatingInterval range = enclose(box[0], box[1], box[2]);
    if (!range.isValid()) return GeometryContainment::Indeterminate;
    if (range.getUpper() < 0) return GeometryContainment::Inside;
    if (range.getLower() > 0) return GeometryContainment::Outside;
    if (tolerance == 0) return GeometryContainment::Indeterminate;
    // F is continuous and the ball is convex: certified opposite signs at two
    // points of the ball prove a boundary point on the segment joining them.
    const Vector3Dd g = gradient(point);
    const double length = g.length();
    if (!(length > 0) || !Double::isFinite(length)) return GeometryContainment::Indeterminate;
    const Vector3Dd unit = g.multiply(1.0 / length);
    const double steps[2] = {tolerance * (1.0 - 1.0 / 1048576.0), tolerance * 0.5};
    for (int s = 0; s < 2; ++s) {
        int signs[2] = {0, 0};
        for (int side = 0; side < 2; ++side) {
            const Vector3Dd q = point.add(unit.multiply(side == 0 ? -steps[s] : steps[s]));
            FloatingInterval offset = FloatingInterval::exact(0);
            offset = offset.add(FloatingInterval::exact(q.x()).subtract(FloatingInterval::exact(point.x())).square());
            offset = offset.add(FloatingInterval::exact(q.y()).subtract(FloatingInterval::exact(point.y())).square());
            offset = offset.add(FloatingInterval::exact(q.z()).subtract(FloatingInterval::exact(point.z())).square());
            const FloatingInterval distance = offset.squareRoot();
            if (!distance.isValid() || distance.getUpper() > tolerance) continue;
            const FloatingInterval value = enclose(FloatingInterval::exact(q.x()),
                FloatingInterval::exact(q.y()), FloatingInterval::exact(q.z()));
            if (!value.isValid()) continue;
            signs[side] = value.getUpper() < 0 ? -1 : value.getLower() > 0 ? 1 : 0;
        }
        if (signs[0] * signs[1] < 0) return GeometryContainment::Boundary;
        // The centre itself may be the second point.
        const FloatingInterval centre = enclose(FloatingInterval::exact(point.x()),
            FloatingInterval::exact(point.y()), FloatingInterval::exact(point.z()));
        if (centre.isValid()) {
            const int sign = centre.getUpper() < 0 ? -1 : centre.getLower() > 0 ? 1 : 0;
            if (sign != 0 && (signs[0] == -sign || signs[1] == -sign)) return GeometryContainment::Boundary;
        }
    }
    return GeometryContainment::Indeterminate;
}

GeometryContainment::Value QuadricSurface::classifyPoint(const Vector3Dd& point, double tolerance) const {
    if (!Double::isFinite(tolerance) || tolerance < 0) return GeometryContainment::InvalidInput;
    if (tolerance != 0) return classifyPointCertified(point, tolerance);
    const double value = evaluate(point);
    if (!Double::isFinite(value)) return GeometryContainment::Indeterminate;
    return value < 0 ? GeometryContainment::Inside : value > 0 ? GeometryContainment::Outside : GeometryContainment::Boundary;
}
RayFirstHitStatus::Value QuadricSurface::queryFirstHit(const Ray& ray, const RayCrossingQuery& query,
    RayHit* hitRef, RayBoundary* boundaryRef) const {
    if (hitRef) hitRef->clear();
    if (boundaryRef) *boundaryRef = RayBoundary();
    double a,b; const RayFirstHitStatus::Value status=roots(ray,query,a,b);
    if (status != RayFirstHitStatus::Hit) return status;
    const double t=a>=query.getMinT() ? a : b;
    if (t<query.getMinT() || t>query.getMaxT()) return RayFirstHitStatus::Miss;
    if (boundaryRef) *boundaryRef=RayBoundary(t,this);
    if (hitRef) { hitRef->setHitDistance(t); if (hitRef->shouldStoreRay()) hitRef->setRay(ray.withT(t));
        if (hitRef->needsAnySurfaceData()) ((QuadricSurface*)(this))->doExtraInformation(ray,t,hitRef); }
    return RayFirstHitStatus::Hit;
}
RayFirstHitStatus::Value QuadricSurface::querySurfaceDetail(const Ray& ray,
    const RayBoundary& boundary, RayHit* hitRef) const
{
    if (hitRef) hitRef->clear();
    if (!hitRef || boundary.getGeometry() != this || !Double::isFinite(boundary.getT()))
        return RayFirstHitStatus::InvalidInput;
    if (boundary.getInstanceCount() != 0) return RayFirstHitStatus::Unsupported;
    const RayFirstHitStatus::Value status = queryFirstHit(ray,
        RayCrossingQuery(boundary.getT(), boundary.getT()), NULL);
    if (status != RayFirstHitStatus::Hit) return status;
    hitRef->setHitDistance(boundary.getT());
    if (hitRef->shouldStoreRay()) hitRef->setRay(ray.withT(boundary.getT()));
    ((QuadricSurface*)(this))->doExtraInformation(ray, boundary.getT(), hitRef);
    if (boundary.isNormalReversed() && hitRef->needsNormal() &&
        (hitRef->getAvailableDetailMask() & RayHit::DETAIL_NORMAL))
        hitRef->setNormal(hitRef->getNormal().multiply(-1));
    return RayFirstHitStatus::Hit;
}
RayCrossingSupport::Value QuadricSurface::emitRayCrossings(const Ray& ray, const RayCrossingQuery& query,
    RayCrossingSink& sink) const {
    double a,b; const RayFirstHitStatus::Value status=roots(ray,query,a,b);
    if (status == RayFirstHitStatus::Miss) return RayCrossingSupport::Supported;
    if (status == RayFirstHitStatus::InvalidInput) return RayCrossingSupport::InvalidInput;
    if (status == RayFirstHitStatus::Unsupported) return RayCrossingSupport::Unsupported;
    if (status != RayFirstHitStatus::Hit) return RayCrossingSupport::Indeterminate;
    const Vector3Dd direction=ray.getDirection();
    const BOOLEAN emitFirst = a>=query.getMinT() && a<=query.getMaxT();
    const BOOLEAN emitSecond = a!=b && b>=query.getMinT() && b<=query.getMaxT();
    double slopeFirst = 0, slopeSecond = 0;
    if (emitFirst) {
        slopeFirst=gradient(ray.getOrigin().add(direction.multiply(a))).dotProduct(direction);
        if (!Double::isFinite(slopeFirst) || (a != b && slopeFirst == 0)) return RayCrossingSupport::Indeterminate;
    }
    if (emitSecond) {
        slopeSecond=gradient(ray.getOrigin().add(direction.multiply(b))).dotProduct(direction);
        if (!Double::isFinite(slopeSecond) || slopeSecond == 0) return RayCrossingSupport::Indeterminate;
    }
    if (emitFirst) sink.crossing(RayCrossing(a,this,slopeFirst == 0 ? RayCrossingKind::Tangent :
        slopeFirst<0 ? RayCrossingKind::Entering : RayCrossingKind::Leaving));
    if (emitSecond) sink.crossing(RayCrossing(b,this,
        slopeSecond<0 ? RayCrossingKind::Entering : RayCrossingKind::Leaving));
    return RayCrossingSupport::Supported;
}
RaySolidQueryStatus::Value QuadricSurface::classifyRay(const Ray& ray,
    const RayCrossingQuery& query, RaySolidClassification& result) const
{
    result.clear();
    if (Double::isNaN(query.getMinT()) || Double::isNaN(query.getMaxT()) ||
        query.getMinT() >= query.getMaxT()) return RaySolidQueryStatus::InvalidInput;
    double first = 0, second = 0;
    const RayFirstHitStatus::Value status = roots(ray, query, first, second);
    if (status == RayFirstHitStatus::InvalidInput) return RaySolidQueryStatus::InvalidInput;
    if (status == RayFirstHitStatus::Unsupported) return RaySolidQueryStatus::Unsupported;
    if (status == RayFirstHitStatus::Indeterminate) return RaySolidQueryStatus::Indeterminate;
    if (status == RayFirstHitStatus::Miss) {
        const double value = evaluate(ray.getOrigin());
        if (!Double::isFinite(value) || value == 0) return RaySolidQueryStatus::Indeterminate;
        return result.getInsideSegments().add(value < 0) ? RaySolidQueryStatus::Supported :
            RaySolidQueryStatus::Indeterminate;
    }
    const Vector3Dd direction = ray.getDirection();
    const double slopeFirst = gradient(ray.getOrigin().add(direction.multiply(first))).dotProduct(direction);
    if (!Double::isFinite(slopeFirst)) return RaySolidQueryStatus::Indeterminate;
    if (first == second && slopeFirst == 0) {
        // A tangent does not change interval membership. F's quadratic term
        // determines whether the ray lies outside or inside on both sides.
        const double a = square.x()*direction.x()*direction.x() +
            square.y()*direction.y()*direction.y() + square.z()*direction.z()*direction.z() +
            mixed.x()*direction.x()*direction.y() + mixed.y()*direction.x()*direction.z() +
            mixed.z()*direction.y()*direction.z();
        if (!Double::isFinite(a) || a == 0) return RaySolidQueryStatus::Indeterminate;
        return result.getInsideSegments().add(a < 0) ? RaySolidQueryStatus::Supported :
            RaySolidQueryStatus::Indeterminate;
    }
    if (slopeFirst == 0) return RaySolidQueryStatus::Indeterminate;
    double slopeSecond = 0;
    if (first != second) {
        slopeSecond = gradient(ray.getOrigin().add(direction.multiply(second))).dotProduct(direction);
        if (!Double::isFinite(slopeSecond) || slopeSecond == 0 ||
            (slopeFirst < 0) == (slopeSecond < 0)) return RaySolidQueryStatus::Indeterminate;
    }
    BOOLEAN inside = slopeFirst > 0;
    if (query.getMinT() > first) inside = slopeFirst < 0;
    if (first != second && query.getMinT() > second) inside = slopeSecond < 0;
    if (!result.getInsideSegments().add(inside)) return RaySolidQueryStatus::Indeterminate;
    if (first >= query.getMinT() && first <= query.getMaxT()) {
        if (!result.getBoundaries().add(RaySolidBoundary(first, this)) ||
            !result.getInsideSegments().add(slopeFirst < 0)) {
            result.clear(); return RaySolidQueryStatus::Indeterminate;
        }
    }
    if (first != second && second >= query.getMinT() && second <= query.getMaxT()) {
        if (!result.getBoundaries().add(RaySolidBoundary(second, this)) ||
            !result.getInsideSegments().add(slopeSecond < 0)) {
            result.clear(); return RaySolidQueryStatus::Indeterminate;
        }
    }
    return RaySolidQueryStatus::Supported;
}
BOOLEAN QuadricSurface::doIntersectionFirstHit(const Ray& ray, RayHit* hitRef) const {
    return queryFirstHit(ray,RayCrossingQuery(1e-9,Double::POSITIVE_INFINITY),hitRef)==RayFirstHitStatus::Hit;
}
void QuadricSurface::doExtraInformation(const Ray& ray, double t, RayHit* hitRef) const {
    if (!hitRef) return;
    hitRef->beginDetailEvaluation();
    const Vector3Dd point=ray.getOrigin().add(ray.getDirection().multiply(t));
    if (hitRef->needsPoint()) { hitRef->setPoint(point); hitRef->markDetailAvailable(RayHit::DETAIL_POINT); }
    if (hitRef->needsNormal()) {
        const Vector3Dd normal=gradient(point); const double length=normal.length();
        if (Double::isFinite(length) && length>0) {
            hitRef->setNormal(normal.multiply(1.0/length)); hitRef->markDetailAvailable(RayHit::DETAIL_NORMAL);
        }
    }
}
int QuadricSurface::doContainmentTest(const Vector3Dd& p, double tolerance) {
    // Legacy integer adapter over the typed world-distance contract.
    const GeometryContainment::Value result = classifyPoint(p, tolerance);
    if (result == GeometryContainment::Inside) return INSIDE;
    if (result == GeometryContainment::Boundary) return LIMIT;
    if (result == GeometryContainment::Outside) return OUTSIDE;
    throw IllegalStateException("Quadric containment cannot be represented by the legacy integer result");
}
double* QuadricSurface::getMinMax() const {
    GeometryBounds bounds;
    getBounds(bounds);
    if (bounds.getKind() == GeometryBounds::Kind::Finite)
        return newMinMax6(bounds.getMinimum().x(), bounds.getMinimum().y(), bounds.getMinimum().z(),
            bounds.getMaximum().x(), bounds.getMaximum().y(), bounds.getMaximum().z());
    return newMinMax6(-1e308,-1e308,-1e308,1e308,1e308,1e308);
}

//= Boundary representation =============================================

/**
C++ port note: the field given to `PolyhedralBoundedSolidFieldConstructions`
(`this::evaluate` in Java).
*/
class _QuadricSurfaceField : public ToDoubleFunction<Vector3Dd> {
private:
    /// BORROW: surface that is being exported; valid while this field is evaluated; never deleted
    /// here.
    const QuadricSurface* quadricRef;
public:
    /// BORROW: `quadricRef`: kept in attribute `quadricRef` (see its owner); never deleted here.
    _QuadricSurfaceField(const QuadricSurface* quadricRef) : quadricRef(quadricRef) {}
    virtual double applyAsDouble(Vector3Dd point)
    {
        return quadricRef->evaluate(point);
    }
};

PolyhedralBoundedSolid* QuadricSurface::exportToPolyhedralBoundedSolid()
{
    return exportToPolyhedralBoundedSolid(
        ImplicitSolid::DEFAULT_POLYGONIZATION_DIVISIONS);
}

PolyhedralBoundedSolid* QuadricSurface::exportToPolyhedralBoundedSolid(
    int divisions)
{
    GeometryBounds bounds;
    getBounds(bounds);
    if ( bounds.getKind() == GeometryBounds::Kind::Finite ) {
        _QuadricSurfaceField field(this);
        return PolyhedralBoundedSolidFieldConstructions::createFromBoundedScalarField(
            field, bounds.getMinimum(), bounds.getMaximum(),
            Math::max(1, divisions));
    }
    if ( bounds.getKind() == GeometryBounds::Kind::Unbounded ) {
        double c = ImplicitSolid::DEFAULT_CLIPPING_HALF_SIZE;
        return exportToPolyhedralBoundedSolid(divisions,
            Vector3Dd(-c, -c, -c), Vector3Dd(c, c, c));
    }
    return NULL;
}

PolyhedralBoundedSolid* QuadricSurface::exportToPolyhedralBoundedSolid(
    int divisions, const Vector3Dd& minimum, const Vector3Dd& maximum)
{
    _QuadricSurfaceField field(this);
    return PolyhedralBoundedSolidFieldConstructions::createFromScalarField(
        field, minimum, maximum, Math::max(1, divisions));
}

const Class QuadricSurface::CLASS = { "QuadricSurface", &Solid::CLASS };

const Class *
QuadricSurface::getClass() const
{
    return &CLASS;
}

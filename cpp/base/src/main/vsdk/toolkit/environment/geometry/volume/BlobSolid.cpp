#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/polynomial/PolynomialSolver.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/polynomial/QuadraticSolver.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/polynomial/QuarticSolver.h"
#include "vsdk/toolkit/environment/geometry/volume/BlobSolid.h"

BlobSolid::BlobSolid(double thresholdValue, bool useSturmSequences) :
    components(), threshold(thresholdValue), sturm(useSturmSequences)
{
    addControlSpecifications();
}

void BlobSolid::addControlSpecifications()
{
    addControlSpecification("double;threshold;(0, INFINITE)",
        &BlobSolid::getThreshold, &BlobSolid::setThreshold);
}

Geometry* BlobSolid::copyGeometry() const { return new BlobSolid(*this); }

void BlobSolid::addComponent(const BlobComponent& component)
{
    components.add(component);
}

/**
Sorted list of the distances along the ray where the blob components start
and stop adding their influence. It would take a very complex blob (with many
components along the current ray) to warrant a faster sort technique.
*/
long int BlobSolid::determineInfluences(const Vector3Dd& p, const Vector3Dd& d,
    double influenceStart, java::ArrayList<BlobInfluenceInterval>& intervals) const
{
    intervals.clear();
    for (long int i = 0; i < components.size(); i++) {
        // Standard sphere intersection with the volume of influence.
        const Vector3Dd v = components.get(i).getCenter().subtract(p);
        const double b = v.dotProduct(d);
        const double t = v.dotProduct(v);
        double disc = b * b - t + components.get(i).getRadiusSquared();
        if (disc < GRAZING_LIMIT) {
            continue;
        }
        disc = java::Math::sqrt(disc);
        double t1 = b + disc;
        if (t1 < influenceStart) {
            t1 = 0.0;
        }
        double t0 = b - disc;
        if (t0 < influenceStart) {
            t0 = 0.0;
        }
        if (t1 == t0) {
            continue;
        }
        if (t1 < t0) {
            disc = t0;
            t0 = t1;
            t1 = disc;
        }
        long int k;
        for (k = 0; k < intervals.size() && t0 > intervals.get(k).getBound(); k++) {
        }
        if (k < intervals.size()) {
            // Smaller than an existing bound: insert it here.
            intervals.add(k, BlobInfluenceInterval(true, i, t0));
            for (k = k + 1; k < intervals.size() && t1 > intervals.get(k).getBound(); k++) {
            }
            if (k < intervals.size()) {
                intervals.add(k, BlobInfluenceInterval(false, i, t1));
            } else {
                intervals.add(BlobInfluenceInterval(false, i, t1));
            }
        } else {
            intervals.add(BlobInfluenceInterval(true, i, t0));
            intervals.add(BlobInfluenceInterval(false, i, t1));
        }
    }
    return intervals.size();
}

double BlobSolid::evaluateDensity(const Vector3Dd& pos) const
{
    double density = 0.0;
    for (long int i = 0; i < components.size(); i++) {
        const BlobComponent& component = components.get(i);
        const Vector3Dd v = component.getCenter().subtract(pos);
        const double len = v.dotProduct(v);
        if (len < component.getRadiusSquared()) {
            // Inside the radius of influence of this component.
            density += len * (len * component.getCoefficients()[0] +
                component.getCoefficients()[1]) + component.getCoefficients()[2];
        }
    }
    return density;
}

Vector3Dd BlobSolid::gradient(const Vector3Dd& point) const
{
    Vector3Dd result(0.0, 0.0, 0.0);
    for (long int i = 0; i < components.size(); i++) {
        const BlobComponent& component = components.get(i);
        const Vector3Dd v(point.x() - component.getCenter().x(),
            point.y() - component.getCenter().y(), point.z() - component.getCenter().z());
        const double dist = v.x() * v.x() + v.y() * v.y() + v.z() * v.z();
        if (dist <= component.getRadiusSquared()) {
            const double val = -2.0 * (2.0 * component.getCoefficients()[0] * dist +
                component.getCoefficients()[1]);
            result = Vector3Dd(result.x() + val * v.x(), result.y() + val * v.y(),
                result.z() + val * v.z());
        }
    }
    return result;
}

/**
With r^2 = t^2 + 2 t t1 + t0 along the ray, where t0 = (P - C).(P - C) and
t1 = D.(P - C) for the unit direction D, each component density
c0 r^4 + c1 r^2 + c2 is the quartic
    t^4 c0 + t^3 4 c0 t1 + t^2 (c1 + 2 c0 t0 + 4 c0 t1^2)
    + t 2 (c1 t1 + 2 c0 t0 t1) + c2 + c1 t0 + c0 t0^2,
summed over the components whose influence intervals overlap.
*/
void BlobSolid::intersect(const Vector3Dd& p, const Vector3Dd& d, double minimumDistance,
    double influenceStart, java::ArrayList<double>& distances) const
{
    java::ArrayList<BlobInfluenceInterval> intervals(2 * components.size());
    const long int cnt = determineInfluences(p, d, influenceStart, intervals);
    if (cnt == 0) {
        return;
    }
    java::ArrayList<double> componentTerms(components.size() * 5);
    for (long int i = 0; i < components.size() * 5; i++) componentTerms.add(0.0);
    double coefficients[5];
    double roots[4];
    for (int i = 0; i < 4; i++) {
        coefficients[i] = 0.0;
    }
    coefficients[4] = -threshold;
    int inFlag = 0;
    for (long int i = 0; i < cnt; i++) {
        /// BORROW: `get`; valid in this function; never deleted here.
        double* termsRef = &componentTerms.get(intervals.get(i).getComponent() * 5);
        if (intervals.get(i).isStart()) {
            // A component starts influencing the ray: add its terms.
            inFlag++;
            const BlobComponent& component = components.get(intervals.get(i).getComponent());
            const Vector3Dd v = p.subtract(component.getCenter());
            const double c0 = component.getCoefficients()[0];
            const double c1 = component.getCoefficients()[1];
            const double c2 = component.getCoefficients()[2];
            const double t0 = v.dotProduct(v);
            const double t1 = v.dotProduct(d);
            termsRef[0] = c0;
            termsRef[1] = 4.0 * c0 * t1;
            termsRef[2] = 2.0 * c0 * (2.0 * t1 * t1 + t0) + c1;
            termsRef[3] = 2.0 * t1 * (2.0 * c0 * t0 + c1);
            termsRef[4] = c0 * t0 * t0 + c1 * t0 + c2;
            for (int j = 0; j < 5; j++) {
                coefficients[j] += termsRef[j];
            }
        } else {
            // A component stops influencing the ray: subtract its terms.
            for (int j = 0; j < 5; j++) {
                coefficients[j] -= termsRef[j];
            }
            if (--inFlag == 0) {
                // No component affects the ray until the next start.
                continue;
            }
        }
        int rootCount;
        if (!sturm) {
            rootCount = QuarticSolver::solve(coefficients, &roots[0], minimumDistance, SOLVER_EPSILON);
        } else if (java::Math::abs(coefficients[0]) < COEFFICIENT_LIMIT) {
            if (java::Math::abs(coefficients[1]) < COEFFICIENT_LIMIT) {
                rootCount = QuadraticSolver::solve(&coefficients[2], &roots[0]);
            } else {
                PolynomialSolver cubicSolver(3, &coefficients[1]);
                rootCount = cubicSolver.solve(&roots[0], minimumDistance, SOLVER_EPSILON);
            }
        } else {
            PolynomialSolver quarticSolver(4, coefficients);
            rootCount = quarticSolver.solve(&roots[0], minimumDistance, SOLVER_EPSILON);
        }
        for (int j = 0; j < rootCount; j++) {
            const double dist = roots[j];
            // Keep roots inside the interval of the active components whose
            // gradient shows a real crossing rather than numerical noise.
            if (dist >= intervals.get(i).getBound() && dist <= intervals.get(i + 1).getBound()) {
                const Vector3Dd point = d.multiply(dist).add(p);
                const Vector3Dd n = gradient(point);
                if (n.dotProduct(n) >= GRAZING_LIMIT) {
                    distances.add(dist);
                }
            }
        }
    }
}

FloatingInterval BlobSolid::clampedFalloff(long int index, const FloatingInterval& x,
    const FloatingInterval& y, const FloatingInterval& z) const
{
    const BlobComponent& component = components.get(index);
    const FloatingInterval dx = x.subtract(FloatingInterval::exact(component.getCenter().x()));
    const FloatingInterval dy = y.subtract(FloatingInterval::exact(component.getCenter().y()));
    const FloatingInterval dz = z.subtract(FloatingInterval::exact(component.getCenter().z()));
    const FloatingInterval q = dx.square().add(dy.square()).add(dz.square()).divide(
        FloatingInterval::exact(component.getRadius()).square());
    if (!q.isValid()) return q;
    if (q.getLower() >= 1.0) return FloatingInterval::exact(0.0);
    // 1 - min(q, 1): the exact falloff is continuous and zero beyond the radius.
    return FloatingInterval::exact(1.0).subtract(FloatingInterval::spanning(
        java::Math::max(q.getLower(), 0.0), java::Math::min(q.getUpper(), 1.0)));
}

FloatingInterval BlobSolid::encloseField(const FloatingInterval& x, const FloatingInterval& y,
    const FloatingInterval& z) const
{
    if (!x.isValid() || !y.isValid() || !z.isValid() || !java::Double::isFinite(threshold))
        return FloatingInterval();
    FloatingInterval result = FloatingInterval::exact(threshold);
    for (long int i = 0; i < components.size(); i++) {
        if (components.get(i).isDegenerate()) return FloatingInterval();
        const FloatingInterval e = clampedFalloff(i, x, y, z);
        result = result.subtract(FloatingInterval::exact(components.get(i).getStrength()).multiply(e.square()));
    }
    return result;
}

bool BlobSolid::encloseFieldGradient(const FloatingInterval& x, const FloatingInterval& y,
    const FloatingInterval& z, FloatingInterval& gx, FloatingInterval& gy, FloatingInterval& gz) const
{
    if (!x.isValid() || !y.isValid() || !z.isValid()) return false;
    gx = gy = gz = FloatingInterval::exact(0.0);
    for (long int i = 0; i < components.size(); i++) {
        const BlobComponent& component = components.get(i);
        if (component.isDegenerate()) return false;
        // grad (threshold - s (1 - q)^2) = 4 s (1 - q) (p - c) / radius^2
        const FloatingInterval scale = FloatingInterval::exact(4.0 * component.getStrength()).multiply(
            clampedFalloff(i, x, y, z)).divide(FloatingInterval::exact(component.getRadius()).square());
        gx = gx.add(scale.multiply(x.subtract(FloatingInterval::exact(component.getCenter().x()))));
        gy = gy.add(scale.multiply(y.subtract(FloatingInterval::exact(component.getCenter().y()))));
        gz = gz.add(scale.multiply(z.subtract(FloatingInterval::exact(component.getCenter().z()))));
    }
    return gx.isValid() && gy.isValid() && gz.isValid();
}

bool BlobSolid::findRayRoots(const Vector3Dd& origin, const Vector3Dd& unitDirection,
    double, java::ArrayList<double>& distances) const
{
    for (long int i = 0; i < components.size(); i++)
        if (components.get(i).isDegenerate()) return false;
    if (!java::Double::isFinite(threshold)) return false;
    intersect(origin, unitDirection, 0.0, 0.0, distances);
    return true;
}

void BlobSolid::getBounds(GeometryBounds& result) const
{
    if (!java::Double::isFinite(threshold)) { result.setIndeterminate(); return; }
    for (long int i = 0; i < components.size(); i++)
        if (components.get(i).isDegenerate()) { result.setIndeterminate(); return; }
    // Density above a nonnegative threshold needs a positive component.
    if (threshold < 0) { result.setUnbounded(); return; }
    bool any = false;
    Vector3Dd minimum, maximum;
    for (long int i = 0; i < components.size(); i++) {
        const BlobComponent& component = components.get(i);
        if (component.getStrength() <= 0) continue;
        const FloatingInterval r = FloatingInterval::exact(component.getRadius());
        const double c[3] = {component.getCenter().x(), component.getCenter().y(), component.getCenter().z()};
        double low[3], high[3];
        for (int k = 0; k < 3; k++) {
            low[k] = FloatingInterval::exact(c[k]).subtract(r).getLower();
            high[k] = FloatingInterval::exact(c[k]).add(r).getUpper();
        }
        const Vector3Dd a(low[0], low[1], low[2]), b(high[0], high[1], high[2]);
        if (!any) { minimum = a; maximum = b; any = true; continue; }
        minimum = Vector3Dd(java::Math::min(minimum.x(), a.x()), java::Math::min(minimum.y(), a.y()),
            java::Math::min(minimum.z(), a.z()));
        maximum = Vector3Dd(java::Math::max(maximum.x(), b.x()), java::Math::max(maximum.y(), b.y()),
            java::Math::max(maximum.z(), b.z()));
    }
    if (!any) { result.setEmpty(); return; }
    if (!result.setFinite(minimum, maximum)) result.setIndeterminate();
}

//= Bounds of the field, [KALR1989] ========================================

SignedDistanceQuality BlobSolid::getSignedDistanceQuality() const
{
    if ( !java::Double::isFinite(threshold) ) {
        return SignedDistanceQuality::Unsupported;
    }
    for ( long int i = 0; i < components.size(); i++ ) {
        const BlobComponent& component = components.get(i);
        if ( component.isDegenerate() || !java::Double::isFinite(component.getStrength()) ||
             !java::Double::isFinite(component.getRadiusSquared()) ) {
            return SignedDistanceQuality::Unsupported;
        }
    }
    return SignedDistanceQuality::Bound;
}

double BlobSolid::signedDistance(const Vector3Dd& point) const
{
    return getSignedDistanceQuality() == SignedDistanceQuality::Unsupported ?
        java::Double::NaN : signedDistanceBound(point);
}

double BlobSolid::fieldAt(const Vector3Dd& point) const { return threshold - evaluateDensity(point); }
Vector3Dd BlobSolid::fieldGradientAt(const Vector3Dd& point) const { return gradient(point); }

/**
The field is a sum, so its bound is the sum of those of its components
([KALR1989], appendix A.1), and only the components that reach the ball count.
The slope of strength * (1 - d^2/R^2)^2 is 4 strength d/R^2 (1 - d^2/R^2), with
its maximum at d = R / sqrt(3).
*/
double BlobSolid::lipschitzConstant(const Vector3Dd& center, double radius) const
{
    double sum = 0;
    for ( long int i = 0; i < components.size(); i++ ) {
        const BlobComponent& component = components.get(i);
        const double distance = component.getCenter().subtract(center).length();
        const double nearest = java::Math::max(0.0, distance - radius);
        const double reach = java::Math::abs(component.getRadius());
        if ( nearest >= reach ) {
            continue;
        }
        const double steepest = java::Math::min(distance + radius,
            java::Math::max(nearest, reach / java::Math::sqrt(3.0)));
        sum += 4 * java::Math::abs(component.getStrength()) * steepest / component.getRadiusSquared() *
            (1 - steepest * steepest / component.getRadiusSquared());
    }
    return java::Math::min(sum, gradient(center).length() + radius * gradientLipschitzConstant(center, radius));
}

/**
With u = d^2/R^2, the second derivatives of a component are
4 strength/R^2 (1 - 3u) along the radius and 4 strength/R^2 (1 - u) across it.
Both have their largest size at an end of the values of u in the ball. The
gradient is continuous at u = 1, where the component ends.
*/
double BlobSolid::gradientLipschitzConstant(const Vector3Dd& center, double radius) const
{
    double sum = 0;
    for ( long int i = 0; i < components.size(); i++ ) {
        const BlobComponent& component = components.get(i);
        const double distance = component.getCenter().subtract(center).length();
        const double nearest = java::Math::max(0.0, distance - radius);
        const double farthest = distance + radius;
        const double first = nearest * nearest / component.getRadiusSquared();
        if ( first >= 1 ) {
            continue;
        }
        const double last = java::Math::min(1.0, farthest * farthest / component.getRadiusSquared());
        sum += 4 * java::Math::abs(component.getStrength()) / component.getRadiusSquared() *
            java::Math::max(1 - first, java::Math::max(java::Math::abs(1 - 3 * first), java::Math::abs(1 - 3 * last)));
    }
    return sum;
}

/**
The slope of a sum is the sum of slopes ([GALI2020], section 4.2). With
m(t) = (p(t) - center) . direction, that of a component is
4 strength/R^2 (1 - d^2/R^2) m(t), the product of its falloff and of the slope of
the distance to a point (section 4.1). Both factors have known limits in a
segment: m is linear, and d^2 has its minimum where m is zero. As the paper
advises, the field comes from the same loop.
*/
void BlobSolid::sampleSegment(const Vector3Dd& origin, const Vector3Dd& direction, double t, double length,
    double& outValue, double& outLowestSlope, double& outHighestSlope) const
{
    const Vector3Dd point = origin.add(direction.multiply(t));
    const double squaredSpeed = direction.dotProduct(direction);
    outValue = threshold;
    outLowestSlope = 0;
    outHighestSlope = 0;
    for ( long int i = 0; i < components.size(); i++ ) {
        const BlobComponent& component = components.get(i);
        const Vector3Dd v = point.subtract(component.getCenter());
        const double firstM = v.dotProduct(direction);
        const double lastM = firstM + squaredSpeed * length;
        const double firstQ = v.dotProduct(v) / component.getRadiusSquared();
        const double lastQ = firstQ + length * (firstM + lastM) / component.getRadiusSquared();
        const double nearestQ = firstM < 0 && lastM > 0 ?
            java::Math::max(0.0, firstQ - firstM * firstM / (squaredSpeed * component.getRadiusSquared())) :
            java::Math::min(firstQ, lastQ);
        if ( nearestQ >= 1 ) {
            continue;
        }
        const double largest = 1 - nearestQ;
        const double smallest = java::Math::max(0.0, 1 - java::Math::max(firstQ, lastQ));
        const double falloff = java::Math::max(0.0, 1 - firstQ);
        const double scale = 4 * component.getStrength() / component.getRadiusSquared();
        const double low = scale * firstM * (firstM < 0 ? largest : smallest);
        const double high = scale * lastM * (lastM > 0 ? largest : smallest);
        outValue -= component.getStrength() * falloff * falloff;
        outLowestSlope += java::Math::min(low, high);
        outHighestSlope += java::Math::max(low, high);
    }
}

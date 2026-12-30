#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/volume/VoxelCellSurface.h"

/** Relative width of an interval that cannot be divided any more */
static const double ROUNDING = 1e-15;

VoxelCellSurface::VoxelCellSurface(const double* corners) : inside(false), outside(false)
{
    for ( int i = 0; i < 8; i++ ) {
        inside = inside || corners[i] < 0;
        outside = outside || !(corners[i] < 0);
    }
    double* k = coefficients;
    const double a = corners[5] - corners[4];
    k[0] = corners[0];
    k[1] = corners[1] - corners[0];
    k[2] = corners[2] - corners[0];
    k[3] = corners[3] - corners[2] - k[1];
    k[4] = k[0] - corners[4];
    k[5] = k[1] - a;
    k[6] = k[2] - (corners[6] - corners[4]);
    k[7] = k[3] - (corners[7] - corners[6] - a);
}

// Equation 2 has the opposite sign of equation 1
double VoxelCellSurface::evaluate(const Vector3Dd& p) const
{
    const double* k = coefficients;
    const double xy = p.x() * p.y();
    return k[0] + k[1] * p.x() + k[2] * p.y() + k[3] * xy -
        p.z() * (k[4] + k[5] * p.x() + k[6] * p.y() + k[7] * xy);
}

Vector3Dd VoxelCellSurface::gradient(const Vector3Dd& p) const
{
    const double* k = coefficients;
    return Vector3Dd(
        k[1] + k[3] * p.y() - p.z() * (k[5] + k[7] * p.y()),
        k[2] + k[3] * p.x() - p.z() * (k[6] + k[7] * p.x()),
        -(k[4] + k[5] * p.x() + k[6] * p.y() + k[7] * p.x() * p.y()));
}

/** @return the crossing between a position where the cubic is not negative and other where it is */
double VoxelCellSurface::refine(const double c[4], double start, double end)
{
    const double first = evaluate(c, start);
    const double last = evaluate(c, end);
    const double precision = ROUNDING * end;
    double t = start + (end - start) * first / (first - last);
    for ( int i = 0; i < MAXIMUM_REFINEMENTS && end - start > precision; i++ ) {
        const double value = evaluate(c, t);
        if ( value < 0 ) {
            end = t;
        }
        else {
            start = t;
        }
        const double slope = (3 * c[3] * t + 2 * c[2]) * t + c[1];
        double next = slope < 0 ? t - value / slope : 0.5 * (start + end);
        if ( !(next > start && next < end) ) {
            // Newton ends at the limit of the interval, or leaves it
            if ( java::Math::abs(next - t) <= precision ) {
                break;
            }
            next = 0.5 * (start + end);
        }
        const double change = java::Math::abs(next - t);
        t = next;
        if ( change <= precision ) {
            break;
        }
    }
    return t;
}

double VoxelCellSurface::firstCrossing(const Vector3Dd& origin, const Vector3Dd& direction, double length,
    bool startsInside) const
{
    // Equations 6 and 7, with the sign that makes the side of the ray positive
    const double* k = coefficients;
    const double sign = startsInside ? 1 : -1;
    const double m0 = origin.x() * origin.y();
    const double m1 = direction.x() * direction.y();
    const double m2 = origin.x() * direction.y() + origin.y() * direction.x();
    const double m3 = k[5] * origin.z() - k[1];
    const double m4 = k[6] * origin.z() - k[2];
    const double m5 = k[7] * origin.z() - k[3];
    const double c[4] = {
        sign * (k[4] * origin.z() - k[0] + origin.x() * m3 + origin.y() * m4 + m0 * m5),
        sign * (direction.x() * m3 + direction.y() * m4 + m2 * m5 +
            direction.z() * (k[4] + k[5] * origin.x() + k[6] * origin.y() + k[7] * m0)),
        sign * (m1 * m5 + direction.z() * (k[5] * direction.x() + k[6] * direction.y() + k[7] * m2)),
        sign * k[7] * m1 * direction.z()};
    if ( c[0] < 0 ) {
        return 0;
    }

    // The derivative is zero at most in two positions
    double ends[3] = {length, length, length};
    const double discriminant = c[2] * c[2] - 3 * c[3] * c[1];
    if ( discriminant > 0 ) {
        const double q = -(c[2] + (c[2] < 0 ? -1 : 1) * java::Math::sqrt(discriminant));
        const double a = c[3] != 0 ? q / (3 * c[3]) : length;
        const double b = q != 0 ? c[1] / q : length;
        ends[0] = java::Math::min(a, b);
        ends[1] = java::Math::max(a, b);
    }
    double start = 0;
    for ( int i = 0; i < 3; i++ ) {
        if ( !(ends[i] > start) ) {
            continue;
        }
        const double end = java::Math::min(ends[i], length);
        if ( evaluate(c, end) < 0 ) {
            return refine(c, start, end);
        }
        start = end;
    }
    return java::Double::POSITIVE_INFINITY;
}

#ifndef TORUS_GLSL
#define TORUS_GLSL

#include "geometry/geometryTables.glsl"

// `Torus`: around the Z axis, centered at the origin.
// numbers: major radius, minor radius
//
// The quartic of the ray is only used to separate its roots: between two
// roots of its derivative it is monotonic. The sign that says whether there
// is a root there, and the root itself, come from the implicit function
//   G = (rho - R)^2 + z^2 - r^2,  rho^2 = x^2 + y^2
// which has the size of a length squared, and not of its square: single
// precision is enough for it. The quartic is G H, H = (rho + R)^2 + z^2 - r^2;
// the zeros of H, inside a torus whose minor radius is the larger one, are not
// points of the surface, and G does not change its sign there.
//
// The class is a surface: it does not classify rays nor points.

const int TORUS_MAXIMUM_ITERATIONS = 60;

// G and its derivative along the ray
rvec2 torusValue(rvec2 radii, rvec3 p, rvec3 d, real t)
{
    rvec3 q = p + t * d;
    real rho = length(q.xy);
    real a = rho - radii.x;
    real slope = rho > real(0) ? a * dot(q.xy, d.xy) / rho : real(0);
    // Difference of squares: exact next to the surface
    real tube = length(rvec2(a, q.z));
    return rvec2((tube - radii.y) * (tube + radii.y), real(2.0) * (slope + q.z * d.z));
}

// Root of G between `low` and `high`, where its sign changes: Newton, or
// bisection when it leaves the bracket
real torusRefine(rvec2 radii, rvec3 p, rvec3 d, real low, real high, bool isLowInside)
{
    real t = real(0.5) * (low + high);
    for ( int i = 0; i < TORUS_MAXIMUM_ITERATIONS; i++ ) {
        rvec2 value = torusValue(radii, p, d, t);
        if ( (value.x < real(0)) == isLowInside ) low = t;
        else high = t;
        real next = t - value.x / value.y;
        if ( !(next > low && next < high) ) next = real(0.5) * (low + high);
        bool isDone = abs(next - t) <= real(2.0) * REAL_EPSILON;
        t = next;
        if ( isDone ) break;
    }
    return t;
}

// Real roots of t^3 + p t + q in increasing order; when there is only one,
// the other two are REAL_MAX
rvec3 torusCubicRoots(real p, real q)
{
    real discriminant = real(0.25) * q * q + p * p * p / real(27.0);
    if ( discriminant < real(0) ) {
        real m = sqrt(-p / real(3.0));
        real angle = racos(real(-0.5) * q / (m * m * m)) / real(3.0);
        real high = real(2.0) * m * rcos(angle);
        real low = real(2.0) * m * rcos(angle + real(2.0) * REAL_PI / real(3.0));
        // By the product of the three: the sum would cancel
        return rvec3(low, -q / (low * high), high);
    }
    real root = sqrt(discriminant);
    real u = rcbrt(q > real(0) ? real(-0.5) * q - root : root - real(0.5) * q);
    real t = u == real(0) ? real(0) : u - p / (real(3.0) * u);
    for ( int i = 0; i < 2; i++ ) {
        real slope = real(3.0) * t * t + p;
        if ( slope > real(0) ) t -= ((t * t + p) * t + q) / slope;
    }
    return rvec3(t, REAL_MAX, REAL_MAX);
}

bool torusFirstHit(rvec2 radii, rvec3 o, rvec3 d, real tMin, real tMax, out real t)
{
    // Unit: the outer radius. Origin: the point of the ray nearest to the
    // center, which is orthogonal to d, so the quartic has no cubic term
    real unit = radii.x + radii.y;
    real shift = -dot(o, d);
    rvec3 p = (o + shift * d) / unit;
    t = real(0);
    // Sphere and slab around the torus, with a margin that leaves the signs
    // of their ends out of the rounding
    const real margin = real(0.01LF);
    real chord = (real(1.0) + margin) * (real(1.0) + margin) - dot(p, p);
    if ( chord < real(0) ) return false;
    radii /= unit;
    real end = sqrt(chord);
    real low = -end;
    real slab = radii.y + margin;
    if ( abs(p.z) + abs(d.z) * end > slab ) {
        if ( d.z == real(0) ) return false;
        real a = (-slab - p.z) / d.z;
        real b = (slab - p.z) / d.z;
        low = max(low, min(a, b));
        end = min(end, max(a, b));
    }
    low = max(low, (tMin - shift) / unit);
    if ( !(low < end) ) return false;

    // Quartic t^4 + 2 b t^2 + c t + e
    real major2 = radii.x * radii.x;
    real b = dot(p, p) - major2 - radii.y * radii.y + real(2.0) * major2 * d.z * d.z;
    real c = real(8.0) * major2 * p.z * d.z;
    rvec3 critical = torusCubicRoots(b, real(0.25) * c);
    bool isInside = torusValue(radii, p, d, low).x < real(0);
    for ( int i = 0; i < 4; i++ ) {
        real high = i < 3 ? min(critical[i], end) : end;
        if ( !(high > low) ) continue;
        if ( (torusValue(radii, p, d, high).x < real(0)) != isInside ) {
            t = shift + unit * torusRefine(radii, p, d, low, high, isInside);
            return t > tMin && t < tMax;
        }
        low = high;
    }
    return false;
}

bool torusIntersectClosest(GeometryRecord g, rvec3 o, rvec3 d, real tMin, real tMax, inout GeometryHit hit)
{
    real t;
    if ( !torusFirstHit(rvec2(numbers[g.number], numbers[g.number + 1]), o, d, tMin, tMax, t) ) return false;
    hit.t = t;
    hit.element = 0;
    return true;
}

bool torusIntersectAny(GeometryRecord g, rvec3 o, rvec3 d, real tMin, real tMax)
{
    real t;
    return torusFirstHit(rvec2(numbers[g.number], numbers[g.number + 1]), o, d, tMin, tMax, t);
}

void torusSurfaceDetail(GeometryRecord g, rvec3 o, rvec3 d, GeometryHit hit, inout SurfaceDetail detail)
{
    rvec3 p = o + hit.t * d;
    real rho = length(p.xy);
    real tube = rho - numbers[g.number];
    rvec2 radial = rho > real(0) ? p.xy / rho : rvec2(1, 0);
    detail.normal = normalize(rvec3(radial * tube, p.z));
    detail.tangent = rvec3(-radial.y, radial.x, 0);
    detail.u = real(0.5) + ratan2(p.y, p.x) / (real(2.0) * REAL_PI);
    detail.v = real(0.5) + ratan2(p.z, tube) / (real(2.0) * REAL_PI);
}

#endif

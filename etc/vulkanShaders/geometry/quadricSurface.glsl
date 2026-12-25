#ifndef QUADRIC_SURFACE_GLSL
#define QUADRIC_SURFACE_GLSL

#include "geometry/geometryTables.glsl"

// `QuadricSurface`: the solid F <= 0, with q = p - center and
//   F = square . (x^2, y^2, z^2) + mixed . (x y, x z, y z) + linear . q + constant
// numbers: square (3), mixed (3), linear (3), constant, center (3)
//
// The packer moves the origin of F to the center of symmetry (or the axis, or
// the origin of a quadric without them), where F has the fewest digits to lose.

real quadricValue(int n, rvec3 q)
{
    return dot(readNumbers3(n), q * q) + dot(readNumbers3(n + 3), rvec3(q.x * q.y, q.x * q.z, q.y * q.z)) +
        dot(readNumbers3(n + 6), q) + numbers[n + 9];
}

rvec3 quadricGradient(int n, rvec3 q)
{
    rvec3 mixed = readNumbers3(n + 3);
    return real(2.0) * readNumbers3(n) * q + readNumbers3(n + 6) +
        rvec3(mixed.x * q.y + mixed.y * q.z, mixed.x * q.x + mixed.z * q.z, mixed.y * q.x + mixed.z * q.y);
}

// F along the ray is a t^2 + b t + c. Returns the number of its roots, in
// `near` and `far`, and in `coefficients` the values of a, b and c.
int quadricRoots(int n, rvec3 o, rvec3 d, out real near, out real far, out rvec3 coefficients)
{
    rvec3 q = o - readNumbers3(n + 10);
    real shift = -dot(q, d);
    q += shift * d;
    real a = dot(readNumbers3(n), d * d) + dot(readNumbers3(n + 3), rvec3(d.x * d.y, d.x * d.z, d.y * d.z));
    real b = dot(quadricGradient(n, q), d);
    real c = quadricValue(n, q);
    near = real(0);
    far = real(0);
    coefficients = rvec3(a, b, c);
    if ( a == real(0) ) {
        if ( b == real(0) ) return 0;
        near = shift - c / b;
        far = near;
        return 1;
    }
    real discriminant = b * b - real(4.0) * a * c;
    if ( abs(discriminant) < real(0.25) * b * b ) {
        // Almost tangent: again from the middle of the chord, where b is
        // almost zero and nothing cancels
        real middle = -b / (real(2.0) * a);
        shift += middle;
        q += middle * d;
        b = dot(quadricGradient(n, q), d);
        c = quadricValue(n, q);
        discriminant = b * b - real(4.0) * a * c;
    }
    if ( discriminant < real(0) ) return 0;
    real root = sqrt(discriminant);
    real s = real(-0.5) * (b < real(0) ? b - root : b + root);
    real t0 = s / a;
    real t1 = s != real(0) ? c / s : t0;
    near = shift + min(t0, t1);
    far = shift + max(t0, t1);
    return 2;
}

bool quadricSurfaceIntersectClosest(GeometryRecord g, rvec3 o, rvec3 d, real tMin, real tMax, inout GeometryHit hit)
{
    real near;
    real far;
    rvec3 coefficients;
    if ( quadricRoots(g.number, o, d, near, far, coefficients) == 0 ) return false;
    real t = near > tMin ? near : far;
    if ( !(t > tMin && t < tMax) ) return false;
    hit.t = t;
    hit.element = 0;
    return true;
}

bool quadricSurfaceIntersectAny(GeometryRecord g, rvec3 o, rvec3 d, real tMin, real tMax)
{
    GeometryHit hit;
    return quadricSurfaceIntersectClosest(g, o, d, tMin, tMax, hit);
}

bool quadricSurfaceCollectCrossings(GeometryRecord g, rvec3 o, rvec3 d, real tMin)
{
    real near;
    real far;
    rvec3 coefficients;
    int count = quadricRoots(g.number, o, d, near, far, coefficients);
    if ( count == 0 ) {
        // One sign along the line, the one of the term of highest degree
        return (coefficients.x != real(0) ? coefficients.x : coefficients.z) < real(0);
    }
    if ( count == 1 ) {
        bool entering = coefficients.y < real(0);
        if ( near < tMin ) return entering;
        addCrossing(near, 0, entering);
        return !entering;
    }
    // Between both roots F has the sign opposite to a
    bool insideBetween = coefficients.x > real(0);
    if ( near == far ) return !insideBetween;
    if ( near >= tMin ) addCrossing(near, 0, insideBetween);
    if ( far >= tMin ) addCrossing(far, 0, !insideBetween);
    return (near < tMin && far >= tMin) == insideBetween;
}

int quadricSurfaceClassify(GeometryRecord g, rvec3 p)
{
    return classifySign(quadricValue(g.number, p - readNumbers3(g.number + 10)));
}

void quadricSurfaceSurfaceDetail(GeometryRecord g, rvec3 o, rvec3 d, GeometryHit hit, inout SurfaceDetail detail)
{
    // `QuadricSurface` gives no tangent nor texture coordinates
    rvec3 n = quadricGradient(g.number, (o - readNumbers3(g.number + 10)) + hit.t * d);
    real size = length(n);
    if ( size > real(0) ) detail.normal = n / size;
}

#endif

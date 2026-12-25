#ifndef POLYNOMIAL_SURFACE_GLSL
#define POLYNOMIAL_SURFACE_GLSL

#include "common/polynomial.glsl"
#include "geometry/geometryTables.glsl"

// `PolynomialSurface`: solid F(x, y, z) < 0 of a polynomial of degree 2 to 7.
// numbers: center of the polynomial (3), from which the powers below are
//     taken; then its coefficients, by decreasing powers of x, of y and of z
// integers: degree n; greatest power of x, i; then for each power from i to 0
//     the greatest power of y that goes with it, j, or -1; and after each j,
//     for each power from j to 0, the greatest power of z, or -1

// The roots beyond this distance are not looked for (the solvers of the CPU
// have a limit too). With coefficients up to 1 and degree n, the powers of
// the distance stay inside the range of `float`.
real polynomialSurfaceReach(int degree)
{
#ifdef DOUBLE_PRECISION
    return 1.0e7LF;
#else
    return degree <= 4 ? 1.0e7 : degree <= 5 ? 1.0e6 : 1.0e5;
#endif
}

// F(q + s d) as a polynomial of s, in polynomialCoefficients[]: nested Horner
// scheme, where each product is by one of the lines q.x + s d.x...
void expandPolynomialSurface(GeometryRecord g, rvec3 q, rvec3 d)
{
    int number = g.number + 3;
    int integer = g.integer + 1;
    real inY[POLYNOMIAL_SIZE];
    real inZ[POLYNOMIAL_SIZE];
    for ( int i = 0; i < POLYNOMIAL_SIZE; i++ ) {
        polynomialCoefficients[i] = real(0);
        inY[i] = real(0);
        inZ[i] = real(0);
    }
    int powerX = integers[integer++];
    int degree = -1;
    for ( ; powerX >= 0; powerX-- ) {
        int powerY = integers[integer++];
        int degreeY = -1;
        for ( ; powerY >= 0; powerY-- ) {
            int powerZ = integers[integer++];
            for ( int k = 0; k <= powerZ; k++ ) {
                for ( int m = k; m > 0; m-- ) inZ[m] = inZ[m] * q.z + inZ[m - 1] * d.z;
                inZ[0] = inZ[0] * q.z + numbers[number++];
            }
            degreeY = degreeY < 0 ? powerZ : max(degreeY + 1, powerZ);
            for ( int m = degreeY; m > 0; m-- ) inY[m] = inY[m] * q.y + inY[m - 1] * d.y;
            inY[0] *= q.y;
            for ( int m = 0; m <= powerZ; m++ ) {
                inY[m] += inZ[m];
                inZ[m] = real(0);
            }
        }
        degree = degree < 0 ? degreeY : max(degree + 1, degreeY);
        for ( int m = degree; m > 0; m-- ) {
            polynomialCoefficients[m] = polynomialCoefficients[m] * q.x + polynomialCoefficients[m - 1] * d.x;
        }
        polynomialCoefficients[0] *= q.x;
        for ( int m = 0; m <= degreeY; m++ ) {
            polynomialCoefficients[m] += inY[m];
            inY[m] = real(0);
        }
    }
}

// Gradient of F, and F in w, at a point relative to the center
rvec4 evaluatePolynomialSurface(GeometryRecord g, rvec3 q)
{
    int number = g.number + 3;
    int integer = g.integer + 1;
    rvec4 inX = rvec4(0);
    for ( int powerX = integers[integer++]; powerX >= 0; powerX-- ) {
        rvec3 inY = rvec3(0); // Derivatives by y and z, and value
        for ( int powerY = integers[integer++]; powerY >= 0; powerY-- ) {
            rvec2 inZ = rvec2(0); // Derivative by z, and value
            for ( int powerZ = integers[integer++]; powerZ >= 0; powerZ-- ) {
                inZ = inZ * q.z + rvec2(inZ.y, numbers[number++]);
            }
            inY = inY * q.y + rvec3(inY.z, inZ);
        }
        inX = inX * q.x + rvec4(inX.w, inY);
    }
    return inX;
}

// Roots with tMin < t < tMax, relative to the returned distance: the one of
// the point of the ray that is nearest to the center, whose expansion has the
// smallest coefficients
real findPolynomialSurfaceRoots(GeometryRecord g, rvec3 o, rvec3 d, real tMin, real tMax, int wanted)
{
    rvec3 fromCenter = o - readNumbers3(g.number);
    real nearest = -dot(fromCenter, d);
    expandPolynomialSurface(g, fromCenter + nearest * d, d);
    int degree = integers[g.integer];
    real bound = min(polynomialRootBound(degree), polynomialSurfaceReach(degree));
    // Past the bound the sign does not change any more
    real first = clamp(tMin - nearest, -bound, bound);
    real last = min(tMax - nearest, bound);
    findPolynomialRoots(degree, first, last, REAL_EPSILON * abs(nearest), wanted);
    return nearest;
}

bool polynomialSurfaceIntersectClosest(GeometryRecord g, rvec3 o, rvec3 d, real tMin, real tMax,
    inout GeometryHit hit)
{
    real nearest = findPolynomialSurfaceRoots(g, o, d, tMin, tMax, 1);
    if ( polynomialRootCount == 0 ) return false;
    real t = nearest + polynomialRoots[0];
    if ( !(t > tMin && t < tMax) ) return false;
    hit.t = t;
    hit.element = 0;
    return true;
}

bool polynomialSurfaceIntersectAny(GeometryRecord g, rvec3 o, rvec3 d, real tMin, real tMax)
{
    GeometryHit hit;
    return polynomialSurfaceIntersectClosest(g, o, d, tMin, tMax, hit);
}

bool polynomialSurfaceCollectCrossings(GeometryRecord g, rvec3 o, rvec3 d, real tMin)
{
    real nearest = findPolynomialSurfaceRoots(g, o, d, tMin, REAL_MAX, POLYNOMIAL_SIZE);
    bool isInside = polynomialStartsNegative;
    for ( int i = 0; i < polynomialRootCount; i++ ) {
        isInside = !isInside;
        addCrossing(max(nearest + polynomialRoots[i], tMin), 0, isInside);
    }
    return polynomialStartsNegative;
}

int polynomialSurfaceClassify(GeometryRecord g, rvec3 p)
{
    return classifySign(evaluatePolynomialSurface(g, p - readNumbers3(g.number)).w);
}

void polynomialSurfaceSurfaceDetail(GeometryRecord g, rvec3 o, rvec3 d, GeometryHit hit,
    inout SurfaceDetail detail)
{
    // `ImplicitSolid` gives neither tangent nor texture coordinates
    rvec3 fromCenter = o - readNumbers3(g.number);
    rvec3 gradient = evaluatePolynomialSurface(g, fromCenter + hit.t * d).xyz;
    real size = length(gradient);
    detail.normal = size > real(0) ? gradient / size : rvec3(0);
}

#endif

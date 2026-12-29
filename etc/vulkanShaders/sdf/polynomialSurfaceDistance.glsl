#ifndef POLYNOMIAL_SURFACE_DISTANCE_GLSL
#define POLYNOMIAL_SURFACE_DISTANCE_GLSL

#include "common/intervalArithmetic.glsl"
#include "geometry/polynomialSurface.glsl"
#include "sdf/lipschitzDistance.glsl"

const int POLYNOMIAL_POWERS = 8; // From 0 to PolynomialSurface::MAXIMUM_ORDER

// The terms of the polynomial, one by one: see the integers of
// `polynomialSurface.glsl`
struct PolynomialTerm {
    ivec3 power;
    int number; // Of its coefficient
    int integer;
};

PolynomialTerm beforeFirstTerm(GeometryRecord g)
{
    return PolynomialTerm(ivec3(integers[g.integer + 1] + 1, 0, 0), g.number + 2, g.integer + 2);
}

bool toNextTerm(inout PolynomialTerm term)
{
    term.power.z--;
    while ( term.power.z < 0 ) {
        term.power.y--;
        while ( term.power.y < 0 ) {
            term.power.x--;
            if ( term.power.x < 0 ) return false;
            term.power.y = integers[term.integer++];
        }
        term.power.z = integers[term.integer++];
    }
    term.number++;
    return true;
}

real polynomialSurfaceField(GeometryRecord g, rvec3 p)
{
    return evaluatePolynomialSurface(g, p - readNumbers3(g.number)).w;
}

rvec3 polynomialSurfaceFieldGradient(GeometryRecord g, rvec3 p)
{
    return evaluatePolynomialSurface(g, p - readNumbers3(g.number)).xyz;
}

// The bound of a sum is the sum of those of its terms ([KALR1989], appendix
// A.1), whose derivatives are largest at the largest |x|, |y| and |z|
rvec2 polynomialSurfaceFieldBounds(GeometryRecord g, rvec3 center, real radius, real slope)
{
    rvec3 largest = abs(center - readNumbers3(g.number)) + radius;
    rvec3 powers[POLYNOMIAL_POWERS];
    powers[0] = rvec3(1.0);
    for ( int i = 1; i < POLYNOMIAL_POWERS; i++ ) {
        powers[i] = i <= integers[g.integer] ? powers[i - 1] * largest : rvec3(0);
    }
    rvec3 first = rvec3(0);
    rvec3 second = rvec3(0);  // xx, yy, zz
    rvec3 crossed = rvec3(0); // yz, xz, xy
    PolynomialTerm term = beforeFirstTerm(g);
    while ( toNextTerm(term) ) {
        real c = abs(numbers[term.number]);
        if ( c == real(0) ) continue;
        rvec3 value;
        rvec3 derivative;
        rvec3 curvature;
        for ( int axis = 0; axis < 3; axis++ ) {
            int e = term.power[axis];
            value[axis] = powers[e][axis];
            derivative[axis] = e > 0 ? real(e) * powers[e - 1][axis] : real(0);
            curvature[axis] = e > 1 ? real(e * (e - 1)) * powers[e - 2][axis] : real(0);
        }
        first += c * derivative * value.yzx * value.zxy;
        second += c * curvature * value.yzx * value.zxy;
        crossed += c * value * derivative.yzx * derivative.zxy;
    }
    real curvatureBound = sqrt(dot(second, second) + real(2.0) * dot(crossed, crossed));
    // The second one is better in small balls, where the terms cancel each other
    return rvec2(min(length(first), slope + radius * curvatureBound), curvatureBound);
}

DEFINE_FIELD_DISTANCE(polynomialSurface)

int polynomialSurfaceNearestElement(GeometryRecord g, rvec3 p)
{
    return 0;
}

struct IntervalPowers {
    rvec2 x[POLYNOMIAL_POWERS];
    rvec2 y[POLYNOMIAL_POWERS];
    rvec2 z[POLYNOMIAL_POWERS];
};

rvec2[POLYNOMIAL_POWERS] powersOfInterval(rvec2 a)
{
    rvec2 powers[POLYNOMIAL_POWERS];
    powers[0] = rvec2(1.0);
    powers[1] = a;
    for ( int i = 2; i < POLYNOMIAL_POWERS; i++ ) {
        powers[i] = i % 2 == 0 ? squareInterval(powers[i / 2]) : multiplyIntervals(a, powers[i - 1]);
    }
    return powers;
}

IntervalPowers polynomialPowers(GeometryRecord g, IntervalVector p)
{
    rvec3 center = readNumbers3(g.number);
    return IntervalPowers(powersOfInterval(addToInterval(p.x, -center.x)),
        powersOfInterval(addToInterval(p.y, -center.y)), powersOfInterval(addToInterval(p.z, -center.z)));
}

rvec2 polynomialSurfaceEncloseField(GeometryRecord g, IntervalVector p)
{
    IntervalPowers powers = polynomialPowers(g, p);
    rvec2 result = rvec2(0);
    PolynomialTerm term = beforeFirstTerm(g);
    while ( toNextTerm(term) ) {
        real c = numbers[term.number];
        if ( c == real(0) ) continue;
        result = addIntervals(result, scaleInterval(multiplyIntervals(
            multiplyIntervals(powers.x[term.power.x], powers.y[term.power.y]), powers.z[term.power.z]), c));
    }
    return result;
}

IntervalVector polynomialSurfaceEncloseGradient(GeometryRecord g, IntervalVector p)
{
    IntervalPowers powers = polynomialPowers(g, p);
    IntervalVector result = IntervalVector(rvec2(0), rvec2(0), rvec2(0));
    PolynomialTerm term = beforeFirstTerm(g);
    while ( toNextTerm(term) ) {
        real c = numbers[term.number];
        if ( c == real(0) ) continue;
        ivec3 e = term.power;
        if ( e.x > 0 ) {
            result.x = addIntervals(result.x, scaleInterval(multiplyIntervals(
                multiplyIntervals(powers.x[e.x - 1], powers.y[e.y]), powers.z[e.z]), c * real(e.x)));
        }
        if ( e.y > 0 ) {
            result.y = addIntervals(result.y, scaleInterval(multiplyIntervals(
                multiplyIntervals(powers.x[e.x], powers.y[e.y - 1]), powers.z[e.z]), c * real(e.y)));
        }
        if ( e.z > 0 ) {
            result.z = addIntervals(result.z, scaleInterval(multiplyIntervals(
                multiplyIntervals(powers.x[e.x], powers.y[e.y]), powers.z[e.z - 1]), c * real(e.z)));
        }
    }
    return result;
}

// `LipschitzField::sampleSegment`: the slope at the middle, plus what the
// gradient may change
rvec3 polynomialSurfaceSampleSegment(GeometryRecord g, rvec3 o, rvec3 d, real t, real size)
{
    rvec3 middle = o + (t + real(0.5) * size) * d;
    real speed = length(d);
    real radius = real(0.5) * size * speed;
    real slope = dot(polynomialSurfaceFieldGradient(g, middle), d);
    real change = polynomialSurfaceFieldBounds(g, middle, radius, real(0)).y * radius * speed;
    return rvec3(polynomialSurfaceField(g, o + t * d), slope - change, slope + change);
}

#endif

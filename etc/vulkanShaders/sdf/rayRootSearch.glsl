#ifndef RAY_ROOT_SEARCH_GLSL
#define RAY_ROOT_SEARCH_GLSL

#include "sdf/distanceDispatch.glsl"

// First crossing of a ray with the surface of a field, as `RayRootSearch`: the
// ray is divided in two until a "root inclusion test" proves that a segment
// has no crossing, or exactly one. The test is that of [KALR1989], section
// 3.2, with Lipschitz constants, or that of [MITC1990], section 3, with
// intervals.
//
// Departure: the pruned space of [KALR1989], section 3.1, which the CPU has, is
// not used: a body has one segment, the ray in its box. It only changes the
// speed.

const int ROOT_STACK_SIZE = 64;
const int ROOT_REFINEMENTS = 96;
// Relative length of the segments that are not divided
#ifdef DOUBLE_PRECISION
const real ROOT_TOLERANCE = 1.0e-10LF;
#else
const real ROOT_TOLERANCE = 4.0e-7;
#endif

const int ROOT_NONE = 0;
const int ROOT_MONOTONIC = 1; // The ends tell if there is a root
const int ROOT_UNKNOWN = 2;

struct FieldRay {
    int geometry;
    rvec3 o; // In the coordinates of the geometry
    rvec3 d; // Not a unit vector: the distances are those of the world
    real speed;
};

rvec2 encloseCoordinate(real origin, real direction, rvec2 t)
{
    return addToInterval(scaleInterval(t, direction), origin);
}

// [KALR1989], equations 8 and 9; G is the second bound times speed^2
int testRootByBounds(FieldRay ray, real low, real high, bool crosses, real middleValue, rvec3 gradient)
{
    real radius = real(0.5) * (high - low) * ray.speed;
    rvec2 bounds = geometryFieldBounds(ray.geometry, ray.o + real(0.5) * (low + high) * ray.d, radius,
        length(gradient));
    if ( !crosses && abs(middleValue) > bounds.x * radius ) return ROOT_NONE;
    return abs(dot(gradient, ray.d)) > bounds.y * ray.speed * radius ? ROOT_MONOTONIC : ROOT_UNKNOWN;
}

// The two steps of [MITC1990]
int testRootByIntervals(FieldRay ray, real low, real high, bool crosses)
{
    rvec2 t = rvec2(low, high);
    IntervalVector p = IntervalVector(encloseCoordinate(ray.o.x, ray.d.x, t),
        encloseCoordinate(ray.o.y, ray.d.y, t), encloseCoordinate(ray.o.z, ray.d.z, t));
    if ( !crosses && excludesZero(geometryEncloseField(ray.geometry, p)) ) return ROOT_NONE;
    IntervalVector gradient = geometryEncloseGradient(ray.geometry, p);
    rvec2 slope = addIntervals(addIntervals(scaleInterval(gradient.x, ray.d.x), scaleInterval(gradient.y, ray.d.y)),
        scaleInterval(gradient.z, ray.d.z));
    return excludesZero(slope) ? ROOT_MONOTONIC : ROOT_UNKNOWN;
}

// What the loop of `findRoot` does with the field at one position
const int ROOT_AT_START = 0;
const int ROOT_AT_END = 1;
const int ROOT_TEST = 2;   // Of the segment, with its middle
const int ROOT_REFINE = 3; // Newton, or bisection when it leaves the segment

// The first crossing in the segment, or REAL_MAX
real findRoot(FieldRay ray, real low, real high, bool usesIntervals, int maximumSteps)
{
    real ends[ROOT_STACK_SIZE]; // The nearest one is the last one
    real values[ROOT_STACK_SIZE];
    int count = 0;
    bool inside = false;
    int refinements = 0;
    int phase = ROOT_AT_START;
    real t = low;
    for ( int steps = 0; steps < maximumSteps; steps++ ) {
        rvec3 p = ray.o + t * ray.d;
        real value = geometryField(ray.geometry, p);
        rvec3 gradient = phase == ROOT_REFINE || (phase == ROOT_TEST && !usesIntervals) ?
            geometryFieldGradient(ray.geometry, p) : rvec3(0);
        if ( phase == ROOT_REFINE ) {
            if ( value == real(0) || refinements++ == ROOT_REFINEMENTS ) return t;
            if ( (value < real(0)) == inside ) low = t;
            else high = t;
            real slope = dot(gradient, ray.d);
            real next = slope != real(0) ? t - value / slope : low;
            if ( !(next > low && next < high) ) next = real(0.5) * (low + high);
            if ( abs(next - t) <= real(2.0) * REAL_EPSILON * abs(t) ) return next;
            t = next;
            continue;
        }
        if ( phase == ROOT_AT_START ) {
            inside = value < real(0);
            t = high;
            phase = ROOT_AT_END;
            continue;
        }
        if ( phase == ROOT_AT_END ) {
            ends[count] = high;
            values[count++] = value;
        }
        else {
            bool crosses = (values[count - 1] < real(0)) != inside;
            int test = usesIntervals ? testRootByIntervals(ray, low, high, crosses) :
                testRootByBounds(ray, low, high, crosses, value, gradient);
            if ( test == ROOT_UNKNOWN ) {
                ends[count] = t;
                values[count++] = value;
            }
            else if ( crosses ) {
                phase = ROOT_REFINE;
                continue; // From the middle, where t is
            }
            else {
                low = high;
                count--;
            }
        }
        // The next segment that is long enough to prove something: of the
        // other ones only the sides of the ends count
        while ( true ) {
            if ( count == 0 ) return REAL_MAX;
            high = ends[count - 1];
            t = real(0.5) * (low + high);
            if ( count < ROOT_STACK_SIZE && high - low > ROOT_TOLERANCE * max(real(1.0), abs(high)) ) break;
            if ( (values[count - 1] < real(0)) != inside ) return t;
            low = high;
            count--;
        }
        phase = ROOT_TEST;
    }
    return REAL_MAX;
}

#endif

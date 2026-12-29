#ifndef RAYMARCHING_GLSL
#define RAYMARCHING_GLSL

// References:
// [PERL1989] Perlin, Ken and Hoffert, Eric M. "Hypertexture", Computer
//     Graphics 23(3), SIGGRAPH '89 Proceedings, 1989.
//     PDF: doc/references/[PERL1989]_*.pdf
// [HART1989b] Hart, John C., Sandin, Daniel J. and Kauffman, Louis H.
//     "Ray Tracing Deterministic 3-D Fractals", Computer Graphics 23(3),
//     SIGGRAPH '89 Proceedings, 1989.
//     PDF: doc/references/[HART1989b]_*.pdf
// [KALR1989] Kalra, Devendra and Barr, Alan H. "Guaranteed Ray Intersections
//     with Implicit Surfaces", Computer Graphics 23(3), SIGGRAPH '89
//     Proceedings, 1989.
//     PDF: doc/references/[KALR1989]_*.pdf
// [MITC1990] Mitchell, Don P. "Robust Ray Intersection with Interval
//     Arithmetic", Proceedings of Graphics Interface '90, 1990.
//     PDF: doc/references/[MITC1990]_*.pdf
// [HART1996a] Hart, John C. "Sphere Tracing: A Geometric Method for the
//     Antialiased Ray Tracing of Implicit Surfaces", The Visual Computer 12,
//     1996.
//     PDF: doc/references/[HART1996a]_*.pdf
// [REIN2011] Reiner, Tim, Mueckl, Gregor and Dachsbacher, Carsten.
//     "Interactive Modeling of Implicit Surfaces using a Direct Visualization
//     Approach with Signed Distance Functions", Computers & Graphics 35(3),
//     2011.
//     PDF: doc/references/[REIN2011]_*.pdf
// [KEIN2014] Keinert, Benjamin, Schaefer, Henry, Korndoerfer, Johann, Ganse,
//     Urs and Stamminger, Marc. "Enhanced Sphere Tracing", Smart Tools & Apps
//     for Graphics (STAG), 2014.
//     PDF: doc/references/[KEIN2014]_*.pdf
// [BALI2018] Balint, Csaba and Valasek, Gabor. "Accelerating Sphere Tracing",
//     Eurographics 2018, Short Papers, 2018.
//     PDF: doc/references/[BALI2018]_*.pdf
// [GALI2020] Galin, Eric, Guerin, Eric, Paris, Axel and Peytavie, Adrien.
//     "Segment Tracing Using Local Lipschitz Bounds", Computer Graphics Forum
//     39(2), Eurographics 2020, 2020.
//     PDF: doc/references/[GALI2020]_*.pdf
//
// `RaymarchingIntersector` on the device: the same methods, start of the
// rays and tolerances, whose reasons and departures are in that class.
//
// The sphere tracing of [REIN2011], section 4.2, has one distance, the minimum
// of those of all the objects of the scene (section 3.5). Here each body is
// marched alone inside its box, as in the CPU: the hierarchy of the scene
// leaves out the bodies that the ray does not reach.
//
// Single precision adds one limit to each tolerance: a distance is not known
// better than the rounding of the coordinates it comes from (`marchRounding`).

// Values of `RaymarchingMethod`
const int MARCH_FIXED_STEP = 0;
const int MARCH_UNBOUNDING_SPHERES = 1;
const int MARCH_GUARANTEED_INTERSECTIONS = 2;
const int MARCH_INTERVAL_ARITHMETIC = 3;
const int MARCH_SPHERE_TRACING = 4;
const int MARCH_ENHANCED_SPHERE_TRACING = 5;
const int MARCH_PLANAR_SPHERE_TRACING = 6;
const int MARCH_SEGMENT_TRACING = 7;
const int MARCH_ANALYTIC_VOXELS = 8;
layout(constant_id = 2) const int MARCHING_METHOD = MARCH_SPHERE_TRACING;
const bool MARCH_SOLVES_VOXELS = MARCHING_METHOD == MARCH_ANALYTIC_VOXELS;
// Of `bodyDistance.glsl`: the other methods do not need them
const bool BODY_ADVANCES = MARCHING_METHOD == MARCH_SEGMENT_TRACING || MARCH_SOLVES_VOXELS;

#include "integrators/simpleRaytracer/shadingTables.glsl"
#include "sdf/bodyDistance.glsl"
#include "sdf/rayRootSearch.glsl"
#include "sdf/voxelCells.glsl"

// `RaymarchingConfiguration`, in frame[] after the camera
const int MARCH_EYE = 18;
const int MARCH_STEP_SIZE = 21;
const int MARCH_CLARITY_PROPORTION = 22;
const int MARCH_CLARITY_EXPONENT = 23;
const int MARCH_PRECISION = 24;
const int MARCH_MAXIMUM_DISTANCE = 25;
const int MARCH_MAXIMUM_STEPS = 26;
const int MARCH_USES_CONVEXITY = 27;
const int MARCH_RELAXATION = 28;
const int MARCH_PLANAR_RELAXATION = 29;
const int MARCH_AMPLIFICATION = 30;

const real MARCH_ROUNDINGS = real(4.0);
const int MARCH_SMOOTHING_ITERATIONS = 3; // RaymarchingIntersector::SMOOTHING_ITERATIONS
const bool MARCH_IS_ENHANCED = MARCHING_METHOD == MARCH_ENHANCED_SPHERE_TRACING;
// Segment tracing has the steps of the planar one in the bodies whose slope is not known
const bool MARCH_IS_PLANAR = MARCHING_METHOD == MARCH_PLANAR_SPHERE_TRACING ||
    BODY_ADVANCES;
// The steps may be longer than the distance
const bool MARCH_CHECKS_STEPS = MARCH_IS_ENHANCED || MARCH_IS_PLANAR;

real largestCoordinate(rvec3 p)
{
    return max(abs(p.x), max(abs(p.y), abs(p.z)));
}

// Error of a distance of a body to a position of a ray. The local coordinates
// are those of the world and of the origin of the body, which is far away in
// the spheres that are used as a floor.
real marchRounding(int body, rvec3 o, real t)
{
    return MARCH_ROUNDINGS * REAL_EPSILON *
        (largestCoordinate(o) + t + numbers[bodyRecords[body].placement + BODY_REACH]);
}

real distanceFromEye(rvec3 p)
{
    return length(p - rvec3(frame[MARCH_EYE], frame[MARCH_EYE + 1], frame[MARCH_EYE + 2]));
}

// The clarity function of [HART1989b], equations 16 to 18
real marchClarity(real eyeDistance)
{
    real exponent = frame[MARCH_CLARITY_EXPONENT];
    return frame[MARCH_CLARITY_PROPORTION] * (exponent == real(1.0) ? eyeDistance :
        exponent == real(0) ? real(1.0) : rpow(eyeDistance, exponent));
}

// The distance that is a hit, at a distance of the eye
real marchTolerance(real eyeDistance)
{
    return MARCHING_METHOD == MARCH_UNBOUNDING_SPHERES || MARCH_IS_ENHANCED ? marchClarity(eyeDistance) :
        frame[MARCH_PRECISION] * eyeDistance;
}

// The part of [near, far] in the box of a body; false when there is none
bool clipToBody(int body, rvec3 o, rvec3 d, inout real near, inout real far)
{
    int place = bodyRecords[body].placement;
    int kind = int(numbers[place + BODY_BOX_KIND]);
    if ( kind == BODY_BOX_EMPTY ) return false;
    if ( kind != BODY_BOX_FINITE ) return true;
    // The limits were rounded, and so is the origin
    rvec3 margin = rvec3(marchRounding(body, o, real(0)));
    rvec3 inverse = inverseDirection(d);
    rvec3 a = (readNumbers3(place + BODY_BOX) - margin - o) * inverse;
    rvec3 b = (readNumbers3(place + BODY_BOX + 3) + margin - o) * inverse;
    rvec3 low = min(a, b);
    rvec3 high = max(a, b);
    near = max(near, max(low.x, max(low.y, low.z)));
    far = min(far, min(high.x, min(high.y, high.z)));
    return near <= far;
}

real distanceToBodyBox(int body, rvec3 p)
{
    int place = bodyRecords[body].placement;
    if ( int(numbers[place + BODY_BOX_KIND]) != BODY_BOX_FINITE ) return real(0);
    return length(max(max(readNumbers3(place + BODY_BOX) - p, p - readNumbers3(place + BODY_BOX + 3)), rvec3(0)));
}

// The distance plus a part of the one that the next position would have if the
// surface were a plane ([BALI2018], equation 1): see the CPU
real planarStep(real distance, real lastDistance, real lastStep)
{
    real closing = lastStep + lastDistance - distance;
    real opening = max(real(0), lastStep - lastDistance + distance);
    return closing > real(0) ? distance + frame[MARCH_PLANAR_RELAXATION] * distance * opening / closing : REAL_MAX;
}

struct MarchCandidate {
    real t;     // REAL_MAX without a candidate
    real error; // Its distance, relative to that of a hit
    NearestSurface surface;
};

// What the loop of `marchBody` does with the distance at one position
const int MARCH_AT_START = 0;
const int MARCH_FIND_SIDE = 1;
const int MARCH_ADVANCE = 2;
const int MARCH_SMOOTH = 3;

// The first crossing of a ray with the surface of a body, or REAL_MAX. The
// loop has three parts:
// - a ray that starts near the surface (`RaymarchingIntersector::startMarch`)
//   advances until it is clear on which side it goes (`findStartSide`);
// - then it looks for the other side: with samples at multiples of the step,
//   [PERL1989], section 3.1; or with unbounding spheres, [HART1989b], section
//   3.2, and sphere tracing, [HART1996a], section 2.2. These two differ in the
//   tolerance, which is also the smallest step, and in the longer steps towards
//   a convex solid ([HART1996a], section 2.6.5);
//   Enhanced sphere tracing ([KEIN2014], `RaymarchingIntersector::marchEnhanced`)
//   makes longer steps, checks them, and goes back once if one was too long;
//   and it goes from the end of the box towards the origin of the ray to find
//   the exit of a convex solid;
//   Segment tracing ([GALI2020], section 3.2) takes, in place of the distance,
//   how far the ray may advance in the next segment;
// - a hit of enhanced sphere tracing is smoothed ([KEIN2014], section 3.4).
// For the methods that isolate roots, `findRoot` does the second part, and for
// the voxels of `MARCH_ANALYTIC_VOXELS`, `voxelCrossing`.
//
// `candidate` receives where a march that the step limit ended was nearest to
// the surface, for the size of a pixel ([KEIN2014], section 3.2).
real marchBody(int body, rvec3 o, rvec3 d, real tMin, real tMax, out NearestSurface surface,
    out MarchCandidate candidate)
{
    candidate.t = REAL_MAX;
    candidate.error = REAL_MAX;
    candidate.surface.leaf = -1;
    candidate.surface.reversed = false;
    MarchCandidate nearest = candidate;
    surface.leaf = -1;
    surface.reversed = false;
    real last = min(frame[MARCH_MAXIMUM_DISTANCE], tMax);
    real near = tMin;
    real far = last;
    if ( !clipToBody(body, o, d, near, far) || near >= tMax ) return REAL_MAX;
    real boxExit = far;

    BodyRecord record = bodyRecords[body];
    bool isFixed = MARCHING_METHOD == MARCH_FIXED_STEP;
    bool isPrecise = !isFixed && MARCHING_METHOD != MARCH_UNBOUNDING_SPHERES;
    bool isolatesRoots = MARCHING_METHOD == MARCH_GUARANTEED_INTERSECTIONS ||
        MARCHING_METHOD == MARCH_INTERVAL_ARITHMETIC;
    bool usesField = (isFixed || isolatesRoots) && record.csg < 0 && hasField(record.geometry);
    FieldRay ray;
    ray.geometry = record.geometry;
    ray.o = toLocalPoint(record.placement, o);
    ray.d = toLocalDirection(record.placement, d);
    ray.speed = length(ray.d);
    int maximumSteps = int(frame[MARCH_MAXIMUM_STEPS]);
    real stepSize = frame[MARCH_STEP_SIZE];

    // The rays start at tMin of the hit, and this is not at its exact position
    real error = max(isFixed ? stepSize : marchTolerance(distanceFromEye(o)), marchRounding(body, o, tMin)) +
        real(2.0) * tMin;
    bool inside = false;     // The ray looks for the exit of the body
    bool atBox = near > tMin; // It comes from outside the box of the body
    int phase = !atBox || distanceToBodyBox(body, o + tMin * d) <= error ? MARCH_AT_START : MARCH_ADVANCE;
    bool isAdvancing = false;
    bool isConvex = false;
    bool leftTheSurface = false;
    real k = real(0);
    real sideError = error;
    real sideStep = error;
    bool isReversed = false; // Towards the origin of the ray
    real first = near;
    real omega = frame[MARCH_RELAXATION];
    bool isRelaxed = false; // The last step was longer than the distance
    int smoothings = 0;
    // Segment tracing ([GALI2020], `RaymarchingIntersector::marchSegments`)
    bool usesSegments = false;
    real segment = real(0);
    bool isFound = false; // The surface is at t, and only its operand is missing
    real lastStep = real(0);
    real lastDistance = real(0);
    real t = tMin;
    for ( int steps = 0; steps < maximumSteps; steps++ ) {
        if ( phase == MARCH_ADVANCE && !isAdvancing ) {
            isAdvancing = true;
            steps = 0;
            if ( inside ) far = last; // Its exit may be after the last sample in the box
            if ( near > far ) return REAL_MAX;
            if ( isolatesRoots && usesField ) {
                return findRoot(ray, near, min(far, tMax), MARCHING_METHOD == MARCH_INTERVAL_ARITHMETIC,
                    maximumSteps);
            }
            if ( MARCH_SOLVES_VOXELS && record.csg < 0 && hasGeometryType(GEOMETRY_VOXEL_DISTANCE) &&
                 geometryRecords[record.geometry].type == GEOMETRY_VOXEL_DISTANCE ) {
                GeometryRecord g = geometryRecords[record.geometry];
                return voxelCrossing(body, g, o, d, toVoxelRay(g, ray.o, ray.d), ray.speed, near, min(far, tMax),
                    inside, maximumSteps);
            }
            leftTheSurface = atBox;
            isConvex = isPrecise && frame[MARCH_USES_CONVEXITY] != real(0) &&
                numbers[record.placement + BODY_CONVEX] != real(0);
            usesSegments = BODY_ADVANCES && !isConvex &&
                (record.csg >= 0 || hasField(record.geometry));
            segment = min(far, tMax) - near;
            isReversed = MARCH_CHECKS_STEPS && isConvex && inside && boxExit > near &&
                int(numbers[record.placement + BODY_BOX_KIND]) == BODY_BOX_FINITE;
            if ( isReversed ) {
                inside = false;
                leftTheSurface = true;
            }
            isConvex = isConvex && !inside;
            first = isReversed ? boxExit : near;
            k = max(ceil(near / stepSize), floor(tMin / stepSize) + real(1.0));
            t = isFixed ? k * stepSize : first;
        }
        if ( isReversed ) {
            // It was inside at `near`, so the exit is not before
            if ( phase == MARCH_ADVANCE && t < near ) return near;
        }
        // A step up to the end of the ray is checked there too
        else if ( phase == MARCH_ADVANCE && !isRelaxed && (t > far || t >= tMax) ) return REAL_MAX;

        rvec3 p = o + t * d;
        // Only the side of a sample matters, and the field gives it with less work
        real signedDistance = isFixed && usesField && phase == MARCH_ADVANCE ?
            geometryField(ray.geometry, ray.o + t * ray.d) :
            bodyDistance(body, o, d, t, usesSegments, segment, surface);

        if ( BODY_ADVANCES && isFound ) return t;
        if ( phase == MARCH_AT_START ) {
            phase = MARCH_ADVANCE;
            if ( abs(signedDistance) <= error ) {
                atBox = false;
                near = tMin;
                inside = signedDistance < real(0);
                // The dynamic epsilon of [KEIN2014], section 3.3, along the ray
                if ( MARCH_CHECKS_STEPS ) {
                    sideError = real(2.0) * max(max(tMin, marchRounding(body, o, t)), abs(signedDistance));
                    sideStep = sideError;
                }
                t += sideStep;
                if ( t < last ) phase = MARCH_FIND_SIDE;
            }
            else if ( !atBox ) inside = signedDistance < real(0);
        }
        else if ( phase == MARCH_FIND_SIDE ) {
            if ( (signedDistance < real(0)) != inside || abs(signedDistance) > sideError ) {
                inside = signedDistance < real(0);
                near = t;
                phase = MARCH_ADVANCE;
                continue;
            }
            if ( isPrecise ) sideStep *= real(2.0);
            t += sideStep;
            if ( t >= last || steps == maximumSteps - 2 ) phase = MARCH_ADVANCE;
        }
        else if ( isFixed ) {
            if ( (signedDistance < real(0)) != inside ) return t;
            k += real(1.0);
            t = k * stepSize;
        }
        else {
            real distance = inside ? -signedDistance : signedDistance;
            real rounding = marchRounding(body, o, t);
            real smallest = max(marchTolerance(distanceFromEye(p)), rounding);
            if ( phase == MARCH_SMOOTH ) {
                t = isReversed ? min(t - (distance - smallest), first) : max(t + (distance - smallest), first);
                if ( ++smoothings == MARCH_SMOOTHING_ITERATIONS ) return t;
                continue;
            }
            // The unbounding spheres of the last two positions do not touch
            if ( isRelaxed && (distance < real(0) || distance + lastDistance < lastStep) ) {
                t += lastDistance - lastStep;
                lastStep = lastDistance;
                isRelaxed = false;
                omega = real(1.0);
                continue;
            }
            if ( distance < real(0) ||
                 (leftTheSurface && distance < smallest && !(usesSegments && distance >= segment)) ) {
                if ( usesSegments ) {
                    // The operand of the hit is that of the distance: an operand that was
                    // just crossed is left behind, and its advance is the whole segment
                    usesSegments = false;
                    isFound = true;
                    steps = min(steps, maximumSteps - 2);
                    continue;
                }
                if ( !MARCH_IS_ENHANCED ) return t;
                phase = MARCH_SMOOTH;
                steps = 0;
                continue;
            }
            leftTheSurface = leftTheSurface || distance >= smallest;
            if ( MARCH_CHECKS_STEPS && !usesSegments && leftTheSurface && distance < nearest.error * smallest ) {
                nearest.error = distance / smallest;
                nearest.t = t;
                nearest.surface = surface;
            }
            real step = max(distance, smallest);
            isRelaxed = false;
            if ( usesSegments ) segment = frame[MARCH_AMPLIFICATION] * step;
            else if ( isConvex && lastStep > real(0) ) {
                // The real decrease is not larger than this one
                real decrease = lastDistance - distance + real(2.0) * rounding;
                if ( decrease <= real(0) ) return isReversed ? near : REAL_MAX;
                step = max(step, distance * lastStep / decrease);
            }
            else if ( MARCH_IS_PLANAR && !isConvex && lastStep > real(0) && distance >= smallest ) {
                step = max(distance, min(min(far, tMax) - t, planarStep(distance, lastDistance, lastStep)));
                isRelaxed = step > distance;
            }
            else if ( MARCH_IS_ENHANCED && !isConvex && omega > real(1.0) && distance >= smallest &&
                      t + omega * distance <= min(far, tMax) ) {
                step = omega * distance;
                isRelaxed = true;
            }
            lastStep = step;
            lastDistance = distance;
            t += isReversed ? -step : step;
            if ( usesSegments ) {
                // From the new position: a segment without length has no side
                if ( t >= min(far, tMax) ) return REAL_MAX;
                segment = min(segment, min(far, tMax) - t);
            }
        }
    }
    if ( phase == MARCH_SMOOTH ) return t;
    candidate = nearest;
    return REAL_MAX;
}

// The queries of the bodies, with the meaning of those of `body.glsl`

// The best candidate of the bodies that a ray abandoned, for `marchClosestHit`
real marchCandidateError;
BodyHit marchCandidateHit;

bool bodyMarchClosest(int body, rvec3 o, rvec3 d, real tMin, real tMax, inout BodyHit hit)
{
    NearestSurface surface;
    MarchCandidate candidate;
    real t = marchBody(body, o, d, tMin, tMax, surface, candidate);
    bool found = t < tMax;
    if ( MARCH_CHECKS_STEPS && !found && candidate.t < REAL_MAX && candidate.error < marchCandidateError ) {
        t = candidate.t;
        surface = candidate.surface;
    }
    else if ( !found ) return false;
    // The last distance of the loop was that of the hit, or almost, except after
    // the methods that use a field: those bodies have only one surface
    BodyHit result = bodyHitAt(body, surface, o + t * d, t);
    if ( found ) hit = result;
    else {
        marchCandidateError = candidate.error;
        marchCandidateHit = result;
    }
    return found;
}

bool bodyMarchAny(int body, rvec3 o, rvec3 d, real tMin, real tMax)
{
    NearestSurface surface;
    MarchCandidate candidate;
    return marchBody(body, o, d, tMin, tMax, surface, candidate) < tMax;
}

#endif

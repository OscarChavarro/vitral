#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/RayQueryWorkspace.h"
#include "vsdk/toolkit/environment/geometry/element/IntervalField.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/geometry/volume/VoxelDistanceField.h"
#include "vsdk/toolkit/environment/scene/PreparedSimpleScene.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/render/raymarching/SurfaceOctree.h"
#include "vsdk/toolkit/render/raymarching/SurfaceOctreeSet.h"
#include "vsdk/toolkit/render/raymarching/IntervalRaySearch.h"
#include "vsdk/toolkit/render/raymarching/LipschitzRaySearch.h"
#include "vsdk/toolkit/render/raymarching/RaymarchingIntersector.h"

namespace {

inline Vector3Dd pointAt(const Ray& ray, double t)
{
    return ray.getOrigin().add(ray.getDirection().multiply(t));
}

/**
[BALI2018], equation 1 and algorithm 3.
@param lastStep between the positions of `lastDistance` and `distance`
@return the distance plus a part of the one inferred for the next position; infinite if the ray leaves the plane
by the shortest way, or if the distances are bounds that grow by more than the step
*/
inline double planarStep(double distance, double lastDistance, double lastStep, double relaxation)
{
    const double closing = lastStep + lastDistance - distance;
    const double opening = java::Math::max(0.0, lastStep - lastDistance + distance);
    return closing > 0 ? distance + relaxation * distance * opening / closing : java::Double::POSITIVE_INFINITY;
}

}

RaymarchingIntersector::BodyMarch::BodyMarch()
    : hitT(java::Double::POSITIVE_INFINITY), abandonedT(java::Double::POSITIVE_INFINITY), steps(0), evaluations(0),
      candidateT(java::Double::POSITIVE_INFINITY), candidateError(java::Double::POSITIVE_INFINITY)
{
}

RaymarchingIntersector::RaymarchingIntersector(const PreparedSimpleScene& scene,
    const RaymarchingConfiguration& configuration, const SurfaceOctreeSet* octreesRef)
    : scene(scene), configuration(configuration), octreesRef(octreesRef), stepSize(configuration.getStepSize())
{
    for ( int i = 0; i < scene.getNumberOfBodies(); i++ ) {
        if ( canMarch(*scene.getBody(i)) ) {
            GeometryBounds box;
            scene.getBody(i)->getWorldBounds(box);
            bodies.add(i);
            bounds.add(box);
        }
    }
    if ( !(stepSize > 0) ) {
        stepSize = automaticStepSize();
    }
    if ( !(this->configuration.getClarityProportion() > 0) ) {
        this->configuration.setClarityProportion(DEFAULT_CLARITY_PROPORTION);
    }
}

bool RaymarchingIntersector::canMarch(const SimpleBody& body)
{
    return body.getSignedDistanceQuality() != SignedDistanceQuality::Unsupported;
}

/**
A constant step misses what is thinner than itself, so it depends on the
smallest body. Nothing tells the size of the details of a body without a box: it
counts as one with sides of 1.
*/
double RaymarchingIntersector::automaticStepSize() const
{
    double smallest = java::Double::POSITIVE_INFINITY;
    for ( long int i = 0; i < bounds.size(); i++ ) {
        if ( bounds.get(i).getKind() == GeometryBounds::Kind::Empty ) {
            continue;
        }
        if ( bounds.get(i).getKind() != GeometryBounds::Kind::Finite ) {
            smallest = java::Math::min(smallest, 1.0);
            continue;
        }
        const Vector3Dd size = bounds.get(i).getMaximum().subtract(bounds.get(i).getMinimum());
        const double side = java::Math::min(size.x(), java::Math::min(size.y(), size.z()));
        if ( side > 0 && side < smallest ) {
            smallest = side;
        }
    }
    return java::Double::isFinite(smallest) ? smallest / STEPS_IN_SMALLEST_BODY : DEFAULT_STEP_SIZE;
}

/**
@return false if the ray does not cross the box; otherwise, the part of
[nearT, farT] inside it
*/
bool RaymarchingIntersector::clip(const GeometryBounds& box, const Ray& ray, double& nearT, double& farT)
{
    if ( box.getKind() == GeometryBounds::Kind::Empty ) {
        return false;
    }
    if ( box.getKind() != GeometryBounds::Kind::Finite ) {
        return true;
    }
    const double origin[3] = {ray.getOrigin().x(), ray.getOrigin().y(), ray.getOrigin().z()};
    const double direction[3] = {ray.getDirection().x(), ray.getDirection().y(), ray.getDirection().z()};
    const double minimum[3] = {box.getMinimum().x(), box.getMinimum().y(), box.getMinimum().z()};
    const double maximum[3] = {box.getMaximum().x(), box.getMaximum().y(), box.getMaximum().z()};
    for ( int i = 0; i < 3; i++ ) {
        if ( direction[i] == 0 ) {
            if ( origin[i] < minimum[i] || origin[i] > maximum[i] ) {
                return false;
            }
            continue;
        }
        const double a = (minimum[i] - origin[i]) / direction[i];
        const double b = (maximum[i] - origin[i]) / direction[i];
        nearT = java::Math::max(nearT, java::Math::min(a, b));
        farT = java::Math::min(farT, java::Math::max(a, b));
    }
    return nearT <= farT;
}

/** @return the distance from a point outside a finite box to it, or 0 */
double RaymarchingIntersector::distanceToBox(const GeometryBounds& box, const Vector3Dd& position)
{
    if ( box.getKind() != GeometryBounds::Kind::Finite ) {
        return 0;
    }
    const Vector3Dd below = box.getMinimum().subtract(position);
    const Vector3Dd above = position.subtract(box.getMaximum());
    return Vector3Dd(java::Math::max(0.0, java::Math::max(below.x(), above.x())),
        java::Math::max(0.0, java::Math::max(below.y(), above.y())),
        java::Math::max(0.0, java::Math::max(below.z(), above.z()))).length();
}

/**
Marching by constant steps, [PERL1989] section 3.1: the ray is clipped to the
box of the volume and is sampled at x(k) = x(0) + k * step, from the front to
the back, until the accumulated opacity reaches one.

Departures from the paper:
- A solid has density one inside and zero outside, so the opacity reaches one
  at the first sample inside, and there is nothing to accumulate.
- The positions are the same for all the bodies: x(0) is the origin of the ray
  and not its entry to each box. Then marching the bodies one by one finds the
  same sample as marching their union, without distances of bodies that are
  far from the ray.
- The position is not refined, as in the paper: its error is up to one step.
*/
RaymarchingIntersector::BodyMarch RaymarchingIntersector::marchFixedStep(const SimpleBody& body, const Ray& ray,
    double minimumDistance, double nearT, double farT, double bestT, bool startsInside) const
{
    BodyMarch march;
    const long long firstStep = (long long)java::Math::floor(minimumDistance / stepSize) + 1;
    // Only the side matters here, and the field gives it with less work than the distance
    /// BORROW: geometry of the body; valid in this function; never deleted here.
    const LipschitzField* fieldRef = body.getGeometry() != nullptr ? body.getGeometry()->getLipschitzField() : nullptr;
    Vector3Dd origin;
    Vector3Dd direction;
    if ( fieldRef != nullptr && !body.localizeRay(ray, origin, direction) ) {
        fieldRef = nullptr;
    }
    long long k = (long long)java::Math::ceil(nearT / stepSize);
    if ( k < firstStep ) {
        k = firstStep;
    }
    for ( ;; k++ ) {
        const double t = (double)k * stepSize;
        if ( t > farT || t >= bestT ) {
            break;
        }
        if ( march.steps >= configuration.getMaximumSteps() ) {
            march.abandonedT = t;
            break;
        }
        march.steps++;
        const double value = fieldRef != nullptr ? fieldRef->fieldAt(origin.add(direction.multiply(t))) :
            body.signedDistance(pointAt(ray, t));
        if ( (value < 0) != startsInside ) {
            march.hitT = t;
            break;
        }
    }
    march.evaluations = march.steps;
    return march;
}

/**
The clarity function of [HART1989b], equations 16 to 18
*/
double RaymarchingIntersector::tolerance(double t) const
{
    const double exponent = configuration.getClarityExponent();
    return configuration.getClarityProportion() *
        (exponent == 1 ? t : exponent == 0 ? 1.0 : java::Math::pow(t, exponent));
}

/**
@param eyeDistance distance from the eye to the origin of the ray
@return the distance from the eye to a position of the ray
*/
double RaymarchingIntersector::distanceFromEye(const Ray& ray, double t, double eyeDistance) const
{
    return eyeDistance == 0 ? t : configuration.distanceFromEye(pointAt(ray, t));
}

/**
Marching by unbounding spheres, [HART1989b] section 3.2: the sphere around a
point with its distance as radius contains no part of the object, so the ray
advances by that radius, and by no less than a small increment (equation 9).
The march ends when the distance is less than the increment, as in section 3.3,
and the increment grows with the distance to the eye (section 4.2).

Departures from the paper:
- A ray that starts on a surface, closer than the increment, leaves it by
  smallest steps before a hit counts. It also hits if it changes of side.
- Inside a solid the ray advances in the same way, towards its exit.
- The distance to the eye is the straight one, also for the rays that were
  reflected or refracted.
*/
RaymarchingIntersector::BodyMarch RaymarchingIntersector::marchUnboundingSpheres(const SimpleBody& body,
    const Ray& ray, double nearT, double farT, double bestT, double eyeDistance, bool startsInside,
    bool startsAtBox) const
{
    BodyMarch march;
    bool leftTheSurface = startsAtBox;
    for ( double t = nearT; t <= farT && t < bestT; ) {
        if ( march.steps >= configuration.getMaximumSteps() ) {
            march.abandonedT = t;
            break;
        }
        march.steps++;
        const double signedDistance = body.signedDistance(pointAt(ray, t));
        const double distance = startsInside ? -signedDistance : signedDistance;
        const double smallest = tolerance(distanceFromEye(ray, t, eyeDistance));
        if ( distance < 0 || (leftTheSurface && distance < smallest) ) {
            march.hitT = t;
            break;
        }
        leftTheSurface = leftTheSurface || distance >= smallest;
        t += java::Math::max(distance, smallest);
    }
    march.evaluations = march.steps;
    return march;
}

/**
Sphere tracing, [HART1996a] section 2.2, figure 1: the ray advances by the
distance until this is less than the precision. The papers of 1989 had the same
steps with a smallest one; without it, the error of a hit is the precision and
not the size of a pixel.

With a convex distance the steps are longer (section 2.6.5, theorem 4): to
where a plane tangent to the distance would be zero, and the ray ends when it
does not approach the solid (corollary 4.1).

Departures from the paper:
- The slope of the distance along the ray is that between the last two points
  and not the one of its gradient. In a convex function it is never greater
  than the slope at the last point, so the step does not cross the surface. It
  needs neither gradients nor a distance that is exact: a convex bound serves.
- Each body is marched alone, inside its box, up to the hit that is already
  known. Then a body does not shorten the steps of the others, and the triangle
  inequality of section 2.6.3 has nothing to save.
- The rays that start on a surface or inside a solid are treated as in
  `marchUnboundingSpheres`.
*/
RaymarchingIntersector::BodyMarch RaymarchingIntersector::marchSphereTracing(const SimpleBody& body,
    const Ray& ray, double nearT, double farT, double bestT, double eyeDistance, bool startsInside,
    bool startsAtBox) const
{
    BodyMarch march;
    const bool convex = configuration.usesConvexity() && !startsInside && body.isSignedDistanceConvex();
    bool leftTheSurface = startsAtBox;
    double lastStep = 0;
    double lastDistance = 0;
    for ( double t = nearT; t <= farT && t < bestT; t += lastStep ) {
        if ( march.steps >= configuration.getMaximumSteps() ) {
            march.abandonedT = t;
            break;
        }
        march.steps++;
        const double signedDistance = body.signedDistance(pointAt(ray, t));
        const double distance = startsInside ? -signedDistance : signedDistance;
        const double precision = configuration.getPrecision() * distanceFromEye(ray, t, eyeDistance);
        if ( distance < 0 || (leftTheSurface && distance < precision) ) {
            march.hitT = t;
            break;
        }
        leftTheSurface = leftTheSurface || distance >= precision;
        double step = java::Math::max(distance, precision);
        if ( convex && lastStep > 0 ) {
            const double decrease = lastDistance - distance;
            if ( decrease <= 0 ) {
                break;
            }
            step = java::Math::max(step, distance * lastStep / decrease);
        }
        lastStep = step;
        lastDistance = distance;
    }
    march.evaluations = march.steps;
    return march;
}

/**
The discontinuity reduction of [KEIN2014], section 3.4: moves a hit along the
ray to where its distance is the tolerance, by the fixed point iteration of
equation 3. The hits of neighbor pixels end with different distances, and with
patterns on the surface it is seen.
@param t position of the hit
@param firstT start of the march, which the hit does not pass
@param way 1, or -1 when the march goes towards the origin of the ray
*/
double RaymarchingIntersector::smoothHit(const SimpleBody& body, const Ray& ray, double t, double firstT, bool inside,
    double way, double eyeDistance, BodyMarch& inoutWork) const
{
    for ( int i = 0; i < SMOOTHING_ITERATIONS; i++ ) {
        inoutWork.evaluations++;
        const double signedDistance = body.signedDistance(pointAt(ray, t));
        const double distance = inside ? -signedDistance : signedDistance;
        t += way * (distance - tolerance(distanceFromEye(ray, t, eyeDistance)));
        t = way > 0 ? java::Math::max(t, firstT) : java::Math::min(t, firstT);
    }
    return t;
}

/**
Enhanced sphere tracing, [KEIN2014], listing 2. The ray advances by more than
the distance (section 3.1). If the unbounding spheres of the last two positions
do not touch, there may be a surface between them: the ray goes back, and
continues without relaxation. A hit is closer than half a pixel (section 3.2),
and is smoothed (`smoothHit`).

When the step limit ends the march, the result has the position with the
smallest distance relative to the size of a pixel (section 3.2).

The exit of a convex solid is found from outside, from the end of its box
towards the origin of the ray (section 3.5).

Departures from the paper:
- After a step that was too long the ray goes to the end of the sphere before
  it, which is the farthest safe position. Listing 2 goes a little less far.
- A relaxed step never passes the end of the ray in the body: what it jumped
  would not be checked.
- Towards a convex solid the steps are those of `marchSphereTracing`, which are
  longer than the relaxed ones and need no check.
- The level set that compensates the half pixel by which the objects grow, which
  the paper mentions, is not used.

The same march serves `PLANAR_SPHERE_TRACING`, [BALI2018] section 3, algorithm
3: with the last two distances and the step between them, equation 1 infers the
next distance as if the surface were a plane, and the step goes to where both
unbounding spheres would touch. The check is the same, but after a step that was
too long only the next one is simple. A hit is as precise as in
`marchSphereTracing`, so it is not smoothed. Departures from this paper:
- A step to beyond the end of the ray in the body goes to that end. A ray that
  leaves the body behind usually ends there, with one distance.
- The convex solids have the treatment above, because their steps to the tangent
  plane are longer: they do not leave room for the next sphere.
- The multiresolution rendering of section 4 is not made.
*/
RaymarchingIntersector::BodyMarch RaymarchingIntersector::marchEnhanced(const SimpleBody& body, const Ray& ray,
    const MarchStart& start, double bestT, double eyeDistance) const
{
    BodyMarch march;
    const bool convex = configuration.usesConvexity() && body.isSignedDistanceConvex();
    const bool reversed = convex && start.inside && start.boxExitT > start.nearT &&
        java::Double::isFinite(start.boxExitT);
    const bool inside = start.inside && !reversed;
    const double way = reversed ? -1 : 1;
    const double firstT = reversed ? start.boxExitT : start.nearT;
    const double endT = java::Math::min(start.farT, bestT);
    const bool planar = configuration.getMethod() != RaymarchingMethod::ENHANCED_SPHERE_TRACING;
    double omega = configuration.getRelaxation();
    bool leftTheSurface = start.atBox || reversed;
    bool relaxed = false; // The last step was longer than the distance
    double lastStep = 0;
    double lastDistance = 0;
    // A step up to the end of the ray is checked there too
    for ( double t = firstT; reversed || relaxed || (t <= start.farT && t < bestT); ) {
        if ( reversed && t < start.nearT ) {
            march.hitT = start.nearT; // It was inside there, so the exit is not before
            break;
        }
        if ( march.steps >= configuration.getMaximumSteps() ) {
            march.abandonedT = t;
            break;
        }
        march.steps++;
        const double signedDistance = body.signedDistance(pointAt(ray, t));
        const double distance = inside ? -signedDistance : signedDistance;
        if ( relaxed && (distance < 0 || distance + lastDistance < lastStep) ) {
            t += lastDistance - lastStep;
            lastStep = lastDistance;
            relaxed = false;
            omega = 1;
            continue;
        }
        const double smallest = planar ? configuration.getPrecision() * distanceFromEye(ray, t, eyeDistance) :
            tolerance(distanceFromEye(ray, t, eyeDistance));
        if ( distance < 0 || (leftTheSurface && distance < smallest) ) {
            march.hitT = planar ? t : smoothHit(body, ray, t, firstT, inside, way, eyeDistance, march);
            break;
        }
        leftTheSurface = leftTheSurface || distance >= smallest;
        if ( leftTheSurface && distance < march.candidateError * smallest ) {
            march.candidateError = distance / smallest;
            march.candidateT = t;
        }
        double step = java::Math::max(distance, smallest);
        relaxed = false;
        if ( convex && !inside ) {
            const double decrease = lastDistance - distance;
            if ( lastStep > 0 && decrease <= 0 ) {
                march.hitT = reversed ? start.nearT : march.hitT;
                break;
            }
            step = lastStep > 0 ? java::Math::max(step, distance * lastStep / decrease) : step;
        }
        else if ( planar && lastStep > 0 && distance >= smallest ) {
            step = java::Math::max(distance, java::Math::min(endT - t,
                planarStep(distance, lastDistance, lastStep, configuration.getPlanarRelaxation())));
            relaxed = step > distance;
        }
        else if ( !planar && omega > 1 && distance >= smallest && t + omega * distance <= endT ) {
            step = omega * distance;
            relaxed = true;
        }
        lastStep = step;
        lastDistance = distance;
        t += way * step;
    }
    march.evaluations += march.steps;
    return march;
}

/**
Segment tracing, [GALI2020] section 3.2: a step looks only at the segment in
front of the ray, where the field changes less than in the whole space, and
the next segment is some times longer than the last step.

Departures from the paper:
- What a step gives is the length without a crossing (`Geometry::signedAdvance`)
  and not the field and the bound of its slope. Then each operand of a
  constructive solid has its own bound, and the solids without a field take
  part with their distance.
- The slope has a sign: a ray that goes away from the surface has nothing to
  find in the segment.
- The first segment is the whole ray in the box. If the bound is bad there, the
  next segments are short, and grow.
- A hit is a surface closer than the precision along the ray, and not in any
  direction.
*/
RaymarchingIntersector::BodyMarch RaymarchingIntersector::marchSegments(const SimpleBody& body, const Ray& ray,
    const MarchStart& start, double bestT, double eyeDistance) const
{
    BodyMarch march;
    const double endT = java::Math::min(start.farT, bestT);
    bool leftTheSurface = start.atBox;
    double length = endT - start.nearT;
    for ( double t = start.nearT; t < endT; ) {
        if ( march.steps >= configuration.getMaximumSteps() ) {
            march.abandonedT = t;
            break;
        }
        march.steps++;
        const double signedAdvance = body.signedAdvance(ray, t, length);
        const double advance = start.inside ? -signedAdvance : signedAdvance;
        const double precision = configuration.getPrecision() * distanceFromEye(ray, t, eyeDistance);
        if ( advance < 0 || (leftTheSurface && advance < precision && advance < length) ) {
            march.hitT = t;
            break;
        }
        leftTheSurface = leftTheSurface || advance >= precision;
        const double step = java::Math::max(advance, precision);
        t += step;
        length = java::Math::min(endT - t, configuration.getAmplification() * step);
    }
    march.evaluations = march.steps;
    return march;
}

/**
The first body to march in sphere tracing: that of the nearest box, whose hit
probably ends the march of the others. It is the order of [HART1996a], section
2.6.2, only for its first element.
@return its position in `bodies`, or -1 if the ray crosses no box
*/
int RaymarchingIntersector::findNearestBox(const Ray& ray, double minimumDistance) const
{
    int nearest = -1;
    double nearestT = java::Double::POSITIVE_INFINITY;
    for ( long int i = 0; i < bodies.size(); i++ ) {
        double nearT = minimumDistance;
        double farT = configuration.getMaximumDistance();
        if ( bounds.get(i).getKind() == GeometryBounds::Kind::Finite && clip(bounds.get(i), ray, nearT, farT) &&
             nearT < nearestT ) {
            nearestT = nearT;
            nearest = (int)i;
        }
    }
    return nearest;
}

/** Gives to the search the parts of a ray where a body may have its surface */
void RaymarchingIntersector::searchRoot(int bodyIndex, RayRootSearch& search, const Vector3Dd& origin,
    const Vector3Dd& direction, double firstT, double lastT, BodyMarch& outMarch) const
{
    /// BORROW: element of `octreesRef`; valid in this function; never deleted here.
    const SurfaceOctree* octreeRef = octreesRef != nullptr ? octreesRef->getOctree(bodyIndex) : nullptr;
    if ( octreeRef == nullptr ) {
        search.search(firstT, lastT);
    }
    else {
        SurfaceOctree::Traversal boxes(*octreeRef, origin, direction, firstT, lastT);
        double enterT;
        double exitT;
        while ( boxes.next(enterT, exitT) && !search.search(enterT, exitT) ) {
        }
    }
    outMarch.hitT = search.getHitT();
    outMarch.abandonedT = search.getAbandonedT();
    outMarch.steps = search.getSteps();
    outMarch.evaluations = search.getEvaluations();
}

/**
Isolation and refinement of the first root of the field along the ray, by the
bounds of [KALR1989] or by the intervals of [MITC1990]: the pruned space gives
the segments of the ray that may have a crossing, and each one is searched. A
body without a box has one segment, its whole ray, which both papers allow.
@return false if the body has no field that serves the method
*/
bool RaymarchingIntersector::marchToRoot(int bodyIndex, const Ray& ray, double nearT, double farT, double bestT,
    BodyMarch& outMarch) const
{
    /// BORROW: geometry of a body of the scene; valid in this function; never deleted here.
    const Geometry* geometryRef = scene.getBody(bodyIndex)->getGeometry();
    /// BORROW: the same geometry; valid in this function; never deleted here.
    const LipschitzField* fieldRef = geometryRef != nullptr ? geometryRef->getLipschitzField() : nullptr;
    /// BORROW: the same geometry; valid in this function; never deleted here.
    const IntervalField* intervalsRef =
        geometryRef != nullptr && FloatingInterval::isSupportedEnvironment() ? geometryRef->getIntervalField() : nullptr;
    const bool withIntervals = configuration.getMethod() == RaymarchingMethod::INTERVAL_ARITHMETIC;
    Vector3Dd origin;
    Vector3Dd direction;
    if ( (withIntervals ? intervalsRef == nullptr : fieldRef == nullptr) ||
         !scene.getBody(bodyIndex)->localizeRay(ray, origin, direction) ) {
        return false;
    }
    const double lastT = java::Math::min(farT, bestT);
    if ( withIntervals ) {
        IntervalRaySearch search(*intervalsRef, origin, direction, nearT, configuration.getMaximumSteps());
        searchRoot(bodyIndex, search, origin, direction, nearT, lastT, outMarch);
    }
    else {
        LipschitzRaySearch search(*fieldRef, origin, direction, nearT, configuration.getMaximumSteps());
        searchRoot(bodyIndex, search, origin, direction, nearT, lastT, outMarch);
    }
    return true;
}

/**
The hit of a volume of voxels, by the cubic polynomials of its cells ([HANS2022]).
Each cell counts as a step. The voxels that are part of a constructive solid
are not solved: there the ray advances by their distance.
@return false if the body is not a volume of voxels
*/
bool RaymarchingIntersector::solveVoxels(const SimpleBody& body, const Ray& ray, const MarchStart& start,
    double bestT, BodyMarch& outMarch) const
{
    /// BORROW: geometry of a body of the scene; valid in this function; never deleted here.
    const Geometry* geometryRef = body.getGeometry();
    /// BORROW: the same geometry; valid in this function; never deleted here.
    const VoxelDistanceField* fieldRef = geometryRef != nullptr ? geometryRef->getVoxelDistanceField() : nullptr;
    Vector3Dd origin;
    Vector3Dd direction;
    if ( fieldRef == nullptr || !body.localizeRay(ray, origin, direction) ) {
        return false;
    }
    int cells;
    outMarch.hitT = fieldRef->firstCrossing(origin, direction, start.nearT, java::Math::min(start.farT, bestT),
        start.inside, configuration.getMaximumSteps(), cells, outMarch.abandonedT);
    outMarch.steps = cells;
    outMarch.evaluations = cells;
    return true;
}

/**
The first crossing of a ray with the surface of a body, by the method of the
configuration. Without a field, the methods that isolate roots leave the body
to sphere tracing. Segment tracing leaves the bodies of which it knows only the
distance, and the convex ones, to the steps of `PLANAR_SPHERE_TRACING`.
`ANALYTIC_VOXELS` only differs from it in the volumes of voxels.
@param index position of the body in `bodies`
@param eyeDistance distance from the eye to the origin of the ray
*/
RaymarchingIntersector::BodyMarch RaymarchingIntersector::marchBody(long int index, const Ray& ray,
    double minimumDistance, const MarchStart& start, double bestT, double eyeDistance) const
{
    const SimpleBody& body = *scene.getBody(bodies.get(index));
    BodyMarch march;
    if ( configuration.getMethod() == RaymarchingMethod::FIXED_STEP ) {
        march = marchFixedStep(body, ray, minimumDistance, start.nearT, start.farT, bestT, start.inside);
    }
    else if ( configuration.getMethod() == RaymarchingMethod::UNBOUNDING_SPHERES ) {
        march = marchUnboundingSpheres(body, ray, start.nearT, start.farT, bestT, eyeDistance, start.inside,
            start.atBox);
    }
    else if ( configuration.getMethod() == RaymarchingMethod::ANALYTIC_VOXELS &&
              solveVoxels(body, ray, start, bestT, march) ) {
        return march;
    }
    else if ( RaymarchingMethodUtil::usesSegments(configuration.getMethod()) && body.boundsAdvance() &&
              !(configuration.usesConvexity() && body.isSignedDistanceConvex()) ) {
        march = marchSegments(body, ray, start, bestT, eyeDistance);
    }
    else if ( RaymarchingMethodUtil::checksSteps(configuration.getMethod()) ) {
        march = marchEnhanced(body, ray, start, bestT, eyeDistance);
    }
    else if ( !RaymarchingMethodUtil::isolatesRoots(configuration.getMethod()) ||
              !marchToRoot(bodies.get(index), ray, start.nearT, start.farT, bestT, march) ) {
        march = marchSphereTracing(body, ray, start.nearT, start.farT, bestT, eyeDistance, start.inside, start.atBox);
    }
    return march;
}

/**
@return how far from a surface may be a hit of `closestHit`, at a distance of the eye
*/
double RaymarchingIntersector::positionError(double eyeDistance) const
{
    if ( configuration.getMethod() == RaymarchingMethod::FIXED_STEP ) {
        return stepSize;
    }
    return RaymarchingMethodUtil::stopsAtPixelSize(configuration.getMethod()) ? tolerance(eyeDistance) :
        configuration.getPrecision() * eyeDistance;
}

/**
Advances a ray that starts on the surface of a body, up to the error of the
position, until it is clear on which side it goes: where it crosses the
surface, or gets farther from it than the error.
@param error first step, and distance from the surface that tells the side
@param inoutStart it has the side of the first position, and receives that of
the ray and where it is known. Nothing changes if the ray ends before
*/
void RaymarchingIntersector::findStartSide(const SimpleBody& body, const Ray& ray, double error, double maximumT,
    MarchStart& inoutStart, BodyMarch& inoutWork) const
{
    // Close to the surface the distance says little. Longer and longer steps are safe where the error is very
    // small, as it may be with `ENHANCED_SPHERE_TRACING` too: only a ray that is almost tangent makes many
    const bool precise = configuration.getMethod() != RaymarchingMethod::FIXED_STEP &&
        configuration.getMethod() != RaymarchingMethod::UNBOUNDING_SPHERES;
    double t = inoutStart.nearT;
    double step = error;
    for ( int k = 1; k <= configuration.getMaximumSteps(); k++, step *= precise ? 2 : 1 ) {
        t += step;
        if ( t >= maximumT ) {
            return;
        }
        inoutWork.steps++;
        inoutWork.evaluations++;
        const double distance = body.signedDistance(pointAt(ray, t));
        if ( (distance < 0) != inoutStart.inside || java::Math::abs(distance) > error ) {
            inoutStart.inside = distance < 0;
            inoutStart.nearT = t;
            return;
        }
    }
}

/**
Finds the part of a ray where a body may be, and the side where the ray starts.
@param maximumDistance end of the ray
@param outWork receives the steps and evaluations made
@return false if the ray does not reach the box of the body
*/
bool RaymarchingIntersector::startMarch(long int index, const Ray& ray, double minimumDistance,
    double maximumDistance, double eyeDistance, MarchStart& outStart, BodyMarch& outWork) const
{
    const double lastT = java::Math::min(configuration.getMaximumDistance(), maximumDistance);
    outWork = BodyMarch();
    outStart.nearT = minimumDistance;
    outStart.farT = lastT;
    outStart.inside = false;
    if ( !clip(bounds.get(index), ray, outStart.nearT, outStart.farT) || outStart.nearT >= maximumDistance ) {
        return false;
    }

    outStart.boxExitT = bounds.get(index).getKind() == GeometryBounds::Kind::Finite ? outStart.farT :
        java::Double::POSITIVE_INFINITY;

    // The rays start at `minimumDistance` of the hit, and this is not at its exact position either
    const double error = positionError(eyeDistance) + 2 * minimumDistance;
    const Vector3Dd position = pointAt(ray, minimumDistance);
    // A ray that enters the box from outside starts outside the body, but perhaps on its surface
    outStart.atBox = outStart.nearT > minimumDistance;
    if ( !outStart.atBox || distanceToBox(bounds.get(index), position) <= error ) {
        const SimpleBody& body = *scene.getBody(bodies.get(index));
        const double distance = body.signedDistance(position);
        outWork.evaluations++;
        if ( java::Math::abs(distance) <= error ) {
            outStart.atBox = false;
            outStart.nearT = minimumDistance;
            outStart.inside = distance < 0;
            // The dynamic epsilon of [KEIN2014], section 3.3: the start leaves the surface by its own distance,
            // and not by the greatest one that a hit may have. The paper moves it along the normal, to the side
            // that the integrator knows; here it goes along the ray, whose side is what has to be known
            const double offset = RaymarchingMethodUtil::checksSteps(configuration.getMethod()) ?
                2 * java::Math::max(minimumDistance, java::Math::abs(distance)) : error;
            findStartSide(body, ray, offset, lastT, outStart, outWork);
        }
        else if ( !outStart.atBox ) {
            outStart.inside = distance < 0;
        }
        if ( outStart.inside ) {
            outStart.farT = lastT; // Its exit may be after the last sample in the box
        }
    }
    return outStart.nearT <= outStart.farT; // It may leave the surface and the box at once
}

bool RaymarchingIntersector::closestHit(const Ray& ray, double minimumDistance, RayHit* outHitRef, RayHit*,
    RayQueryWorkspace* workspaceRef) const
{
    const double eyeDistance = configuration.distanceFromEye(ray.getOrigin());
    double bestT = java::Double::POSITIVE_INFINITY;
    double abandonedT = java::Double::POSITIVE_INFINITY;
    int bestBody = -1;
    double candidateT = java::Double::POSITIVE_INFINITY;
    double candidateError = java::Double::POSITIVE_INFINITY;
    int candidateBody = -1;
    long long steps = 0;
    long long evaluations = 0;

    const long int first = configuration.getMethod() == RaymarchingMethod::SPHERE_TRACING ||
        RaymarchingMethodUtil::checksSteps(configuration.getMethod()) ?
        findNearestBox(ray, minimumDistance) : -1;
    for ( long int k = first < 0 ? 0 : -1; k < bodies.size(); k++ ) {
        const long int i = k < 0 ? first : k;
        MarchStart start;
        BodyMarch work;
        if ( k == first || !startMarch(i, ray, minimumDistance, bestT, eyeDistance, start, work) ) {
            continue;
        }
        const BodyMarch march = marchBody(i, ray, minimumDistance, start, bestT, eyeDistance);
        steps += work.steps;
        evaluations += work.evaluations;
        steps += march.steps;
        evaluations += march.evaluations;
        abandonedT = java::Math::min(abandonedT, march.abandonedT);
        if ( march.hitT < bestT ) {
            bestT = march.hitT;
            bestBody = bodies.get(i);
        }
        else if ( java::Double::isFinite(march.abandonedT) && march.candidateError < candidateError ) {
            candidateT = march.candidateT;
            candidateError = march.candidateError;
            candidateBody = bodies.get(i);
        }
    }

    workspaceRef->getRaymarchingStatistics().recordRay(steps, evaluations, abandonedT < bestT);
    if ( bestBody < 0 ) {
        // [KEIN2014], section 3.2: a ray that the step limit ended has its hit where it was nearest to a surface,
        // for the size of a pixel. Here only if it found no body: the other ones were marched to their end
        bestT = candidateT;
        bestBody = candidateBody;
    }
    if ( bestBody < 0 ) {
        return false;
    }
    outHitRef->resetForDistanceOnly();
    outHitRef->setHitDistance(bestT);
    outHitRef->setInstanceIndex(bestBody);
    outHitRef->setMeshIndex(-1);
    outHitRef->setTriangleIndex(-1);
    return true;
}

void RaymarchingIntersector::resolveSurface(const Ray& hitRay, const RayHit& firstHit, int detailMask,
    RayHit* outHitRef) const
{
    scene.resolveSurface(hitRay, firstHit, detailMask, outHitRef, true);
}

/**
The rays towards the lights are those of any raytracer, which give the shadows
of the other bodies and of the body itself ([HART1989b], section 3): only the
way to advance is new.
*/
double RaymarchingIntersector::transmittance(const Ray& ray, double minimumDistance, double maximumDistance,
    RayHit*, RayQueryWorkspace* workspaceRef, bool) const
{
    const double eyeDistance = configuration.distanceFromEye(ray.getOrigin());
    double factor = 1.0;
    double abandonedT = java::Double::POSITIVE_INFINITY;
    long long steps = 0;
    long long evaluations = 0;

    for ( long int i = 0; i < bodies.size() && factor > 0; i++ ) {
        MarchStart start;
        BodyMarch work;
        if ( !startMarch(i, ray, minimumDistance, maximumDistance, eyeDistance, start, work) ) {
            continue;
        }
        const BodyMarch march = marchBody(i, ray, minimumDistance, start, maximumDistance, eyeDistance);
        steps += work.steps;
        evaluations += work.evaluations;
        steps += march.steps;
        evaluations += march.evaluations;
        abandonedT = java::Math::min(abandonedT, march.abandonedT);
        if ( march.hitT < maximumDistance ) {
            /// BORROW: result of `SurfaceAppearance::getMaterial`; valid in this function; never
            /// deleted here.
            const SimpleMaterial* materialRef = scene.getBodyAppearance(bodies.get(i)).getMaterial();
            factor *= materialRef != nullptr ? java::Math::max(0.0, materialRef->getRefractionCoefficient()) : 0.0;
        }
    }
    workspaceRef->getRaymarchingStatistics().recordRay(steps, evaluations,
        factor > 0 && java::Double::isFinite(abandonedT));
    return factor;
}

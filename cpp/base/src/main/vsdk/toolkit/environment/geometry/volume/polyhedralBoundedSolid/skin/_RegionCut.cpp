#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/_PlanarContours.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/_RegionCut.h"

static const double ANGLE_TOLERANCE = 1.0e-6;

_RegionCut::_RegionCut():
    startContour(0), startIndex(0), length(0), endContour(0), endIndex(0), isEndCorner(false), isSolvingBoth(false)
{
}

_RegionCut::_RegionCut(long startContour, long startIndex, const Vector2Dd &end, double length, long endContour,
    long endIndex, bool isEndCorner, bool isSolvingBoth):
    startContour(startContour), startIndex(startIndex), end(end), length(length), endContour(endContour),
    endIndex(endIndex), isEndCorner(isEndCorner), isSolvingBoth(isSolvingBoth)
{
}

bool
_RegionCut::findBest(const java::ArrayList<java::ArrayList<Vector2Dd>> &region, double tolerance, _RegionCut &best)
{
    bool isFound = false;
    for ( long i = 0; i < region.size(); i++ ) {
        const java::ArrayList<Vector2Dd> &contour = region.get(i);
        for ( long j = 0; j < contour.size(); j++ ) {
            if ( !isConcave(contour, j, tolerance) ) {
                continue;
            }
            const Vector2Dd &corner = contour.get(j);
            for ( int k = 0; k < 2; k++ ) {
                const Vector2Dd &from = k == 0 ? _PlanarContours::previous(contour, j) :
                    _PlanarContours::next(contour, j);
                _RegionCut cut;
                if ( shoot(region, i, j, _PlanarContours::direction(from, corner), tolerance, cut) &&
                     (!isFound || cut.isBetterThan(best, tolerance)) ) {
                    best = cut;
                    isFound = true;
                }
            }
        }
    }
    return isFound;
}

void
_RegionCut::apply(const java::ArrayList<java::ArrayList<Vector2Dd>> &region, double tolerance,
    java::ArrayList<java::ArrayList<java::ArrayList<Vector2Dd>>> &parts) const
{
    const java::ArrayList<Vector2Dd> first = rotated(region.get(startContour), startIndex);
    if ( startContour == endContour ) {
        // From the start to the end, and from the end to the start
        const long count = region.get(startContour).size();
        const long place = (endIndex - startIndex + count) % count;
        java::ArrayList<Vector2Dd> before;
        for ( long i = 0; i <= place; i++ ) {
            before.add(first.get(i));
        }
        if ( !isEndCorner ) {
            before.add(end);
        }
        java::ArrayList<Vector2Dd> after;
        after.add(end);
        for ( long i = place + 1; i < count; i++ ) {
            after.add(first.get(i));
        }
        after.add(first.get(0));
        // When the contour is a hole, one of them is still a hole
        java::ArrayList<java::ArrayList<Vector2Dd>> contours;
        contours.add(before);
        contours.add(after);
        for ( long i = 0; i < region.size(); i++ ) {
            if ( i != startContour ) {
                contours.add(region.get(i));
            }
        }
        parts.addAll(_PlanarContours::separate(contours, tolerance));
        return;
    }
    const java::ArrayList<Vector2Dd> second = rotated(region.get(endContour), endIndex);
    java::ArrayList<Vector2Dd> joined;
    joined.add(first.get(0));
    joined.add(end);
    for ( long i = 1; i < second.size(); i++ ) {
        joined.add(second.get(i));
    }
    if ( !isEndCorner ) {
        joined.add(second.get(0));
    }
    joined.add(end);
    joined.addAll(first);
    java::ArrayList<java::ArrayList<Vector2Dd>> part;
    part.add(joined);
    for ( long i = 0; i < region.size(); i++ ) {
        if ( i != startContour && i != endContour ) {
            part.add(region.get(i));
        }
    }
    parts.add(part);
}

bool
_RegionCut::isBetterThan(const _RegionCut &other, double tolerance) const
{
    if ( isSolvingBoth != other.isSolvingBoth ) {
        return isSolvingBoth;
    }
    return length < other.length - tolerance;
}

bool
_RegionCut::isConcave(const java::ArrayList<Vector2Dd> &contour, long index, double tolerance)
{
    const Vector2Dd &corner = contour.get(index);
    const Vector2Dd &before = _PlanarContours::previous(contour, index);
    const Vector2Dd &after = _PlanarContours::next(contour, index);
    if ( Vector2Dd::distance(before, corner) <= tolerance || Vector2Dd::distance(corner, after) <= tolerance ) {
        return false;
    }
    return turn(_PlanarContours::direction(corner, after), _PlanarContours::direction(corner, before)) >
        java::Math::PI + ANGLE_TOLERANCE;
}

/**
@return the angle from one direction to another, counterclockwise, more
than 0 and up to one turn
*/
double
_RegionCut::turn(const Vector2Dd &from, const Vector2Dd &to)
{
    const double angle = java::Math::atan2(_PlanarContours::cross(from, to), _PlanarContours::dot(from, to));
    return angle <= ANGLE_TOLERANCE ? angle + 2.0*java::Math::PI : angle;
}

/**
@return whether a direction that leaves a corner goes into the region
*/
bool
_RegionCut::isGoingInside(const java::ArrayList<Vector2Dd> &contour, long index, const Vector2Dd &direction)
{
    const Vector2Dd &corner = contour.get(index);
    const Vector2Dd after = _PlanarContours::direction(corner, _PlanarContours::next(contour, index));
    const Vector2Dd before = _PlanarContours::direction(corner, _PlanarContours::previous(contour, index));
    const double angle = turn(after, direction);
    return angle < 2.0*java::Math::PI - ANGLE_TOLERANCE && angle < turn(after, before) - ANGLE_TOLERANCE;
}

/**
@param nearest receives the cut from a corner in a direction
@return false when there is none
*/
bool
_RegionCut::shoot(const java::ArrayList<java::ArrayList<Vector2Dd>> &region, long startContour, long startIndex,
    const Vector2Dd &direction, double tolerance, _RegionCut &nearest)
{
    const Vector2Dd &start = region.get(startContour).get(startIndex);
    bool isFound = false;
    if ( !isGoingInside(region.get(startContour), startIndex, direction) ) {
        return false;
    }
    for ( long i = 0; i < region.size(); i++ ) {
        const java::ArrayList<Vector2Dd> &contour = region.get(i);
        for ( long j = 0; j < contour.size(); j++ ) {
            const Vector2Dd &corner = contour.get(j);
            const Vector2Dd &after = _PlanarContours::next(contour, j);
            const double side1 = _PlanarContours::cross(direction, corner.subtract(start));
            const double side2 = _PlanarContours::cross(direction, after.subtract(start));
            if ( java::Math::abs(side1) <= tolerance ) {
                const double distance = _PlanarContours::dot(direction, corner.subtract(start));
                if ( distance > tolerance && (!isFound || distance < nearest.length - tolerance) &&
                     isGoingInside(contour, j, direction.multiply(-1.0)) ) {
                    nearest = _RegionCut(startContour, startIndex, corner, distance, i, j, true,
                        isSolving(contour, j, direction.multiply(-1.0), tolerance));
                    isFound = true;
                }
            }
            else if ( side1 < 0.0 && side2 > tolerance ) {
                // A side that has the start at its left
                const Vector2Dd point = corner.add(after.subtract(corner).multiply(side1/(side1 - side2)));
                const double distance = _PlanarContours::dot(direction, point.subtract(start));
                if ( distance > tolerance && (!isFound || distance < nearest.length - tolerance) ) {
                    nearest = _RegionCut(startContour, startIndex, point, distance, i, j, false, false);
                    isFound = true;
                }
            }
        }
    }
    return isFound;
}

/**
@return whether a cut in this direction leaves a concave corner convex
*/
bool
_RegionCut::isSolving(const java::ArrayList<Vector2Dd> &contour, long index, const Vector2Dd &direction,
    double tolerance)
{
    if ( !isConcave(contour, index, tolerance) ) {
        return false;
    }
    const Vector2Dd &corner = contour.get(index);
    const Vector2Dd after = _PlanarContours::direction(corner, _PlanarContours::next(contour, index));
    const Vector2Dd before = _PlanarContours::direction(corner, _PlanarContours::previous(contour, index));
    return turn(after, direction) <= java::Math::PI + ANGLE_TOLERANCE &&
        turn(direction, before) <= java::Math::PI + ANGLE_TOLERANCE;
}

java::ArrayList<Vector2Dd>
_RegionCut::rotated(const java::ArrayList<Vector2Dd> &contour, long first)
{
    java::ArrayList<Vector2Dd> result;
    for ( long i = 0; i < contour.size(); i++ ) {
        result.add(contour.get((first + i) % contour.size()));
    }
    return result;
}

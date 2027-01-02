#include "java/lang/ArithmeticException.h"
#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/genericPolygonClipper/WeilerAthertonPolygonClipper.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/_PlanarContours.h"

static const double MINIMUM_CONTACT_FRACTION = 1.0e-9;
// How far from a contour its inside is looked for, in tolerances
static const double PROBE_STEPS = 4.0;

double
_PlanarContours::cross(const Vector2Dd &first, const Vector2Dd &second)
{
    return first.x()*second.y() - first.y()*second.x();
}

double
_PlanarContours::dot(const Vector2Dd &first, const Vector2Dd &second)
{
    return first.x()*second.x() + first.y()*second.y();
}

Vector2Dd
_PlanarContours::direction(const Vector2Dd &from, const Vector2Dd &to)
{
    const Vector2Dd offset = to.subtract(from);
    return offset.multiply(1.0/offset.length());
}

const Vector2Dd &
_PlanarContours::next(const java::ArrayList<Vector2Dd> &contour, long index)
{
    return contour.get((index + 1) % contour.size());
}

const Vector2Dd &
_PlanarContours::previous(const java::ArrayList<Vector2Dd> &contour, long index)
{
    return contour.get((index + contour.size() - 1) % contour.size());
}

double
_PlanarContours::signedArea(const java::ArrayList<Vector2Dd> &contour)
{
    double sum = 0.0;
    for ( long i = 2; i < contour.size(); i++ ) {
        sum += cross(contour.get(i - 1).subtract(contour.get(0)), contour.get(i).subtract(contour.get(0)));
    }
    return sum/2.0;
}

double
_PlanarContours::areaOf(const java::ArrayList<java::ArrayList<Vector2Dd>> &contours)
{
    double sum = 0.0;
    for ( long i = 0; i < contours.size(); i++ ) {
        sum += signedArea(contours.get(i));
    }
    return sum;
}

double
_PlanarContours::distanceToSegment(const Vector2Dd &point, const Vector2Dd &start, const Vector2Dd &end)
{
    const Vector2Dd side = end.subtract(start);
    const double squaredLength = side.lengthSquared();
    const double position = squaredLength == 0.0 ? 0.0 :
        java::Math::max(0.0, java::Math::min(1.0, dot(point.subtract(start), side)/squaredLength));
    return Vector2Dd::distance(point, start.add(side.multiply(position)));
}

bool
_PlanarContours::contains(const java::ArrayList<java::ArrayList<Vector2Dd>> &contours, const Vector2Dd &point)
{
    bool isInside = false;
    for ( long i = 0; i < contours.size(); i++ ) {
        if ( isInsideContour(contours.get(i), point) ) {
            isInside = !isInside;
        }
    }
    return isInside;
}

bool
_PlanarContours::isInsideContour(const java::ArrayList<Vector2Dd> &contour, const Vector2Dd &point)
{
    bool isInside = false;
    for ( long i = 0; i < contour.size(); i++ ) {
        const Vector2Dd &start = contour.get(i);
        const Vector2Dd &end = next(contour, i);
        if ( (start.y() > point.y()) != (end.y() > point.y()) &&
             point.x() < start.x() + (end.x() - start.x())*(point.y() - start.y())/(end.y() - start.y()) ) {
            isInside = !isInside;
        }
    }
    return isInside;
}

bool
_PlanarContours::isInBorder(const java::ArrayList<java::ArrayList<Vector2Dd>> &contours, const Vector2Dd &point,
    double tolerance)
{
    for ( long i = 0; i < contours.size(); i++ ) {
        for ( long j = 0; j < contours.get(i).size(); j++ ) {
            if ( distanceToSegment(point, contours.get(i).get(j), next(contours.get(i), j)) <= tolerance ) {
                return true;
            }
        }
    }
    return false;
}

void
_PlanarContours::boundsOf(const java::ArrayList<java::ArrayList<Vector2Dd>> &contours, double *boundsRef)
{
    boundsRef[0] = java::Double::MAX_VALUE;
    boundsRef[1] = java::Double::MAX_VALUE;
    boundsRef[2] = -java::Double::MAX_VALUE;
    boundsRef[3] = -java::Double::MAX_VALUE;
    for ( long i = 0; i < contours.size(); i++ ) {
        for ( long j = 0; j < contours.get(i).size(); j++ ) {
            const Vector2Dd &point = contours.get(i).get(j);
            boundsRef[0] = java::Math::min(boundsRef[0], point.x());
            boundsRef[1] = java::Math::min(boundsRef[1], point.y());
            boundsRef[2] = java::Math::max(boundsRef[2], point.x());
            boundsRef[3] = java::Math::max(boundsRef[3], point.y());
        }
    }
}

bool
_PlanarContours::areApart(const double *firstRef, const double *secondRef, double tolerance)
{
    return firstRef[0] > secondRef[2] + tolerance || secondRef[0] > firstRef[2] + tolerance ||
        firstRef[1] > secondRef[3] + tolerance || secondRef[1] > firstRef[3] + tolerance;
}

void
_PlanarContours::divide(const java::ArrayList<java::ArrayList<Vector2Dd>> &clip,
    const java::ArrayList<java::ArrayList<Vector2Dd>> &subject, double tolerance,
    java::ArrayList<java::ArrayList<Vector2Dd>> &inner, java::ArrayList<java::ArrayList<Vector2Dd>> &outer)
{
    Polygon2D clipPolygon;
    Polygon2D subjectPolygon;
    Polygon2D innerPolygon;
    Polygon2D outerPolygon;
    WeilerAthertonPolygonClipper clipper(contactFractionOf(clip, subject, tolerance));
    toPolygon(clip, clipPolygon);
    toPolygon(subject, subjectPolygon);
    clipper.clipPolygons(&clipPolygon, &subjectPolygon, &innerPolygon, &outerPolygon);
    if ( clipper.isLastClipAbandoned() ) {
        throw java::ArithmeticException("A face cannot be divided by a claim");
    }
    addContours(innerPolygon, tolerance, inner);
    addContours(outerPolygon, tolerance, outer);
}

java::ArrayList<java::ArrayList<Vector2Dd>>
_PlanarContours::unite(const java::ArrayList<java::ArrayList<Vector2Dd>> &first,
    const java::ArrayList<java::ArrayList<Vector2Dd>> &second, double tolerance)
{
    java::ArrayList<java::ArrayList<Vector2Dd>> result;
    Polygon2D firstPolygon;
    Polygon2D secondPolygon;
    Polygon2D polygon;
    WeilerAthertonPolygonClipper clipper(contactFractionOf(first, second, tolerance));
    toPolygon(first, firstPolygon);
    toPolygon(second, secondPolygon);
    clipper.unionPolygons(&firstPolygon, &secondPolygon, &polygon);
    if ( clipper.isLastClipAbandoned() ) {
        throw java::ArithmeticException("Two regions of a face cannot be joined");
    }
    addContours(polygon, tolerance, result);
    return result;
}

java::ArrayList<java::ArrayList<java::ArrayList<Vector2Dd>>>
_PlanarContours::separate(const java::ArrayList<java::ArrayList<Vector2Dd>> &contours, double tolerance)
{
    java::ArrayList<java::ArrayList<java::ArrayList<Vector2Dd>>> parts;
    for ( long i = 0; i < contours.size(); i++ ) {
        if ( signedArea(contours.get(i)) > 0.0 ) {
            java::ArrayList<java::ArrayList<Vector2Dd>> part;
            part.add(contours.get(i));
            parts.add(part);
        }
    }
    for ( long i = 0; i < contours.size(); i++ ) {
        if ( signedArea(contours.get(i)) <= 0.0 ) {
            const long owner = findOwner(parts, contours.get(i), tolerance);
            if ( owner < 0 ) {
                throw java::ArithmeticException("A hole is out of every outline");
            }
            parts.get(owner).add(contours.get(i));
        }
    }
    return parts;
}

/**
@return the smallest outline around a hole, or -1
*/
long
_PlanarContours::findOwner(const java::ArrayList<java::ArrayList<java::ArrayList<Vector2Dd>>> &parts,
    const java::ArrayList<Vector2Dd> &hole, double tolerance)
{
    const Vector2Dd probe = pointAtLeft(hole, tolerance);
    long owner = -1;
    for ( long i = 0; i < parts.size(); i++ ) {
        const java::ArrayList<Vector2Dd> &outline = parts.get(i).get(0);
        if ( isInsideContour(outline, probe) &&
             (owner < 0 || signedArea(outline) < signedArea(parts.get(owner).get(0))) ) {
            owner = i;
        }
    }
    return owner;
}

java::ArrayList<Vector2Dd>
_PlanarContours::straightened(const java::ArrayList<Vector2Dd> &contour, double tolerance)
{
    java::ArrayList<Vector2Dd> result = contour;
    long i = 0;
    while ( i < result.size() && result.size() > 3 ) {
        if ( distanceToSegment(result.get(i), previous(result, i), next(result, i)) <= tolerance ) {
            result.remove(i);
            i = java::Math::max(i - 1, 0L);
        }
        else {
            i++;
        }
    }
    return result;
}

void
_PlanarContours::toPolygon(const java::ArrayList<java::ArrayList<Vector2Dd>> &contours, Polygon2D &polygon)
{
    for ( long i = 0; i < contours.size(); i++ ) {
        if ( i > 0 ) {
            polygon.nextLoop();
        }
        for ( long j = 0; j < contours.get(i).size(); j++ ) {
            polygon.addVertex(contours.get(i).get(j).x(), contours.get(i).get(j).y());
        }
    }
}

/**
@return a point near the longest side of the contour, at its left
*/
Vector2Dd
_PlanarContours::pointAtLeft(const java::ArrayList<Vector2Dd> &contour, double tolerance)
{
    long longest = 0;
    double length = 0.0;
    for ( long i = 0; i < contour.size(); i++ ) {
        const double each = Vector2Dd::distance(contour.get(i), next(contour, i));
        if ( each > length ) {
            length = each;
            longest = i;
        }
    }
    const Vector2Dd along = direction(contour.get(longest), next(contour, longest));
    const Vector2Dd middle = contour.get(longest).add(next(contour, longest)).multiply(0.5);
    return middle.add(Vector2Dd(-along.y(), along.x()).multiply(PROBE_STEPS*tolerance));
}

/**
Without the contours that are only a line
*/
void
_PlanarContours::addContours(const Polygon2D &polygon, double tolerance,
    java::ArrayList<java::ArrayList<Vector2Dd>> &result)
{
    for ( long i = 0; i < polygon.getLoops().size(); i++ ) {
        const java::ArrayList<Vertex2D> &vertices = polygon.getLoops().get(i)->getVertices();
        java::ArrayList<Vector2Dd> contour;
        double perimeter = 0.0;
        for ( long j = 0; j < vertices.size(); j++ ) {
            contour.add(Vector2Dd(vertices.get(j).getX(), vertices.get(j).getY()));
        }
        for ( long j = 0; j < contour.size(); j++ ) {
            perimeter += Vector2Dd::distance(contour.get(j), next(contour, j));
        }
        if ( java::Math::abs(signedArea(contour)) > tolerance*perimeter ) {
            result.add(contour);
        }
    }
}

/**
@return the tolerance as a fraction of the diagonal of both operands, as the
clipper receives it
*/
double
_PlanarContours::contactFractionOf(const java::ArrayList<java::ArrayList<Vector2Dd>> &first,
    const java::ArrayList<java::ArrayList<Vector2Dd>> &second, double tolerance)
{
    double box1[4];
    double box2[4];
    boundsOf(first, box1);
    boundsOf(second, box2);
    const double width = java::Math::max(box1[2], box2[2]) - java::Math::min(box1[0], box2[0]);
    const double height = java::Math::max(box1[3], box2[3]) - java::Math::min(box1[1], box2[1]);
    const double fraction = tolerance/java::Math::sqrt(width*width + height*height);
    return java::Math::max(MINIMUM_CONTACT_FRACTION, java::Math::min(0.5, fraction));
}

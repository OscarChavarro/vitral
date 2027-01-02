#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunay/DelaunayTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/RefinedTriangulator.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/_PlanarContours.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/_RegionGrid.h"

_RegionGrid::_RegionGrid(): tolerance(0), isStraight(false)
{
    bounds[0] = bounds[1] = bounds[2] = bounds[3] = 0;
}

_RegionGrid::_RegionGrid(const java::ArrayList<java::ArrayList<Vector2Dd>> &region, double tolerance,
    java::ArrayList<Vector2Dd> &ends):
    tolerance(tolerance), isStraight(findAxis(region, tolerance, axis))
{
    for ( long i = 0; i < region.size(); i++ ) {
        java::ArrayList<Vector2Dd> contour;
        for ( long j = 0; j < region.get(i).size(); j++ ) {
            contour.add(isStraight ? turned(region.get(i).get(j)) : region.get(i).get(j));
        }
        contours.add(contour);
    }
    _PlanarContours::boundsOf(contours, bounds);
    for ( long i = 0; i < region.size(); i++ ) {
        for ( long j = 0; j < region.get(i).size(); j++ ) {
            if ( !isStraight ) {
                ends.add(region.get(i).get(j));
            }
            else {
                addLine(0, contours.get(i).get(j).x(), ends);
                addLine(1, contours.get(i).get(j).y(), ends);
            }
        }
    }
}

void
_RegionGrid::addBorderPoint(const Vector2Dd &point, java::ArrayList<Vector2Dd> &ends)
{
    const Vector2Dd place = isStraight ? turned(point) : point;
    if ( place.x() < bounds[0] - tolerance || place.x() > bounds[2] + tolerance ||
         place.y() < bounds[1] - tolerance || place.y() > bounds[3] + tolerance ) {
        return;
    }
    for ( long i = 0; i < contours.size(); i++ ) {
        java::ArrayList<Vector2Dd> &contour = contours.get(i);
        for ( long j = 0; j < contour.size(); j++ ) {
            const Vector2Dd &start = contour.get(j);
            const Vector2Dd &end = _PlanarContours::next(contour, j);
            if ( _PlanarContours::distanceToSegment(place, start, end) > tolerance ||
                 Vector2Dd::distance(place, start) <= tolerance || Vector2Dd::distance(place, end) <= tolerance ) {
                continue;
            }
            if ( !isStraight ) {
                contour.add(j + 1, place);
                return;
            }
            if ( java::Math::abs(end.x() - start.x()) > java::Math::abs(end.y() - start.y()) ) {
                addLine(0, place.x(), ends);
            }
            else {
                addLine(1, place.y(), ends);
            }
        }
    }
}

java::ArrayList<java::ArrayList<Vector2Dd>>
_RegionGrid::divide(double largestSize, double largestProportion, double smallestSize) const
{
    if ( !isStraight ) {
        return triangulate(largestSize);
    }
    java::ArrayList<double> first = divideIntervals(lines[0], largestSize);
    java::ArrayList<double> second = divideIntervals(lines[1], largestSize);
    if ( largestProportion > 0.0 ) {
        const double firstLimit = java::Math::max(smallestSize, largestProportion*smallestInterval(second));
        second = divideIntervals(second, java::Math::max(smallestSize, largestProportion*smallestInterval(first)));
        first = divideIntervals(first, firstLimit);
    }

    java::ArrayList<java::ArrayList<Vector2Dd>> rectangles;
    for ( long i = 1; i < first.size(); i++ ) {
        for ( long j = 1; j < second.size(); j++ ) {
            const double left = first.get(i - 1);
            const double right = first.get(i);
            const double bottom = second.get(j - 1);
            const double top = second.get(j);
            if ( _PlanarContours::contains(contours, Vector2Dd((left + right)/2.0, (bottom + top)/2.0)) ) {
                java::ArrayList<Vector2Dd> rectangle;
                rectangle.add(returned(left, bottom));
                rectangle.add(returned(right, bottom));
                rectangle.add(returned(right, top));
                rectangle.add(returned(left, top));
                rectangles.add(rectangle);
            }
        }
    }
    return rectangles;
}

java::ArrayList<java::ArrayList<Vector2Dd>>
_RegionGrid::triangulate(double largestSize) const
{
    Polygon2D polygon;
    _PlanarContours::toPolygon(contours, polygon);
    const RefinedTriangulator refined(largestSize);
    const DelaunayTriangulator delaunay;
    const PolygonTriangulation mesh = largestSize > 0.0 ? refined.triangulate(polygon) : delaunay.triangulate(polygon);
    java::ArrayList<java::ArrayList<Vector2Dd>> triangles;
    for ( long i = 0; i < mesh.getTriangleCount(); i++ ) {
        java::ArrayList<Vector2Dd> triangle;
        for ( int j = 0; j < 3; j++ ) {
            triangle.add(mesh.getTriangleVertex(i, j));
        }
        triangles.add(triangle);
    }
    return triangles;
}

/**
@param axis receives the direction of the longest side
@return false when there are angles that are not right
*/
bool
_RegionGrid::findAxis(const java::ArrayList<java::ArrayList<Vector2Dd>> &region, double tolerance, Vector2Dd &axis)
{
    Vector2Dd longest;
    for ( long i = 0; i < region.size(); i++ ) {
        for ( long j = 0; j < region.get(i).size(); j++ ) {
            const Vector2Dd side = _PlanarContours::next(region.get(i), j).subtract(region.get(i).get(j));
            if ( side.length() > longest.length() ) {
                longest = side;
            }
        }
    }
    axis = longest.multiply(1.0/longest.length());
    // In the first quarter, so that turned regions of one face agree
    for ( int k = 0; k < 3 && (axis.x() <= 0.0 || axis.y() < 0.0); k++ ) {
        axis = Vector2Dd(-axis.y(), axis.x());
    }
    for ( long i = 0; i < region.size(); i++ ) {
        for ( long j = 0; j < region.get(i).size(); j++ ) {
            const Vector2Dd side = _PlanarContours::next(region.get(i), j).subtract(region.get(i).get(j));
            if ( java::Math::abs(_PlanarContours::cross(axis, side)) > tolerance &&
                 java::Math::abs(_PlanarContours::dot(axis, side)) > tolerance ) {
                return false;
            }
        }
    }
    return true;
}

void
_RegionGrid::addLine(int direction, double value, java::ArrayList<Vector2Dd> &ends)
{
    java::ArrayList<double> &values = lines[direction];
    long place = 0;
    while ( place < values.size() && values.get(place) < value - tolerance ) {
        place++;
    }
    if ( place < values.size() && values.get(place) <= value + tolerance ) {
        return;
    }
    values.add(place, value);
    for ( long i = 0; i < contours.size(); i++ ) {
        for ( long j = 0; j < contours.get(i).size(); j++ ) {
            const Vector2Dd &start = contours.get(i).get(j);
            const Vector2Dd &end = _PlanarContours::next(contours.get(i), j);
            const double from = start.component(direction);
            const double to = end.component(direction);
            if ( java::Math::abs(to - from) > tolerance &&
                 value > java::Math::min(from, to) - tolerance && value < java::Math::max(from, to) + tolerance ) {
                ends.add(direction == 0 ? returned(value, start.y()) : returned(start.x(), value));
            }
        }
    }
}

java::ArrayList<double>
_RegionGrid::divideIntervals(const java::ArrayList<double> &values, double limit)
{
    java::ArrayList<double> result;
    result.add(values.get(0));
    for ( long i = 1; i < values.size(); i++ ) {
        const double length = values.get(i) - values.get(i - 1);
        const int count = limit > 0.0 ? java::Math::max(1, (int)java::Math::ceil(length/limit - 1.0e-6)) : 1;
        for ( int j = 1; j < count; j++ ) {
            result.add(values.get(i - 1) + length*j/count);
        }
        result.add(values.get(i));
    }
    return result;
}

double
_RegionGrid::smallestInterval(const java::ArrayList<double> &values)
{
    double smallest = java::Double::MAX_VALUE;
    for ( long i = 1; i < values.size(); i++ ) {
        smallest = java::Math::min(smallest, values.get(i) - values.get(i - 1));
    }
    return smallest;
}

Vector2Dd
_RegionGrid::turned(const Vector2Dd &point) const
{
    return Vector2Dd(_PlanarContours::dot(axis, point), _PlanarContours::cross(axis, point));
}

Vector2Dd
_RegionGrid::returned(double first, double second) const
{
    return Vector2Dd(axis.x()*first - axis.y()*second, axis.y()*first + axis.x()*second);
}

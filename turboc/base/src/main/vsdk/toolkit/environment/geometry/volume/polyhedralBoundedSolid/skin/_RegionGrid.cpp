#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunay/DelaunayTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/RefinedTriangulator.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/_PlanarContours.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/_RegionGrid.h"

_RegionGrid::_RegionGrid(): tolerance(0), isStraight(FALSE)
{
    bounds[0] = bounds[1] = bounds[2] = bounds[3] = 0;
}

_RegionGrid::_RegionGrid(const ArrayList<ArrayList<Vector2Dd> > &region, double tolerance,
    ArrayList<Vector2Dd> &ends):
    tolerance(tolerance), isStraight(findAxis(region, tolerance, axis))
{
    long i;
    for ( i = 0; i < region.size(); i++ ) {
        ArrayList<Vector2Dd> contour;
        for ( long j = 0; j < region.get(i).size(); j++ ) {
            if ( isStraight ) {
                contour.add(turned(region.get(i).get(j)));
            }
            else {
                contour.add(region.get(i).get(j));
            }
        }
        contours.add(contour);
    }
    _PlanarContours::boundsOf(contours, bounds);
    for ( i = 0; i < region.size(); i++ ) {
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
_RegionGrid::addBorderPoint(const Vector2Dd &point, ArrayList<Vector2Dd> &ends)
{
    Vector2Dd place = point;
    if ( isStraight ) {
        place = turned(point);
    }
    if ( place.x() < bounds[0] - tolerance || place.x() > bounds[2] + tolerance ||
         place.y() < bounds[1] - tolerance || place.y() > bounds[3] + tolerance ) {
        return;
    }
    for ( long i = 0; i < contours.size(); i++ ) {
        ArrayList<Vector2Dd> &contour = contours.get(i);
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
            if ( Math::abs(end.x() - start.x()) > Math::abs(end.y() - start.y()) ) {
                addLine(0, place.x(), ends);
            }
            else {
                addLine(1, place.y(), ends);
            }
        }
    }
}

ArrayList<ArrayList<Vector2Dd> >
_RegionGrid::divide(double largestSize, double largestProportion, double smallestSize) const
{
    if ( !isStraight ) {
        return triangulate(largestSize);
    }
    ArrayList<double> first = divideIntervals(lines[0], largestSize);
    ArrayList<double> second = divideIntervals(lines[1], largestSize);
    if ( largestProportion > 0.0 ) {
        const double firstLimit = Math::max(smallestSize, largestProportion*smallestInterval(second));
        second = divideIntervals(second, Math::max(smallestSize, largestProportion*smallestInterval(first)));
        first = divideIntervals(first, firstLimit);
    }

    ArrayList<ArrayList<Vector2Dd> > rectangles;
    for ( long i = 1; i < first.size(); i++ ) {
        for ( long j = 1; j < second.size(); j++ ) {
            const double left = first.get(i - 1);
            const double right = first.get(i);
            const double bottom = second.get(j - 1);
            const double top = second.get(j);
            if ( _PlanarContours::contains(contours, Vector2Dd((left + right)/2.0, (bottom + top)/2.0)) ) {
                ArrayList<Vector2Dd> rectangle;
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

ArrayList<ArrayList<Vector2Dd> >
_RegionGrid::triangulate(double largestSize) const
{
    Polygon2D polygon;
    _PlanarContours::toPolygon(contours, polygon);
    const RefinedTriangulator refined(largestSize);
    const DelaunayTriangulator delaunay;
    PolygonTriangulation mesh(polygon);
    if ( largestSize > 0.0 ) {
        mesh = refined.triangulate(polygon);
    }
    else {
        mesh = delaunay.triangulate(polygon);
    }
    ArrayList<ArrayList<Vector2Dd> > triangles;
    for ( long i = 0; i < mesh.getTriangleCount(); i++ ) {
        ArrayList<Vector2Dd> triangle;
        for ( int j = 0; j < 3; j++ ) {
            triangle.add(mesh.getTriangleVertex(i, j));
        }
        triangles.add(triangle);
    }
    return triangles;
}

/**
@param axis receives the direction of the longest side
@return falsefalse when there are angles that are not right
*/
BOOLEAN
_RegionGrid::findAxis(const ArrayList<ArrayList<Vector2Dd> > &region, double tolerance, Vector2Dd &axis)
{
    Vector2Dd longest;
    long i;
    for ( i = 0; i < region.size(); i++ ) {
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
    for ( i = 0; i < region.size(); i++ ) {
        for ( long j = 0; j < region.get(i).size(); j++ ) {
            const Vector2Dd side = _PlanarContours::next(region.get(i), j).subtract(region.get(i).get(j));
            if ( Math::abs(_PlanarContours::cross(axis, side)) > tolerance &&
                 Math::abs(_PlanarContours::dot(axis, side)) > tolerance ) {
                return FALSE;
            }
        }
    }
    return TRUE;
}

void
_RegionGrid::addLine(int direction, double value, ArrayList<Vector2Dd> &ends)
{
    ArrayList<double> &values = lines[direction];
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
            if ( Math::abs(to - from) > tolerance &&
                 value > Math::min(from, to) - tolerance && value < Math::max(from, to) + tolerance ) {
                if ( direction == 0 ) {
                    ends.add(returned(value, start.y()));
                }
                else {
                    ends.add(returned(start.x(), value));
                }
            }
        }
    }
}

ArrayList<double>
_RegionGrid::divideIntervals(const ArrayList<double> &values, double limit)
{
    ArrayList<double> result;
    result.add(values.get(0));
    for ( long i = 1; i < values.size(); i++ ) {
        const double length = values.get(i) - values.get(i - 1);
        const int count = limit > 0.0 ? Math::max(1, (int)Math::ceil(length/limit - 1.0e-6)) : 1;
        for ( int j = 1; j < count; j++ ) {
            result.add(values.get(i - 1) + length*j/count);
        }
        result.add(values.get(i));
    }
    return result;
}

double
_RegionGrid::smallestInterval(const ArrayList<double> &values)
{
    double smallest = Double::MAX_VALUE;
    for ( long i = 1; i < values.size(); i++ ) {
        smallest = Math::min(smallest, values.get(i) - values.get(i - 1));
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

#include "java/lang/Double.h"
#include <cmath>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/Vertex2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/contourHierarchy/_FilledRegionFinder.h"

static const double EPSILON = 1.0e-9;
static const double MINIMUM_SIZE = 1024.0;
static const double MAXIMUM_COORDINATE = 268435456.0;

static double minValue(double a, double b)
{
    return (b < a) ? b : a;
}

static double maxValue(double a, double b)
{
    return (a < b) ? b : a;
}

void _FilledRegionFinder::find(const Polygon2D &polygon,
    java::ArrayList<_FilledRegion> &regions)
{
    java::ArrayList<_ContourData> contours;
    flattenContours(polygon, contours);
    classifyContourHierarchy(contours);

    regions.clear();
    for (long i = 0; i < contours.size(); i++) {
        const _ContourData &contour = contours.get(i);
        if ((contour.getDepth() % 2) == 0) {
            continue;
        }
        _FilledRegion region(prepareContour(contour, true));
        if (region.getOuter().size() < 3) {
            continue;
        }
        for (long j = 0; j < contour.getChildContours().size(); j++) {
            const java::ArrayList<_IndexedVertex> hole = prepareContour(
                contours.get(contour.getChildContours().get(j)), false);
            if (hole.size() >= 3) {
                region.addHole(hole);
            }
        }
        regions.add(region);
    }
}

java::ArrayList<_IndexedVertex> _FilledRegionFinder::prepareContour(
    const _ContourData &contour, bool isCounterClockwise)
{
    java::ArrayList<_IndexedVertex> vertices = contour.getVertices();
    normalizeOrientation(vertices, isCounterClockwise);
    return removeConsecutiveDuplicates(vertices);
}

void _FilledRegionFinder::reverse(java::ArrayList<_IndexedVertex> &vertices)
{
    for (long i = 0, j = vertices.size() - 1; i < j; i++, j--) {
        const _IndexedVertex temp = vertices.get(i);
        vertices.get(i) = vertices.get(j);
        vertices.get(j) = temp;
    }
}

/**
The triangulators compare the coordinates with fixed tolerances, so the
contours are scaled to a similar size.
@return power of two, so that the scaled coordinates are exact
*/
double _FilledRegionFinder::computeScale(const Polygon2D &input)
{
    Polygon2D &mutableInput = const_cast<Polygon2D &>(input);
    double minimumX = java::Double::POSITIVE_INFINITY;
    double maximumX = -java::Double::POSITIVE_INFINITY;
    double minimumY = java::Double::POSITIVE_INFINITY;
    double maximumY = -java::Double::POSITIVE_INFINITY;
    for (long i = 0; i < mutableInput.getLoops().size(); i++) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        _Polygon2DContour *contourRef = mutableInput.getLoops().get(i);
        for (long j = 0; j < contourRef->getVertices().size(); j++) {
            const Vertex2D &vertex = contourRef->getVertices().get(j);
            minimumX = minValue(minimumX, vertex.getX());
            maximumX = maxValue(maximumX, vertex.getX());
            minimumY = minValue(minimumY, vertex.getY());
            maximumY = maxValue(maximumY, vertex.getY());
        }
    }
    const double size = maxValue(maximumX - minimumX, maximumY - minimumY);
    const double farthest = maxValue(
        maxValue(std::abs(minimumX), std::abs(maximumX)),
        maxValue(std::abs(minimumY), std::abs(maximumY)));
    if (!(size > 0.0) || farthest == java::Double::POSITIVE_INFINITY) {
        return 1.0;
    }

    double scale = 1.0;
    while (scale * size < MINIMUM_SIZE && scale * farthest < MAXIMUM_COORDINATE) {
        scale *= 2.0;
    }
    while (scale * farthest > MAXIMUM_COORDINATE) {
        scale *= 0.5;
    }
    return scale;
}

void _FilledRegionFinder::flattenContours(const Polygon2D &input,
    java::ArrayList<_ContourData> &contours)
{
    const double scale = computeScale(input);
    int flattenedIndex = 0;
    Polygon2D &mutableInput = const_cast<Polygon2D &>(input);

    for (long contourIndex = 0; contourIndex < mutableInput.getLoops().size();
         contourIndex++) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        _Polygon2DContour *loopRef = mutableInput.getLoops().get(contourIndex);
        if (loopRef->getVertices().size() <= 0) {
            continue;
        }

        _ContourData contour;
        for (long vertexIndex = 0; vertexIndex < loopRef->getVertices().size();
             vertexIndex++) {
            const Vertex2D &vertex = loopRef->getVertices().get(vertexIndex);
            contour.getVertices().add(_IndexedVertex(
                scale * vertex.getX(), scale * vertex.getY(), flattenedIndex++));
        }
        contour.setSignedArea(signedArea(contour.getVertices()));
        if (std::abs(contour.getSignedArea()) > EPSILON) {
            contours.add(contour);
        }
    }
}

void _FilledRegionFinder::classifyContourHierarchy(java::ArrayList<_ContourData> &contours)
{
    size_t i;
    for (i = 0; i < static_cast<size_t>(contours.size()); i++) {
        _ContourData &contour = contours.get(i);
        const _IndexedVertex &probe = contour.getVertices().get(0);
        double bestContainerArea = java::Double::POSITIVE_INFINITY;

        for (size_t j = 0; j < static_cast<size_t>(contours.size()); j++) {
            if (i == j) {
                continue;
            }

            _ContourData &candidate = contours.get(j);
            const double candidateAbsArea = std::abs(candidate.getSignedArea());
            if (candidateAbsArea <= std::abs(contour.getSignedArea()) + EPSILON) {
                continue;
            }

            if (containsPoint(candidate.getVertices(), probe.getX(), probe.getY()) &&
                candidateAbsArea < bestContainerArea) {
                bestContainerArea = candidateAbsArea;
                contour.setParentContour(static_cast<int>(j));
            }
        }
    }

    for (i = 0; i < static_cast<size_t>(contours.size()); i++) {
        computeDepth(contours, static_cast<int>(i));
    }

    for (i = 0; i < static_cast<size_t>(contours.size()); i++) {
        const int parentIndex = contours.get(i).getParentContour();
        if (parentIndex >= 0) {
            contours.get(parentIndex).getChildContours().add(static_cast<int>(i));
        }
    }
}

int _FilledRegionFinder::computeDepth(java::ArrayList<_ContourData> &contours, int contourIndex)
{
    _ContourData &contour = contours.get(contourIndex);
    if (contour.getDepth() >= 0) {
        return contour.getDepth();
    }
    if (contour.getParentContour() < 0) {
        contour.setDepth(1);
    }
    else {
        contour.setDepth(computeDepth(contours, contour.getParentContour()) + 1);
    }
    return contour.getDepth();
}

void _FilledRegionFinder::normalizeOrientation(java::ArrayList<_IndexedVertex> &vertices,
    bool wantCounterClockwise)
{
    const double area = signedArea(vertices);
    if ((wantCounterClockwise && area < 0.0) ||
        (!wantCounterClockwise && area > 0.0)) {
        reverse(vertices);
    }
}

java::ArrayList<_IndexedVertex> _FilledRegionFinder::removeConsecutiveDuplicates(
    const java::ArrayList<_IndexedVertex> &polygon)
{
    java::ArrayList<_IndexedVertex> result;
    for (size_t i = 0; i < static_cast<size_t>(polygon.size()); i++) {
        if (result.size() == 0 || !samePoint(result.get(result.size() - 1), polygon.get(i))) {
            result.add(polygon.get(i));
        }
    }
    if (result.size() > 1 && samePoint(result.get(0), result.get(result.size() - 1))) {
        result.remove(result.size() - 1);
    }
    return result;
}

bool _FilledRegionFinder::containsPoint(const java::ArrayList<_IndexedVertex> &contour, double x, double y)
{
    bool inside = false;
    for (size_t i = 0, j = contour.size() - 1; i < static_cast<size_t>(contour.size()); j = i++) {
        const _IndexedVertex &a = contour.get(i);
        const _IndexedVertex &b = contour.get(j);

        if (pointOnSegment(x, y, a, b)) {
            return true;
        }

        const bool intersects = ((a.getY() > y) != (b.getY() > y)) &&
            (x < (b.getX() - a.getX()) * (y - a.getY()) / (b.getY() - a.getY()) + a.getX());
        if (intersects) {
            inside = !inside;
        }
    }
    return inside;
}

bool _FilledRegionFinder::pointOnSegment(double x, double y, const _IndexedVertex &a,
    const _IndexedVertex &b)
{
    const double areaTwice = (b.getX() - a.getX()) * (y - a.getY()) -
        (b.getY() - a.getY()) * (x - a.getX());
    if (std::abs(areaTwice) > EPSILON) {
        return false;
    }

    return x >= minValue(a.getX(), b.getX()) - EPSILON &&
        x <= maxValue(a.getX(), b.getX()) + EPSILON &&
        y >= minValue(a.getY(), b.getY()) - EPSILON &&
        y <= maxValue(a.getY(), b.getY()) + EPSILON;
}

bool _FilledRegionFinder::samePoint(const _IndexedVertex &a, const _IndexedVertex &b)
{
    return std::abs(a.getX() - b.getX()) <= EPSILON && std::abs(a.getY() - b.getY()) <= EPSILON;
}

double _FilledRegionFinder::signedArea(const java::ArrayList<_IndexedVertex> &vertices)
{
    double area = 0.0;
    for (size_t i = 0; i < static_cast<size_t>(vertices.size()); i++) {
        const _IndexedVertex &current = vertices.get(i);
        const _IndexedVertex &next = vertices.get((i + 1) % vertices.size());
        area += current.getX() * next.getY() - next.getX() * current.getY();
    }
    return area * 0.5;
}

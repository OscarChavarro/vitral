#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "java/util/Comparator.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonMeasurer.h"

class Segment {
public:
    Vertex2D low;
    Vertex2D high;

    // Only used by ArrayList
    Segment() {}
    Segment(const Vertex2D& a, const Vertex2D& b) : low(a), high(b) {}

    double xAt(double y) const
    {
        return low.getX() + (high.getX() - low.getX()) * ((y - low.getY()) / (high.getY() - low.getY()));
    }
};

static ArrayList<Segment> collectNonHorizontalSegments(const Polygon2D& polygon)
{
    ArrayList<Segment> segments;
    for (long i = 0; i < polygon.getLoops().size(); ++i) {
        const ArrayList<Vertex2D>& loop = polygon.getLoops().get(i)->getVertices();
        for (long j = 0; j < loop.size(); ++j) {
            const Vertex2D& a = loop.get(j);
            const Vertex2D& b = loop.get((j + 1) % loop.size());
            if (a.getY() < b.getY()) {
                segments.add(Segment(a, b));
            }
            else if (b.getY() < a.getY()) {
                segments.add(Segment(b, a));
            }
        }
    }
    return segments;
}

static void addCrossingHeight(const Segment& s, const Segment& t, ArrayList<double>& heights)
{
    const double yMin = Math::max(s.low.getY(), t.low.getY());
    const double yMax = Math::min(s.high.getY(), t.high.getY());
    if (yMin >= yMax) {
        return;
    }
    const double lowGap = s.xAt(yMin) - t.xAt(yMin);
    const double highGap = s.xAt(yMax) - t.xAt(yMax);
    if ((lowGap < 0.0 && highGap > 0.0) || (lowGap > 0.0 && highGap < 0.0)) {
        heights.add(yMin + (yMax - yMin) * (lowGap / (lowGap - highGap)));
    }
}

BoundingBox2D PolygonMeasurer::boundingBox(const Polygon2D& polygon)
{
    const double* minMax = polygon.getMinMax();
    const BoundingBox2D box(minMax[0], minMax[1], minMax[3], minMax[4]);
    delete[] minMax;
    return box;
}

// The polygon is cut in horizontal slabs, at its vertices and at the crossings of
// its edges. Inside a slab, every piece of the polygon is a trapezoid.
double PolygonMeasurer::area(const Polygon2D& polygon)
{
    const ArrayList<Segment> segments = collectNonHorizontalSegments(polygon);
    ArrayList<double> heights;
    long i;
    for (i = 0; i < segments.size(); ++i) {
        heights.add(segments.get(i).low.getY());
        heights.add(segments.get(i).high.getY());
        for (long j = i + 1; j < segments.size(); ++j) {
            addCrossingHeight(segments.get(i), segments.get(j), heights);
        }
    }
    heights.sort(_NaturalOrderComparator<double>());

    double totalArea = 0.0;
    ArrayList<double> crossings;
    for (i = 0; i + 1 < heights.size(); ++i) {
        const double slabHeight = heights.get(i + 1) - heights.get(i);
        if (slabHeight == 0.0) {
            continue;
        }
        const double y = heights.get(i) + slabHeight / 2.0;
        crossings.clear();
        long j;
        for (j = 0; j < segments.size(); ++j) {
            const Segment& segment = segments.get(j);
            if (segment.low.getY() <= y && y < segment.high.getY()) {
                crossings.add(segment.xAt(y));
            }
        }
        crossings.sort(_NaturalOrderComparator<double>());
        for (j = 0; j + 1 < crossings.size(); j += 2) {
            totalArea += (crossings.get(j + 1) - crossings.get(j)) * slabHeight;
        }
    }
    return totalArea;
}

BOOLEAN PolygonMeasurer::contains(const Polygon2D& polygon, double x, double y)
{
    BOOLEAN inside = FALSE;
    const ArrayList<Segment> segments = collectNonHorizontalSegments(polygon);
    for (long i = 0; i < segments.size(); ++i) {
        const Segment& segment = segments.get(i);
        if (segment.low.getY() <= y && y < segment.high.getY() && x < segment.xAt(y)) {
            inside = !inside;
        }
    }
    return inside;
}

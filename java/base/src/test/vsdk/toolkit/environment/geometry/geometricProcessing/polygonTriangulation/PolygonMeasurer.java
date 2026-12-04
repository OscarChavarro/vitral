package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation;

import java.util.ArrayList;
import java.util.List;

import vsdk.toolkit.environment.geometry.element.Vertex2D;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;

/**
Properties of a polygon whose interior is defined by the even-odd rule. They do
not depend on any triangulation, so they are used to verify them.
*/
class PolygonMeasurer
{
    private static class Segment
    {
        final Vertex2D low;
        final Vertex2D high;

        Segment(Vertex2D low, Vertex2D high)
        {
            this.low = low;
            this.high = high;
        }

        double xAt(double y)
        {
            return low.x + (high.x - low.x) * ((y - low.y) / (high.y - low.y));
        }
    }

    private static ArrayList<Segment> collectNonHorizontalSegments(Polygon2D polygon)
    {
        ArrayList<Segment> segments = new ArrayList<>();
        for ( int i = 0; i < polygon.loops.size(); ++i ) {
            List<Vertex2D> loop = polygon.loops.get(i).vertices;
            for ( int j = 0; j < loop.size(); ++j ) {
                Vertex2D a = loop.get(j);
                Vertex2D b = loop.get((j + 1) % loop.size());
                if ( a.y < b.y ) {
                    segments.add(new Segment(a, b));
                }
                else if ( b.y < a.y ) {
                    segments.add(new Segment(b, a));
                }
            }
        }
        return segments;
    }

    private static void addCrossingHeight(Segment s, Segment t, ArrayList<Double> heights)
    {
        double yMin = Math.max(s.low.y, t.low.y);
        double yMax = Math.min(s.high.y, t.high.y);
        if ( yMin >= yMax ) {
            return;
        }
        double lowGap = s.xAt(yMin) - t.xAt(yMin);
        double highGap = s.xAt(yMax) - t.xAt(yMax);
        if ( (lowGap < 0.0 && highGap > 0.0) || (lowGap > 0.0 && highGap < 0.0) ) {
            heights.add(yMin + (yMax - yMin) * (lowGap / (lowGap - highGap)));
        }
    }

    static BoundingBox2D boundingBox(Polygon2D polygon)
    {
        double[] minMax = polygon.getMinMax();
        return new BoundingBox2D(minMax[0], minMax[1], minMax[3], minMax[4]);
    }

    /**
    The polygon is cut in horizontal slabs, at its vertices and at the crossings of
    its edges. Inside a slab, every piece of the polygon is a trapezoid.
    */
    static double area(Polygon2D polygon)
    {
        ArrayList<Segment> segments = collectNonHorizontalSegments(polygon);
        ArrayList<Double> heights = new ArrayList<>();
        for ( int i = 0; i < segments.size(); ++i ) {
            heights.add(segments.get(i).low.y);
            heights.add(segments.get(i).high.y);
            for ( int j = i + 1; j < segments.size(); ++j ) {
                addCrossingHeight(segments.get(i), segments.get(j), heights);
            }
        }
        heights.sort(null);

        double area = 0.0;
        ArrayList<Double> crossings = new ArrayList<>();
        for ( int i = 0; i + 1 < heights.size(); ++i ) {
            double slabHeight = heights.get(i + 1) - heights.get(i);
            if ( slabHeight == 0.0 ) {
                continue;
            }
            double y = heights.get(i) + slabHeight / 2.0;
            crossings.clear();
            for ( int j = 0; j < segments.size(); ++j ) {
                Segment segment = segments.get(j);
                if ( segment.low.y <= y && y < segment.high.y ) {
                    crossings.add(segment.xAt(y));
                }
            }
            crossings.sort(null);
            for ( int j = 0; j + 1 < crossings.size(); j += 2 ) {
                area += (crossings.get(j + 1) - crossings.get(j)) * slabHeight;
            }
        }
        return area;
    }

    static boolean contains(Polygon2D polygon, double x, double y)
    {
        boolean inside = false;
        ArrayList<Segment> segments = collectNonHorizontalSegments(polygon);
        for ( int i = 0; i < segments.size(); ++i ) {
            Segment segment = segments.get(i);
            if ( segment.low.y <= y && y < segment.high.y && x < segment.xAt(y) ) {
                inside = !inside;
            }
        }
        return inside;
    }
}

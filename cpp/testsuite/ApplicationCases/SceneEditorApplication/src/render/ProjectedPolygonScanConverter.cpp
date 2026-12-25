#include <cmath>

#include "java/util/ArrayList.txx"
#include "render/ProjectedPolygon.h"
#include "render/ProjectedPolygonScanConverter.h"

void ProjectedPolygonScanConverter::fill(const ProjectedPolygon& polygon,
    int x0, int y0, int width, int height, SpanSink& sink)
{
    const Polygon2D* area = polygon.getArea();
    java::ArrayList<double> px;
    java::ArrayList<double> py;
    java::ArrayList<int> starts;
    double minY = 0.0;
    double maxY = 0.0;
    bool first = true;

    // Vertices in pixel coordinates, as AwtProjectedPolygonRenderer maps them
    for ( long l = 0; l < area->getLoops().size(); l++ ) {
        const _Polygon2DContour* loop = area->getLoops().get(l);
        starts.add((int)px.size());
        for ( long i = 0; i < loop->getVertices().size(); i++ ) {
            double vx = x0 + (loop->getVertices().get(i).getX() + 1.0) / 2.0 * width;
            double vy = y0 + (1.0 - loop->getVertices().get(i).getY()) / 2.0 * height;
            px.add(vx);
            py.add(vy);
            if ( first || vy < minY ) minY = vy;
            if ( first || vy > maxY ) maxY = vy;
            first = false;
        }
    }
    starts.add((int)px.size());
    if ( first ) {
        return;
    }

    int rowStart = (int)std::floor(minY);
    int rowEnd = (int)std::ceil(maxY);
    if ( rowStart < y0 ) rowStart = y0;
    if ( rowEnd > y0 + height ) rowEnd = y0 + height;

    java::ArrayList<double> crossings;
    for ( int row = rowStart; row < rowEnd; row++ ) {
        double center = row + 0.5;
        crossings.clear();
        for ( long l = 0; l + 1 < starts.size(); l++ ) {
            long begin = starts.get(l);
            long end = starts.get(l + 1);
            if ( end - begin < 3 ) {
                continue;
            }
            for ( long i = begin; i < end; i++ ) {
                long j = i + 1 < end ? i + 1 : begin;
                double ya = py.get(i);
                double yb = py.get(j);
                if ( (ya <= center) == (yb <= center) ) {
                    continue;
                }
                double t = (center - ya) / (yb - ya);
                double cx = px.get(i) + t * (px.get(j) - px.get(i));
                // Insertion in order (few crossings by row)
                long k = crossings.size();
                crossings.add(cx);
                while ( k > 0 && crossings.get(k - 1) > cx ) {
                    crossings.get(k) = crossings.get(k - 1);
                    k--;
                }
                crossings.get(k) = cx;
            }
        }
        for ( long k = 0; k + 1 < crossings.size(); k += 2 ) {
            int a = (int)std::ceil(crossings.get(k) - 0.5);
            int b = (int)std::ceil(crossings.get(k + 1) - 0.5);
            if ( a < x0 ) a = x0;
            if ( b > x0 + width ) b = x0 + width;
            if ( a < b ) {
                sink.fillSpan(a, b, row);
            }
        }
    }
}

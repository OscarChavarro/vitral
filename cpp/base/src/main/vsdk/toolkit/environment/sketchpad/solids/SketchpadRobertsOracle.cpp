#include <cmath>

#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadPolyhedron.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadRobertsOracle.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidProjection.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidValidator.h"

/**
Cuts the region of the rays with the half-spaces of a module moved `depth` to
its inside. A place (x, y) of the region is the point
`corner[0] + x corner[1] + y corner[2]` of the space.
@param start the four corners (x, y) of the region
@return false if nothing is left; else the range of the parameter of the edge
*/
bool
SketchpadRobertsOracle::cut(const SketchpadPolyhedron &solid, const Vector3Dd (&corner)[3], double depth,
    const double (&start)[8], bool perspective, double &outStart, double &outEnd)
{
    java::ArrayList<double> region;
    java::ArrayList<double> next;
    for ( int i = 0; i < 8; i++ ) {
        region.add(start[i]);
    }
    for ( long face = 0; face < solid.getFaces().size(); face++ ) {
        const Vector3Dd &normal = solid.getNormal(static_cast<int>(face));
        const double constant = -depth - solid.getDistance(static_cast<int>(face), corner[0]);
        const double byX = -normal.dotProduct(corner[1]);
        const double byY = -normal.dotProduct(corner[2]);
        next.clear();
        const long count = region.size() / 2;
        for ( long i = 0; i < count; i++ ) {
            const long j = (i + 1) % count;
            const double x0 = region.get(2 * i);
            const double y0 = region.get(2 * i + 1);
            const double x1 = region.get(2 * j);
            const double y1 = region.get(2 * j + 1);
            const double inside0 = constant + byX * x0 + byY * y0;
            const double inside1 = constant + byX * x1 + byY * y1;
            if ( inside0 >= 0.0 ) {
                next.add(x0);
                next.add(y0);
            }
            if ( (inside0 >= 0.0) != (inside1 >= 0.0) ) {
                const double t = inside0 / (inside0 - inside1);
                next.add(x0 + t * (x1 - x0));
                next.add(y0 + t * (y1 - y0));
            }
        }
        if ( next.size() < 6 ) {
            return false;
        }
        region = next;
    }
    outStart = java::Double::MAX_VALUE;
    outEnd = -java::Double::MAX_VALUE;
    for ( long i = 0; i < region.size(); i += 2 ) {
        const double a = perspective ? region.get(i + 1) / region.get(i) : region.get(i);
        outStart = java::Math::min(outStart, a);
        outEnd = java::Math::max(outEnd, a);
    }
    return true;
}

bool
SketchpadRobertsOracle::hide(const SketchpadPolyhedron &solid, const SketchpadSolidProjection &projection,
    const Vector3Dd &start, const Vector3Dd &end, double &outStart, double &outEnd)
{
    const double depth = EPSILON * solid.getScale();
    double ignoredStart;
    double ignoredEnd;
    if ( projection.isPerspective() ) {
        // eye + x (start - eye) + y (end - start), with 0 < x <= 1 and
        // 0 <= y <= x: x = 1 is the edge, and y / x is its parameter
        const Vector3Dd corner[3] = {projection.getEye(), start.subtract(projection.getEye()), end.subtract(start)};
        const double region[8] = {EPSILON, 0.0, 1.0, 0.0, 1.0, 1.0, EPSILON, EPSILON};
        return cut(solid, corner, depth, region, true, ignoredStart, ignoredEnd) &&
            cut(solid, corner, 0.0, region, true, outStart, outEnd);
    }
    // start + x (end - start) + y toEye, up to the last point of the module
    const Vector3Dd &toEye = projection.getDirectionToEye();
    double reach = -java::Double::MAX_VALUE;
    for ( long i = 0; i < solid.getPositions().size(); i++ ) {
        reach = java::Math::max(reach, solid.getPositions().get(i).dotProduct(toEye));
    }
    reach -= java::Math::min(start.dotProduct(toEye), end.dotProduct(toEye));
    if ( reach <= 0.0 ) {
        return false;
    }
    const Vector3Dd corner[3] = {start, end.subtract(start), toEye};
    const double region[8] = {0.0, 0.0, 1.0, 0.0, 1.0, reach, 0.0, reach};
    return cut(solid, corner, depth, region, false, ignoredStart, ignoredEnd) &&
        cut(solid, corner, 0.0, region, false, outStart, outEnd);
}

bool
SketchpadRobertsOracle::isHiding(const SketchpadPolyhedron &solid, const SketchpadSolidProjection &projection,
    const Vector3Dd &point, double growth)
{
    const Vector3Dd direction = projection.isPerspective() ? projection.getEye().subtract(point) :
        projection.getDirectionToEye();
    double low = 0.0;
    double high = projection.isPerspective() ? 1.0 : java::Double::MAX_VALUE;
    for ( long face = 0; face < solid.getFaces().size(); face++ ) {
        const double inside = growth - solid.getDistance(static_cast<int>(face), point);
        const double slope = -solid.getNormal(static_cast<int>(face)).dotProduct(direction);
        if ( slope > 0.0 ) {
            low = java::Math::max(low, -inside / slope);
        }
        else if ( slope < 0.0 ) {
            high = java::Math::min(high, -inside / slope);
        }
        else if ( inside <= 0.0 ) {
            return false;
        }
    }
    return high > low;
}

namespace {

/** Box of points in the view, for the rejection before the exact test */
class ViewBox {
  private:
    double low[3];
    double high[3];
    bool complete;

  public:
    ViewBox() : complete(true)
    {
        for ( int i = 0; i < 3; i++ ) {
            low[i] = java::Double::MAX_VALUE;
            high[i] = -java::Double::MAX_VALUE;
        }
    }

    void add(const SketchpadView3 &view, const Vector3Dd &point)
    {
        double at[3];
        if ( !view.project(point, at[0], at[1], at[2]) ) {
            complete = false;
            return;
        }
        for ( int i = 0; i < 3; i++ ) {
            low[i] = java::Math::min(low[i], at[i]);
            high[i] = java::Math::max(high[i], at[i]);
        }
    }

    /** @return false only if this one can not hide the other */
    bool canHide(const ViewBox &other) const
    {
        const double margin = 1e-9;
        if ( !complete || !other.complete ) {
            return true;
        }
        return low[0] < other.high[0] + margin && other.low[0] < high[0] + margin &&
            low[1] < other.high[1] + margin && other.low[1] < high[1] + margin &&
            low[2] < other.high[2] + margin;
    }
};

}

SketchpadSolidCheck
SketchpadRobertsOracle::compute(const java::ArrayList<SketchpadPolyhedron> &solids, const SketchpadView3 &view,
    java::ArrayList<SketchpadEdgeVisibility> &outEdges)
{
    outEdges.clear();
    const SketchpadSolidProjection projection(view);
    java::ArrayList<ViewBox> boxes;
    for ( long i = 0; i < solids.size(); i++ ) {
        const SketchpadPolyhedron &solid = solids.get(i);
        const SketchpadSolidCheck check = SketchpadSolidValidator::checkConvex(solid);
        if ( !check.isOk() ) {
            return check;
        }
        ViewBox box;
        for ( long j = 0; j < solid.getPositions().size(); j++ ) {
            box.add(view, solid.getPositions().get(j));
        }
        boxes.add(box);
    }

    for ( long i = 0; i < solids.size(); i++ ) {
        const SketchpadPolyhedron &solid = solids.get(i);
        for ( long j = 0; j < solid.getEdges().size(); j++ ) {
            const SketchpadSolidEdge &edge = solid.getEdges().get(j);
            SketchpadEdgeVisibility result(static_cast<int>(i), static_cast<int>(j),
                projection.getLineClass(solid, edge));
            if ( result.getLineClass() == SketchpadSolidLineClass::HIDDEN ) {
                result.getHidden().add(0.0, 1.0);
                outEdges.add(result);
                continue;
            }
            const Vector3Dd &start = solid.getStart(edge);
            const Vector3Dd &end = solid.getEnd(edge);
            ViewBox box;
            box.add(view, start);
            box.add(view, end);
            for ( long k = 0; k < solids.size(); k++ ) {
                double from;
                double to;
                if ( k != i && boxes.get(k).canHide(box) &&
                    hide(solids.get(k), projection, start, end, from, to) ) {
                    result.getHidden().add(from, to);
                }
            }
            outEdges.add(result);
        }
    }
    return SketchpadSolidCheck();
}

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/ParametricCurvePainter.h"

#include <float.h>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/curve/ParametricCurve.h"
#include "vsdk/toolkit/render/gizmo/GizmoPrimitiveSink.h"

const double ParametricCurvePainter::LINE_WIDTH = 1.0;
const ColorRgb ParametricCurvePainter::VERTEX_CROSS_COLOR(1, 0, 0);
const double ParametricCurvePainter::VERTEX_CROSS_SIZE_FACTOR = 0.01;
const double ParametricCurvePainter::VERTEX_CROSS_LINE_WIDTH = 2.0;
const double ParametricCurvePainter::CONTROL_POINT_HALF_SIZE = 0.02;
const ColorRgb ParametricCurvePainter::CONTROL_LINE_COLOR(1, 1, 0);
const ColorRgb ParametricCurvePainter::CONTROL_CENTER_POINT_COLOR(1, 0, 0);
const ColorRgb ParametricCurvePainter::CONTROL_TANGENT_POINT_COLOR(0, 1, 0);

ArrayList<ArrayList<Vector3Dd> >
ParametricCurvePainter::calculatePolylines(const ParametricCurve* curveRef)
{
    ArrayList<ArrayList<Vector3Dd> > polylines;

    if ( curveRef == NULL ) {
        return polylines;
    }
    for ( int i = 1; i < curveRef->getPointSize(); i++ ) {
        if ( curveRef->getPointType(i) == ParametricCurve::BREAK ) {
            i++;
            continue;
        }
        polylines.add(curveRef->calculatePoints(i, FALSE));
    }
    return polylines;
}

void ParametricCurvePainter::paintPolylines(GizmoPrimitiveSink* outRef,
    const ParametricCurve* curveRef, const ColorRgb& color)
{
    ArrayList<ArrayList<Vector3Dd> > polylines =
        calculatePolylines(curveRef);

    for ( long i = 0; i < polylines.size(); i++ ) {
        const ArrayList<Vector3Dd>& polyline = polylines.get(i);
        for ( long j = 0; j + 1 < polyline.size(); j++ ) {
            outRef->addSegment(polyline.get(j), polyline.get(j + 1), color,
                LINE_WIDTH, 0.0);
        }
    }
}

void ParametricCurvePainter::paintVertexCrosses(GizmoPrimitiveSink* outRef,
    const ParametricCurve* curveRef)
{
    ArrayList<ArrayList<Vector3Dd> > polylines =
        calculatePolylines(curveRef);
    ArrayList<Vector3Dd> vertices;
    long i;

    for ( i = 0; i < polylines.size(); i++ ) {
        vertices.addAll(polylines.get(i));
    }
    if ( vertices.isEmpty() ) {
        return;
    }
    double minmax[6] = {
        DBL_MAX,
        DBL_MAX,
        DBL_MAX,
        -DBL_MAX,
        -DBL_MAX,
        -DBL_MAX
    };
    for ( i = 0; i < vertices.size(); i++ ) {
        const Vector3Dd& v = vertices.get(i);
        minmax[0] = Math::min(minmax[0], v.x());
        minmax[1] = Math::min(minmax[1], v.y());
        minmax[2] = Math::min(minmax[2], v.z());
        minmax[3] = Math::max(minmax[3], v.x());
        minmax[4] = Math::max(minmax[4], v.y());
        minmax[5] = Math::max(minmax[5], v.z());
    }
    double size = Math::max(minmax[3] - minmax[0],
        Math::max(minmax[4] - minmax[1], minmax[5] - minmax[2]));
    double h = Math::max(size, 1e-6) * VERTEX_CROSS_SIZE_FACTOR;
    const Vector3Dd axes[3] = {
        Vector3Dd(h, 0, 0), Vector3Dd(0, h, 0), Vector3Dd(0, 0, h)
    };

    for ( i = 0; i < vertices.size(); i++ ) {
        const Vector3Dd& v = vertices.get(i);
        for ( int a = 0; a < 3; a++ ) {
            outRef->addSegment(v.subtract(axes[a]), v.add(axes[a]),
                VERTEX_CROSS_COLOR, VERTEX_CROSS_LINE_WIDTH, 0.0);
        }
    }
}

void ParametricCurvePainter::paintCross(GizmoPrimitiveSink* outRef,
    const Vector3Dd& p, const ColorRgb& color)
{
    double h = CONTROL_POINT_HALF_SIZE;
    outRef->addSegment(Vector3Dd(p.x() + h, p.y() - h, p.z()),
        Vector3Dd(p.x() - h, p.y() + h, p.z()), color, LINE_WIDTH, 0.0);
    outRef->addSegment(Vector3Dd(p.x() + h, p.y() + h, p.z()),
        Vector3Dd(p.x() - h, p.y() - h, p.z()), color, LINE_WIDTH, 0.0);
}

void ParametricCurvePainter::paintFirstPointMark(GizmoPrimitiveSink* outRef,
    const Vector3Dd& p, const ColorRgb& color)
{
    double h = CONTROL_POINT_HALF_SIZE;
    const Vector3Dd strip[5] = {
        Vector3Dd(p.x() - h, p.y() - h, p.z()),
        Vector3Dd(p.x() + h, p.y() - h, p.z()),
        Vector3Dd(p.x() - h, p.y() + h, p.z()),
        Vector3Dd(p.x() + h, p.y() + h, p.z()),
        Vector3Dd(p.x() - h, p.y() - h, p.z())
    };
    for ( int i = 0; i + 1 < 5; i++ ) {
        outRef->addSegment(strip[i], strip[i + 1], color, LINE_WIDTH, 0.0);
    }
}

void ParametricCurvePainter::paintPointCrosses(GizmoPrimitiveSink* outRef,
    const ArrayList<ArrayList<Vector3Dd> >& points)
{
    for ( long i = 0; i < points.size(); i++ ) {
        paintCross(outRef, points.get(i).get(0), CONTROL_CENTER_POINT_COLOR);
    }
}

/**
Adds a cross at the center point of an element and, for each tangent
point given, a cross at it and the line from the center point to it.
*/
void ParametricCurvePainter::paintElement(GizmoPrimitiveSink* outRef,
    const ArrayList<Vector3Dd>& element, const int* tangentPointsRef,
    int tangentCount, const ColorRgb& lineColor,
    const ColorRgb& centerPointColor, const ColorRgb& tangentPointColor)
{
    paintCross(outRef, element.get(0), centerPointColor);
    for ( int k = 0; k < tangentCount; k++ ) {
        int t = tangentPointsRef[k];
        paintCross(outRef, element.get(t), tangentPointColor);
        outRef->addSegment(element.get(0), element.get(t), lineColor,
            LINE_WIDTH, 0.0);
    }
}

void ParametricCurvePainter::paintControlPoints(GizmoPrimitiveSink* outRef,
    const ParametricCurve* curveRef, const ColorRgb& lineColor,
    const ColorRgb& centerPointColor, const ColorRgb& tangentPointColor)
{
    if ( curveRef == NULL || curveRef->getPointSize() == 0 ) {
        return;
    }
    int last = curveRef->getPointSize() - 1;

    for ( int i = 0; i <= last; i++ ) {
        int type = curveRef->getPointType(i);
        const ArrayList<Vector3Dd>& element = curveRef->getPointVector(i);

        if ( type == ParametricCurve::BEZIER ||
             type == ParametricCurve::HERMITE ) {
            static const int FIRST[1] = { 2 };
            static const int LAST[1] = { 1 };
            static const int BOTH[2] = { 1, 2 };
            if ( i == 0 ) {
                paintElement(outRef, element, FIRST, 1, lineColor,
                    centerPointColor, tangentPointColor);
            }
            else if ( i == last ) {
                paintElement(outRef, element, LAST, 1, lineColor,
                    centerPointColor, tangentPointColor);
            }
            else {
                paintElement(outRef, element, BOTH, 2, lineColor,
                    centerPointColor, tangentPointColor);
            }
        }
        else {
            paintCross(outRef, element.get(0), centerPointColor);
        }
        if ( i == 0 ) {
            paintFirstPointMark(outRef, element.get(0), centerPointColor);
        }
    }
}

ArrayList<ArrayList<Vector3Dd> >
ParametricCurvePainter::calculateInteriorContours(
    const ParametricCurve* curveRef)
{
    ArrayList<ArrayList<Vector3Dd> > contours;
    ArrayList<Vector3Dd> contour;

    if ( curveRef == NULL ) {
        return contours;
    }
    for ( int i = 1; i < curveRef->getPointSize(); i++ ) {
        if ( curveRef->getPointType(i) == ParametricCurve::BREAK ) {
            i++;
            if ( !contour.isEmpty() ) {
                contours.add(contour);
            }
            contour = ArrayList<Vector3Dd>();
            continue;
        }
        ArrayList<Vector3Dd> polyline = curveRef->calculatePoints(i, FALSE);

        for ( long k = 0; k < polyline.size(); k++ ) {
            const Vector3Dd& v = polyline.get(k);
            if ( contour.isEmpty() ) {
                contour.add(v);
            }
            // C++ port note: the turboc Vector3Dd has no static distance
            else if ( v.distance(contour.get(contour.size() - 1)) >
                          VSDK::EPSILON &&
                      v.distance(contour.get(0)) > VSDK::EPSILON ) {
                contour.add(v);
            }
        }
    }
    if ( !contour.isEmpty() ) {
        contours.add(contour);
    }
    return contours;
}

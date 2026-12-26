#include <stddef.h>
#include <math.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/curve/ParametricCurve.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/media/calligraphic/Calligraphic3DBuffer.h"
#include <float.h>
static Matrix4x4d buildLinearMatrix()
{
    const double m[4][4] = {
        { 0.0,  0.0,  0.0,  1.0},
        { 0.0,  0.0,  1.0,  1.0},
        {-1.0,  1.0,  0.0,  0.0},
        { 1.0,  0.0,  0.0,  0.0}
    };
    return Matrix4x4d::copyOf(m);
}

static Matrix4x4d buildHermiteMatrix()
{
    const double m[4][4] = {
        { 2.0, -2.0,  1.0,  1.0},
        {-3.0,  3.0, -2.0, -1.0},
        { 0.0,  0.0,  1.0,  0.0},
        { 1.0,  0.0,  0.0,  0.0}
    };
    return Matrix4x4d::copyOf(m);
}

static Matrix4x4d buildBezierMatrix()
{
    const double m[4][4] = {
        {-1.0,  3.0, -3.0, 1.0},
        { 3.0, -6.0,  3.0, 0.0},
        {-3.0,  3.0,  0.0, 0.0},
        { 1.0,  0.0,  0.0, 0.0}
    };
    return Matrix4x4d::copyOf(m);
}

static Matrix4x4d buildUnrbSplineMatrix()
{
    const double m[4][4] = {
        {-1.0,  3.0, -3.0, 1.0},
        { 3.0, -6.0,  3.0, 0.0},
        {-3.0,  0.0,  3.0, 0.0},
        { 1.0,  4.0,  1.0, 0.0}
    };
    return Matrix4x4d::copyOf(m);
}

static Matrix4x4d buildCatmullRomMatrix()
{
    const double m[4][4] = {
        {-0.5,  1.5, -1.5,  0.5},
        { 1.0, -2.5,  2.0, -0.5},
        {-0.5,  0.0,  0.5,  0.0},
        { 0.0,  1.0,  0.0,  0.0}
    };
    return Matrix4x4d::copyOf(m);
}

const Matrix4x4d ParametricCurve::LINEAR_MATRIX = buildLinearMatrix();
const Matrix4x4d ParametricCurve::HERMITE_MATRIX = buildHermiteMatrix();
const Matrix4x4d ParametricCurve::BEZIER_MATRIX = buildBezierMatrix();
const Matrix4x4d ParametricCurve::UNRBSPLINE_MATRIX = buildUnrbSplineMatrix();
const Matrix4x4d ParametricCurve::CATMULL_ROM_MATRIX = buildCatmullRomMatrix();

ParametricCurve::ParametricCurve()
    : approximationSteps(INITIAL_APPROXIMATION_STEPS)
{
}

int ParametricCurve::getApproximationSteps() const
{
    return approximationSteps;
}

void ParametricCurve::setApproximationSteps(int n)
{
    approximationSteps = n;
}

int ParametricCurve::getPointType(int pos) const
{
    return types.get(pos);
}

/**
Two consecutive equal points add nothing to the curve: a point is skipped when
it has the type of the previous one and the same parameters, all of them
within EPSILON.
*/
BOOLEAN ParametricCurve::shouldSkipConsecutivePoint(const ArrayList<Vector3Dd>& point, int type) const
{
    if ( type == BREAK || point.size() < 1 || points.size() == 0 ) {
        return FALSE;
    }

    const long int previousIndex = points.size() - 1;
    if ( types.get(previousIndex) != type ) {
        return FALSE;
    }

    const ArrayList<Vector3Dd>& previousPoint = points.get(previousIndex);
    if ( previousPoint.size() != point.size() ) {
        return FALSE;
    }
    for ( long int i = 0; i < point.size(); i++ ) {
        if ( !(previousPoint.get(i).subtract(point.get(i)).length() < VSDK::EPSILON) ) {
            return FALSE;
        }
    }
    return TRUE;
}

void ParametricCurve::addPoint(const ArrayList<Vector3Dd>& point, int type)
{
    if ( type == BREAK && points.size() == 0 ) {
        return;
    }
    if ( shouldSkipConsecutivePoint(point, type) ) {
        return;
    }
    points.add(point);
    types.add(type);
}

void ParametricCurve::addPointAt(const ArrayList<Vector3Dd>& point, int type, int position)
{
    if ( type == BREAK && position < 1 ) {
        return;
    }
    points.add((long int)position, point);
    types.add((long int)position, type);
}

const ArrayList<Vector3Dd>& ParametricCurve::getPointVector(int pos) const
{
    return ((ArrayList< ArrayList<Vector3Dd> >&)(points)).get((long int)pos);
}

const Vector3Dd* ParametricCurve::getPoint(int idx) const
{
    if ( idx < 0 || idx >= (int)points.size() ) {
        return NULL;
    }
    ArrayList<Vector3Dd>& v = ((ArrayList< ArrayList<Vector3Dd> >&)(points)).get((long int)idx);
    if ( v.size() == 0 ) {
        return NULL;
    }
    return &v.get(0);
}

int ParametricCurve::getPointSize() const
{
    return (int)points.size();
}

void ParametricCurve::removePoint(int pos)
{
    points.remove((long int)pos);
    types.remove((long int)pos);
}

void ParametricCurve::setPointAt(const ArrayList<Vector3Dd>& p, int pos)
{
    points.get((long int)pos) = p;
}

int ParametricCurve::getNumPieces() const
{
    int sum = 1;
    for (long int i = 1; i < types.size(); ++i) {
        if ( types.get(i) == BREAK ) {
            sum++;
        }
    }
    return sum;
}

double ParametricCurve::matrixTerm(const Matrix4x4d& m, int col, double t)
{
    double vt = 0.0;
    for ( int i = 0; i < 4; ++i ) {
        vt += m.get(i, col) * pow(t, 3 - i);
    }
    return vt;
}

BOOLEAN ParametricCurve::evaluate(int endingSegment, double t, Vector3Dd& outPoint) const
{
    if ( endingSegment < 0 || endingSegment >= (int)types.size() ) {
        return FALSE;
    }

    if ( types.get(endingSegment) == CORNER ) return evaluateLinear(endingSegment, t, outPoint);
    if ( types.get(endingSegment) == QUAD ) return evaluateQuadratic(endingSegment, t, outPoint);
    if ( types.get(endingSegment) == HERMITE ) return evaluateHermite(endingSegment, t, outPoint);
    if ( types.get(endingSegment) == BEZIER ) return evaluateBezier(endingSegment, t, outPoint);
    if ( types.get(endingSegment) == UNRBSPLINE ) return evaluateBspline(endingSegment, t, outPoint);

    return FALSE;
}

BOOLEAN ParametricCurve::evaluateLinear(int nseg, double t, Vector3Dd& outPoint) const
{
    if ( nseg <= 0 || nseg >= (int)points.size()
        || points.get(nseg - 1).size() == 0
        || points.get(nseg).size() == 0 ) {
        return FALSE;
    }

    Vector3Dd p1 = points.get(nseg - 1).get(0);
    Vector3Dd p2 = points.get(nseg).get(0);

    Vector3Dd result = p1.multiply(matrixTerm(LINEAR_MATRIX, 0, t));
    result = result.add(p2.multiply(matrixTerm(LINEAR_MATRIX, 1, t)));
    outPoint = result;
    return TRUE;
}

BOOLEAN ParametricCurve::evaluateQuadratic(int nseg, double t, Vector3Dd& outPoint) const
{
    if ( nseg <= 0 || nseg >= (int)points.size()
        || points.get(nseg - 1).size() == 0
        || points.get(nseg).size() < 2 ) {
        return FALSE;
    }

    Vector3Dd qp0 = points.get(nseg - 1).get(0);
    Vector3Dd qp1 = points.get(nseg).get(1);
    Vector3Dd qp2 = points.get(nseg).get(0);

    Vector3Dd result = qp0.multiply(matrixTerm(BEZIER_MATRIX, 0, t));
    Vector3Dd p1 = qp0.add(qp1.subtract(qp0).multiply(2.0 / 3.0));
    result = result.add(p1.multiply(matrixTerm(BEZIER_MATRIX, 1, t)));

    Vector3Dd p2 = qp1.add(qp2.subtract(qp1).multiply(1.0 / 3.0));
    result = result.add(p2.multiply(matrixTerm(BEZIER_MATRIX, 2, t)));
    result = result.add(qp2.multiply(matrixTerm(BEZIER_MATRIX, 3, t)));

    outPoint = result;
    return TRUE;
}

BOOLEAN ParametricCurve::evaluateHermite(int nseg, double t, Vector3Dd& outPoint) const
{
    if ( nseg <= 0 || nseg >= (int)points.size()
        || points.get(nseg - 1).size() < 3
        || points.get(nseg).size() < 2 ) {
        return FALSE;
    }

    ArrayList<Vector3Dd> start = points.get(nseg - 1);
    ArrayList<Vector3Dd> end = points.get(nseg);

    Vector3Dd result = start.get(0).multiply(matrixTerm(HERMITE_MATRIX, 0, t));
    result = result.add(end.get(0).multiply(matrixTerm(HERMITE_MATRIX, 1, t)));
    result = result.add(start.get(2).multiply(matrixTerm(HERMITE_MATRIX, 2, t)));
    result = result.add(end.get(1).multiply(matrixTerm(HERMITE_MATRIX, 3, t)));

    outPoint = result;
    return TRUE;
}

BOOLEAN ParametricCurve::evaluateBezier(int nseg, double t, Vector3Dd& outPoint) const
{
    if ( nseg <= 0 || nseg >= (int)points.size()
        || points.get(nseg - 1).size() < 3
        || points.get(nseg).size() < 2 ) {
        return FALSE;
    }

    ArrayList<Vector3Dd> start = points.get(nseg - 1);
    ArrayList<Vector3Dd> end = points.get(nseg);

    Vector3Dd result = start.get(0).multiply(matrixTerm(BEZIER_MATRIX, 0, t));
    result = result.add(start.get(2).multiply(matrixTerm(BEZIER_MATRIX, 1, t)));
    result = result.add(end.get(1).multiply(matrixTerm(BEZIER_MATRIX, 2, t)));
    result = result.add(end.get(0).multiply(matrixTerm(BEZIER_MATRIX, 3, t)));

    outPoint = result;
    return TRUE;
}

BOOLEAN ParametricCurve::evaluateBspline(int nseg, double t, Vector3Dd& outPoint) const
{
    if ( points.size() < 4 ) {
        return FALSE;
    }

    Vector3Dd result(0.0, 0.0, 0.0);
    for ( int np = 0; np < 4; ++np ) {
        int idx = nseg - 3 + np;
        if ( idx < 0 || idx >= (int)points.size() || points.get(idx).size() == 0 ) {
            return FALSE;
        }
        double vt = matrixTerm(UNRBSPLINE_MATRIX, np, t);
        result = result.add(points.get(idx).get(0).multiply(vt / 6.0));
    }

    outPoint = result;
    return TRUE;
}

int ParametricCurve::calculatePointPosition(int pin) const
{
    int pout = 0;
    for ( int i = 0; i < (int)types.size() && i < pin; ++i ) {
        if ( types.get(i) == BREAK ) {
            // The next point is the first one of a new piece
            pout = 0;
        }
        else {
            pout++;
        }
    }
    return pout;
}

ArrayList<Vector3Dd> ParametricCurve::calculatePoints(int endingPointForSegment, BOOLEAN withBrokenRects) const
{
    ArrayList<Vector3Dd> pol;

    if ( endingPointForSegment <= 0 || endingPointForSegment >= (int)types.size() ) {
        return pol;
    }

    int relativePoint = calculatePointPosition(endingPointForSegment);
    int t = types.get(endingPointForSegment);

    if ( ((relativePoint <= 2) && t == UNRBSPLINE) || relativePoint <= 0 ) {
        return pol;
    }

    if ( t == CORNER && !withBrokenRects ) {
        if ( points.get(endingPointForSegment - 1).size() != 0 ) pol.add(points.get(endingPointForSegment - 1).get(0));
        if ( points.get(endingPointForSegment).size() != 0 ) pol.add(points.get(endingPointForSegment).get(0));
        return pol;
    }

    Vector3Dd q;
    if ( !evaluate(endingPointForSegment, 0.0, q) ) {
        return pol;
    }
    pol.add(q);

    for ( int i = 1; i <= approximationSteps; ++i ) {
        if ( evaluate(endingPointForSegment, (double)i / (double)approximationSteps, q) ) {
            pol.add(q);
        }
    }

    return pol;
}

void ParametricCurve::getBounds(GeometryBounds& result) const
{
    double minX = 0, minY = 0, minZ = 0, maxX = 0, maxY = 0, maxZ = 0;
    BOOLEAN first = TRUE;
    for (int i = 1; i < (int)types.size(); i++) {
        const ArrayList<Vector3Dd> polyline = calculatePoints(i, FALSE);
        for (long int j = 0; j < polyline.size(); j++) {
            const Vector3Dd p = polyline.get(j);
            const double x = p.x(), y = p.y(), z = p.z();
            if (!Double::isFinite(x) || !Double::isFinite(y) || !Double::isFinite(z)) {
                result.setIndeterminate(); return;
            }
            if (first) {
                minX = maxX = x; minY = maxY = y; minZ = maxZ = z;
                first = FALSE;
            }
            minX = Math::min(minX, x); minY = Math::min(minY, y); minZ = Math::min(minZ, z);
            maxX = Math::max(maxX, x); maxY = Math::max(maxY, y); maxZ = Math::max(maxZ, z);
        }
    }
    if (first) result.setEmpty();
    else result.setFinite(Vector3Dd(minX, minY, minZ), Vector3Dd(maxX, maxY, maxZ));
}

double* ParametricCurve::getMinMax() const
{
    /// OWN: returned to the caller.
    double* minmax = new double[6];
    minmax[0] = minmax[1] = minmax[2] = DBL_MAX;
    minmax[3] = minmax[4] = minmax[5] = -DBL_MAX;

    for ( int i = 1; i < (int)types.size(); ++i ) {
        ArrayList<Vector3Dd> polyline = calculatePoints(i, FALSE);
        for ( long int j = 0; j < polyline.size(); ++j ) {
            Vector3Dd p = polyline.get(j);
            if ( p.x() < minmax[0] ) minmax[0] = p.x();
            if ( p.y() < minmax[1] ) minmax[1] = p.y();
            if ( p.z() < minmax[2] ) minmax[2] = p.z();
            if ( p.x() > minmax[3] ) minmax[3] = p.x();
            if ( p.y() > minmax[4] ) minmax[4] = p.y();
            if ( p.z() > minmax[5] ) minmax[5] = p.z();
        }
    }

    return minmax;
}

// Distance from point `p` to the segment from `p0` to `p1`, which can be a
// single point
static double distanceToSegment(const Vector3Dd& p0, const Vector3Dd& p1, const Vector3Dd& p)
{
    Vector3Dd d = p1.subtract(p0);
    double squaredLength = d.dotProduct(d);
    double t = 0.0;

    if ( squaredLength > 0.0 ) {
        t = p.subtract(p0).dotProduct(d) / squaredLength;
        t = t < 0.0 ? 0.0 : (t > 1.0 ? 1.0 : t);
    }
    return p0.add(d.multiply(t)).subtract(p).length();
}

int ParametricCurve::doContainmentTest(const Vector3Dd& p, double distanceTolerance)
{
    for ( int i = 1; i < (int)types.size(); ++i ) {
        if ( types.get((long int)i) == BREAK ) {
            i++;
            continue;
        }

        ArrayList<Vector3Dd> polyline = calculatePoints(i, FALSE);
        for ( long int j = 0; j + 1 < polyline.size(); ++j ) {
            if ( distanceToSegment(polyline.get(j), polyline.get(j + 1), p) < distanceTolerance ) {
                return LIMIT;
            }
        }
    }

    return OUTSIDE;
}

Calligraphic3DBuffer* ParametricCurve::exportToCalligraphic3DBuffer()
{
    /// OWN: returned to the caller.
    Calligraphic3DBuffer* lines = new Calligraphic3DBuffer();
    int i;
    long j;

    for ( i = 1; i < types.size(); i++ ) {
        if ( types.get(i) == BREAK ) {
            i++;
            continue;
        }
        ArrayList<Vector3Dd> polyline = calculatePoints(i, FALSE);
        for ( j = 0; j + 1 < polyline.size(); j++ ) {
            lines->add3DLine(polyline.get(j), polyline.get(j + 1));
        }
    }
    return lines;
}

const Class ParametricCurve::CLASS = { "ParametricCurve", &Curve::CLASS };

const Class *
ParametricCurve::getClass() const
{
    return &CLASS;
}

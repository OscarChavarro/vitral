#include "vsdk/toolkit/environment/geometry/surface/nurbs/SurfaceGridSampler.h"

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/DifferentiableSurface.h"

/// Longest side of a cell of the grid, compared with the shortest one
static const double LONGEST_CELL = 4.0;
static const int MAXIMUM_BISECTIONS = 6;
/// Times that the cells are checked again after adding lines
static const int MAXIMUM_REFINEMENTS = 4;
static const int MAXIMUM_PARTS = 64;
/// Lines of the surface that are examined to divide the other direction
static const int EXAMINED_LINES = 7;

SurfaceGridSampler::SurfaceGridSampler(
    const DifferentiableSurface& surface, double angularDeflection, double linearDeflection)
    : surface(surface),
      angularDeflection(angularDeflection),
      linearDeflection(linearDeflection),
      uFirst(0.0),
      uLast(0.0),
      vFirst(0.0),
      vLast(0.0),
      uLength(0.0),
      vLength(0.0),
      uScale(0.0),
      vScale(0.0)
{}

void
SurfaceGridSampler::setRange(double uFirst, double uLast, double vFirst, double vLast)
{
    this->uFirst = uFirst;
    this->uLast = uLast;
    this->vFirst = vFirst;
    this->vLast = vLast;
    uLines.clear();
    uLines.add(uFirst);
    uLines.add(uLast);
    vLines.clear();
    vLines.add(vFirst);
    vLines.add(vLast);
    uLength = averageLength(TRUE, uFirst, uLast, vFirst, vLast);
    vLength = averageLength(FALSE, vFirst, vLast, uFirst, uLast);
    uScale = uLength / (uLast - uFirst);
    vScale = vLength / (vLast - vFirst);
}

void
SurfaceGridSampler::divide(const ArrayList<double>& uBreaks, const ArrayList<double>& vBreaks)
{
    uLines = divideDirection(TRUE, uFirst, uLast, vFirst, vLast, uBreaks);
    vLines = divideDirection(FALSE, vFirst, vLast, uFirst, uLast, vBreaks);
    if (uLines.size() <= 2 && vLines.size() <= 2) {
        return;
    }
    const double uCell = uLength / (uLines.size() - 1);
    const double vCell = vLength / (vLines.size() - 1);
    if (uCell > LONGEST_CELL * vCell && vCell > 0.0) {
        // C++ port note: the minimum is taken before the conversion, as the quotient may not fit in an int
        uLines = refineEvenly(
            uLines, (int)Math::min((double)MAXIMUM_PARTS, Math::ceil(uCell / (LONGEST_CELL * vCell))));
    } else if (vCell > LONGEST_CELL * uCell && uCell > 0.0) {
        vLines = refineEvenly(
            vLines, (int)Math::min((double)MAXIMUM_PARTS, Math::ceil(vCell / (LONGEST_CELL * uCell))));
    }
    uScale = (uLines.size() - 1) / (uLast - uFirst);
    vScale = (vLines.size() - 1) / (vLast - vFirst);
}

void
SurfaceGridSampler::refineCells()
{
    for (int refinement = 0; refinement < MAXIMUM_REFINEMENTS; refinement++) {
        ArrayList<BOOLEAN> uMarks;
        ArrayList<BOOLEAN> vMarks;
        long i;
        long j;
        for (i = 0; i + 1 < uLines.size(); i++) {
            uMarks.add(FALSE);
        }
        for (j = 0; j + 1 < vLines.size(); j++) {
            vMarks.add(FALSE);
        }
        BOOLEAN close = TRUE;
        for (i = 0; i + 1 < uLines.size(); i++) {
            for (j = 0; j + 1 < vLines.size(); j++) {
                BOOLEAN alongU = TRUE;
                if (!isCellClose(uLines.get(i), uLines.get(i + 1), vLines.get(j), vLines.get(j + 1), alongU)) {
                    close = FALSE;
                    if (alongU) {
                        uMarks.set(i, TRUE);
                    } else {
                        vMarks.set(j, TRUE);
                    }
                }
            }
        }
        if (close) {
            return;
        }
        uLines = halve(uLines, uMarks);
        vLines = halve(vLines, vMarks);
    }
}

/**
@param outAlongU receives the direction to divide when the result is false:
the one whose middle line is farther from its chord, or the longest one if
the cell is only twisted
*/
BOOLEAN
SurfaceGridSampler::isCellClose(double uStart, double uEnd, double vStart, double vEnd, BOOLEAN& outAlongU) const
{
    const Vector3Dd origin = evaluatePoint(uStart, vStart);
    const Vector3Dd uCorner = evaluatePoint(uEnd, vStart);
    const Vector3Dd vCorner = evaluatePoint(uStart, vEnd);
    const Vector3Dd opposite = evaluatePoint(uEnd, vEnd);
    const double uMiddle = (uStart + uEnd) / 2.0;
    const double vMiddle = (vStart + vEnd) / 2.0;
    const Vector3Dd center = evaluatePoint(uMiddle, vMiddle);

    BOOLEAN close = deflectionOfChord(origin, opposite, center) <= linearDeflection;
    const Vector3Dd corners[2] = {uCorner, vCorner};
    for (int i = 0; i < 2 && close; i++) {
        // The center of the triangle with the origin, the opposite corner and this one
        const double uCenter = i == 0 ? (uStart + 2.0 * uEnd) / 3.0 : (2.0 * uStart + uEnd) / 3.0;
        const double vCenter = i == 0 ? (2.0 * vStart + vEnd) / 3.0 : (vStart + 2.0 * vEnd) / 3.0;
        const Vector3Dd normal = corners[i].subtract(origin).crossProduct(opposite.subtract(origin));
        const double length = normal.length();
        // Without area, its points are the ones of the chords
        if (length > 0.0) {
            const Vector3Dd toPoint = evaluatePoint(uCenter, vCenter).subtract(origin);
            close = Math::abs(toPoint.dotProduct(normal)) / length <= linearDeflection;
        }
    }
    if (close) {
        return TRUE;
    }
    const double uDeflection =
        deflectionOfChord(evaluatePoint(uStart, vMiddle), evaluatePoint(uEnd, vMiddle), center);
    const double vDeflection =
        deflectionOfChord(evaluatePoint(uMiddle, vStart), evaluatePoint(uMiddle, vEnd), center);
    if (Math::max(uDeflection, vDeflection) > linearDeflection / 4.0) {
        outAlongU = uDeflection >= vDeflection;
    } else {
        outAlongU = origin.distance(uCorner) + vCorner.distance(opposite) >=
            origin.distance(vCorner) + uCorner.distance(opposite);
    }
    return FALSE;
}

double
SurfaceGridSampler::deflectionOfChord(const Vector3Dd& start, const Vector3Dd& end, const Vector3Dd& point)
{
    const Vector3Dd chord = end.subtract(start);
    const Vector3Dd toPoint = point.subtract(start);
    const double length = chord.length();
    return length > 0.0 ? chord.crossProduct(toPoint).length() / length : toPoint.length();
}

/**
@return the parameters, with a new one in the middle of each marked interval
*/
ArrayList<double>
SurfaceGridSampler::halve(const ArrayList<double>& parameters, const ArrayList<BOOLEAN>& marks)
{
    ArrayList<double> result;
    for (long i = 0; i < parameters.size(); i++) {
        result.add(parameters.get(i));
        if (i < marks.size() && marks.get(i)) {
            result.add((parameters.get(i) + parameters.get(i + 1)) / 2.0);
        }
    }
    return result;
}

Vector3Dd
SurfaceGridSampler::evaluateNormal(double u, double v) const
{
    Vector3Dd normal;
    const double step = 1.0e-3;
    const double closerU = u + step * ((uFirst + uLast) / 2.0 - u);
    const double closerV = v + step * ((vFirst + vLast) / 2.0 - v);
    if (computeNormal(u, v, normal) || computeNormal(u, closerV, normal) || computeNormal(closerU, v, normal) ||
        computeNormal(closerU, closerV, normal)) {
        return normal;
    }
    return Vector3Dd(0, 0, 1);
}

Vector3Dd
SurfaceGridSampler::evaluatePoint(double u, double v) const
{
    return surface.evaluatePoint(u, v);
}

void
SurfaceGridSampler::computeFirstDerivatives(double u, double v, Vector3Dd& derivativeU, Vector3Dd& derivativeV) const
{
    Vector3Dd point;
    surface.computeUpToFirstDerivative(u, v, point, derivativeU, derivativeV);
}

/**
@return false where the derivatives are null or parallel
*/
BOOLEAN
SurfaceGridSampler::computeNormal(double u, double v, Vector3Dd& normal) const
{
    Vector3Dd derivativeU;
    Vector3Dd derivativeV;
    computeFirstDerivatives(u, v, derivativeU, derivativeV);
    normal = derivativeU.crossProduct(derivativeV);
    const double length = normal.length();
    if (length <= 1.0e-9 * (derivativeU.lengthSquared() + derivativeV.lengthSquared()) || length <= 0.0) {
        return FALSE;
    }
    normal = Vector3Dd(normal.x() / length, normal.y() / length, normal.z() / length);
    return TRUE;
}

/**
@return true if a stretch of a line of the surface is well replaced by a
segment: its normal turns less than the angular deflection, and its points
are closer to it than the linear one
*/
BOOLEAN
SurfaceGridSampler::isNearlyFlat(BOOLEAN alongU, double first, double last, double other) const
{
    Vector3Dd points[5];
    Vector3Dd firstNormal;
    BOOLEAN hasFirstNormal = FALSE;
    const double limit = Math::cos(angularDeflection * 1.001);
    int i;
    for (i = 0; i < 5; i++) {
        const double parameter = first + (last - first) * i / 4.0;
        const double u = alongU ? parameter : other;
        const double v = alongU ? other : parameter;
        points[i] = evaluatePoint(u, v);
        Vector3Dd normal;
        if (!computeNormal(u, v, normal)) {
            continue;
        }
        if (!hasFirstNormal) {
            firstNormal = normal;
            hasFirstNormal = TRUE;
        } else if (firstNormal.dotProduct(normal) < limit) {
            return FALSE;
        }
    }
    for (i = 1; i < 4; i++) {
        if (deflectionOfChord(points[0], points[4], points[i]) > linearDeflection) {
            return FALSE;
        }
    }
    return TRUE;
}

/**
@return true if all the equal parts of a stretch are nearly flat, on all the
examined lines
*/
BOOLEAN
SurfaceGridSampler::areNearlyFlat(
    BOOLEAN alongU, double first, double last, int parts, double otherFirst, double otherLast) const
{
    for (int part = 0; part < parts; part++) {
        const double start = first + (last - first) * part / parts;
        const double end = first + (last - first) * (part + 1) / parts;
        for (int line = 0; line < EXAMINED_LINES; line++) {
            const double other = otherFirst + (otherLast - otherFirst) * (line + 0.5) / EXAMINED_LINES;
            if (!isNearlyFlat(alongU, start, end, other)) {
                return FALSE;
            }
        }
    }
    return TRUE;
}

ArrayList<double>
SurfaceGridSampler::divideDirection(BOOLEAN alongU, double first, double last, double otherFirst, double otherLast,
    const ArrayList<double>& breaks) const
{
    ArrayList<double> stretches;
    stretches.add(first);
    const double margin = 1.0e-6 * (last - first);
    long i;
    for (i = 0; i < breaks.size(); i++) {
        if (breaks.get(i) > stretches.get(stretches.size() - 1) + margin && breaks.get(i) < last - margin) {
            stretches.add(breaks.get(i));
        }
    }
    stretches.add(last);

    ArrayList<double> result;
    result.add(first);
    for (i = 0; i + 1 < stretches.size(); i++) {
        // The same number of parts in all the stretch: twice the previous one until all of them are flat
        const double start = stretches.get(i);
        const double end = stretches.get(i + 1);
        // Where a stretch ends at a corner, the normal is the one of this side
        const double inside = 1.0e-9 * (end - start);
        const double examinedStart = i > 0 ? start + inside : start;
        const double examinedEnd = i + 2 < stretches.size() ? end - inside : end;
        int parts = 1;
        for (int bisection = 0; bisection < MAXIMUM_BISECTIONS; bisection++) {
            if (areNearlyFlat(alongU, examinedStart, examinedEnd, parts, otherFirst, otherLast)) {
                break;
            }
            parts *= 2;
        }
        for (int part = 1; part <= parts; part++) {
            result.add(start + (end - start) * part / parts);
        }
    }
    return result;
}

double
SurfaceGridSampler::averageLength(BOOLEAN alongU, double first, double last, double otherFirst, double otherLast) const
{
    double sum = 0.0;
    for (int line = 0; line < 3; line++) {
        const double other = otherFirst + (otherLast - otherFirst) * (line + 0.5) / 3.0;
        Vector3Dd previous;
        for (int i = 0; i <= 8; i++) {
            const double parameter = first + (last - first) * i / 8.0;
            const Vector3Dd point = evaluatePoint(alongU ? parameter : other, alongU ? other : parameter);
            if (i > 0) {
                sum += point.distance(previous) / 3.0;
            }
            previous = point;
        }
    }
    return sum;
}

ArrayList<double>
SurfaceGridSampler::refineEvenly(const ArrayList<double>& parameters, int parts)
{
    ArrayList<double> result;
    result.add(parameters.get(0));
    for (long i = 0; i + 1 < parameters.size(); i++) {
        const double start = parameters.get(i);
        const double end = parameters.get(i + 1);
        for (int part = 1; part <= parts; part++) {
            result.add(start + (end - start) * part / parts);
        }
    }
    return result;
}

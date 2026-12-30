// Copyright (c) 2000-2004
// Utrecht University (The Netherlands),
// ETH Zurich (Switzerland),
// INRIA Sophia-Antipolis (France),
// Max-Planck-Institute Saarbruecken (Germany),
// and Tel-Aviv University (Israel).  All rights reserved.
//
// This file is based on the 2D kernel of CGAL (www.cgal.org)
//
// SPDX-License-Identifier: LGPL-3.0-or-later
//
// Author(s) of the original code: Herve Bronnimann, Andreas Fabri,
// Geert-Jan Giezeman, Sylvain Pion, Stefan Schirra, Sven Schoenherr

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar;

import vsdk.toolkit.common.VSDKFatalException;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.scene.csg.CsgDyadic;

/**
Measures and new points. They are evaluated in double precision and their
rounding errors are part of the result of the triangulations: the order of
the operations matters.
*/
public class _PlanarConstructions {
    /**
    Point where two segments cross each other in their interiors. The segments
    p0p1 and q0q1 go from left to right, and p0 is not to the right of q0.
    */
    private static Vector2Dd crossingPoint(Vector2Dd p0, Vector2Dd p1, Vector2Dd q0, Vector2Dd q1) {
        if (p0.x() == p1.x() && q0.y() == q1.y()) {
            return new Vector2Dd(p0.x(), q0.y());
        }
        if (p0.y() == p1.y() && q0.x() == q1.x()) {
            return new Vector2Dd(q0.x(), p0.y());
        }
        double px = p0.x() - p1.x();
        double py = p0.y() - p1.y();
        double qx = q1.x() - q0.x();
        double qy = q1.y() - q0.y();
        double lx = q1.x() - p1.x();
        double ly = q1.y() - p1.y();
        double weight = Math.fma(lx, qy, -ly * qx) / Math.fma(px, qy, -py * qx);
        if (Double.isNaN(weight)) {
            weight = 0.5;
        } else if (weight < 0.0) {
            weight = 0.0;
        } else if (weight > 1.0) {
            weight = 1.0;
        }
        double otherWeight = 1.0 - weight;
        return new Vector2Dd(weight * p0.x() + otherWeight * p1.x(), weight * p0.y() + otherWeight * p1.y());
    }

    /** Both segments go from left to right and p0 < q0 <= p1 in lexicographic order. */
    private static boolean intersectOrdered(
        Vector2Dd p0, Vector2Dd p1, Vector2Dd q0, Vector2Dd q1, Vector2Dd point) {
        int startSide = _PlanarPredicates.orientation(p0, p1, q0);
        if (_PlanarPredicates.compareXY(p1, q1) < 0) {
            // The left end of q is in the range of p, and the right end of p is in
            // the range of q.
            int endSide = _PlanarPredicates.orientation(q0, q1, p1);
            if (startSide == 0) {
                if (endSide == 0) {
                    return false;
                }
                point.set(q0);
                return true;
            }
            if (endSide == 0) {
                point.set(p1);
                return true;
            }
            if (startSide != endSide) {
                return false;
            }
        } else {
            // The whole q is in the range of p.
            int endSide = _PlanarPredicates.orientation(p0, p1, q1);
            if (startSide == 0) {
                if (endSide == 0) {
                    return false;
                }
                point.set(q0);
                return true;
            }
            if (endSide == 0) {
                point.set(q1);
                return true;
            }
            if (startSide == endSide) {
                return false;
            }
        }
        point.set(crossingPoint(p0, p1, q0, q1));
        return true;
    }

    private static void check(boolean succeeded) {
        if (!succeeded) {
            throw new VSDKFatalException("The coordinates of the points must be finite");
        }
    }

    /** result = (a - b) * (c - d) */
    private static void multiplyDifferences(double a, double b, double c, double d, CsgDyadic result) {
        CsgDyadic x = new CsgDyadic();
        CsgDyadic y = new CsgDyadic();
        CsgDyadic first = new CsgDyadic();
        CsgDyadic second = new CsgDyadic();
        check(CsgDyadic.fromDouble(a, x) && CsgDyadic.fromDouble(b, y) && CsgDyadic.subtract(x, y, first));
        check(CsgDyadic.fromDouble(c, x) && CsgDyadic.fromDouble(d, y) && CsgDyadic.subtract(x, y, second));
        check(CsgDyadic.multiply(first, second, result));
    }

    /** result = determinant of the vectors from a to b and from c to d */
    private static void exactDeterminant(
        Vector2Dd a, Vector2Dd b, Vector2Dd c, Vector2Dd d, CsgDyadic result) {
        CsgDyadic first = new CsgDyadic();
        CsgDyadic second = new CsgDyadic();
        multiplyDifferences(b.x(), a.x(), d.y(), c.y(), first);
        multiplyDifferences(b.y(), a.y(), d.x(), c.x(), second);
        check(CsgDyadic.subtract(first, second, result));
    }

    /**
    Number closest to (firstWeight*first + secondWeight*second) / (firstWeight + secondWeight),
    for weights that are not negative and whose sum is positive.
    */
    private static double closestToAverage(
        double first, CsgDyadic firstWeight, double second, CsgDyadic secondWeight) {
        CsgDyadic numerator = new CsgDyadic();
        CsgDyadic denominator = new CsgDyadic();
        CsgDyadic number = new CsgDyadic();
        CsgDyadic product = new CsgDyadic();
        check(CsgDyadic.fromDouble(first, number) && CsgDyadic.multiply(firstWeight, number, numerator) &&
            CsgDyadic.fromDouble(second, number) && CsgDyadic.multiply(secondWeight, number, product) &&
            CsgDyadic.add(numerator, product, numerator) &&
            CsgDyadic.add(firstWeight, secondWeight, denominator));

        // Binary search between the two numbers, until there is not any other
        // number in between.
        double low = first < second ? first : second;
        double high = first < second ? second : first;
        CsgDyadic difference = new CsgDyadic();
        while (true) {
            double gap = high - low;
            double middle = Double.isFinite(gap) ? low + gap / 2.0 : low / 2.0 + high / 2.0;
            if (!(low < middle && middle < high)) {
                break;
            }
            check(CsgDyadic.fromDouble(middle, number) && CsgDyadic.multiply(number, denominator, product) &&
                CsgDyadic.subtract(numerator, product, difference));
            if (difference.getSign() == 0) {
                return middle;
            }
            if (difference.getSign() > 0) {
                low = middle;
            } else {
                high = middle;
            }
        }

        // Compare twice the exact value with low + high.
        CsgDyadic sum = new CsgDyadic();
        check(CsgDyadic.fromDouble(low, number) && CsgDyadic.fromDouble(high, sum) &&
            CsgDyadic.add(number, sum, sum) && CsgDyadic.multiply(sum, denominator, product) &&
            CsgDyadic.add(numerator, numerator, numerator) &&
            CsgDyadic.subtract(numerator, product, difference));
        return difference.getSign() > 0 ? high : low;
    }

    /** Difference of the products of the diagonals of the matrix (ux uy; vx vy). */
    public static double determinant(double ux, double uy, double vx, double vy) {
        return ux * vy - vx * uy;
    }

    public static double dotProduct(Vector2Dd u, Vector2Dd v) {
        return u.x() * v.x() + u.y() * v.y();
    }

    /** Positive for counterclockwise triangles. */
    public static double signedArea(Vector2Dd p, Vector2Dd q, Vector2Dd r) {
        return determinant(q.x() - p.x(), q.y() - p.y(), r.x() - p.x(), r.y() - p.y()) / 2.0;
    }

    public static double squaredDistance(Vector2Dd p, Vector2Dd q) {
        return p.subtract(q).lengthSquared();
    }

    public static double squaredDistance(Vector2Dd point, _PlanarLine line) {
        double value = line.getXCoefficient() * point.x() + line.getYCoefficient() * point.y() + line.getConstantCoefficient();
        return value * value /
            (line.getXCoefficient() * line.getXCoefficient() + line.getYCoefficient() * line.getYCoefficient());
    }

    public static double squaredDistance(Vector2Dd point, _PlanarSegment segment) {
        Vector2Dd toPoint = point.subtract(segment.getSource());
        Vector2Dd toTarget = segment.getTarget().subtract(segment.getSource());
        double projection = dotProduct(toPoint, toTarget);
        if (projection <= 0.0) {
            return toPoint.lengthSquared();
        }
        if (projection > toTarget.lengthSquared()) {
            return squaredDistance(point, segment.getTarget());
        }
        return squaredDistance(point, new _PlanarLine(segment.getSource(), segment.getTarget()));
    }

    public static Vector2Dd midpoint(Vector2Dd p, Vector2Dd q) {
        return new Vector2Dd((p.x() + q.x()) / 2.0, (p.y() + q.y()) / 2.0);
    }

    public static Vector2Dd centroid(Vector2Dd p, Vector2Dd q, Vector2Dd r) {
        return new Vector2Dd((p.x() + q.x() + r.x()) / 3.0, (p.y() + q.y() + r.y()) / 3.0);
    }

    public static Vector2Dd circumcenter(Vector2Dd p, Vector2Dd q, Vector2Dd r) {
        // Intersection of the bisectors, relative to p.
        Vector2Dd pq = q.subtract(p);
        Vector2Dd pr = r.subtract(p);
        double q2 = pq.lengthSquared();
        double r2 = pr.lengthSquared();
        double denominator = 2.0 * determinant(pq.x(), pq.y(), pr.x(), pr.y());
        double x = determinant(pr.y(), pq.y(), r2, q2) / denominator;
        double y = -determinant(pr.x(), pq.x(), r2, q2) / denominator;
        return new Vector2Dd(x + p.x(), y + p.y());
    }

    /**
    Returns false, without changing the point, when there is not a single
    point in common or it is too far to be represented.
    */
    public static boolean intersect(_PlanarLine line, _PlanarLine other, Vector2Dd point) {
        double denominator = line.getXCoefficient() * other.getYCoefficient() - other.getXCoefficient() * line.getYCoefficient();
        if (denominator == 0.0) {
            return false;
        }
        double x =
            (line.getYCoefficient() * other.getConstantCoefficient() - other.getYCoefficient() * line.getConstantCoefficient()) /
            denominator;
        double y =
            (other.getXCoefficient() * line.getConstantCoefficient() - line.getXCoefficient() * other.getConstantCoefficient()) /
            denominator;
        if (!Double.isFinite(x) || !Double.isFinite(y)) {
            return false;
        }
        point.set(x, y);
        return true;
    }

    /**
    Returns false, without changing the point, when there is not a single
    point in common. The answer is exact; the point is rounded.
    */
    public static boolean intersect(_PlanarSegment segment, _PlanarSegment other, Vector2Dd point) {
        boolean isForward = _PlanarPredicates.compareXY(segment.getSource(), segment.getTarget()) < 0;
        Vector2Dd p0 = isForward ? segment.getSource() : segment.getTarget();
        Vector2Dd p1 = isForward ? segment.getTarget() : segment.getSource();
        boolean isOtherForward = _PlanarPredicates.compareXY(other.getSource(), other.getTarget()) < 0;
        Vector2Dd q0 = isOtherForward ? other.getSource() : other.getTarget();
        Vector2Dd q1 = isOtherForward ? other.getTarget() : other.getSource();

        // In the lexicographic order, the segments have to overlap.
        if (_PlanarPredicates.compareXY(p1, q0) < 0 || _PlanarPredicates.compareXY(q1, p0) < 0) {
            return false;
        }
        int startOrder = _PlanarPredicates.compareXY(p0, q0);
        int endOrder = _PlanarPredicates.compareXY(p1, q1);
        if (startOrder == 0) {
            if (endOrder == 0 || _PlanarPredicates.orientation(p0, p1, q1) == 0) {
                return false;
            }
            point.set(p0);
            return true;
        }
        if (endOrder == 0) {
            if (_PlanarPredicates.orientation(p0, p1, q0) == 0) {
                return false;
            }
            point.set(p1);
            return true;
        }
        if (_PlanarPredicates.areEqual(p1, q0)) {
            point.set(p1);
            return true;
        }
        if (_PlanarPredicates.areEqual(q1, p0)) {
            point.set(p0);
            return true;
        }
        return startOrder < 0 ? intersectOrdered(p0, p1, q0, q1, point) :
                                intersectOrdered(q0, q1, p0, p1, point);
    }

    /**
    Point in common of two segments that cross each other. Each coordinate is
    the double precision number closest to the exact one. It is much slower
    than the other functions.
    */
    public static Vector2Dd closestToCrossing(_PlanarSegment segment, _PlanarSegment other) {
        // Each end is weighted by its side to the other segment.
        Vector2Dd p = segment.getSource();
        Vector2Dd q = segment.getTarget();
        CsgDyadic sourceWeight = new CsgDyadic();
        CsgDyadic targetWeight = new CsgDyadic();
        exactDeterminant(other.getSource(), other.getTarget(), other.getSource(), q, sourceWeight);
        exactDeterminant(other.getSource(), other.getTarget(), p, other.getSource(), targetWeight);
        if (sourceWeight.getSign() < 0 || targetWeight.getSign() < 0) {
            sourceWeight.negate();
            targetWeight.negate();
        }
        return new Vector2Dd(closestToAverage(p.x(), sourceWeight, q.x(), targetWeight),
            closestToAverage(p.y(), sourceWeight, q.y(), targetWeight));
    }
}

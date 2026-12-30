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

// References:
// [MELQ2007] Melquiond, G. and Pion, S. "Formally certified floating-point
//     filters for homogeneous geometric predicates". RAIRO Theoretical
//     Informatics and Applications 41(1), 2007, pp. 57-69.
// [BRON2001] Bronnimann, H., Burnikel, C. and Pion, S. "Interval arithmetic
//     yields efficient dynamic filters for computational geometry". Discrete
//     Applied Mathematics 109(1-2), 2001, pp. 25-47.
// [TOUR2010b] Tournois, J., Alliez, P. and Devillers, O. "2D Centroidal Voronoi
//     Tessellations with Constraints". Numerical Mathematics: Theory, Methods
//     and Applications 3(2), 2010, pp. 212-222.

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar;

import java.util.function.DoubleFunction;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;

/**
Exact predicates for points with finite coordinates: the answer is the sign
of an expression as if it had been evaluated without rounding errors. Signs
are returned as -1, 0 or 1.
*/
public class _PlanarPredicates {
    /*
    Each predicate is the sign of a polynomial, that is found by the first evaluation that can certify
    it. It is a cascade of filters as described in section [BRON2001].2, from the cheapest one to the
    exact computation:
    - semi-static filter: plain double precision with a bound of its error, that depends on the
      magnitude of the coordinates. Only for the predicates used the most, `orientation` and
      `sideOfOrientedCircle`, following algorithm [MELQ2007].2 and section [MELQ2007].4.1.
    - dynamic filter: interval arithmetic, with `_IntervalNumber`, as described in sections
      [BRON2001].3.1 and [BRON2001].3.2.
    - exact arithmetic, with `_ExactNumber`.

    The polynomials are written once, as generics on the type of the number, for the two last steps.
    The same three steps are the combination "our filter + interval + exact" of section [MELQ2007].4.4,
    whose measures show the advantage of the first one.
    */

    private static <Number extends _PlanarNumber<Number>> Number determinant(
        _Coordinates<Number> u, _Coordinates<Number> v) {
        return u.getX().multiply(v.getY()).subtract(u.getY().multiply(v.getX()));
    }

    private static <Number extends _PlanarNumber<Number>> Number dotProduct(
        _Coordinates<Number> u, _Coordinates<Number> v) {
        return u.getX().multiply(v.getX()).add(u.getY().multiply(v.getY()));
    }

    private static <Number extends _PlanarNumber<Number>> boolean findOrientation(
        DoubleFunction<Number> numberType, Vector2Dd p, Vector2Dd q, Vector2Dd r, int[] sign) {
        _Coordinates<Number> origin = new _Coordinates<>(p, numberType);
        _Coordinates<Number> pq = new _Coordinates<>(origin, new _Coordinates<>(q, numberType));
        _Coordinates<Number> pr = new _Coordinates<>(origin, new _Coordinates<>(r, numberType));
        return determinant(pq, pr).findSign(sign);
    }

    private static <Number extends _PlanarNumber<Number>> boolean findSideOfOrientedCircle(
        DoubleFunction<Number> numberType, Vector2Dd p, Vector2Dd q, Vector2Dd r, Vector2Dd t, int[] sign) {
        _Coordinates<Number> origin = new _Coordinates<>(p, numberType);
        _Coordinates<Number> other = new _Coordinates<>(q, numberType);
        _Coordinates<Number> pq = new _Coordinates<>(origin, other);
        _Coordinates<Number> pr = new _Coordinates<>(origin, new _Coordinates<>(r, numberType));
        _Coordinates<Number> pt = new _Coordinates<>(origin, new _Coordinates<>(t, numberType));
        _Coordinates<Number> qr = new _Coordinates<>(other, new _Coordinates<>(r, numberType));
        _Coordinates<Number> qt = new _Coordinates<>(other, new _Coordinates<>(t, numberType));
        Number result = determinant(pq, pt)
                            .multiply(dotProduct(pr, qr))
                            .subtract(determinant(pq, pr).multiply(dotProduct(pt, qt)));
        return result.findSign(sign);
    }

    private static <Number extends _PlanarNumber<Number>> boolean findAngle(
        DoubleFunction<Number> numberType, Vector2Dd p, Vector2Dd q, Vector2Dd r, int[] sign) {
        _Coordinates<Number> apex = new _Coordinates<>(q, numberType);
        _Coordinates<Number> qp = new _Coordinates<>(apex, new _Coordinates<>(p, numberType));
        _Coordinates<Number> qr = new _Coordinates<>(apex, new _Coordinates<>(r, numberType));
        return dotProduct(qp, qr).findSign(sign);
    }

    private static <Number extends _PlanarNumber<Number>> boolean findDistanceOrder(
        DoubleFunction<Number> numberType, Vector2Dd p, Vector2Dd q, Vector2Dd r, int[] sign) {
        _Coordinates<Number> origin = new _Coordinates<>(p, numberType);
        _Coordinates<Number> pq = new _Coordinates<>(origin, new _Coordinates<>(q, numberType));
        _Coordinates<Number> pr = new _Coordinates<>(origin, new _Coordinates<>(r, numberType));
        return dotProduct(pq, pq).subtract(dotProduct(pr, pr)).findSign(sign);
    }

    /**
    Predicate P from section [TOUR2010b].2, that does not construct the circumcenter. The article
    does not give its polynomial: it is the orientation of the ends of the segment and the
    circumcenter, multiplied by the denominator of the circumcenter, that is positive.
    */
    private static <Number extends _PlanarNumber<Number>> boolean findSideOfCircumcenter(
        DoubleFunction<Number> numberType, _PlanarSegment segment, _PlanarTriangle triangle, int[] sign) {
        // Everything is relative to the first corner of the triangle, where the
        // circumcenter is (q2*r.y - r2*q.y, r2*q.x - q2*r.x) / (2*determinant(q, r)),
        // with q2 and r2 the squared lengths of q and r.
        _Coordinates<Number> origin = new _Coordinates<>(triangle.getCorners()[0], numberType);
        _Coordinates<Number> q =
            new _Coordinates<>(origin, new _Coordinates<>(triangle.getCorners()[1], numberType));
        _Coordinates<Number> r =
            new _Coordinates<>(origin, new _Coordinates<>(triangle.getCorners()[2], numberType));
        _Coordinates<Number> source = new _Coordinates<>(segment.getSource(), numberType);
        _Coordinates<Number> start = new _Coordinates<>(origin, source);
        _Coordinates<Number> direction =
            new _Coordinates<>(source, new _Coordinates<>(segment.getTarget(), numberType));
        Number doubleArea = determinant(q, r);
        Number result = dotProduct(r, r)
                            .multiply(dotProduct(direction, q))
                            .subtract(dotProduct(q, q).multiply(dotProduct(direction, r)))
                            .subtract(doubleArea.add(doubleArea).multiply(determinant(direction, start)));
        return result.findSign(sign);
    }

    private static int compare(double a, double b) {
        return a < b ? -1 : (a > b ? 1 : 0);
    }

    private static double smaller(double a, double b) {
        return b < a ? b : a;
    }

    private static double larger(double a, double b) {
        return a < b ? b : a;
    }

    /**
    Whether the points have the same coordinates. Positive and negative zeros are equal, that is
    the difference with `Vector2Dd.equals`.
    */
    public static boolean areEqual(Vector2Dd p, Vector2Dd q) {
        return p.x() == q.x() && p.y() == q.y();
    }

    public static int compareX(Vector2Dd p, Vector2Dd q) {
        return compare(p.x(), q.x());
    }

    public static int compareY(Vector2Dd p, Vector2Dd q) {
        return compare(p.y(), q.y());
    }

    /** Lexicographic order: first x, then y. */
    public static int compareXY(Vector2Dd p, Vector2Dd q) {
        int order = compare(p.x(), q.x());
        return order != 0 ? order : compare(p.y(), q.y());
    }

    /**
    Positive when p, q, r turn counterclockwise, 0 when they are collinear.

    Its first step is the semi-static filter of section [MELQ2007].2.3, following algorithm
    [MELQ2007].2:
    - `xExtent` and `yExtent` are the maximum differences in x and in y.
    - `smallest` equal to 0 certifies that the points are collinear (section [MELQ2007].3.1).
    - The limits of `smallest` and `largest` discard the underflows and the overflows (sections
      [MELQ2007].3.2.3 and [MELQ2007].3.4).
    - `errorBound` is the bound δ of the rounding errors (sections [MELQ2007].3.2 and
      [MELQ2007].3.3).

    The factor of the bound is the one of CGAL, 8.8872057372592798e-16. It is slightly larger than
    the one that the article proves, 8.8872057372592758e-16, so the filter is still valid.
    */
    public static int orientation(Vector2Dd p, Vector2Dd q, Vector2Dd r) {
        double pqx = q.x() - p.x();
        double pqy = q.y() - p.y();
        double prx = r.x() - p.x();
        double pry = r.y() - p.y();
        double xExtent = larger(Math.abs(pqx), Math.abs(prx));
        double yExtent = larger(Math.abs(pqy), Math.abs(pry));
        double smallest = smaller(xExtent, yExtent);
        double largest = larger(xExtent, yExtent);
        if (smallest == 0.0) {
            return 0;
        }

        // The limits avoid underflows and overflows.
        if (smallest >= 1e-146 && largest < 1e153) {
            double determinant = pqx * pry - prx * pqy;
            double errorBound = 8.8872057372592798e-16 * smallest * largest;
            if (determinant > errorBound) {
                return 1;
            }
            if (determinant < -errorBound) {
                return -1;
            }
        }

        int[] sign = {0};
        if (!findOrientation(_IntervalNumber::new, p, q, r, sign)) {
            findOrientation(_ExactNumber::new, p, q, r, sign);
        }
        return sign[0];
    }

    /**
    Positive when t is inside of the circle through p, q, r, for
    counterclockwise p, q, r. The sign is the opposite for clockwise ones.

    The same filter for the incircle predicate, that is one of the homogeneous polynomials to which
    section [MELQ2007].4.1 extends the one of the orientation. The article does not give its
    constants: they are the ones of CGAL.
    */
    public static int sideOfOrientedCircle(Vector2Dd p, Vector2Dd q, Vector2Dd r, Vector2Dd t) {
        double pqx = q.x() - p.x();
        double pqy = q.y() - p.y();
        double prx = r.x() - p.x();
        double pry = r.y() - p.y();
        double ptx = t.x() - p.x();
        double pty = t.y() - p.y();
        double qtx = t.x() - q.x();
        double qty = t.y() - q.y();
        double qrx = r.x() - q.x();
        double qry = r.y() - q.y();
        double xExtent = larger(Math.abs(pqx), Math.abs(prx));
        xExtent = larger(xExtent, larger(Math.abs(ptx), larger(Math.abs(qtx), Math.abs(qrx))));
        double yExtent = larger(Math.abs(pqy), Math.abs(pry));
        yExtent = larger(yExtent, larger(Math.abs(pty), larger(Math.abs(qty), Math.abs(qry))));
        double smallest = smaller(xExtent, yExtent);
        double largest = larger(xExtent, yExtent);
        if (smallest == 0.0) {
            return 0;
        }

        // The limits avoid underflows and overflows.
        if (smallest >= 1e-73 && largest < 1e76) {
            double determinant = (pqx * pty - pqy * ptx) * (prx * qrx + pry * qry) -
                (pqx * pry - pqy * prx) * (ptx * qtx + pty * qty);
            double errorBound = 8.8878565762001373e-15 * smallest * largest * (largest * largest);
            if (determinant > errorBound) {
                return 1;
            }
            if (determinant < -errorBound) {
                return -1;
            }
        }

        int[] sign = {0};
        if (!findSideOfOrientedCircle(_IntervalNumber::new, p, q, r, t, sign)) {
            findSideOfOrientedCircle(_ExactNumber::new, p, q, r, t, sign);
        }
        return sign[0];
    }

    /**
    Angle p, q, r with its apex at q: -1 when it is obtuse, 0 when it is
    right and 1 when it is acute.
    */
    public static int angle(Vector2Dd p, Vector2Dd q, Vector2Dd r) {
        int[] sign = {0};
        if (!findAngle(_IntervalNumber::new, p, q, r, sign)) {
            findAngle(_ExactNumber::new, p, q, r, sign);
        }
        return sign[0];
    }

    /** Negative when q is closer to p than r. */
    public static int compareDistance(Vector2Dd p, Vector2Dd q, Vector2Dd r) {
        int[] sign = {0};
        if (!findDistanceOrder(_IntervalNumber::new, p, q, r, sign)) {
            findDistanceOrder(_ExactNumber::new, p, q, r, sign);
        }
        return sign[0];
    }

    /**
    Positive when the circumcenter of a counterclockwise triangle is to the
    left of the line that supports the segment.
    */
    public static int sideOfCircumcenter(_PlanarSegment segment, _PlanarTriangle triangle) {
        int[] sign = {0};
        if (!findSideOfCircumcenter(_IntervalNumber::new, segment, triangle, sign)) {
            findSideOfCircumcenter(_ExactNumber::new, segment, triangle, sign);
        }
        return sign[0];
    }

    /** Whether the segment and the box have some point in common. */
    public static boolean intersects(_PlanarBox box, _PlanarSegment segment) {
        Vector2Dd p = segment.getSource();
        Vector2Dd q = segment.getTarget();
        if (larger(p.x(), q.x()) < box.getXMin() || smaller(p.x(), q.x()) > box.getXMax() || larger(p.y(), q.y()) < box.getYMin() ||
            smaller(p.y(), q.y()) > box.getYMax()) {
            return false;
        }

        // The line of the segment only misses the box when it leaves the four
        // corners strictly on the same side.
        int side = orientation(p, q, new Vector2Dd(box.getXMin(), box.getYMin()));
        return side == 0 || side != orientation(p, q, new Vector2Dd(box.getXMax(), box.getYMin())) ||
            side != orientation(p, q, new Vector2Dd(box.getXMax(), box.getYMax())) ||
            side != orientation(p, q, new Vector2Dd(box.getXMin(), box.getYMax()));
    }
}

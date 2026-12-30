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

import { Vector2Dd } from "../../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import { _Coordinates } from "./_Coordinates.js";
import { _ExactNumber } from "./_ExactNumber.js";
import { _IntervalNumber } from "./_IntervalNumber.js";
import type { _PlanarBox } from "./_PlanarBox.js";
import type { _PlanarNumber } from "./_PlanarNumber.js";
import type { _PlanarSegment } from "./_PlanarSegment.js";
import type { _PlanarTriangle } from "./_PlanarTriangle.js";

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

The polynomials are written once, as generic methods on the type of the number, for the two last
steps. The same three steps are the combination "our filter + interval + exact" of section
[MELQ2007].4.4, whose measures show the advantage of the first one.
*/

const intervalNumberOf = (value: number): _IntervalNumber => new _IntervalNumber(value);
const exactNumberOf = (value: number): _ExactNumber => new _ExactNumber(value);

/**
Exact predicates for points with finite coordinates: the answer is the sign
of an expression as if it had been evaluated without rounding errors. Signs
are returned as -1, 0 or 1.
*/
export class _PlanarPredicates {
    private constructor() {}

    private static determinant<N extends _PlanarNumber<N>>(u: _Coordinates<N>, v: _Coordinates<N>): N {
        return u.getX().multiply(v.getY()).subtract(u.getY().multiply(v.getX()));
    }

    private static dotProduct<N extends _PlanarNumber<N>>(u: _Coordinates<N>, v: _Coordinates<N>): N {
        return u.getX().multiply(v.getX()).add(u.getY().multiply(v.getY()));
    }

    private static findOrientation<N extends _PlanarNumber<N>>(
        numberOf: (value: number) => N,
        p: Vector2Dd,
        q: Vector2Dd,
        r: Vector2Dd,
    ): number | null {
        const origin = _Coordinates.ofPoint(numberOf, p);
        const pq = _Coordinates.between(origin, _Coordinates.ofPoint(numberOf, q));
        const pr = _Coordinates.between(origin, _Coordinates.ofPoint(numberOf, r));
        return _PlanarPredicates.determinant(pq, pr).findSign();
    }

    private static findSideOfOrientedCircle<N extends _PlanarNumber<N>>(
        numberOf: (value: number) => N,
        p: Vector2Dd,
        q: Vector2Dd,
        r: Vector2Dd,
        t: Vector2Dd,
    ): number | null {
        const origin = _Coordinates.ofPoint(numberOf, p);
        const other = _Coordinates.ofPoint(numberOf, q);
        const pq = _Coordinates.between(origin, other);
        const pr = _Coordinates.between(origin, _Coordinates.ofPoint(numberOf, r));
        const pt = _Coordinates.between(origin, _Coordinates.ofPoint(numberOf, t));
        const qr = _Coordinates.between(other, _Coordinates.ofPoint(numberOf, r));
        const qt = _Coordinates.between(other, _Coordinates.ofPoint(numberOf, t));
        const result = _PlanarPredicates
            .determinant(pq, pt)
            .multiply(_PlanarPredicates.dotProduct(pr, qr))
            .subtract(_PlanarPredicates.determinant(pq, pr).multiply(_PlanarPredicates.dotProduct(pt, qt)));
        return result.findSign();
    }

    private static findAngle<N extends _PlanarNumber<N>>(
        numberOf: (value: number) => N,
        p: Vector2Dd,
        q: Vector2Dd,
        r: Vector2Dd,
    ): number | null {
        const apex = _Coordinates.ofPoint(numberOf, q);
        const qp = _Coordinates.between(apex, _Coordinates.ofPoint(numberOf, p));
        const qr = _Coordinates.between(apex, _Coordinates.ofPoint(numberOf, r));
        return _PlanarPredicates.dotProduct(qp, qr).findSign();
    }

    private static findDistanceOrder<N extends _PlanarNumber<N>>(
        numberOf: (value: number) => N,
        p: Vector2Dd,
        q: Vector2Dd,
        r: Vector2Dd,
    ): number | null {
        const origin = _Coordinates.ofPoint(numberOf, p);
        const pq = _Coordinates.between(origin, _Coordinates.ofPoint(numberOf, q));
        const pr = _Coordinates.between(origin, _Coordinates.ofPoint(numberOf, r));
        return _PlanarPredicates.dotProduct(pq, pq).subtract(_PlanarPredicates.dotProduct(pr, pr)).findSign();
    }

    /**
    Predicate P from section [TOUR2010b].2, that does not construct the circumcenter. The article
    does not give its polynomial: it is the orientation of the ends of the segment and the
    circumcenter, multiplied by the denominator of the circumcenter, that is positive.
    */
    private static findSideOfCircumcenter<N extends _PlanarNumber<N>>(
        numberOf: (value: number) => N,
        segment: _PlanarSegment,
        triangle: _PlanarTriangle,
    ): number | null {
        // Everything is relative to the first corner of the triangle, where the
        // circumcenter is (q2*r.y - r2*q.y, r2*q.x - q2*r.x) / (2*determinant(q, r)),
        // with q2 and r2 the squared lengths of q and r.
        const origin = _Coordinates.ofPoint(numberOf, triangle.getCorners()[0]);
        const q = _Coordinates.between(origin, _Coordinates.ofPoint(numberOf, triangle.getCorners()[1]));
        const r = _Coordinates.between(origin, _Coordinates.ofPoint(numberOf, triangle.getCorners()[2]));
        const source = _Coordinates.ofPoint(numberOf, segment.getSource());
        const start = _Coordinates.between(origin, source);
        const direction = _Coordinates.between(source, _Coordinates.ofPoint(numberOf, segment.getTarget()));
        const doubleArea = _PlanarPredicates.determinant(q, r);
        const result = _PlanarPredicates
            .dotProduct(r, r)
            .multiply(_PlanarPredicates.dotProduct(direction, q))
            .subtract(_PlanarPredicates.dotProduct(q, q).multiply(_PlanarPredicates.dotProduct(direction, r)))
            .subtract(doubleArea.add(doubleArea).multiply(_PlanarPredicates.determinant(direction, start)));
        return result.findSign();
    }

    private static compare(a: number, b: number): number {
        return a < b ? -1 : a > b ? 1 : 0;
    }

    private static smaller(a: number, b: number): number {
        return b < a ? b : a;
    }

    private static larger(a: number, b: number): number {
        return a < b ? b : a;
    }

    public static compareX(p: Vector2Dd, q: Vector2Dd): number {
        return _PlanarPredicates.compare(p.x(), q.x());
    }

    public static compareY(p: Vector2Dd, q: Vector2Dd): number {
        return _PlanarPredicates.compare(p.y(), q.y());
    }

    /** Lexicographic order: first x, then y. */
    public static compareXY(p: Vector2Dd, q: Vector2Dd): number {
        const order = _PlanarPredicates.compare(p.x(), q.x());
        return order !== 0 ? order : _PlanarPredicates.compare(p.y(), q.y());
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
    public static orientation(p: Vector2Dd, q: Vector2Dd, r: Vector2Dd): number {
        const pqx = q.x() - p.x();
        const pqy = q.y() - p.y();
        const prx = r.x() - p.x();
        const pry = r.y() - p.y();
        const xExtent = _PlanarPredicates.larger(Math.abs(pqx), Math.abs(prx));
        const yExtent = _PlanarPredicates.larger(Math.abs(pqy), Math.abs(pry));
        const smallest = _PlanarPredicates.smaller(xExtent, yExtent);
        const largest = _PlanarPredicates.larger(xExtent, yExtent);
        if (smallest === 0.0) {
            return 0;
        }

        // The limits avoid underflows and overflows.
        if (smallest >= 1e-146 && largest < 1e153) {
            const determinant = pqx * pry - prx * pqy;
            const errorBound = 8.8872057372592798e-16 * smallest * largest;
            if (determinant > errorBound) {
                return 1;
            }
            if (determinant < -errorBound) {
                return -1;
            }
        }

        return (
            _PlanarPredicates.findOrientation(intervalNumberOf, p, q, r) ??
            _PlanarPredicates.findOrientation(exactNumberOf, p, q, r)!
        );
    }

    /**
    Positive when t is inside of the circle through p, q, r, for
    counterclockwise p, q, r. The sign is the opposite for clockwise ones.

    The same filter for the incircle predicate, that is one of the homogeneous polynomials to which
    section [MELQ2007].4.1 extends the one of the orientation. The article does not give its
    constants: they are the ones of CGAL.
    */
    public static sideOfOrientedCircle(p: Vector2Dd, q: Vector2Dd, r: Vector2Dd, t: Vector2Dd): number {
        const pqx = q.x() - p.x();
        const pqy = q.y() - p.y();
        const prx = r.x() - p.x();
        const pry = r.y() - p.y();
        const ptx = t.x() - p.x();
        const pty = t.y() - p.y();
        const qtx = t.x() - q.x();
        const qty = t.y() - q.y();
        const qrx = r.x() - q.x();
        const qry = r.y() - q.y();
        let xExtent = _PlanarPredicates.larger(Math.abs(pqx), Math.abs(prx));
        xExtent = _PlanarPredicates.larger(
            xExtent,
            _PlanarPredicates.larger(Math.abs(ptx), _PlanarPredicates.larger(Math.abs(qtx), Math.abs(qrx))),
        );
        let yExtent = _PlanarPredicates.larger(Math.abs(pqy), Math.abs(pry));
        yExtent = _PlanarPredicates.larger(
            yExtent,
            _PlanarPredicates.larger(Math.abs(pty), _PlanarPredicates.larger(Math.abs(qty), Math.abs(qry))),
        );
        const smallest = _PlanarPredicates.smaller(xExtent, yExtent);
        const largest = _PlanarPredicates.larger(xExtent, yExtent);
        if (smallest === 0.0) {
            return 0;
        }

        // The limits avoid underflows and overflows.
        if (smallest >= 1e-73 && largest < 1e76) {
            const determinant =
                (pqx * pty - pqy * ptx) * (prx * qrx + pry * qry) - (pqx * pry - pqy * prx) * (ptx * qtx + pty * qty);
            const errorBound = 8.8878565762001373e-15 * smallest * largest * (largest * largest);
            if (determinant > errorBound) {
                return 1;
            }
            if (determinant < -errorBound) {
                return -1;
            }
        }

        return (
            _PlanarPredicates.findSideOfOrientedCircle(intervalNumberOf, p, q, r, t) ??
            _PlanarPredicates.findSideOfOrientedCircle(exactNumberOf, p, q, r, t)!
        );
    }

    /**
    Angle p, q, r with its apex at q: -1 when it is obtuse, 0 when it is
    right and 1 when it is acute.
    */
    public static angle(p: Vector2Dd, q: Vector2Dd, r: Vector2Dd): number {
        return (
            _PlanarPredicates.findAngle(intervalNumberOf, p, q, r) ??
            _PlanarPredicates.findAngle(exactNumberOf, p, q, r)!
        );
    }

    /** Negative when q is closer to p than r. */
    public static compareDistance(p: Vector2Dd, q: Vector2Dd, r: Vector2Dd): number {
        return (
            _PlanarPredicates.findDistanceOrder(intervalNumberOf, p, q, r) ??
            _PlanarPredicates.findDistanceOrder(exactNumberOf, p, q, r)!
        );
    }

    /**
    Positive when the circumcenter of a counterclockwise triangle is to the
    left of the line that supports the segment.
    */
    public static sideOfCircumcenter(segment: _PlanarSegment, triangle: _PlanarTriangle): number {
        return (
            _PlanarPredicates.findSideOfCircumcenter(intervalNumberOf, segment, triangle) ??
            _PlanarPredicates.findSideOfCircumcenter(exactNumberOf, segment, triangle)!
        );
    }

    /** Whether the segment and the box have some point in common. */
    public static intersects(box: _PlanarBox, segment: _PlanarSegment): boolean {
        const p = segment.getSource();
        const q = segment.getTarget();
        if (
            _PlanarPredicates.larger(p.x(), q.x()) < box.getXMin() ||
            _PlanarPredicates.smaller(p.x(), q.x()) > box.getXMax() ||
            _PlanarPredicates.larger(p.y(), q.y()) < box.getYMin() ||
            _PlanarPredicates.smaller(p.y(), q.y()) > box.getYMax()
        ) {
            return false;
        }

        // The line of the segment only misses the box when it leaves the four
        // corners strictly on the same side.
        const side = _PlanarPredicates.orientation(p, q, new Vector2Dd(box.getXMin(), box.getYMin()));
        return (
            side === 0 ||
            side !== _PlanarPredicates.orientation(p, q, new Vector2Dd(box.getXMax(), box.getYMin())) ||
            side !== _PlanarPredicates.orientation(p, q, new Vector2Dd(box.getXMax(), box.getYMax())) ||
            side !== _PlanarPredicates.orientation(p, q, new Vector2Dd(box.getXMin(), box.getYMax()))
        );
    }
}

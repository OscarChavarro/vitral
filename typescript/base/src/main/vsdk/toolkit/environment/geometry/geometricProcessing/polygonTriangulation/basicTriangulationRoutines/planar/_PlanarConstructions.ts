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

import { Math } from "../../../../../../../../java/lang/Math.js";
import { VSDKFatalException } from "../../../../../../common/VSDKFatalException.js";
import { Vector2Dd } from "../../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import { CsgDyadic } from "../../../../../scene/csg/CsgDyadic.js";
import { _PlanarLine } from "./_PlanarLine.js";
import { _PlanarPredicates } from "./_PlanarPredicates.js";
import { _PlanarSegment } from "./_PlanarSegment.js";

/**
Measures and new points. They are evaluated in double precision and their
rounding errors are part of the result of the triangulations: the order of
the operations matters.
*/
export class _PlanarConstructions {
    private constructor() {}

    /**
    Point where two segments cross each other in their interiors. The segments
    p0p1 and q0q1 go from left to right, and p0 is not to the right of q0.
    */
    private static crossingPoint(p0: Vector2Dd, p1: Vector2Dd, q0: Vector2Dd, q1: Vector2Dd): Vector2Dd {
        if (p0.x() === p1.x() && q0.y() === q1.y()) {
            return new Vector2Dd(p0.x(), q0.y());
        }
        if (p0.y() === p1.y() && q0.x() === q1.x()) {
            return new Vector2Dd(q0.x(), p0.y());
        }
        const px = p0.x() - p1.x();
        const py = p0.y() - p1.y();
        const qx = q1.x() - q0.x();
        const qy = q1.y() - q0.y();
        const lx = q1.x() - p1.x();
        const ly = q1.y() - p1.y();
        let weight = Math.fma(lx, qy, -ly * qx) / Math.fma(px, qy, -py * qx);
        if (Number.isNaN(weight)) {
            weight = 0.5;
        } else if (weight < 0.0) {
            weight = 0.0;
        } else if (weight > 1.0) {
            weight = 1.0;
        }
        const otherWeight = 1.0 - weight;
        return new Vector2Dd(weight * p0.x() + otherWeight * p1.x(), weight * p0.y() + otherWeight * p1.y());
    }

    /** Both segments go from left to right and p0 < q0 <= p1 in lexicographic order. */
    private static intersectOrdered(
        p0: Vector2Dd,
        p1: Vector2Dd,
        q0: Vector2Dd,
        q1: Vector2Dd,
        point: Vector2Dd,
    ): boolean {
        const startSide = _PlanarPredicates.orientation(p0, p1, q0);
        if (_PlanarPredicates.compareXY(p1, q1) < 0) {
            // The left end of q is in the range of p, and the right end of p is in
            // the range of q.
            const endSide = _PlanarPredicates.orientation(q0, q1, p1);
            if (startSide === 0) {
                if (endSide === 0) {
                    return false;
                }
                point.set(q0);
                return true;
            }
            if (endSide === 0) {
                point.set(p1);
                return true;
            }
            if (startSide !== endSide) {
                return false;
            }
        } else {
            // The whole q is in the range of p.
            const endSide = _PlanarPredicates.orientation(p0, p1, q1);
            if (startSide === 0) {
                if (endSide === 0) {
                    return false;
                }
                point.set(q0);
                return true;
            }
            if (endSide === 0) {
                point.set(q1);
                return true;
            }
            if (startSide === endSide) {
                return false;
            }
        }
        point.set(_PlanarConstructions.crossingPoint(p0, p1, q0, q1));
        return true;
    }

    private static check(succeeded: boolean): void {
        if (!succeeded) {
            throw new VSDKFatalException("The coordinates of the points must be finite");
        }
    }

    /** result = (a - b) * (c - d) */
    private static multiplyDifferences(a: number, b: number, c: number, d: number, result: CsgDyadic): void {
        const x = new CsgDyadic();
        const y = new CsgDyadic();
        const first = new CsgDyadic();
        const second = new CsgDyadic();
        _PlanarConstructions.check(
            CsgDyadic.fromDouble(a, x) && CsgDyadic.fromDouble(b, y) && CsgDyadic.subtract(x, y, first),
        );
        _PlanarConstructions.check(
            CsgDyadic.fromDouble(c, x) && CsgDyadic.fromDouble(d, y) && CsgDyadic.subtract(x, y, second),
        );
        _PlanarConstructions.check(CsgDyadic.multiply(first, second, result));
    }

    /** result = determinant of the vectors from a to b and from c to d */
    private static exactDeterminant(a: Vector2Dd, b: Vector2Dd, c: Vector2Dd, d: Vector2Dd, result: CsgDyadic): void {
        const first = new CsgDyadic();
        const second = new CsgDyadic();
        _PlanarConstructions.multiplyDifferences(b.x(), a.x(), d.y(), c.y(), first);
        _PlanarConstructions.multiplyDifferences(b.y(), a.y(), d.x(), c.x(), second);
        _PlanarConstructions.check(CsgDyadic.subtract(first, second, result));
    }

    /**
    Number closest to (firstWeight*first + secondWeight*second) / (firstWeight + secondWeight),
    for weights that are not negative and whose sum is positive.
    */
    private static closestToAverage(
        first: number,
        firstWeight: CsgDyadic,
        second: number,
        secondWeight: CsgDyadic,
    ): number {
        const numerator = new CsgDyadic();
        const denominator = new CsgDyadic();
        const number = new CsgDyadic();
        const product = new CsgDyadic();
        _PlanarConstructions.check(
            CsgDyadic.fromDouble(first, number) &&
                CsgDyadic.multiply(firstWeight, number, numerator) &&
                CsgDyadic.fromDouble(second, number) &&
                CsgDyadic.multiply(secondWeight, number, product) &&
                CsgDyadic.add(numerator, product, numerator) &&
                CsgDyadic.add(firstWeight, secondWeight, denominator),
        );

        // Binary search between the two numbers, until there is not any other
        // number in between.
        let low = first < second ? first : second;
        let high = first < second ? second : first;
        const difference = new CsgDyadic();
        for (;;) {
            const gap = high - low;
            const middle = Number.isFinite(gap) ? low + gap / 2.0 : low / 2.0 + high / 2.0;
            if (!(low < middle && middle < high)) {
                break;
            }
            _PlanarConstructions.check(
                CsgDyadic.fromDouble(middle, number) &&
                    CsgDyadic.multiply(number, denominator, product) &&
                    CsgDyadic.subtract(numerator, product, difference),
            );
            if (difference.getSign() === 0) {
                return middle;
            }
            if (difference.getSign() > 0) {
                low = middle;
            } else {
                high = middle;
            }
        }

        // Compare twice the exact value with low + high.
        const sum = new CsgDyadic();
        _PlanarConstructions.check(
            CsgDyadic.fromDouble(low, number) &&
                CsgDyadic.fromDouble(high, sum) &&
                CsgDyadic.add(number, sum, sum) &&
                CsgDyadic.multiply(sum, denominator, product) &&
                CsgDyadic.add(numerator, numerator, numerator) &&
                CsgDyadic.subtract(numerator, product, difference),
        );
        return difference.getSign() > 0 ? high : low;
    }

    /** Difference of the products of the diagonals of the matrix (ux uy; vx vy). */
    public static determinant(ux: number, uy: number, vx: number, vy: number): number {
        return ux * vy - vx * uy;
    }

    public static dotProduct(u: Vector2Dd, v: Vector2Dd): number {
        return u.x() * v.x() + u.y() * v.y();
    }

    /** Positive for counterclockwise triangles. */
    public static signedArea(p: Vector2Dd, q: Vector2Dd, r: Vector2Dd): number {
        return _PlanarConstructions.determinant(q.x() - p.x(), q.y() - p.y(), r.x() - p.x(), r.y() - p.y()) / 2.0;
    }

    public static squaredDistance(p: Vector2Dd, q: Vector2Dd): number;
    public static squaredDistance(point: Vector2Dd, line: _PlanarLine): number;
    public static squaredDistance(point: Vector2Dd, segment: _PlanarSegment): number;
    public static squaredDistance(point: Vector2Dd, other: Vector2Dd | _PlanarLine | _PlanarSegment): number {
        if (other instanceof _PlanarLine) {
            return _PlanarConstructions.squaredDistanceToLine(point, other);
        }
        if (other instanceof _PlanarSegment) {
            return _PlanarConstructions.squaredDistanceToSegment(point, other);
        }
        return point.subtract(other).lengthSquared();
    }

    private static squaredDistanceToLine(point: Vector2Dd, line: _PlanarLine): number {
        const value =
            line.getXCoefficient() * point.x() + line.getYCoefficient() * point.y() + line.getConstantCoefficient();
        return (
            (value * value) /
            (line.getXCoefficient() * line.getXCoefficient() + line.getYCoefficient() * line.getYCoefficient())
        );
    }

    private static squaredDistanceToSegment(point: Vector2Dd, segment: _PlanarSegment): number {
        const toPoint = point.subtract(segment.getSource());
        const toTarget = segment.getTarget().subtract(segment.getSource());
        const projection = _PlanarConstructions.dotProduct(toPoint, toTarget);
        if (projection <= 0.0) {
            return toPoint.lengthSquared();
        }
        if (projection > toTarget.lengthSquared()) {
            return _PlanarConstructions.squaredDistance(point, segment.getTarget());
        }
        return _PlanarConstructions.squaredDistance(point, new _PlanarLine(segment.getSource(), segment.getTarget()));
    }

    public static midpoint(p: Vector2Dd, q: Vector2Dd): Vector2Dd {
        return new Vector2Dd((p.x() + q.x()) / 2.0, (p.y() + q.y()) / 2.0);
    }

    public static centroid(p: Vector2Dd, q: Vector2Dd, r: Vector2Dd): Vector2Dd {
        return new Vector2Dd((p.x() + q.x() + r.x()) / 3.0, (p.y() + q.y() + r.y()) / 3.0);
    }

    public static circumcenter(p: Vector2Dd, q: Vector2Dd, r: Vector2Dd): Vector2Dd {
        // Intersection of the bisectors, relative to p.
        const pq = q.subtract(p);
        const pr = r.subtract(p);
        const q2 = pq.lengthSquared();
        const r2 = pr.lengthSquared();
        const denominator = 2.0 * _PlanarConstructions.determinant(pq.x(), pq.y(), pr.x(), pr.y());
        const x = _PlanarConstructions.determinant(pr.y(), pq.y(), r2, q2) / denominator;
        const y = -_PlanarConstructions.determinant(pr.x(), pq.x(), r2, q2) / denominator;
        return new Vector2Dd(x + p.x(), y + p.y());
    }

    /**
    Returns false, without changing the point, when there is not a single
    point in common or it is too far to be represented.
    */
    public static intersect(line: _PlanarLine, other: _PlanarLine, point: Vector2Dd): boolean;
    /**
    Returns false, without changing the point, when there is not a single
    point in common. The answer is exact; the point is rounded.
    */
    public static intersect(segment: _PlanarSegment, other: _PlanarSegment, point: Vector2Dd): boolean;
    public static intersect(
        first: _PlanarLine | _PlanarSegment,
        second: _PlanarLine | _PlanarSegment,
        point: Vector2Dd,
    ): boolean {
        return first instanceof _PlanarLine
            ? _PlanarConstructions.intersectLines(first, second as _PlanarLine, point)
            : _PlanarConstructions.intersectSegments(first, second as _PlanarSegment, point);
    }

    private static intersectLines(line: _PlanarLine, other: _PlanarLine, point: Vector2Dd): boolean {
        const denominator =
            line.getXCoefficient() * other.getYCoefficient() - other.getXCoefficient() * line.getYCoefficient();
        if (denominator === 0.0) {
            return false;
        }
        const x =
            (line.getYCoefficient() * other.getConstantCoefficient() -
                other.getYCoefficient() * line.getConstantCoefficient()) /
            denominator;
        const y =
            (other.getXCoefficient() * line.getConstantCoefficient() -
                line.getXCoefficient() * other.getConstantCoefficient()) /
            denominator;
        if (!Number.isFinite(x) || !Number.isFinite(y)) {
            return false;
        }
        point.set(x, y);
        return true;
    }

    private static intersectSegments(segment: _PlanarSegment, other: _PlanarSegment, point: Vector2Dd): boolean {
        const isForward = _PlanarPredicates.compareXY(segment.getSource(), segment.getTarget()) < 0;
        const p0 = isForward ? segment.getSource() : segment.getTarget();
        const p1 = isForward ? segment.getTarget() : segment.getSource();
        const isOtherForward = _PlanarPredicates.compareXY(other.getSource(), other.getTarget()) < 0;
        const q0 = isOtherForward ? other.getSource() : other.getTarget();
        const q1 = isOtherForward ? other.getTarget() : other.getSource();

        // In the lexicographic order, the segments have to overlap.
        if (_PlanarPredicates.compareXY(p1, q0) < 0 || _PlanarPredicates.compareXY(q1, p0) < 0) {
            return false;
        }
        const startOrder = _PlanarPredicates.compareXY(p0, q0);
        const endOrder = _PlanarPredicates.compareXY(p1, q1);
        if (startOrder === 0) {
            if (endOrder === 0 || _PlanarPredicates.orientation(p0, p1, q1) === 0) {
                return false;
            }
            point.set(p0);
            return true;
        }
        if (endOrder === 0) {
            if (_PlanarPredicates.orientation(p0, p1, q0) === 0) {
                return false;
            }
            point.set(p1);
            return true;
        }
        if (_PlanarPredicates.compareXY(p1, q0) === 0) {
            point.set(p1);
            return true;
        }
        if (_PlanarPredicates.compareXY(q1, p0) === 0) {
            point.set(p0);
            return true;
        }
        return startOrder < 0
            ? _PlanarConstructions.intersectOrdered(p0, p1, q0, q1, point)
            : _PlanarConstructions.intersectOrdered(q0, q1, p0, p1, point);
    }

    /**
    Point in common of two segments that cross each other. Each coordinate is
    the double precision number closest to the exact one. It is much slower
    than the other functions.
    */
    public static closestToCrossing(segment: _PlanarSegment, other: _PlanarSegment): Vector2Dd {
        // Each end is weighted by its side to the other segment.
        const p = segment.getSource();
        const q = segment.getTarget();
        const sourceWeight = new CsgDyadic();
        const targetWeight = new CsgDyadic();
        _PlanarConstructions.exactDeterminant(other.getSource(), other.getTarget(), other.getSource(), q, sourceWeight);
        _PlanarConstructions.exactDeterminant(other.getSource(), other.getTarget(), p, other.getSource(), targetWeight);
        if (sourceWeight.getSign() < 0 || targetWeight.getSign() < 0) {
            sourceWeight.negate();
            targetWeight.negate();
        }
        return new Vector2Dd(
            _PlanarConstructions.closestToAverage(p.x(), sourceWeight, q.x(), targetWeight),
            _PlanarConstructions.closestToAverage(p.y(), sourceWeight, q.y(), targetWeight),
        );
    }
}

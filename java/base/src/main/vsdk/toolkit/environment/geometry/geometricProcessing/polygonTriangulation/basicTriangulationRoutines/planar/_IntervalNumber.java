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

import vsdk.toolkit.mathCore.numerics.FloatingInterval;

/**
Number known to be inside of an interval: dynamic filter of section [BRON2001].3.1. With respect
to the article, that changes the rounding mode of the processor, `FloatingInterval` keeps it and
moves each bound to the next double precision number.
*/
class _IntervalNumber implements _PlanarNumber<_IntervalNumber> {
    private final FloatingInterval interval;

    private _IntervalNumber(FloatingInterval value) {
        interval = value;
    }

    public _IntervalNumber(double value) {
        interval = FloatingInterval.exact(value);
    }

    @Override
    public _IntervalNumber add(_IntervalNumber other) {
        return new _IntervalNumber(interval.add(other.interval));
    }

    @Override
    public _IntervalNumber subtract(_IntervalNumber other) {
        return new _IntervalNumber(interval.subtract(other.interval));
    }

    @Override
    public _IntervalNumber multiply(_IntervalNumber other) {
        return new _IntervalNumber(interval.multiply(other.interval));
    }

    /**
    Returns false when the interval does not determine the sign, that is the answer "NO IDEA"
    of section [BRON2001].3.2. A zero is only certified by the interval that has a single point.
    */
    @Override
    public boolean findSign(int[] sign) {
        if (!interval.isValid()) {
            return false;
        }
        if (interval.getLower() > 0.0) {
            sign[0] = 1;
        } else if (interval.getUpper() < 0.0) {
            sign[0] = -1;
        } else if (interval.getLower() == 0.0 && interval.getUpper() == 0.0) {
            sign[0] = 0;
        } else {
            return false;
        }
        return true;
    }
}

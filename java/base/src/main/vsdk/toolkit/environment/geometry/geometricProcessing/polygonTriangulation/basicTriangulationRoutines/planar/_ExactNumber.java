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

import vsdk.toolkit.common.VSDKFatalException;
import vsdk.toolkit.environment.scene.csg.CsgDyadic;

/**
Number without rounding errors: last step of the cascade of section [BRON2001].2. Its capacity
is enough for the polynomials of this file with any finite coordinates.
*/
class _ExactNumber implements _PlanarNumber<_ExactNumber> {
    private final CsgDyadic number;

    private _ExactNumber() {
        number = new CsgDyadic();
    }

    private static void check(boolean succeeded) {
        if (!succeeded) {
            throw new VSDKFatalException("The coordinates of the points must be finite");
        }
    }

    public _ExactNumber(double value) {
        number = new CsgDyadic();
        check(CsgDyadic.fromDouble(value, number));
    }

    @Override
    public _ExactNumber add(_ExactNumber other) {
        _ExactNumber result = new _ExactNumber();
        check(CsgDyadic.add(number, other.number, result.number));
        return result;
    }

    @Override
    public _ExactNumber subtract(_ExactNumber other) {
        _ExactNumber result = new _ExactNumber();
        check(CsgDyadic.subtract(number, other.number, result.number));
        return result;
    }

    @Override
    public _ExactNumber multiply(_ExactNumber other) {
        _ExactNumber result = new _ExactNumber();
        check(CsgDyadic.multiply(number, other.number, result.number));
        return result;
    }

    @Override
    public boolean findSign(int[] sign) {
        sign[0] = number.getSign();
        return true;
    }
}

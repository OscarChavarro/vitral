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

/** Coordinates of a point, or of the vector between two points. */
class _Coordinates<Number extends _PlanarNumber<Number>> {
    private final Number x;
    private final Number y;

    public _Coordinates(Vector2Dd point, DoubleFunction<Number> numberType) {
        x = numberType.apply(point.x());
        y = numberType.apply(point.y());
    }

    public _Coordinates(_Coordinates<Number> from, _Coordinates<Number> to) {
        x = to.x.subtract(from.x);
        y = to.y.subtract(from.y);
    }

    public Number getX() {
        return x;
    }

    public Number getY() {
        return y;
    }
}

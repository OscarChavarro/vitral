// Copyright (c) 1999
// Utrecht University (The Netherlands),
// ETH Zurich (Switzerland),
// INRIA Sophia-Antipolis (France),
// Max-Planck-Institute Saarbruecken (Germany),
// and Tel-Aviv University (Israel).  All rights reserved.
//
// This file is part of CGAL (www.cgal.org)
//
// SPDX-License-Identifier: LGPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s)     : Stefan Schirra

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay;

/** Signs, and the names that they have as the result of each predicate. */
public final class _Sign {
    public static final int NEGATIVE = -1;
    public static final int ZERO = 0;
    public static final int POSITIVE = 1;

    // _Orientation constants:
    public static final int RIGHT_TURN = -1;
    public static final int LEFT_TURN = 1;

    public static final int CLOCKWISE = -1;
    public static final int COUNTERCLOCKWISE = 1;

    public static final int COLLINEAR = 0;
    public static final int COPLANAR = 0;
    public static final int DEGENERATE = 0;

    // _OrientedSide constants:
    public static final int ON_NEGATIVE_SIDE = -1;
    public static final int ON_ORIENTED_BOUNDARY = 0;
    public static final int ON_POSITIVE_SIDE = 1;

    // _ComparisonResult constants:
    public static final int SMALLER = -1;
    public static final int EQUAL = 0;
    public static final int LARGER = 1;

    private _Sign() {}
}

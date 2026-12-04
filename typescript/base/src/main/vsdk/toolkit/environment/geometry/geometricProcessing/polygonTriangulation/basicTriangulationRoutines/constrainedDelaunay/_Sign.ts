// Copyright (c) 1999
// Utrecht University (The Netherlands),
// ETH Zurich (Switzerland),
// INRIA Sophia-Antipolis (France),
// Max-Planck-Institute Saarbruecken (Germany),
// and Tel-Aviv University (Israel).  All rights reserved.
//
// This file is part of CGAL (www.cgal.org)
//
// $URL$
// $Id$
// SPDX-License-Identifier: LGPL-3.0-or-later OR LicenseRef-Commercial
//
//
// Author(s)     : Stefan Schirra

/** Names of the signs that the predicates return. Several of them have the same value. */
export class _Sign {
    public static readonly NEGATIVE: number = -1;
    public static readonly ZERO: number = 0;
    public static readonly POSITIVE: number = 1;

    // Orientation constants:
    public static readonly RIGHT_TURN: number = -1;
    public static readonly LEFT_TURN: number = 1;

    public static readonly CLOCKWISE: number = -1;
    public static readonly COUNTERCLOCKWISE: number = 1;

    public static readonly COLLINEAR: number = 0;
    public static readonly COPLANAR: number = 0;
    public static readonly DEGENERATE: number = 0;

    // _OrientedSide constants:
    public static readonly ON_NEGATIVE_SIDE: number = -1;
    public static readonly ON_ORIENTED_BOUNDARY: number = 0;
    public static readonly ON_POSITIVE_SIDE: number = 1;

    // _ComparisonResult constants:
    public static readonly SMALLER: number = -1;
    public static readonly EQUAL: number = 0;
    public static readonly LARGER: number = 1;

    private constructor() {}
}

// Copyright (c) 2013 INRIA Sophia-Antipolis (France),
//               2014-2015 GeometryFactory (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s) : Jane Tournois, Pierre Alliez

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.centroidalVoronoi;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;

/** Pure virtual class. */
public abstract class _SizingField2 {
    public abstract double apply(Vector2Dd p);
}

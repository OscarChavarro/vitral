// Copyright (c) 2005  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org)
//
// SPDX-License-Identifier: LGPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s)     : Laurent RINEAU

// References:
// [RINE2007] Rineau, L. and Yvinec, M. "A generic software design for Delaunay
//     refinement meshing". Computational Geometry 38(1-2), 2007, pp. 100-110.

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.mesherLevel;

import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines._ConstrainedMesh;

/** This class implements the `triangulationRefImpl` function. */
public class _TriangulationRefImpl {
    private final _ConstrainedMesh constrainedTriangulation;

    public _TriangulationRefImpl(_ConstrainedMesh t) {
        constrainedTriangulation = t;
    }

    public _ConstrainedMesh triangulationRefImpl() {
        return constrainedTriangulation;
    }
}

// Copyright (c) 1997  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s)     : Mariette Yvinec

// References:
// [BOIS2002] Boissonnat, J.-D. et al. "Triangulations in CGAL". Computational
//     Geometry 22(1-3), 2002, pp. 5-19.

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._TriangulationDsVertexBase2;

/**
Adds the position to the vertex. It is the geometric information of the bottom layer of section
[BOIS2002].4.2, that the data structure does not know.
*/
public class _TriangulationVertexBase2 extends _TriangulationDsVertexBase2 {
    private Vector2Dd position;

    public _TriangulationVertexBase2() {
        position = new Vector2Dd();
    }

    @Override
    public void initialize() {
        super.initialize();
        position = new Vector2Dd();
    }

    public void setPoint(Vector2Dd p) {
        position = new Vector2Dd(p);
    }

    /** It must not be changed: `setPoint` gives another position to the vertex. */
    public Vector2Dd point() {
        return position;
    }
}

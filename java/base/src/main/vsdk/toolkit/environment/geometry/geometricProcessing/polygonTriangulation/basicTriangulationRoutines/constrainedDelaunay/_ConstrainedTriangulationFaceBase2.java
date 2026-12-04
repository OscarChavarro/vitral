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

/**
Adds to the face the status of its edges: `constrainedEdges[i]` says whether the edge opposite to
the vertex i is constrained. The edges are implicit, so each status is stored in the two faces of
the edge, as described in section [BOIS2002].3.
*/
public class _ConstrainedTriangulationFaceBase2 extends _TriangulationFaceBase2 {
    protected final boolean[] constrainedEdges;

    public _ConstrainedTriangulationFaceBase2() {
        constrainedEdges = new boolean[3];
    }

    @Override
    public void initialize() {
        super.initialize();
        setConstraints(false, false, false);
    }

    public boolean isConstrained(int i) {
        return constrainedEdges[i];
    }

    public void setConstraints(boolean c0, boolean c1, boolean c2) {
        constrainedEdges[0] = c0;
        constrainedEdges[1] = c1;
        constrainedEdges[2] = c2;
    }

    public void setConstraint(int i, boolean b) {
        constrainedEdges[i] = b;
    }

    @Override
    public void reorient() {
        super.reorient();
        setConstraints(constrainedEdges[1], constrainedEdges[0], constrainedEdges[2]);
    }

    @Override
    public void ccwPermute() {
        super.ccwPermute();
        setConstraints(constrainedEdges[2], constrainedEdges[0], constrainedEdges[1]);
    }

    @Override
    public void cwPermute() {
        super.cwPermute();
        setConstraints(constrainedEdges[1], constrainedEdges[2], constrainedEdges[0]);
    }
}

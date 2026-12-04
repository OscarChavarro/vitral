// Copyright (c) 2013 INRIA Sophia-Antipolis (France),
//               2014-2015 GeometryFactory (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s) : Jane Tournois, Raul Gallegos
//

// References:
// [TOUR2010b] Tournois, J., Alliez, P. and Devillers, O. "2D Centroidal Voronoi
//     Tessellations with Constraints". Numerical Mathematics: Theory, Methods
//     and Applications 3(2), 2010, pp. 212-222.

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay;

import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._HandlePair;

/**
Adds to the face the results of algorithm [TOUR2010b].1: whether it is blind (definition
[TOUR2010b].2.1), and the constrained edge that separates it from its circumcenter. See
`_BoundedVoronoiDiagram`.
*/
public class _ConstrainedDelaunayTriangulationFaceBase2 extends _ConstrainedTriangulationFaceBase2 {
    private boolean blind;
    private _HandlePair<_DelaunayMeshFaceBase2, Integer> blindingConstraint;

    public _ConstrainedDelaunayTriangulationFaceBase2() {
        blind = false;
        blindingConstraint = null;
    }

    @Override
    public void initialize() {
        super.initialize();
        blind = false;
        blindingConstraint = null;
    }

    /** Definition [TOUR2010b].2.1: sees its circumcenter or not? */
    public boolean isBlind() {
        return blind;
    }

    public void setBlind(boolean b) {
        blind = b;
    }

    /**
    If blind, the constrained edge that prevents the face to see its circumcenter: S_f in algorithm
    [TOUR2010b].2.
    */
    public _HandlePair<_DelaunayMeshFaceBase2, Integer> getBlindingConstraint() {
        return blindingConstraint;
    }

    public void setBlindingConstraint(_HandlePair<_DelaunayMeshFaceBase2, Integer> e) {
        blindingConstraint = e;
    }
}

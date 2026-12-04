// Copyright (c) 2004-2006  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s)     : Laurent RINEAU

// References:
// [RUPP1995] Ruppert, J. "A Delaunay Refinement Algorithm for Quality
//     2-Dimensional Mesh Generation". Journal of Algorithms 18(3), 1995,
//     pp. 548-585.
// [SHEW2002] Shewchuk, J. R. "Delaunay Refinement Algorithms for Triangular
//     Mesh Generation". Computational Geometry 22(1-3), 2002, pp. 21-74.
// [RINE2007] Rineau, L. and Yvinec, M. "A generic software design for Delaunay
//     refinement meshing". Computational Geometry 38(1-2), 2007, pp. 100-110.

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.delaunayRefinement;

import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines._ConstrainedMesh;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshFaceBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.encroachedSegments._EncroachedSubsegmentsLevelWithClusters;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.mesherLevel._MesherLevel;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar._PlanarTriangle;

/** The mesher level of the faces, whose previous level is the one of the edges. */
public class _BadTrianglesLevel
    extends _BadTrianglesLevelBase implements _MesherLevel<_DelaunayMeshFaceBase2, _PlanarTriangle> {
    private final _EncroachedSubsegmentsLevelWithClusters previousLevel;

    public _BadTrianglesLevel(_ConstrainedMesh t, _DelaunayMeshSizeCriteria2 criteria,
        _EncroachedSubsegmentsLevelWithClusters previous) {
        super(t, criteria, previous);
        previousLevel = previous;
    }

    @Override
    public _EncroachedSubsegmentsLevelWithClusters getPreviousLevel() {
        return previousLevel;
    }
}

// Copyright (c) 2004-2005  INRIA Sophia-Antipolis (France).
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
// [RUPP1995] Ruppert, J. "A Delaunay Refinement Algorithm for Quality
//     2-Dimensional Mesh Generation". Journal of Algorithms 18(3), 1995,
//     pp. 548-585.

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.mesherLevel;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshFaceBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.mesherLevel._TriangulationMesherLevelTraits2.Zone;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._HandlePair;

/**
Trivial level, without elements to be refined, that is the previous one of the level with the
highest priority: Null_mesher_level from section [RINE2007].3.2.
*/
public class _NullMesherLevel implements _PreviousMesherLevel<_HandlePair<_DelaunayMeshFaceBase2, Integer>> {
    @Override
    public void refine(_MeshVisitor<_HandlePair<_DelaunayMeshFaceBase2, Integer>> visitor) {}

    @Override
    public _RefinementPointStatus checkRefinementPoint(Vector2Dd p, Zone zone) {
        return _RefinementPointStatus.PERMITTED;
    }

    @Override
    public boolean areListsEmpty() {
        return true;
    }
}

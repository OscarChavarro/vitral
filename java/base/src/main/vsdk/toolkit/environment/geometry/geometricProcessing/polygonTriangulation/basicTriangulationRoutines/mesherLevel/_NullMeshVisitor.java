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

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshFaceBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshVertexBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.mesherLevel._TriangulationMesherLevelTraits2.Zone;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._HandlePair;

/**
Trivial visitor whose methods do nothing: Null_visitor from section [RINE2007].3.2. The visitors
update the sets of elements to be refined of the other levels when one of them inserts a point.
They are linked with `previousLevel`, in the same way as the levels (figure [RINE2007].1). See
`_EncroachedSubsegmentsLevelVisitor`.
*/
public class _NullMeshVisitor implements _MeshVisitor<_HandlePair<_DelaunayMeshFaceBase2, Integer>> {
    @Override
    public _NullMeshVisitor copy() {
        return new _NullMeshVisitor();
    }

    @Override
    public _NullMeshVisitor previousLevel() {
        return this;
    }

    @Override
    public void beforeConflicts(_HandlePair<_DelaunayMeshFaceBase2, Integer> e, Vector2Dd p) {}

    @Override
    public void beforeInsertion(_HandlePair<_DelaunayMeshFaceBase2, Integer> e, Vector2Dd p, Zone zone) {}

    @Override
    public void afterInsertion(_DelaunayMeshVertexBase2 v) {}

    @Override
    public void afterNoInsertion(_HandlePair<_DelaunayMeshFaceBase2, Integer> e, Vector2Dd p, Zone zone) {}
}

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

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.encroachedSegments;

import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines._ConstrainedMesh;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshFaceBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshVertexBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.mesherLevel._FilteredQueueContainer;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._HandlePair;

/** This class defines several auxiliary types for `_EncroachedSubsegmentsLevelBase`. */
public class _EncroachedSubsegmentsLevelBaseTypes {
    /**
     Object predicate that tests if a given pair of vertices is
          really an edge of the triangulation and is constrained.
          It is the condition "if s is still an edge of T" of the subroutine
          SplitEncroachedSubsegments, line 38 of figure [SHEW2002].39.
    */
    public static class IsAConstrainedEdge
        implements _FilteredQueueContainer
                       .FilterPredicate<_HandlePair<_DelaunayMeshVertexBase2, _DelaunayMeshVertexBase2>,
                           _HandlePair<_DelaunayMeshFaceBase2, Integer>> {
        private final _ConstrainedMesh triangulation;
        private final _DelaunayMeshFaceBase2[] face;
        private final int[] edgeIndex;

        public IsAConstrainedEdge(_ConstrainedMesh triangulation) {
            this.triangulation = triangulation;
            face = new _DelaunayMeshFaceBase2[1];
            edgeIndex = new int[] {-1};
        }

        @Override
        public boolean test(_HandlePair<_DelaunayMeshVertexBase2, _DelaunayMeshVertexBase2> ce) {
            return triangulation.isEdge(ce.getFirst(), ce.getSecond(), face, edgeIndex) &&
                face[0].isConstrained(edgeIndex[0]);
        }

        @Override
        public _HandlePair<_DelaunayMeshFaceBase2, Integer> result() {
            return new _HandlePair<_DelaunayMeshFaceBase2, Integer>(face[0], edgeIndex[0]);
        }
    }
}

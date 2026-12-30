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

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines._ConstrainedMesh;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshFaceBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshVertexBase2;

/**
Criterion that says whether an edge has to be split: `_DiametralCircleCriterion` or
`_CircleTestCriterion`.
*/
public interface _EncroachmentCriterion {
    /** Whether the edge (`fh`, `i`) is encroached. */
    boolean isEncroached(_ConstrainedMesh tr, _DelaunayMeshFaceBase2 fh, int i);

    /** The same test for the edge (`va`, `vb`). */
    boolean isEncroached(_ConstrainedMesh tr, _DelaunayMeshVertexBase2 va, _DelaunayMeshVertexBase2 vb);

    /**
    Tests if the point `p` encroaches upon the edge (`fh`, `i`). Only the criterion of the levels that
    are the previous one of another level needs it.
    */
    default boolean isEncroached(_ConstrainedMesh tr, _DelaunayMeshFaceBase2 fh, int i, Vector2Dd p) {
        throw new UnsupportedOperationException("_EncroachmentCriterion.isEncroached()");
    }
}

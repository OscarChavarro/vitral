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
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar._PlanarPredicates;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._TriangulationCwCcw2;

/**
Criterion that says whether an edge is encroached, by the vertices of its two triangles or by a
given point. The edges that are not encroached are strictly locally conforming Gabriel.

From section [RUPP1995].2, a vertex encroaches upon a segment if it is inside of its diametral
circle, the one that has the segment as its diameter. It is the case when the segment is seen
from the vertex with an obtuse angle. The points on the circle do not encroach upon the segment,
as opposed to the implementation described in appendix [SHEW2002].A.

It is enough to test the vertices of the two triangles of the edge. It is the second local
criterion of section [RUPP1995].6, "it is present, but opposite an obtuse angle in a Delaunay
triangle", and figure [SHEW2002].41 explains why it is also valid in a constrained triangulation.
*/
public class _DiametralCircleCriterion implements _EncroachmentCriterion {
    /** Whether the edge (`fh`, `i`) is encroached by the vertices that are opposite to it. */
    @Override
    public boolean isEncroached(_ConstrainedMesh tr, _DelaunayMeshFaceBase2 fh, int i) {
        _DelaunayMeshVertexBase2 va = fh.vertex(_TriangulationCwCcw2.cw(i));
        _DelaunayMeshVertexBase2 vb = fh.vertex(_TriangulationCwCcw2.ccw(i));

        _DelaunayMeshVertexBase2 vi = fh.vertex(i);
        _DelaunayMeshVertexBase2 mvi = tr.tds().mirrorVertex(fh, i);

        return (!tr.isInfinite(vi) && isEncroached(tr, va, vb, vi.point())) ||
            (!tr.isInfinite(mvi) && isEncroached(tr, va, vb, mvi.point()));
    }

    /** The same test for the edge (`va`, `vb`). */
    @Override
    public boolean isEncroached(
        _ConstrainedMesh tr, _DelaunayMeshVertexBase2 va, _DelaunayMeshVertexBase2 vb) {
        _DelaunayMeshFaceBase2[] fh = new _DelaunayMeshFaceBase2[1];
        int[] i = new int[1];
        tr.isEdge(va, vb, fh, i);

        return isEncroached(tr, fh[0], i[0]);
    }

    /** Tests if the point `p` encroaches upon the edge (`fh`, `i`). */
    @Override
    public boolean isEncroached(_ConstrainedMesh tr, _DelaunayMeshFaceBase2 fh, int i, Vector2Dd p) {
        return isEncroached(
            tr, fh.vertex(_TriangulationCwCcw2.cw(i)), fh.vertex(_TriangulationCwCcw2.ccw(i)), p);
    }

    /**
    Tests if the point `p` encroaches upon the edge (`va`, `vb`): it sees the edge with an obtuse
    angle.
    */
    public boolean isEncroached(
        _ConstrainedMesh tr, _DelaunayMeshVertexBase2 va, _DelaunayMeshVertexBase2 vb, Vector2Dd p) {
        return _PlanarPredicates.angle(va.point(), p, vb.point()) < 0;
    }
}

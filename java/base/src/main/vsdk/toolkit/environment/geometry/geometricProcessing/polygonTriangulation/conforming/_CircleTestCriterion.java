// Copyright (c) 2004-2006  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s)     : Laurent RINEAU

// References:
// [LAWS1977] Lawson, C. L. "Software for C1 Surface Interpolation". JPL
//     Publication 77-30, 1977. Also in Mathematical Software III, Academic
//     Press, 1977, pp. 161-194.
// [GUIB1985] Guibas, L. and Stolfi, J. "Primitives for the Manipulation of
//     General Subdivisions and the Computation of Voronoi Diagrams". ACM
//     Transactions on Graphics 4(2), 1985, pp. 74-123.

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.conforming;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines._ConstrainedMesh;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshFaceBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshVertexBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.encroachedSegments._EncroachmentCriterion;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar._PlanarPredicates;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._TriangulationCwCcw2;

/**
Criterion that says whether an edge has to be split to make the triangulation Delaunay. The
articles about refinement only use "encroached" for the edges of `_DiametralCircleCriterion`.
Here it is also used for the edges that are not strictly locally conforming Delaunay.

An edge that is not encroached passes the circle test of definition 8.2 of section [GUIB1985].8:
the vertex at one of its sides is not inside of the circle of the triangle at the other one. When
all the edges pass it, constrained or not, the triangulation is Delaunay (lemma 8.4 of that
section, and theorem [LAWS1977].3.2.1.2).

As opposed to the test of the article, an edge is encroached when its four points are on the same
circle.
*/
public class _CircleTestCriterion implements _EncroachmentCriterion {
    /** Whether the edge (`fh`, `i`) is encroached. */
    @Override
    public boolean isEncroached(_ConstrainedMesh tr, _DelaunayMeshFaceBase2 fh, int i) {
        _DelaunayMeshVertexBase2[] vi = new _DelaunayMeshVertexBase2[1];
        _DelaunayMeshVertexBase2[] mvi = new _DelaunayMeshVertexBase2[1];

        if (findOppositeVertices(tr, fh, i, vi, mvi)) {
            return false;
        }

        _DelaunayMeshVertexBase2 va = fh.vertex(_TriangulationCwCcw2.cw(i));
        _DelaunayMeshVertexBase2 vb = fh.vertex(_TriangulationCwCcw2.ccw(i));

        return !isOutsideOfCircle(vi[0], vb, va, mvi[0]);
    }

    /** The same test for the edge (`va`, `vb`). */
    @Override
    public boolean isEncroached(
        _ConstrainedMesh tr, _DelaunayMeshVertexBase2 va, _DelaunayMeshVertexBase2 vb) {
        _DelaunayMeshFaceBase2[] fh = new _DelaunayMeshFaceBase2[1];
        int[] i = new int[1];
        tr.isEdge(va, vb, fh, i);

        _DelaunayMeshVertexBase2[] vi = new _DelaunayMeshVertexBase2[1];
        _DelaunayMeshVertexBase2[] mvi = new _DelaunayMeshVertexBase2[1];

        if (findOppositeVertices(tr, fh[0], i[0], vi, mvi)) {
            return false;
        }

        return !isOutsideOfCircle(vi[0], vb, va, mvi[0]);
    }

    /**
    Private function that computes the two vertex vi and mvi that are
    one each side of the edge (fh, i) (vi is in fh and mvi is in
    fh.neighbor(i)) and return true if one of them is infinite.
    */
    private boolean findOppositeVertices(_ConstrainedMesh tr, _DelaunayMeshFaceBase2 fh, int i,
        _DelaunayMeshVertexBase2[] vi, _DelaunayMeshVertexBase2[] mvi) {
        vi[0] = fh.vertex(i);
        mvi[0] = tr.tds().mirrorVertex(fh, i);

        return (tr.isInfinite(vi[0]) || tr.isInfinite(mvi[0]));
    }

    /**
    Private function that returns true if the vertex vs is outside the
    oriented circle passing through vp, vq and vr.
    */
    private boolean isOutsideOfCircle(_DelaunayMeshVertexBase2 vp, _DelaunayMeshVertexBase2 vq,
        _DelaunayMeshVertexBase2 vr, _DelaunayMeshVertexBase2 vs) {
        Vector2Dd p = vp.point();
        Vector2Dd q = vq.point();
        Vector2Dd r = vr.point();
        Vector2Dd s = vs.point();

        // The circle criterion of section [LAWS1977].3.1.2 is the InCircle test of section
        // [GUIB1985].8, with the determinant of its lemma 8.1.
        return (_PlanarPredicates.sideOfOrientedCircle(p, q, r, s) < 0);
    }
}

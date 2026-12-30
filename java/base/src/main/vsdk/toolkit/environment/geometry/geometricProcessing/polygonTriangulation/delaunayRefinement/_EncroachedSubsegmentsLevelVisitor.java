// Copyright (c) 2004-2006  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s)     : Laurent RINEAU

// References:
// [RINE2007] Rineau, L. and Yvinec, M. "A generic software design for Delaunay
//     refinement meshing". Computational Geometry 38(1-2), 2007, pp. 100-110.
// [SHEW2002] Shewchuk, J. R. "Delaunay Refinement Algorithms for Triangular
//     Mesh Generation". Computational Geometry 22(1-3), 2002, pp. 21-74.

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.delaunayRefinement;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines._ConstrainedMesh;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshFaceBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshVertexBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._Triangulation2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.encroachedSegments._EncroachedSubsegmentsLevelBase;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.encroachedSegments._EncroachedSubsegmentsLevelWithClusters;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.mesherLevel._NullMeshVisitor;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.mesherLevel._TriangulationMesherLevelTraits2.Zone;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._HandlePair;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._TriangulationCwCcw2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._TriangulationDsFaceCirculator2;

/**
Visitor of `_EncroachedSubsegmentsLevelBase` when it is called from `_BadTrianglesLevel`.

As described in section [RINE2007].3.2, when a level inserts a point, the sets of elements to be
refined of the other levels have to be updated, and the visitors do it. It is Visitor_for_edges
from figure [RINE2007].1: it updates the set of bad faces after the division of an edge. It is
also part of the subroutine NewVertex, lines 54 and 55 of figure [SHEW2002].39.

It also keeps the marks of the faces in the domain at each side of the edge, that the articles do
not have: they remove the triangles that are outside of the domain.
*/
public class _EncroachedSubsegmentsLevelVisitor extends _NullMeshVisitor {
    private final ArrayList<_DelaunayMeshFaceBase2> zoneFaces;
    private final _BadTrianglesLevel facesMesher;
    private final _EncroachedSubsegmentsLevelWithClusters edgesMesher;
    private final _NullMeshVisitor nullMeshVisitor;

    public _EncroachedSubsegmentsLevelVisitor(_BadTrianglesLevel facesMesher,
        _EncroachedSubsegmentsLevelWithClusters edgesMesher, _NullMeshVisitor nullVisitor) {
        zoneFaces = new ArrayList<>();
        this.facesMesher = facesMesher;
        this.edgesMesher = edgesMesher;
        nullMeshVisitor = nullVisitor;
    }

    @Override
    public _EncroachedSubsegmentsLevelVisitor copy() {
        _EncroachedSubsegmentsLevelVisitor visitor =
            new _EncroachedSubsegmentsLevelVisitor(facesMesher, edgesMesher, nullMeshVisitor);
        visitor.zoneFaces.addAll(zoneFaces);
        return visitor;
    }

    @Override
    public _NullMeshVisitor previousLevel() {
        return nullMeshVisitor;
    }

    /**
    Stores the vertices of the edge `e`, and whether the faces at its left and at its right are in
    the domain.
    */
    @Override
    public void beforeConflicts(_HandlePair<_DelaunayMeshFaceBase2, Integer> e, Vector2Dd p) {
        _DelaunayMeshFaceBase2 fh = e.getFirst();
        int edgeIndex = e.getSecond();

        _EncroachedSubsegmentsLevelBase.SplitSubsegment subsegment =
            new _EncroachedSubsegmentsLevelBase.SplitSubsegment();
        subsegment.setStartVertex(fh.vertex(_TriangulationCwCcw2.cw(edgeIndex)));
        subsegment.setEndVertex(fh.vertex(_TriangulationCwCcw2.ccw(edgeIndex)));
        subsegment.setRightInDomain(fh.isInDomain());
        subsegment.setLeftInDomain(fh.neighbor(edgeIndex).isInDomain());
        edgesMesher.setSplitSubsegment(subsegment);
    }

    @Override
    public void beforeInsertion(_HandlePair<_DelaunayMeshFaceBase2, Integer> e, Vector2Dd p, Zone z) {
        facesMesher.beforeInsertionImpl(null, p, z);
        zoneFaces.clear();
        if (z.getLocateType() == _Triangulation2.LocateType.VERTEX) {
            zoneFaces.addAll(z.getFaces());
        }
    }

    /** Restore markers in the star of `v`, and adds its bad faces to the set of their level. */
    @Override
    public void afterInsertion(_DelaunayMeshVertexBase2 v) {
        _ConstrainedMesh tr = facesMesher.triangulationRefImpl();
        _EncroachedSubsegmentsLevelBase.SplitSubsegment subsegment = edgesMesher.getSplitSubsegment();

        int[] dummy = new int[1];
        _DelaunayMeshFaceBase2[] fh = new _DelaunayMeshFaceBase2[1];

        tr.isEdge(subsegment.getStartVertex(), v, fh, dummy);
        // set fh to the face at the right of [va,v]

        _TriangulationDsFaceCirculator2 fc = tr.incidentFaces(v, fh[0]);
        _TriangulationDsFaceCirculator2 fcbegin = new _TriangulationDsFaceCirculator2(fc);
        // circulators are counterclockwise, so we start at the right of
        // [va,v]
        do {
            if (!tr.isInfinite(fc.handle()))
                fc.handle().setInDomain(subsegment.isRightInDomain());
            fc.increment();
        } while (fc.handle().vertex(_TriangulationCwCcw2.ccw(fc.handle().index(v))) != subsegment.getEndVertex());
        // we are now at the left of [va,vb]
        do {
            if (!tr.isInfinite(fc.handle()))
                fc.handle().setInDomain(subsegment.isLeftInDomain());
            fc.increment();
        } while (!fc.equals(fcbegin));

        // then let's update bad faces
        if (zoneFaces.isEmpty())
            facesMesher.computeNewBadTriangles(v);
        else
            facesMesher.computeNewBadTriangles(zoneFaces);
    }

    @Override
    public void afterNoInsertion(_HandlePair<_DelaunayMeshFaceBase2, Integer> e, Vector2Dd p, Zone zone) {}
}

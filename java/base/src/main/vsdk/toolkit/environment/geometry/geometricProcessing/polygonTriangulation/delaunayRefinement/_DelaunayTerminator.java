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
// [SHEW2000] Shewchuk, J. R. "Mesh Generation for Domains with Small Angles".
//     Proc. 16th Annual Symposium on Computational Geometry, ACM, 2000, pp. 1-10.
// [SHEW2002] Shewchuk, J. R. "Delaunay Refinement Algorithms for Triangular
//     Mesh Generation". Computational Geometry 22(1-3), 2002, pp. 21-74.
// [RINE2007] Rineau, L. and Yvinec, M. "A generic software design for Delaunay
//     refinement meshing". Computational Geometry 38(1-2), 2007, pp. 100-110.

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.delaunayRefinement;

import java.util.ArrayDeque;
import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines._ConstrainedMesh;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshFaceBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.encroachedSegments._DiametralCircleCriterion;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.encroachedSegments._EncroachedSubsegmentsLevelWithClusters;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.encroachedSegments._SubsegmentClusters;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.mesherLevel._NullMeshVisitor;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.mesherLevel._NullMesherLevel;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._CompactContainerIterator;

/**
Delaunay refinement of a constrained triangulation: the algorithm DelaunayRefine of section
[RUPP1995].2, with the modifications of sections [SHEW2000].3 and [SHEW2000].6, that are the ones
of the algorithm "Terminator". From section [SHEW2000].3, it has two rules:
- An encroached subsegment is split. It has priority over the other rule.
- A skinny triangle is split at its circumcenter, or else the subsegments upon which the point
  encroaches are split.

The implementation is the one of section [RINE2007].4.1: each rule is a mesher level,
`subsegmentsLevel` and `trianglesLevel`, and `visitor` links them.

Correspondence with the pseudo-code of figures [SHEW2002].38 and [SHEW2002].39:
- line 1, the constrained Delaunay triangulation: it is received. [RUPP1995] begins with the
  Delaunay one instead.
- line 2, the triangles outside of the domain are removed: they are only marked as not being in
  the domain, and they are never split.
- lines 3 to 5: `_EncroachedSubsegmentsLevelBase.scanSubsegments`.
- lines 7 to 9: `_BadTrianglesLevelBase.scanTriangulationImpl`. They are done before line 6, and
  the visitor then updates the set.
- lines 6, 10 to 13, 15 to 17, and 25: `_MesherLevel.refine`,
  `_MesherLevel.processOneElement` and `_MesherLevel.tryToRefineElement`.
- lines 14, 18 to 24, and SplitPermitted, lines 27 to 35:
  `_EncroachedSubsegmentsLevelBaseWithClusters.checkRefinementPointImpl` and
  `isSplitPermitted`, in the same class.
- SplitEncroachedSubsegments, lines 36 to 49: the level of the edges, with the shells of
  `_EncroachedSubsegmentsLevelBaseWithClusters.refinementPointImpl`. Lines 40 to 43 are for the
  diametral lenses, that are not used.
- NewVertex, lines 50 to 55: `_EncroachedSubsegmentsLevelBase.afterInsertionImpl` and
  `_BadTrianglesLevelBase.computeNewBadTriangles`.
- not in the articles: `markFacets` and the other marking functions.
*/
public class _DelaunayTerminator {
    // --- PRIVATE MEMBER DATA ---
    private final _ConstrainedMesh triangulation;
    private final _DelaunayMeshSizeCriteria2 criteria;
    private final _NullMesherLevel nullLevel;
    private final _NullMeshVisitor nullVisitor;
    private final _SubsegmentClusters clusters;
    private final _EncroachedSubsegmentsLevelWithClusters subsegmentsLevel;
    private final _BadTrianglesLevel trianglesLevel;
    private final _BadTrianglesLevelVisitor visitor;

    public _DelaunayTerminator(_ConstrainedMesh triangulation) {
        this(triangulation, new _DelaunayMeshSizeCriteria2());
    }

    public _DelaunayTerminator(_ConstrainedMesh triangulation, _DelaunayMeshSizeCriteria2 initialCriteria) {
        this.triangulation = triangulation;
        criteria = initialCriteria;
        nullLevel = new _NullMesherLevel();
        nullVisitor = new _NullMeshVisitor();
        clusters = new _SubsegmentClusters(triangulation);
        subsegmentsLevel = new _EncroachedSubsegmentsLevelWithClusters(
            triangulation, clusters, new _DiametralCircleCriterion(), nullLevel);
        trianglesLevel = new _BadTrianglesLevel(triangulation, criteria, subsegmentsLevel);
        visitor = new _BadTrianglesLevelVisitor(trianglesLevel, subsegmentsLevel, nullVisitor);
    }

    // MARKING FUNCTIONS

    /** Procedure that marks facets according to a list of seeds. */
    public static void markFacets(_ConstrainedMesh tr, ArrayList<Vector2Dd> seeds, boolean mark) {
        if (tr.dimension() < 2)
            return;
        if (!seeds.isEmpty()) {
            _CompactContainerIterator<_DelaunayMeshFaceBase2> end = tr.allFacesEnd();
            for (_CompactContainerIterator<_DelaunayMeshFaceBase2> it = tr.allFacesBegin(); !it.equals(end);
                 it.increment())
                it.get().setInDomain(!mark);

            for (int i = 0; i < seeds.size(); ++i) {
                _DelaunayMeshFaceBase2 fh = tr.locate(seeds.get(i), null);
                if (fh != null)
                    propagateMarks(fh, mark);
            }
            propagateMarks(tr.infiniteFace(), false);
        } else
            markConvexHull(tr);
    }

    /**
    Marks all faces of the convex hull but those connected to the
    infinite faces.
    */
    public static void markConvexHull(_ConstrainedMesh tr) {
        _CompactContainerIterator<_DelaunayMeshFaceBase2> end = tr.allFacesEnd();
        for (_CompactContainerIterator<_DelaunayMeshFaceBase2> fit = tr.allFacesBegin(); !fit.equals(end);
             fit.increment())
            fit.get().setInDomain(true);
        propagateMarks(tr.infiniteFace(), false);
    }

    /** Propagates the mark `mark` recursively. */
    public static void propagateMarks(_DelaunayMeshFaceBase2 start, boolean mark) {
        ArrayDeque<_DelaunayMeshFaceBase2> faceQueue = new ArrayDeque<>();
        start.setInDomain(mark);
        faceQueue.addLast(start);
        while (!faceQueue.isEmpty()) {
            _DelaunayMeshFaceBase2 fh = faceQueue.removeFirst();
            for (int i = 0; i < 3; i++) {
                _DelaunayMeshFaceBase2 nb = fh.neighbor(i);
                if (!fh.isConstrained(i) && (mark != nb.isInDomain())) {
                    nb.setInDomain(mark);
                    faceQueue.addLast(nb);
                }
            }
        }
    }

    // MESHING FUNCTIONS

    /**
    As in section [RINE2007].3.1, "the whole Delaunay refinement process is launched by a call to
    the refine() method of the mesher level of lowest priority".
    */
    public void refineMesh() {
        trianglesLevel.refine(visitor.copy());
    }

    // STEP BY STEP FUNCTIONS

    /**
    Initialize the data structures
    (The call of this function is REQUIRED before any step by step
    operation).
    */
    public void init() {
        propagateMarks(triangulation.infiniteFace(), false);
        clusters.createClusters();
        subsegmentsLevel.scanTriangulation();
        trianglesLevel.scanTriangulation();
    }

    /** Refines the faces of `t` that are marked in the domain. */
    public static void refineDelaunayMesh(_ConstrainedMesh t, _DelaunayMeshSizeCriteria2 criteria) {
        _DelaunayTerminator mesher = new _DelaunayTerminator(t, criteria);
        mesher.init();
        mesher.refineMesh();
    }
}

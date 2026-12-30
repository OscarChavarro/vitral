// Copyright (c) 2004-2006  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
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

import { ArrayDeque } from "../../../../../../../java/util/ArrayDeque.js";
import type { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import type { _ConstrainedMesh } from "../basicTriangulationRoutines/_ConstrainedMesh.js";
import type { _DelaunayMeshFaceBase2 } from "../basicTriangulationRoutines/constrainedDelaunay/_DelaunayMeshFaceBase2.js";
import { _DiametralCircleCriterion } from "../basicTriangulationRoutines/encroachedSegments/_DiametralCircleCriterion.js";
import { _EncroachedSubsegmentsLevelWithClusters } from "../basicTriangulationRoutines/encroachedSegments/_EncroachedSubsegmentsLevelWithClusters.js";
import { _SubsegmentClusters } from "../basicTriangulationRoutines/encroachedSegments/_SubsegmentClusters.js";
import { _NullMeshVisitor } from "../basicTriangulationRoutines/mesherLevel/_NullMeshVisitor.js";
import { _NullMesherLevel } from "../basicTriangulationRoutines/mesherLevel/_NullMesherLevel.js";
import { _BadTrianglesLevel } from "./_BadTrianglesLevel.js";
import { _BadTrianglesLevelVisitor } from "./_BadTrianglesLevelVisitor.js";
import { _DelaunayMeshSizeCriteria2 } from "./_DelaunayMeshSizeCriteria2.js";

type Face = _DelaunayMeshFaceBase2;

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
export class _DelaunayTerminator {
    // --- PRIVATE MEMBER DATA ---
    private readonly triangulation: _ConstrainedMesh;
    private readonly criteria: _DelaunayMeshSizeCriteria2;
    private readonly nullLevel: _NullMesherLevel;
    private readonly nullVisitor: _NullMeshVisitor;
    private readonly clusters: _SubsegmentClusters;
    private readonly subsegmentsLevel: _EncroachedSubsegmentsLevelWithClusters;
    private readonly trianglesLevel: _BadTrianglesLevel;
    private readonly visitor: _BadTrianglesLevelVisitor;

    // CONSTRUCTORS
    public constructor(
        triangulation: _ConstrainedMesh,
        initialCriteria: _DelaunayMeshSizeCriteria2 = new _DelaunayMeshSizeCriteria2(),
    ) {
        this.triangulation = triangulation;
        this.criteria = initialCriteria;
        this.nullLevel = new _NullMesherLevel();
        this.nullVisitor = new _NullMeshVisitor();
        this.clusters = new _SubsegmentClusters(triangulation);
        this.subsegmentsLevel = new _EncroachedSubsegmentsLevelWithClusters(
            triangulation,
            this.clusters,
            new _DiametralCircleCriterion(),
            this.nullLevel,
        );
        this.trianglesLevel = new _BadTrianglesLevel(triangulation, this.criteria, this.subsegmentsLevel);
        this.visitor = new _BadTrianglesLevelVisitor(this.trianglesLevel, this.subsegmentsLevel, this.nullVisitor);
    }

    // MARKING FUNCTIONS

    /** Procedure that marks facets according to a list of seeds. */
    public static markFacets(tr: _ConstrainedMesh, seeds: readonly Vector2Dd[], mark = false): void {
        if (tr.dimension() < 2) {
            return;
        }
        if (seeds.length > 0) {
            for (const face of tr.allFaceHandles()) {
                face.setInDomain(!mark);
            }

            for (const seed of seeds) {
                const fh = tr.locate(seed);
                if (fh !== null) {
                    _DelaunayTerminator.propagateMarks(fh, mark);
                }
            }
            _DelaunayTerminator.propagateMarks(tr.infiniteFace(), false);
        } else {
            _DelaunayTerminator.markConvexHull(tr);
        }
    }

    /**
    Marks all faces of the convex hull but those connected to the
    infinite faces.
    */
    public static markConvexHull(tr: _ConstrainedMesh): void {
        for (const face of tr.allFaceHandles()) {
            face.setInDomain(true);
        }
        _DelaunayTerminator.propagateMarks(tr.infiniteFace(), false);
    }

    /** Propagates the mark `mark` recursively. */
    public static propagateMarks(start: Face, mark: boolean): void {
        const faceQueue = new ArrayDeque<Face>();
        start.setInDomain(mark);
        faceQueue.addLast(start);
        while (!faceQueue.isEmpty()) {
            const fh = faceQueue.removeFirst();
            for (let i = 0; i < 3; i++) {
                const nb = fh.neighbor(i);
                if (!fh.isConstrained(i) && mark !== nb.isInDomain()) {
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
    public refineMesh(): void {
        this.trianglesLevel.refine(this.visitor);
    }

    // STEP BY STEP FUNCTIONS

    /**
    Initialize the data structures
    (The call of this function is REQUIRED before any step by step
    operation).
    */
    public init(): void {
        _DelaunayTerminator.propagateMarks(this.triangulation.infiniteFace(), false);
        this.clusters.createClusters();
        this.subsegmentsLevel.scanTriangulation();
        this.trianglesLevel.scanTriangulation();
    }

    /** Refines the faces of `t` that are marked in the domain. */
    public static refineDelaunayMesh(t: _ConstrainedMesh, criteria: _DelaunayMeshSizeCriteria2): void {
        const mesher = new _DelaunayTerminator(t, criteria);
        mesher.init();
        mesher.refineMesh();
    }
}

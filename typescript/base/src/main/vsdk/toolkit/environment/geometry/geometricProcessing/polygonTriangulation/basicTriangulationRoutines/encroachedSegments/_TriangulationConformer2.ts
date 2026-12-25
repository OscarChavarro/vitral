// Copyright (c) 2004  INRIA Sophia-Antipolis (France).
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
// [SHEW2000] Shewchuk, J. R. "Mesh Generation for Domains with Small Angles".
//     Proc. 16th Annual Symposium on Computational Geometry, ACM, 2000, pp. 1-10.
// [RINE2007] Rineau, L. and Yvinec, M. "A generic software design for Delaunay
//     refinement meshing". Computational Geometry 38(1-2), 2007, pp. 100-110.

import type { _ConstrainedMesh } from "../_ConstrainedMesh.js";
import { _NullMeshVisitor } from "../mesherLevel/_NullMeshVisitor.js";
import { _NullMesherLevel } from "../mesherLevel/_NullMesherLevel.js";
import { _EncroachedSubsegmentsLevelWithClusters } from "./_EncroachedSubsegmentsLevelWithClusters.js";
import type { _EncroachmentCriterion } from "./_EncroachmentCriterion.js";
import { _SubsegmentClusters } from "./_SubsegmentClusters.js";

/**
Splits the constrained edges of a triangulation until all of them satisfy a
criterion.

It applies only the first of the two rules of the refinement algorithm of section [SHEW2000].3:
the segments that are encroached are split. No triangle is split because of its shape. What
counts as encroached is given by the criterion. The small angles of the input are handled with
the clusters of section [SHEW2000].6.

In the design of section [RINE2007].3.2, it is a single mesher level, whose previous level and
whose visitor are the null ones.
*/
export class _TriangulationConformer2 {
    private readonly nullLevel: _NullMesherLevel;
    private readonly nullVisitor: _NullMeshVisitor;
    private readonly clusters: _SubsegmentClusters;
    private readonly subsegmentsLevel: _EncroachedSubsegmentsLevelWithClusters;

    /** @param encroachmentCriterionRef The criterion, as in `_EncroachedSubsegmentsLevelBase`. */
    /// BORROW: `encroachmentCriterionRef`: kept by the levels made here; must outlive this object
    public constructor(triangulation: _ConstrainedMesh, encroachmentCriterionRef: _EncroachmentCriterion) {
        this.nullLevel = new _NullMesherLevel();
        this.nullVisitor = new _NullMeshVisitor();
        this.clusters = new _SubsegmentClusters(triangulation);
        this.subsegmentsLevel = new _EncroachedSubsegmentsLevelWithClusters(
            triangulation,
            this.clusters,
            encroachmentCriterionRef,
            this.nullLevel,
        );
    }

    public makeConforming(): void {
        this.clusters.createClusters();
        this.subsegmentsLevel.scanTriangulation();
        this.subsegmentsLevel.refine(this.nullVisitor);
    }
}

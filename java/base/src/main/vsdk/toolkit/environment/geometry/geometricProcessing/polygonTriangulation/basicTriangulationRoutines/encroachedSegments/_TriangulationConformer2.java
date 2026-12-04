// Copyright (c) 2004  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s)     : Laurent RINEAU

// References:
// [SHEW2000] Shewchuk, J. R. "Mesh Generation for Domains with Small Angles".
//     Proc. 16th Annual Symposium on Computational Geometry, ACM, 2000, pp. 1-10.
// [RINE2007] Rineau, L. and Yvinec, M. "A generic software design for Delaunay
//     refinement meshing". Computational Geometry 38(1-2), 2007, pp. 100-110.

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.encroachedSegments;

import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines._ConstrainedMesh;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.mesherLevel._NullMeshVisitor;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.mesherLevel._NullMesherLevel;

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
public class _TriangulationConformer2 {
    private final _ConstrainedMesh triangulation;
    private final _NullMesherLevel nullLevel;
    private final _NullMeshVisitor nullVisitor;
    private final _SubsegmentClusters clusters;
    private final _EncroachedSubsegmentsLevelWithClusters subsegmentsLevel;

    /** The criterion is as in `_EncroachedSubsegmentsLevelBase`. */
    public _TriangulationConformer2(
        _ConstrainedMesh triangulation, _EncroachmentCriterion encroachmentCriterion) {
        this.triangulation = triangulation;
        nullLevel = new _NullMesherLevel();
        nullVisitor = new _NullMeshVisitor();
        clusters = new _SubsegmentClusters(triangulation);
        subsegmentsLevel = new _EncroachedSubsegmentsLevelWithClusters(
            this.triangulation, clusters, encroachmentCriterion, nullLevel);
    }

    public void makeConforming() {
        clusters.createClusters();
        subsegmentsLevel.scanTriangulation();
        subsegmentsLevel.refine(nullVisitor.copy());
    }
}

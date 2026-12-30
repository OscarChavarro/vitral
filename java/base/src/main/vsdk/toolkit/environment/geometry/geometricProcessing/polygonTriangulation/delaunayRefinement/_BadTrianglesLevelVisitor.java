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

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshFaceBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshVertexBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.encroachedSegments._EncroachedSubsegmentsLevelWithClusters;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.mesherLevel._MeshVisitor;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.mesherLevel._NullMeshVisitor;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.mesherLevel._TriangulationMesherLevelTraits2.Zone;

/**
This class is the visitor for _BadTrianglesLevel. It only links the one of the edges, with
`previousLevel` (section [RINE2007].3.2): the insertion of a circumcenter does not encroach upon
any edge, because it has been tested before.
*/
public class _BadTrianglesLevelVisitor implements _MeshVisitor<_DelaunayMeshFaceBase2> {
    private final _EncroachedSubsegmentsLevelVisitor previous;

    public _BadTrianglesLevelVisitor(_BadTrianglesLevel facesMesher,
        _EncroachedSubsegmentsLevelWithClusters edgesMesher, _NullMeshVisitor nullVisitor) {
        this(new _EncroachedSubsegmentsLevelVisitor(facesMesher, edgesMesher, nullVisitor));
    }

    private _BadTrianglesLevelVisitor(_EncroachedSubsegmentsLevelVisitor previous) {
        this.previous = previous;
    }

    @Override
    public _BadTrianglesLevelVisitor copy() {
        return new _BadTrianglesLevelVisitor(previous.copy());
    }

    @Override
    public _EncroachedSubsegmentsLevelVisitor previousLevel() {
        return previous;
    }

    @Override
    public void beforeConflicts(_DelaunayMeshFaceBase2 f, Vector2Dd p) {}

    @Override
    public void beforeInsertion(_DelaunayMeshFaceBase2 f, Vector2Dd p, Zone zone) {}

    @Override
    public void afterInsertion(_DelaunayMeshVertexBase2 v) {}

    @Override
    public void afterNoInsertion(_DelaunayMeshFaceBase2 f, Vector2Dd p, Zone zone) {}
}

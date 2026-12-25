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
// [RINE2007] Rineau, L. and Yvinec, M. "A generic software design for Delaunay
//     refinement meshing". Computational Geometry 38(1-2), 2007, pp. 100-110.
// [SHEW2002] Shewchuk, J. R. "Delaunay Refinement Algorithms for Triangular
//     Mesh Generation". Computational Geometry 22(1-3), 2002, pp. 21-74.

import type { _DelaunayMeshFaceBase2 } from "../basicTriangulationRoutines/constrainedDelaunay/_DelaunayMeshFaceBase2.js";
import type { _EncroachedSubsegmentsLevelWithClusters } from "../basicTriangulationRoutines/encroachedSegments/_EncroachedSubsegmentsLevelWithClusters.js";
import type { _MeshVisitor } from "../basicTriangulationRoutines/mesherLevel/_MeshVisitor.js";
import type { _NullMeshVisitor } from "../basicTriangulationRoutines/mesherLevel/_NullMeshVisitor.js";
import type { _BadTrianglesLevel } from "./_BadTrianglesLevel.js";
import { _EncroachedSubsegmentsLevelVisitor } from "./_EncroachedSubsegmentsLevelVisitor.js";

/**
This class is the visitor for _BadTrianglesLevel. It only links the one of the edges, with
`previousLevel` (section [RINE2007].3.2): the insertion of a circumcenter does not encroach upon
any edge, because it has been tested before.
*/
export class _BadTrianglesLevelVisitor implements _MeshVisitor<_DelaunayMeshFaceBase2> {
    /// BORROW: mesher level of the caller; must outlive this visitor
    private readonly facesMesherRef: _BadTrianglesLevel;
    /// BORROW: mesher level of the caller; must outlive this visitor
    private readonly edgesMesherRef: _EncroachedSubsegmentsLevelWithClusters;
    private readonly nullMeshVisitor: _NullMeshVisitor;
    private previous: _EncroachedSubsegmentsLevelVisitor;

    public constructor(
        facesMesher: _BadTrianglesLevel,
        edgesMesher: _EncroachedSubsegmentsLevelWithClusters,
        nullMeshVisitor: _NullMeshVisitor,
    ) {
        this.facesMesherRef = facesMesher;
        this.edgesMesherRef = edgesMesher;
        this.nullMeshVisitor = nullMeshVisitor;
        this.previous = new _EncroachedSubsegmentsLevelVisitor(facesMesher, edgesMesher, nullMeshVisitor);
    }

    /// OWN (return): new object; the caller owns it
    public copy(): _BadTrianglesLevelVisitor {
        /// OWN: returned to the caller
        const result = new _BadTrianglesLevelVisitor(this.facesMesherRef, this.edgesMesherRef, this.nullMeshVisitor);
        result.previous = this.previous.copy();
        return result;
    }

    public previousLevel(): _EncroachedSubsegmentsLevelVisitor {
        return this.previous;
    }

    public beforeConflicts(): void {}

    public beforeInsertion(): void {}

    public afterInsertion(): void {}

    public afterNoInsertion(): void {}
}

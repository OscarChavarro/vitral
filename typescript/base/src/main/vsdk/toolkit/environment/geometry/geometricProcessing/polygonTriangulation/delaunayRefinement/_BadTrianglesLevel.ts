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
// [SHEW2002] Shewchuk, J. R. "Delaunay Refinement Algorithms for Triangular
//     Mesh Generation". Computational Geometry 22(1-3), 2002, pp. 21-74.
// [RINE2007] Rineau, L. and Yvinec, M. "A generic software design for Delaunay
//     refinement meshing". Computational Geometry 38(1-2), 2007, pp. 100-110.

import type { _ConstrainedMesh } from "../basicTriangulationRoutines/_ConstrainedMesh.js";
import type { _EncroachedSubsegmentsLevelWithClusters } from "../basicTriangulationRoutines/encroachedSegments/_EncroachedSubsegmentsLevelWithClusters.js";
import { _BadTrianglesLevelBase } from "./_BadTrianglesLevelBase.js";
import type { _DelaunayMeshSizeCriteria2 } from "./_DelaunayMeshSizeCriteria2.js";

/** The mesher level of the faces, whose previous level is the one of the edges. */
export class _BadTrianglesLevel extends _BadTrianglesLevelBase {
    public constructor(
        t: _ConstrainedMesh,
        criteria: _DelaunayMeshSizeCriteria2,
        previous: _EncroachedSubsegmentsLevelWithClusters,
    ) {
        super(t, criteria, previous);
    }
}

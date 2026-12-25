// Copyright (c) 2004-2005  INRIA Sophia-Antipolis (France).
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
// [SHEW2002] Shewchuk, J. R. "Delaunay Refinement Algorithms for Triangular
//     Mesh Generation". Computational Geometry 22(1-3), 2002, pp. 21-74.
// [RUPP1995] Ruppert, J. "A Delaunay Refinement Algorithm for Quality
//     2-Dimensional Mesh Generation". Journal of Algorithms 18(3), 1995,
//     pp. 548-585.
// [RINE2007] Rineau, L. and Yvinec, M. "A generic software design for Delaunay
//     refinement meshing". Computational Geometry 38(1-2), 2007, pp. 100-110.

import type { _ConstrainedMesh } from "../_ConstrainedMesh.js";
import type { _NullMesherLevel } from "../mesherLevel/_NullMesherLevel.js";
import { _EncroachedSubsegmentsLevelBaseWithClusters } from "./_EncroachedSubsegmentsLevelBaseWithClusters.js";
import type { _EncroachmentCriterion } from "./_EncroachmentCriterion.js";
import type { _SubsegmentClusters } from "./_SubsegmentClusters.js";

/**
The mesher level of the edges. It is the one with the highest priority, so its previous level is
the null one (section [RINE2007].3.2).
*/
export class _EncroachedSubsegmentsLevelWithClusters extends _EncroachedSubsegmentsLevelBaseWithClusters {
    /// BORROW: `encroachmentCriterionRef`: valid during the call
    public constructor(
        t: _ConstrainedMesh,
        c: _SubsegmentClusters,
        encroachmentCriterionRef: _EncroachmentCriterion,
        nullLevel: _NullMesherLevel,
    ) {
        super(t, c, encroachmentCriterionRef, nullLevel);
    }
}

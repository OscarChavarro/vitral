// Copyright (c) 2004-2005  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org)
//
// $URL$
// $Id$
// SPDX-License-Identifier: LGPL-3.0-or-later OR LicenseRef-Commercial
//
//
// Author(s)     : Laurent RINEAU

// References:
// [RINE2007] Rineau, L. and Yvinec, M. "A generic software design for Delaunay
//     refinement meshing". Computational Geometry 38(1-2), 2007, pp. 100-110.
// [RUPP1995] Ruppert, J. "A Delaunay Refinement Algorithm for Quality
//     2-Dimensional Mesh Generation". Journal of Algorithms 18(3), 1995,
//     pp. 548-585.

import type { _PreviousMesherLevel } from "./_PreviousMesherLevel.js";
import { _RefinementPointStatus } from "./_RefinementPointStatus.js";

/**
Trivial level, without elements to be refined, that is the previous one of the level with the
highest priority: Null_mesher_level from section [RINE2007].3.2.
*/
export class _NullMesherLevel implements _PreviousMesherLevel {
    public refine(): void {}

    public checkRefinementPoint(): _RefinementPointStatus {
        return _RefinementPointStatus.PERMITTED;
    }

    public areListsEmpty(): boolean {
        return true;
    }
}

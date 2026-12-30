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

import type { Vector2Dd } from "../../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import type { _MeshVisitor } from "./_MeshVisitor.js";
import type { _RefinementPointStatus } from "./_RefinementPointStatus.js";
import type { _TriangulationMesherLevelTraits2 } from "./_TriangulationMesherLevelTraits2.js";

/** What a mesher level needs from the previous one (section [RINE2007].3.2). */
export interface _PreviousMesherLevel {
    /// BORROW: `visitorRef`: valid during the call
    refine(visitorRef: _MeshVisitor<never>): void;

    checkRefinementPoint(p: Vector2Dd, zone: _TriangulationMesherLevelTraits2.Zone): _RefinementPointStatus;

    areListsEmpty(): boolean;
}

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

import type { Vector2Dd } from "../../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import type { _ConstrainedMesh } from "../_ConstrainedMesh.js";
import type { _DelaunayMeshFaceBase2 } from "../constrainedDelaunay/_DelaunayMeshFaceBase2.js";
import type { _DelaunayMeshVertexBase2 } from "../constrainedDelaunay/_DelaunayMeshVertexBase2.js";

/**
Criterion that says which edges are encroached: `_DiametralCircleCriterion`, that is the default
one, or `_CircleTestCriterion`.
*/
export interface _EncroachmentCriterion {
    /** Whether the edge (`fh`, `i`) is encroached by the vertices that are opposite to it. */
    isEncroached(tr: _ConstrainedMesh, fh: _DelaunayMeshFaceBase2, i: number): boolean;

    /** The same test for the edge (`va`, `vb`). */
    isEncroached(tr: _ConstrainedMesh, va: _DelaunayMeshVertexBase2, vb: _DelaunayMeshVertexBase2): boolean;

    /** Tests if the point `p` encroaches upon the edge (`fh`, `i`). */
    isEncroached(tr: _ConstrainedMesh, fh: _DelaunayMeshFaceBase2, i: number, p: Vector2Dd): boolean;
}

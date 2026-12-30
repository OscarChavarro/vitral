// Copyright (c) 2005  INRIA Sophia-Antipolis (France).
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

import type { Vector2Dd } from "../../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import type { _DelaunayMeshVertexBase2 } from "../constrainedDelaunay/_DelaunayMeshVertexBase2.js";
import type { _TriangulationMesherLevelTraits2 } from "./_TriangulationMesherLevelTraits2.js";

/**
Visitor of a mesher level, as described in section [RINE2007].3.2. The visitors update the sets of
elements to be refined of the other levels when one of them inserts a point.
*/
export interface _MeshVisitor<Element> {
    /** The levels receive the visitors by value. */
    /// OWN (return): new object; the caller owns it
    copy(): _MeshVisitor<Element>;

    /// BORROW (return): object of this one; valid while it lives
    previousLevel(): _MeshVisitor<never>;

    beforeConflicts(e: Element, p: Vector2Dd): void;

    beforeInsertion(e: Element, p: Vector2Dd, zone: _TriangulationMesherLevelTraits2.Zone): void;

    afterInsertion(v: _DelaunayMeshVertexBase2): void;

    afterNoInsertion(e: Element, p: Vector2Dd, zone: _TriangulationMesherLevelTraits2.Zone): void;
}

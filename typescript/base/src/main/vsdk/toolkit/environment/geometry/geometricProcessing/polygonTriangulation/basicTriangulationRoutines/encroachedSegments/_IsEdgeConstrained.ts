// Copyright (c) 2004-2005  INRIA Sophia-Antipolis (France).
// Copyright (c) 2010       GeometryFactory Sarl (France)
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
//
// Author(s)     : Laurent Rineau

// References:
// [SHEW2000] Shewchuk, J. R. "Mesh Generation for Domains with Small Angles".
//     Proc. 16th Annual Symposium on Computational Geometry, ACM, 2000, pp. 1-10.
// [SHEW2002] Shewchuk, J. R. "Delaunay Refinement Algorithms for Triangular
//     Mesh Generation". Computational Geometry 22(1-3), 2002, pp. 21-74.
// [RINE2007] Rineau, L. and Yvinec, M. "A generic software design for Delaunay
//     refinement meshing". Computational Geometry 38(1-2), 2007, pp. 100-110.

import type { _ConstrainedMesh } from "../_ConstrainedMesh.js";
import type { _TriangulationDsEdgeCirculator2 } from "../triangulationDataStructure/_TriangulationDsEdgeCirculator2.js";
import type { _FilterCirculator } from "./_FilterCirculator.js";

/** Filter of the edges around a vertex: only the constrained ones are part of the clusters. */
export class _IsEdgeConstrained implements _FilterCirculator.Predicate<_TriangulationDsEdgeCirculator2> {
    /// BORROW: triangulation of the caller; must outlive this object
    private readonly triangulationRef: _ConstrainedMesh;

    public constructor(triangulation: _ConstrainedMesh) {
        this.triangulationRef = triangulation;
    }

    /// BORROW: `ecRef`: valid during the call
    public test(ecRef: _TriangulationDsEdgeCirculator2): boolean {
        return this.triangulationRef.isConstrained(ecRef.get());
    }
}

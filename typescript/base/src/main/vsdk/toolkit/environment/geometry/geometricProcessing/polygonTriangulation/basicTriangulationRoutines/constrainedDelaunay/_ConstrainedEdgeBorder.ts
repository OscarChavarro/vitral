// Copyright (c) 2022  GeometryFactory (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s)     : Andreas Fabri

import type { _ConstrainedMesh } from "../_ConstrainedMesh.js";
import type { _HandlePair } from "../triangulationDataStructure/_HandlePair.js";
import type { _DelaunayMeshFaceBase2 } from "./_DelaunayMeshFaceBase2.js";

type Edge = _HandlePair<_DelaunayMeshFaceBase2, number>;

/**
Tells whether an edge separates the domain from the outside: in CGAL, every constrained edge.
*/
export class _ConstrainedEdgeBorder {
    private readonly triangulation: _ConstrainedMesh;

    public constructor(ct: _ConstrainedMesh) {
        this.triangulation = ct;
    }

    public isBorder(e: Edge): boolean {
        return this.triangulation.isConstrained(e);
    }
}

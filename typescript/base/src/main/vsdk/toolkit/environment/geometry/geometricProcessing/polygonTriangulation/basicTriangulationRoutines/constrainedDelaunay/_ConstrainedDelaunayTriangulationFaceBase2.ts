// Copyright (c) 2013 INRIA Sophia-Antipolis (France),
//               2014-2015 GeometryFactory (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s) : Jane Tournois, Raul Gallegos
//

// References:
// [TOUR2010b] Tournois, J., Alliez, P. and Devillers, O. "2D Centroidal Voronoi
//     Tessellations with Constraints". Numerical Mathematics: Theory, Methods
//     and Applications 3(2), 2010, pp. 212-222.

import type { _HandlePair } from "../triangulationDataStructure/_HandlePair.js";
import { _ConstrainedTriangulationFaceBase2 } from "./_ConstrainedTriangulationFaceBase2.js";
import type { _DelaunayMeshFaceBase2 } from "./_DelaunayMeshFaceBase2.js";

/**
Adds to the face the results of algorithm [TOUR2010b].1: whether it is blind (definition
[TOUR2010b].2.1), and the constrained edge that separates it from its circumcenter. See
`_BoundedVoronoiDiagram`.
*/
export class _ConstrainedDelaunayTriangulationFaceBase2 extends _ConstrainedTriangulationFaceBase2 {
    private blind = false;
    private blindingConstraint: _HandlePair<_DelaunayMeshFaceBase2, number> | null = null;

    public override construct(): void {
        super.construct();
        this.blind = false;
        this.blindingConstraint = null;
    }

    /** Definition [TOUR2010b].2.1: sees its circumcenter or not? */
    public isBlind(): boolean {
        return this.blind;
    }

    public setBlind(b: boolean): void {
        this.blind = b;
    }

    /**
    If blind, the constrained edge that prevents the face to see its circumcenter: S_f in algorithm
    [TOUR2010b].2.
    */
    public getBlindingConstraint(): _HandlePair<_DelaunayMeshFaceBase2, number> {
        return this.blindingConstraint!.copy();
    }

    public setBlindingConstraint(e: _HandlePair<_DelaunayMeshFaceBase2, number>): void {
        this.blindingConstraint = e.copy();
    }
}

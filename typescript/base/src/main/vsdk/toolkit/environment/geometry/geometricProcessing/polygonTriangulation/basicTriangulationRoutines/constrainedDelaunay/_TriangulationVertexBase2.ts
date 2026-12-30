// Copyright (c) 1997  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
//
// Author(s)     : Mariette Yvinec

// References:
// [BOIS2002] Boissonnat, J.-D. et al. "Triangulations in CGAL". Computational
//     Geometry 22(1-3), 2002, pp. 5-19.

import { Vector2Dd } from "../../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import { _TriangulationDsVertexBase2 } from "../triangulationDataStructure/_TriangulationDsVertexBase2.js";

/**
Adds the position to the vertex. It is the geometric information of the bottom layer of section
[BOIS2002].4.2, that the data structure does not know.
*/
export class _TriangulationVertexBase2 extends _TriangulationDsVertexBase2 {
    private readonly position: Vector2Dd = new Vector2Dd();

    public override construct(): void {
        super.construct();
        this.position.set(0.0, 0.0);
    }

    public setPoint(p: Vector2Dd): void {
        this.position.set(p);
    }

    /**
    The position itself, that is always the same object: the symbolic perturbation of
    `_Triangulation2.sideOfOrientedCircle` identifies the points with it.
    */
    public point(): Vector2Dd {
        return this.position;
    }
}

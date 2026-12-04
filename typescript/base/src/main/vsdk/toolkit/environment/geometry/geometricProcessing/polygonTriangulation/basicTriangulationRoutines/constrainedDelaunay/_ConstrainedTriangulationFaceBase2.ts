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

import { _TriangulationFaceBase2 } from "./_TriangulationFaceBase2.js";

/**
Adds to the face the status of its edges: `constrainedEdges[i]` says whether the edge opposite to
the vertex i is constrained. The edges are implicit, so each status is stored in the two faces of
the edge, as described in section [BOIS2002].3.
*/
export class _ConstrainedTriangulationFaceBase2 extends _TriangulationFaceBase2 {
    protected readonly constrainedEdges: boolean[] = [false, false, false];

    public override construct(): void {
        super.construct();
        this.setConstraints(false, false, false);
    }

    public setConstraints(c0: boolean, c1: boolean, c2: boolean): void {
        this.constrainedEdges[0] = c0;
        this.constrainedEdges[1] = c1;
        this.constrainedEdges[2] = c2;
    }

    public setConstraint(i: number, b: boolean): void {
        this.constrainedEdges[i] = b;
    }

    public isConstrained(i: number): boolean {
        return this.constrainedEdges[i]!;
    }

    public override reorient(): void {
        super.reorient();
        this.setConstraints(this.constrainedEdges[1]!, this.constrainedEdges[0]!, this.constrainedEdges[2]!);
    }

    public override ccwPermute(): void {
        super.ccwPermute();
        this.setConstraints(this.constrainedEdges[2]!, this.constrainedEdges[0]!, this.constrainedEdges[1]!);
    }

    public override cwPermute(): void {
        super.cwPermute();
        this.setConstraints(this.constrainedEdges[1]!, this.constrainedEdges[2]!, this.constrainedEdges[0]!);
    }
}

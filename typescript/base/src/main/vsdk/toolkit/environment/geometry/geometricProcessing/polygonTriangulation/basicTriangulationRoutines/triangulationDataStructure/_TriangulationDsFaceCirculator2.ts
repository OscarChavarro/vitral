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
//                 Menelaos Karavelas <mkaravel@cse.nd.edu>

import type { _DelaunayMeshFaceBase2 } from "../constrainedDelaunay/_DelaunayMeshFaceBase2.js";
import type { _DelaunayMeshVertexBase2 } from "../constrainedDelaunay/_DelaunayMeshVertexBase2.js";
import { _TriangulationCwCcw2 } from "./_TriangulationCwCcw2.js";

/** Turn around a vertex, through its incident faces. */
export class _TriangulationDsFaceCirculator2 extends _TriangulationCwCcw2 {
    private center: _DelaunayMeshVertexBase2 | null;
    private pos: _DelaunayMeshFaceBase2 | null;

    public constructor(v: _DelaunayMeshVertexBase2 | null, f: _DelaunayMeshFaceBase2 | null = null) {
        super();
        this.center = v;
        this.pos = f;
        if (this.center === null) {
            this.pos = null;
        } else if (this.pos === null) {
            this.pos = this.center.face();
        }

        if (this.pos === null || this.pos.dimension() < 2) {
            this.center = null;
            this.pos = null;
        }
    }

    /// OWN (return): new object; the caller owns it
    public copy(): _TriangulationDsFaceCirculator2 {
        /// OWN: returned to the caller
        const result = new _TriangulationDsFaceCirculator2(null);
        result.center = this.center;
        result.pos = this.pos;
        return result;
    }

    /** Moves to the next face, counterclockwise. */
    public increment(): void {
        const i = this.pos!.index(this.center!);
        this.pos = this.pos!.neighbor(_TriangulationCwCcw2.ccw(i));
    }

    /** Moves to the next face, clockwise. */
    public decrement(): void {
        const i = this.pos!.index(this.center!);
        this.pos = this.pos!.neighbor(_TriangulationCwCcw2.cw(i));
    }

    /// BORROW: `otherRef`: valid during the call
    public equals(otherRef: _TriangulationDsFaceCirculator2): boolean {
        return this.center === otherRef.center && this.pos === otherRef.pos;
    }

    public isEmpty(): boolean {
        return this.center === null || this.pos === null;
    }

    /** The current face. It must not be empty. */
    public get(): _DelaunayMeshFaceBase2 {
        return this.pos!;
    }
}

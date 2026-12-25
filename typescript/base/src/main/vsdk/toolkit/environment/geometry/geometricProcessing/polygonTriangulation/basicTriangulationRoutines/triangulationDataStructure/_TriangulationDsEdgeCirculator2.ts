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
import { _HandlePair } from "./_HandlePair.js";
import { _TriangulationCwCcw2 } from "./_TriangulationCwCcw2.js";

/** Turn around a vertex, through its incident edges. */
export class _TriangulationDsEdgeCirculator2 extends _TriangulationCwCcw2 {
    private edgeIndex: number;
    private center: _DelaunayMeshVertexBase2 | null;
    private pos: _DelaunayMeshFaceBase2 | null;

    public constructor(v: _DelaunayMeshVertexBase2 | null = null, f: _DelaunayMeshFaceBase2 | null = null) {
        super();
        this.edgeIndex = 0;
        this.center = v;
        this.pos = f;
        if (this.center === null) {
            this.pos = null;
        } else if (this.pos === null) {
            this.pos = this.center.face();
        }

        if (this.center === null || this.pos === null || this.pos.dimension() < 1) {
            this.center = null;
            this.pos = null;
            return;
        }
        const i = this.pos.index(this.center);
        if (this.pos.dimension() === 2) {
            this.edgeIndex = _TriangulationCwCcw2.ccw(i);
        } else {
            this.edgeIndex = 2;
        }
    }

    /// OWN (return): new object; the caller owns it
    public copy(): _TriangulationDsEdgeCirculator2 {
        /// OWN: returned to the caller
        const result = new _TriangulationDsEdgeCirculator2();
        result.edgeIndex = this.edgeIndex;
        result.center = this.center;
        result.pos = this.pos;
        return result;
    }

    /** Moves to the next edge, counterclockwise. */
    public increment(): void {
        let i = this.pos!.index(this.center!);
        if (this.pos!.dimension() === 1) {
            this.pos = this.pos!.neighbor(i === 0 ? 1 : 0);
        } else {
            this.pos = this.pos!.neighbor(_TriangulationCwCcw2.ccw(i));
            i = this.pos.index(this.center!);
            this.edgeIndex = _TriangulationCwCcw2.ccw(i);
        }
    }

    /// BORROW: `otherRef`: valid during the call
    public equals(otherRef: _TriangulationDsEdgeCirculator2): boolean {
        return this.center === otherRef.center && this.edgeIndex === otherRef.edgeIndex && this.pos === otherRef.pos;
    }

    public isEmpty(): boolean {
        return this.center === null || this.pos === null;
    }

    /** The current edge, that is a new object each time. It must not be empty. */
    public get(): _HandlePair<_DelaunayMeshFaceBase2, number> {
        return new _HandlePair(this.pos!, this.edgeIndex);
    }
}

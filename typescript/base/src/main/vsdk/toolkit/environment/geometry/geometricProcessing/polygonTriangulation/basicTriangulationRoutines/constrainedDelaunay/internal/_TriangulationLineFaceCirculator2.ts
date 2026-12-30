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
// [SHEW2015] Shewchuk, J. R. and Brown, B. C. "Fast Segment Insertion and
//     Incremental Construction of Constrained Delaunay Triangulations".
//     Computational Geometry 48(8), 2015, pp. 554-574.
// [DEVI2002] Devillers, O., Pion, S. and Teillaud, M. "Walking in a
//     Triangulation". International Journal of Foundations of Computer Science
//     13(2), 2002, pp. 181-199.

import { Vector2Dd } from "../../../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import { _TriangulationCwCcw2 } from "../../triangulationDataStructure/_TriangulationCwCcw2.js";
import type { _DelaunayMeshFaceBase2 } from "../_DelaunayMeshFaceBase2.js";
import type { _DelaunayMeshVertexBase2 } from "../_DelaunayMeshVertexBase2.js";
import { _Sign } from "../_Sign.js";
import type { _Triangulation2 } from "../_Triangulation2.js";

const ccw = _TriangulationCwCcw2.ccw;
const cw = _TriangulationCwCcw2.cw;

/**
Walk through the faces that are crossed by the ray from a vertex to a point. It is the one that
section [SHEW2015].3 uses to find the triangles that a new constraint crosses. It is the straight
walk of section [DEVI2002].3.1.

`State` says how the line enters in the face and how it leaves it, through a vertex or through
an edge. That way it also handles the degenerate cases, where the line goes through a vertex or
along an edge (section [DEVI2002].3.3).
*/
export class _TriangulationLineFaceCirculator2 extends _TriangulationCwCcw2 {
    private pos: _DelaunayMeshFaceBase2 | null = null;
    /// BORROW: triangulation of the caller; must outlive this object
    private triangulationRef: _Triangulation2 | null;
    private state: _TriangulationLineFaceCirculator2.State = _TriangulationLineFaceCirculator2.State.UNDEFINED;
    private vertexIndex = 0;
    private readonly origin: Vector2Dd;
    private readonly target: Vector2Dd;

    /**
    Finds the first face with a turn around the vertex: it is the "rotary traversal" of section
    [SHEW2015].3, and the initialization step of section [DEVI2002].3.1.
    */
    /// BORROW: `trRef`: kept in attribute `triangulationRef`
    public constructor(v: _DelaunayMeshVertexBase2, trRef: _Triangulation2, dir: Vector2Dd) {
        // begin at the face incident to v, traversed by the ray from v to
        // dir
        // or null iterator
        super();
        this.triangulationRef = trRef;
        this.origin = new Vector2Dd(v.point());
        this.target = new Vector2Dd(dir);

        // find a finite vertex to the left of the line
        // if there is no, the line_face_circulator is null
        const fc = trRef.incidentFaces(v);
        const done = fc.copy();
        let ic = fc.get().index(v);
        let vt = fc.get().vertex(cw(ic));
        while (trRef.isInfinite(vt) || trRef.orientation(this.origin, this.target, vt.point()) !== _Sign.LEFT_TURN) {
            fc.increment();
            ic = fc.get().index(v);
            vt = fc.get().vertex(cw(ic));
            if (fc.equals(done)) {
                this.triangulationRef = null;
                return;
            }
        }

        // now vt is finite and to the left of the line
        let vr = fc.get().vertex(ccw(ic));
        let pqr = _Sign.RIGHT_TURN; // warning "pqr might be used uninitialized"
        while (
            !trRef.isInfinite(vr) &&
            (pqr = trRef.orientation(this.origin, this.target, vr.point())) === _Sign.LEFT_TURN
        ) {
            fc.decrement();
            ic = fc.get().index(v);
            vr = fc.get().vertex(ccw(ic));
        }

        // vr can be infinite or finite.
        // If finite [pqr] is COLLINEAR or RIGHT_TURN
        // reset vt and conclude.  vt is still finite and [pqt] still LEFT_TURN
        ic = fc.get().index(v);
        if (trRef.isInfinite(vr)) {
            fc.decrement();
            ic = fc.get().index(v);
            vr = fc.get().vertex(ccw(ic));
            pqr = trRef.orientation(this.origin, this.target, vr.point());
            switch (pqr) {
                case _Sign.RIGHT_TURN:
                case _Sign.COLLINEAR:
                    fc.increment();
                    ic = fc.get().index(trRef.infiniteVertex());
                    this.pos = fc.get();
                    this.state = _TriangulationLineFaceCirculator2.State.VERTEX_VERTEX;
                    this.vertexIndex = ic;
                    break;
                case _Sign.LEFT_TURN:
                    this.triangulationRef = null;
                    break;
                default:
                    break;
            }
        } else if (pqr === _Sign.COLLINEAR) {
            this.pos = fc.get();
            this.state = _TriangulationLineFaceCirculator2.State.VERTEX_VERTEX;
            this.vertexIndex = ccw(ic);
        } else {
            // pqr==RIGHT_TURN
            this.pos = fc.get();
            this.state = _TriangulationLineFaceCirculator2.State.VERTEX_EDGE;
            this.vertexIndex = ic;
        }
    }

    /**
    Goes to the next face. When the line enters through an edge, the orientation of the opposite
    vertex decides through which of the other two edges, or through that vertex, it leaves. When the
    line goes through a vertex, there is a turn around it to find the next face.
    */
    public increment(): void {
        /// BORROW: attribute `triangulationRef`; valid in this function
        const triangulationRef = this.triangulationRef!;
        if (
            this.state === _TriangulationLineFaceCirculator2.State.VERTEX_VERTEX ||
            this.state === _TriangulationLineFaceCirculator2.State.EDGE_VERTEX
        ) {
            let o: number;
            do {
                const n = this.pos!.neighbor(cw(this.vertexIndex));
                this.vertexIndex = n.index(this.pos!);
                this.pos = n;
                if (n.vertex(this.vertexIndex) === triangulationRef.infiniteVertex()) {
                    o = _Sign.COLLINEAR;
                    this.vertexIndex = cw(this.vertexIndex);
                    break;
                }
                o = triangulationRef.orientation(this.origin, this.target, n.vertex(this.vertexIndex).point());
                this.vertexIndex = cw(this.vertexIndex);
            } while (o === _Sign.LEFT_TURN);

            if (o === _Sign.COLLINEAR) {
                this.state = _TriangulationLineFaceCirculator2.State.VERTEX_VERTEX;
                this.vertexIndex = ccw(this.vertexIndex);
            } else {
                this.state = _TriangulationLineFaceCirculator2.State.VERTEX_EDGE;
            }
        } else {
            const n = this.pos!.neighbor(this.vertexIndex);
            const ni = n.index(this.pos!);
            this.pos = n;
            const o = triangulationRef.isInfinite(n.vertex(ni))
                ? _Sign.COLLINEAR
                : triangulationRef.orientation(this.origin, this.target, n.vertex(ni).point());

            switch (o) {
                case _Sign.LEFT_TURN:
                    this.state = _TriangulationLineFaceCirculator2.State.EDGE_EDGE;
                    this.vertexIndex = ccw(ni);
                    break;
                case _Sign.RIGHT_TURN:
                    this.state = _TriangulationLineFaceCirculator2.State.EDGE_EDGE;
                    this.vertexIndex = cw(ni);
                    break;
                default:
                    this.state = _TriangulationLineFaceCirculator2.State.EDGE_VERTEX;
                    this.vertexIndex = ni;
            }
        }
    }

    /** The current face. */
    public get(): _DelaunayMeshFaceBase2 {
        return this.pos!;
    }
}

export namespace _TriangulationLineFaceCirculator2 {
    export enum State {
        UNDEFINED = -1,
        VERTEX_VERTEX,
        VERTEX_EDGE,
        EDGE_VERTEX,
        EDGE_EDGE,
    }
}

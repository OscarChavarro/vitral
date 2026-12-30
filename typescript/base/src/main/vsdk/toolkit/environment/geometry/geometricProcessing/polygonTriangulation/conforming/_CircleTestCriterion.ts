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
// [LAWS1977] Lawson, C. L. "Software for C1 Surface Interpolation". JPL
//     Publication 77-30, 1977. Also in Mathematical Software III, Academic
//     Press, 1977, pp. 161-194.
// [GUIB1985] Guibas, L. and Stolfi, J. "Primitives for the Manipulation of
//     General Subdivisions and the Computation of Voronoi Diagrams". ACM
//     Transactions on Graphics 4(2), 1985, pp. 74-123.

import { VSDKFatalException } from "../../../../../common/VSDKFatalException.js";
import type { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import type { _ConstrainedMesh } from "../basicTriangulationRoutines/_ConstrainedMesh.js";
import type { _DelaunayMeshFaceBase2 } from "../basicTriangulationRoutines/constrainedDelaunay/_DelaunayMeshFaceBase2.js";
import type { _DelaunayMeshVertexBase2 } from "../basicTriangulationRoutines/constrainedDelaunay/_DelaunayMeshVertexBase2.js";
import type { _EncroachmentCriterion } from "../basicTriangulationRoutines/encroachedSegments/_EncroachmentCriterion.js";
import { _PlanarPredicates } from "../basicTriangulationRoutines/planar/_PlanarPredicates.js";
import { _HandlePair } from "../basicTriangulationRoutines/triangulationDataStructure/_HandlePair.js";
import { _TriangulationCwCcw2 } from "../basicTriangulationRoutines/triangulationDataStructure/_TriangulationCwCcw2.js";

type Vertex = _DelaunayMeshVertexBase2;
type Face = _DelaunayMeshFaceBase2;

/**
Criterion that says whether an edge has to be split to make the triangulation Delaunay. The
articles about refinement only use "encroached" for the edges of `_DiametralCircleCriterion`.
Here it is also used for the edges that are not strictly locally conforming Delaunay.

An edge that is not encroached passes the circle test of definition 8.2 of section [GUIB1985].8:
the vertex at one of its sides is not inside of the circle of the triangle at the other one. When
all the edges pass it, constrained or not, the triangulation is Delaunay (lemma 8.4 of that
section, and theorem [LAWS1977].3.2.1.2).

As opposed to the test of the article, an edge is encroached when its four points are on the same
circle.
*/
export class _CircleTestCriterion implements _EncroachmentCriterion {
    /** Whether the edge (`fh`, `i`) is encroached. */
    public isEncroached(tr: _ConstrainedMesh, fh: Face, i: number): boolean;
    /** The same test for the edge (`va`, `vb`). */
    public isEncroached(tr: _ConstrainedMesh, va: Vertex, vb: Vertex): boolean;
    /** This criterion does not have a test for points: in C++ it does not compile. */
    public isEncroached(tr: _ConstrainedMesh, fh: Face, i: number, p: Vector2Dd): boolean;
    public isEncroached(tr: _ConstrainedMesh, a: Face | Vertex, b: number | Vertex, p?: Vector2Dd): boolean {
        if (p !== undefined) {
            throw new VSDKFatalException("_CircleTestCriterion::isEncroached(): there is no test for points");
        }
        let fh: Face;
        let i: number;
        let va: Vertex;
        let vb: Vertex;
        if (typeof b === "number") {
            fh = a as Face;
            i = b;
            va = fh.vertex(_TriangulationCwCcw2.cw(i));
            vb = fh.vertex(_TriangulationCwCcw2.ccw(i));
        } else {
            va = a as Vertex;
            vb = b;
            const edge = tr.isEdge(va, vb)!;
            fh = edge.getFirst()!;
            i = edge.getSecond()!;
        }

        const opposite = this.findOppositeVertices(tr, fh, i);
        if (opposite === null) {
            return false;
        }

        return !this.isOutsideOfCircle(opposite.getFirst()!, vb, va, opposite.getSecond()!);
    }

    /**
    Private function that computes the two vertex vi and mvi that are
    one each side of the edge (fh, i) (vi is in fh and mvi is in
    fh->neighbor(i)) and return null if one of them is infinite.
    */
    private findOppositeVertices(tr: _ConstrainedMesh, fh: Face, i: number): _HandlePair<Vertex, Vertex> | null {
        const vi = fh.vertex(i);
        const mvi = tr.tds().mirrorVertex(fh, i);

        return tr.isInfinite(vi) || tr.isInfinite(mvi) ? null : new _HandlePair(vi, mvi);
    }

    /**
    Private function that returns true if the vertex vs is outside the
    oriented circle passing through vp, vq and vr.
    */
    private isOutsideOfCircle(vp: Vertex, vq: Vertex, vr: Vertex, vs: Vertex): boolean {
        const p = vp.point();
        const q = vq.point();
        const r = vr.point();
        const s = vs.point();

        // The circle criterion of section [LAWS1977].3.1.2 is the InCircle test of section
        // [GUIB1985].8, with the determinant of its lemma 8.1.
        return _PlanarPredicates.sideOfOrientedCircle(p, q, r, s) < 0;
    }
}

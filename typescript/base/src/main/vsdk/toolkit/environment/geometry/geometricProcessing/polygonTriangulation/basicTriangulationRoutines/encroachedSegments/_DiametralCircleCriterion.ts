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
// [RUPP1995] Ruppert, J. "A Delaunay Refinement Algorithm for Quality
//     2-Dimensional Mesh Generation". Journal of Algorithms 18(3), 1995,
//     pp. 548-585.
// [SHEW2002] Shewchuk, J. R. "Delaunay Refinement Algorithms for Triangular
//     Mesh Generation". Computational Geometry 22(1-3), 2002, pp. 21-74.
// [RINE2007] Rineau, L. and Yvinec, M. "A generic software design for Delaunay
//     refinement meshing". Computational Geometry 38(1-2), 2007, pp. 100-110.

import type { Vector2Dd } from "../../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import type { _ConstrainedMesh } from "../_ConstrainedMesh.js";
import type { _DelaunayMeshFaceBase2 } from "../constrainedDelaunay/_DelaunayMeshFaceBase2.js";
import type { _DelaunayMeshVertexBase2 } from "../constrainedDelaunay/_DelaunayMeshVertexBase2.js";
import { _PlanarPredicates } from "../planar/_PlanarPredicates.js";
import { _TriangulationCwCcw2 } from "../triangulationDataStructure/_TriangulationCwCcw2.js";
import type { _EncroachmentCriterion } from "./_EncroachmentCriterion.js";

type Vertex = _DelaunayMeshVertexBase2;
type Face = _DelaunayMeshFaceBase2;

/**
Criterion that says whether an edge is encroached, by the vertices of its two triangles or by a
given point. The edges that are not encroached are strictly locally conforming Gabriel.

From section [RUPP1995].2, a vertex encroaches upon a segment if it is inside of its diametral
circle, the one that has the segment as its diameter. It is the case when the segment is seen
from the vertex with an obtuse angle. The points on the circle do not encroach upon the segment,
as opposed to the implementation described in appendix [SHEW2002].A.

It is enough to test the vertices of the two triangles of the edge. It is the second local
criterion of section [RUPP1995].6, "it is present, but opposite an obtuse angle in a Delaunay
triangle", and figure [SHEW2002].41 explains why it is also valid in a constrained triangulation.
*/
export class _DiametralCircleCriterion implements _EncroachmentCriterion {
    /** Whether the edge (`fh`, `i`) is encroached by the vertices that are opposite to it. */
    public isEncroached(tr: _ConstrainedMesh, fh: Face, i: number): boolean;
    /** The same test for the edge (`va`, `vb`). */
    public isEncroached(tr: _ConstrainedMesh, va: Vertex, vb: Vertex): boolean;
    /** Tests if the point `p` encroaches upon the edge (`fh`, `i`). */
    public isEncroached(tr: _ConstrainedMesh, fh: Face, i: number, p: Vector2Dd): boolean;
    /**
    Tests if the point `p` encroaches upon the edge (`va`, `vb`): it sees the edge with an obtuse
    angle.
    */
    public isEncroached(tr: _ConstrainedMesh, va: Vertex, vb: Vertex, p: Vector2Dd): boolean;
    public isEncroached(tr: _ConstrainedMesh, a: Face | Vertex, b: number | Vertex, p?: Vector2Dd): boolean {
        if (typeof b === "number") {
            const fh = a as Face;
            const va = fh.vertex(_TriangulationCwCcw2.cw(b));
            const vb = fh.vertex(_TriangulationCwCcw2.ccw(b));
            if (p !== undefined) {
                return this.isEncroached(tr, va, vb, p);
            }

            const vi = fh.vertex(b);
            const mvi = tr.tds().mirrorVertex(fh, b);

            return (
                (!tr.isInfinite(vi) && this.isEncroached(tr, va, vb, vi.point())) ||
                (!tr.isInfinite(mvi) && this.isEncroached(tr, va, vb, mvi.point()))
            );
        }

        const va = a as Vertex;
        if (p !== undefined) {
            return _PlanarPredicates.angle(va.point(), p, b.point()) < 0;
        }
        const edge = tr.isEdge(va, b)!;
        return this.isEncroached(tr, edge.getFirst()!, edge.getSecond()!);
    }
}

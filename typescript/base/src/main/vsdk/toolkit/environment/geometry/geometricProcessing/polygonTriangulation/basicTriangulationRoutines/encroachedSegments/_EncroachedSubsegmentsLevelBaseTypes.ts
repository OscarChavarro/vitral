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

import type { _ConstrainedMesh } from "../_ConstrainedMesh.js";
import type { _DelaunayMeshFaceBase2 } from "../constrainedDelaunay/_DelaunayMeshFaceBase2.js";
import type { _DelaunayMeshVertexBase2 } from "../constrainedDelaunay/_DelaunayMeshVertexBase2.js";
import type { _FilteredQueueContainer } from "../mesherLevel/_FilteredQueueContainer.js";
import { _HandlePair } from "../triangulationDataStructure/_HandlePair.js";

/** This class defines several auxiliary types for `_EncroachedSubsegmentsLevelBase`. */
export class _EncroachedSubsegmentsLevelBaseTypes {
    private constructor() {}
}

export namespace _EncroachedSubsegmentsLevelBaseTypes {
    export type ConstrainedEdge = _HandlePair<_DelaunayMeshVertexBase2, _DelaunayMeshVertexBase2>;

    /**
    Object predicate that tests if a given `ConstrainedEdge` is
    really an edge of the triangulation and is constrained.
    It is the condition "if s is still an edge of T" of the subroutine
    SplitEncroachedSubsegments, line 38 of figure [SHEW2002].39.
    */
    export class IsAConstrainedEdge implements _FilteredQueueContainer.Predicate<
        ConstrainedEdge,
        _HandlePair<_DelaunayMeshFaceBase2, number>
    > {
        private readonly triangulation: _ConstrainedMesh;
        private edge: _HandlePair<_DelaunayMeshFaceBase2, number> | null = null;

        /** @param triangulation points to the triangulation. */
        public constructor(triangulation: _ConstrainedMesh) {
            this.triangulation = triangulation;
        }

        public test(ce: ConstrainedEdge): boolean {
            const found = this.triangulation.isEdge(ce.getFirst()!, ce.getSecond()!);
            if (found === null) {
                return false;
            }
            this.edge = found;
            return found.getFirst()!.isConstrained(found.getSecond()!);
        }

        public result(): _HandlePair<_DelaunayMeshFaceBase2, number> {
            return this.edge!.copy();
        }
    }
}

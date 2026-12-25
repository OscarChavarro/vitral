// Copyright (c) 2005  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org)
//
// $URL$
// $Id$
// SPDX-License-Identifier: LGPL-3.0-or-later OR LicenseRef-Commercial
//
//
// Author(s)     : Laurent RINEAU

// References:
// [RINE2007] Rineau, L. and Yvinec, M. "A generic software design for Delaunay
//     refinement meshing". Computational Geometry 38(1-2), 2007, pp. 100-110.

import type { _ConstrainedMesh } from "../_ConstrainedMesh.js";
import { _NoOwnRefinementPointCheck } from "./_NoOwnRefinementPointCheck.js";
import type { _PreviousMesherLevel } from "./_PreviousMesherLevel.js";

/** This class implements the `triangulationRefImpl` function. */
export abstract class _TriangulationRefImpl<
    Element,
    Geometry extends { equals(other: Geometry): boolean },
> extends _NoOwnRefinementPointCheck<Element, Geometry> {
    /** The triangulation itself. */
    private readonly constrainedTriangulation: _ConstrainedMesh;

    /// BORROW: `previousRef`: valid during the call
    public constructor(t: _ConstrainedMesh, previousRef: _PreviousMesherLevel) {
        super(previousRef);
        this.constrainedTriangulation = t;
    }

    public override triangulationRefImpl(): _ConstrainedMesh {
        return this.constrainedTriangulation;
    }
}

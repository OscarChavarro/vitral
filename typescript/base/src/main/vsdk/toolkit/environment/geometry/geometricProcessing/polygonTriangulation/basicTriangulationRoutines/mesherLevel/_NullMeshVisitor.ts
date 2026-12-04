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

import type { _MeshVisitor } from "./_MeshVisitor.js";

/**
Trivial visitor whose methods do nothing: Null_visitor from section [RINE2007].3.2. The visitors
update the sets of elements to be refined of the other levels when one of them inserts a point.
They are linked with `previousLevel`, in the same way as the levels (figure [RINE2007].1). See
`_EncroachedSubsegmentsLevelVisitor`.
*/
export class _NullMeshVisitor implements _MeshVisitor<unknown> {
    public copy(): _NullMeshVisitor {
        return this;
    }

    public previousLevel(): _NullMeshVisitor {
        return this;
    }

    public beforeConflicts(): void {}

    public beforeInsertion(): void {}

    public afterInsertion(): void {}

    public afterNoInsertion(): void {}
}

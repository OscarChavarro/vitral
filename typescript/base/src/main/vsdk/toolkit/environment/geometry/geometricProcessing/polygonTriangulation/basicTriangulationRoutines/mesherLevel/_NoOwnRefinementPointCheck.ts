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

import { _MesherLevel } from "./_MesherLevel.js";
import { _RefinementPointStatus } from "./_RefinementPointStatus.js";

/**
This class implements an empty checkOwnRefinementPointImpl()
function. The levels of a planar mesh do not reject their own points:
only the ones of the levels with less priority are tested (section
[RINE2007].3.1).

In C++ it is one of the several base classes of a level. Here the default implementations are a
chain of classes that derive from the mesher level.
*/
export abstract class _NoOwnRefinementPointCheck<
    Element,
    Geometry extends { equals(other: Geometry): boolean },
> extends _MesherLevel<Element, Geometry> {
    public override checkOwnRefinementPointImpl(): _RefinementPointStatus {
        return _RefinementPointStatus.PERMITTED;
    }
}

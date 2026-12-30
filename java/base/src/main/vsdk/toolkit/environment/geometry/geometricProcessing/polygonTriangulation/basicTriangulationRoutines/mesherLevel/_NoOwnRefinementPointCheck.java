// Copyright (c) 2005  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org)
//
// SPDX-License-Identifier: LGPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s)     : Laurent RINEAU

// References:
// [RINE2007] Rineau, L. and Yvinec, M. "A generic software design for Delaunay
//     refinement meshing". Computational Geometry 38(1-2), 2007, pp. 100-110.

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.mesherLevel;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.mesherLevel._TriangulationMesherLevelTraits2.Zone;

/**
 This interface implements an empty checkOwnRefinementPointImpl()
    function. The levels of a planar mesh do not reject their own points:
    only the ones of the levels with less priority are tested (section
    [RINE2007].3.1).
*/
public interface _NoOwnRefinementPointCheck {
    default _RefinementPointStatus checkOwnRefinementPointImpl(Vector2Dd p, Zone zone) {
        return _RefinementPointStatus.PERMITTED;
    }
}

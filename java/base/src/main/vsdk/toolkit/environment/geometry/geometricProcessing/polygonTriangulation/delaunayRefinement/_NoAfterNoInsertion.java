// Copyright (c) 2005  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org)
//
// SPDX-License-Identifier: LGPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s)     : Laurent RINEAU

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.delaunayRefinement;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshFaceBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.mesherLevel._TriangulationMesherLevelTraits2.Zone;

/**
 This interface implements an empty afterNoInsertionImpl()
    function.
*/
public interface _NoAfterNoInsertion {
    default void afterNoInsertionImpl(_DelaunayMeshFaceBase2 f, Vector2Dd p, Zone zone) {}
}

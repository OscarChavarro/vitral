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
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshVertexBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.mesherLevel._TriangulationMesherLevelTraits2.Zone;

/**
Visitor of a `_MesherLevel`, whose elements are of the type Element. The visitors update the sets of
elements to be refined of the other levels when one of them inserts a point (section
[RINE2007].3.2). The previous level of any level refines edges.
*/
public interface _MeshVisitor<Element> {
    _MeshVisitor<Element> copy();

    _NullMeshVisitor previousLevel();

    void beforeConflicts(Element e, Vector2Dd p);

    void beforeInsertion(Element e, Vector2Dd p, Zone zone);

    void afterInsertion(_DelaunayMeshVertexBase2 v);

    void afterNoInsertion(Element e, Vector2Dd p, Zone zone);
}

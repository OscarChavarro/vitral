// Copyright (c) 1999,2000,2001,2002,2003  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s)     : Mariette Yvinec

// References:
// [BOIS2002] Boissonnat, J.-D. et al. "Triangulations in CGAL". Computational
//     Geometry 22(1-3), 2002, pp. 5-19.

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure;

import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshFaceBase2;

/**
Vertex as described in section [BOIS2002].3, with the pointer to one of its incident faces. It is
part of the bottom layer of section [BOIS2002].4.2.
*/
public class _TriangulationDsVertexBase2 implements _CompactContainerElement {
    private _DelaunayMeshFaceBase2 incidentFace;
    private int timeStamp;

    public _TriangulationDsVertexBase2() {
        incidentFace = null;
    }

    @Override
    public void initialize() {
        incidentFace = null;
    }

    public _DelaunayMeshFaceBase2 face() {
        return incidentFace;
    }

    public void setFace(_DelaunayMeshFaceBase2 f) {
        incidentFace = f;
    }

    // For use by the _CompactContainer.
    @Override
    public int getTimeStamp() {
        return timeStamp;
    }

    @Override
    public void setTimeStamp(int stamp) {
        timeStamp = stamp;
    }
}

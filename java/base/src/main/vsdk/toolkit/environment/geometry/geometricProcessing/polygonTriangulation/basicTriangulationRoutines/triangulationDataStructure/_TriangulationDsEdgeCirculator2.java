// Copyright (c) 1997  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s)     : Mariette Yvinec
//                 Menelaos Karavelas <mkaravel@cse.nd.edu>

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure;

import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshFaceBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshVertexBase2;

/** Turns around a vertex, through its incident edges. */
public class _TriangulationDsEdgeCirculator2 extends _TriangulationCwCcw2 {
    private int edgeIndex;
    private _DelaunayMeshVertexBase2 center;
    private _DelaunayMeshFaceBase2 pos;

    public _TriangulationDsEdgeCirculator2() {
        edgeIndex = 0;
        center = null;
        pos = null;
    }

    public _TriangulationDsEdgeCirculator2(_DelaunayMeshVertexBase2 v, _DelaunayMeshFaceBase2 f) {
        center = v;
        pos = f;
        if (center == null) {
            pos = null;
        } else if (pos == null) {
            pos = v.face();
        }

        if (pos == null || pos.dimension() < 1) {
            edgeIndex = 0;
            center = null;
            pos = null;
            return;
        }
        int i = pos.index(center);
        if (pos.dimension() == 2) {
            edgeIndex = ccw(i);
        } else {
            edgeIndex = 2;
        }
    }

    public _TriangulationDsEdgeCirculator2(_TriangulationDsEdgeCirculator2 other) {
        edgeIndex = other.edgeIndex;
        center = other.center;
        pos = other.pos;
    }

    /** Moves counterclockwise. */
    public void increment() {
        int i = pos.index(center);
        if (pos.dimension() == 1) {
            pos = pos.neighbor(i == 0 ? 1 : 0);
            return;
        } else {
            pos = pos.neighbor(ccw(i));
            i = pos.index(center);
            edgeIndex = ccw(i);
        }
    }

    public boolean equals(_TriangulationDsEdgeCirculator2 vc) {
        return (center == vc.center) && (edgeIndex == vc.edgeIndex) && (pos == vc.pos);
    }

    public boolean isEmpty() {
        return (center == null || pos == null);
    }

    public _HandlePair<_DelaunayMeshFaceBase2, Integer> get() {
        return new _HandlePair<_DelaunayMeshFaceBase2, Integer>(pos, edgeIndex);
    }
}

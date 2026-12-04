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

/** Turns around a vertex, through its incident faces. */
public class _TriangulationDsFaceCirculator2 extends _TriangulationCwCcw2 {
    private _DelaunayMeshVertexBase2 center;
    private _DelaunayMeshFaceBase2 pos;

    public _TriangulationDsFaceCirculator2(_DelaunayMeshVertexBase2 v, _DelaunayMeshFaceBase2 f) {
        center = v;
        pos = f;
        if (center == null)
            pos = null;
        else if (pos == null)
            pos = v.face();

        if (pos == null || pos.dimension() < 2) {
            center = null;
            pos = null;
            return;
        }
    }

    public _TriangulationDsFaceCirculator2(_TriangulationDsFaceCirculator2 other) {
        center = other.center;
        pos = other.pos;
    }

    /** Moves counterclockwise. */
    public void increment() {
        int i = pos.index(center);
        pos = pos.neighbor(ccw(i));
    }

    /** Moves clockwise. */
    public void decrement() {
        int i = pos.index(center);
        pos = pos.neighbor(cw(i));
    }

    public boolean equals(_TriangulationDsFaceCirculator2 fc) {
        return (center == fc.center) && (pos == fc.pos);
    }

    public boolean isEmpty() {
        return (center == null || pos == null);
    }

    public _DelaunayMeshFaceBase2 handle() {
        return pos;
    }
}

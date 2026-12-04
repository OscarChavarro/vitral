// Copyright (c) 1997  INRIA Sophia-Antipolis (France).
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
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshVertexBase2;

/**
Face as described in section [BOIS2002].3: the pointers to its three vertices and to its three
neighbors, indexed in counterclockwise order, where the neighbor i is opposite to the vertex i
(figure [BOIS2002].2). It is part of the bottom layer of section [BOIS2002].4.2.

In the article, the base classes only exchange void pointers. Here they know the types of the
handles, that are the final classes of the hierarchy.
*/
public class _TriangulationDsFaceBase2 implements _CompactContainerElement {
    private final _DelaunayMeshVertexBase2[] vertices;
    private final _DelaunayMeshFaceBase2[] neighbors;
    private int timeStamp;

    public _TriangulationDsFaceBase2() {
        vertices = new _DelaunayMeshVertexBase2[3];
        neighbors = new _DelaunayMeshFaceBase2[3];
    }

    @Override
    public void initialize() {
        setVertices();
        setNeighbors();
    }

    public _DelaunayMeshVertexBase2 vertex(int i) {
        return vertices[i];
    }

    public boolean hasVertex(_DelaunayMeshVertexBase2 v) {
        return (vertices[0] == v) || (vertices[1] == v) || (vertices[2] == v);
    }

    public boolean hasVertex(_DelaunayMeshVertexBase2 v, int[] i) {
        if (v == vertices[0]) {
            i[0] = 0;
            return true;
        }
        if (v == vertices[1]) {
            i[0] = 1;
            return true;
        }
        if (v == vertices[2]) {
            i[0] = 2;
            return true;
        }
        return false;
    }

    public int index(_DelaunayMeshVertexBase2 v) {
        if (v == vertices[0])
            return 0;
        if (v == vertices[1])
            return 1;
        return 2;
    }

    public _DelaunayMeshFaceBase2 neighbor(int i) {
        return neighbors[i];
    }

    public int index(_DelaunayMeshFaceBase2 n) {
        if (n == neighbors[0])
            return 0;
        if (n == neighbors[1])
            return 1;
        return 2;
    }

    public void setVertex(int i, _DelaunayMeshVertexBase2 v) {
        vertices[i] = v;
    }

    public void setVertices() {
        vertices[0] = vertices[1] = vertices[2] = null;
    }

    public void setVertices(
        _DelaunayMeshVertexBase2 v0, _DelaunayMeshVertexBase2 v1, _DelaunayMeshVertexBase2 v2) {
        vertices[0] = v0;
        vertices[1] = v1;
        vertices[2] = v2;
    }

    public void setNeighbor(int i, _DelaunayMeshFaceBase2 n) {
        neighbors[i] = n;
    }

    public void setNeighbors() {
        neighbors[0] = neighbors[1] = neighbors[2] = null;
    }

    public void setNeighbors(
        _DelaunayMeshFaceBase2 n0, _DelaunayMeshFaceBase2 n1, _DelaunayMeshFaceBase2 n2) {
        neighbors[0] = n0;
        neighbors[1] = n1;
        neighbors[2] = n2;
    }

    public void reorient() {
        // exchange the vertices 0 and 1
        setVertices(vertices[1], vertices[0], vertices[2]);
        setNeighbors(neighbors[1], neighbors[0], neighbors[2]);
    }

    public void ccwPermute() {
        setVertices(vertices[2], vertices[0], vertices[1]);
        setNeighbors(neighbors[2], neighbors[0], neighbors[1]);
    }

    public void cwPermute() {
        setVertices(vertices[1], vertices[2], vertices[0]);
        setNeighbors(neighbors[1], neighbors[2], neighbors[0]);
    }

    public int dimension() {
        if (vertices[2] != null) {
            return 2;
        } else
            return (vertices[1] != null ? 1 : 0);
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

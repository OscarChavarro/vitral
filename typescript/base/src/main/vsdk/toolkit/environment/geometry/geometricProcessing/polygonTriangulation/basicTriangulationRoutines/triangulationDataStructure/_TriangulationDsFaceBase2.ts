// Copyright (c) 1997  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
//
// Author(s)     : Mariette Yvinec

// References:
// [BOIS2002] Boissonnat, J.-D. et al. "Triangulations in CGAL". Computational
//     Geometry 22(1-3), 2002, pp. 5-19.

import type { _DelaunayMeshFaceBase2 } from "../constrainedDelaunay/_DelaunayMeshFaceBase2.js";
import type { _DelaunayMeshVertexBase2 } from "../constrainedDelaunay/_DelaunayMeshVertexBase2.js";
import type { _CompactContainerElement } from "./_CompactContainerElement.js";

/**
Face as described in section [BOIS2002].3: the pointers to its three vertices and to its three
neighbors, indexed in counterclockwise order, where the neighbor i is opposite to the vertex i
(figure [BOIS2002].2). It is part of the bottom layer of section [BOIS2002].4.2.

In the article, the base classes only exchange void pointers. Here they know the final class of
the faces and the vertices of the data structure, that is the last one of their hierarchy.
*/
export class _TriangulationDsFaceBase2 implements _CompactContainerElement {
    private readonly vertices: (_DelaunayMeshVertexBase2 | null)[] = [null, null, null];
    private readonly neighbors: (_DelaunayMeshFaceBase2 | null)[] = [null, null, null];
    private timeStamp = -1;

    public construct(): void {
        this.setVertices();
        this.setNeighbors();
    }

    /** It is null when the dimension of the face is less than i. */
    public vertex(i: number): _DelaunayMeshVertexBase2 {
        return this.vertices[i]!;
    }

    /** @param i if given, its element 0 receives the index of the vertex, if the face has it */
    public hasVertex(v: _DelaunayMeshVertexBase2 | null, i?: number[]): boolean {
        for (let index = 0; index < 3; ++index) {
            if (v === this.vertices[index]) {
                if (i !== undefined) {
                    i[0] = index;
                }
                return true;
            }
        }
        return false;
    }

    /** It is null when the dimension of the face is less than i, and while it is not set. */
    public neighbor(i: number): _DelaunayMeshFaceBase2 {
        return this.neighbors[i]!;
    }

    /** Index of one of the vertices, or of one of the neighbors. */
    public index(handle: _DelaunayMeshVertexBase2 | _DelaunayMeshFaceBase2): number {
        if (handle === this.vertices[0] || handle === this.neighbors[0]) {
            return 0;
        }
        if (handle === this.vertices[1] || handle === this.neighbors[1]) {
            return 1;
        }
        return 2;
    }

    public setVertex(i: number, v: _DelaunayMeshVertexBase2 | null): void {
        this.vertices[i] = v;
    }

    public setVertices(
        v0: _DelaunayMeshVertexBase2 | null = null,
        v1: _DelaunayMeshVertexBase2 | null = null,
        v2: _DelaunayMeshVertexBase2 | null = null,
    ): void {
        this.vertices[0] = v0;
        this.vertices[1] = v1;
        this.vertices[2] = v2;
    }

    public setNeighbor(i: number, n: _DelaunayMeshFaceBase2 | null): void {
        this.neighbors[i] = n;
    }

    public setNeighbors(
        n0: _DelaunayMeshFaceBase2 | null = null,
        n1: _DelaunayMeshFaceBase2 | null = null,
        n2: _DelaunayMeshFaceBase2 | null = null,
    ): void {
        this.neighbors[0] = n0;
        this.neighbors[1] = n1;
        this.neighbors[2] = n2;
    }

    public reorient(): void {
        //exchange the vertices 0 and 1
        this.setVertices(this.vertices[1], this.vertices[0], this.vertices[2]);
        this.setNeighbors(this.neighbors[1], this.neighbors[0], this.neighbors[2]);
    }

    public ccwPermute(): void {
        this.setVertices(this.vertices[2], this.vertices[0], this.vertices[1]);
        this.setNeighbors(this.neighbors[2], this.neighbors[0], this.neighbors[1]);
    }

    public cwPermute(): void {
        this.setVertices(this.vertices[1], this.vertices[2], this.vertices[0]);
        this.setNeighbors(this.neighbors[1], this.neighbors[2], this.neighbors[0]);
    }

    public dimension(): number {
        if (this.vertices[2] !== null) {
            return 2;
        }
        return this.vertices[1] !== null ? 1 : 0;
    }

    /** For use by the _CompactContainer. */
    public getTimeStamp(): number {
        return this.timeStamp;
    }

    public setTimeStamp(stamp: number): void {
        this.timeStamp = stamp;
    }
}

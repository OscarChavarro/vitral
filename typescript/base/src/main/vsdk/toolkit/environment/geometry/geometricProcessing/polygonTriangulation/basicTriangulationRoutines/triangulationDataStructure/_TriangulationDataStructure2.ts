// Copyright (c) 1997-2010  INRIA Sophia-Antipolis (France).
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

import { _DelaunayMeshFaceBase2 } from "../constrainedDelaunay/_DelaunayMeshFaceBase2.js";
import { _DelaunayMeshVertexBase2 } from "../constrainedDelaunay/_DelaunayMeshVertexBase2.js";
import { _CompactContainer } from "./_CompactContainer.js";
import type { _CompactContainerIterator } from "./_CompactContainerIterator.js";
import { _HandlePair } from "./_HandlePair.js";
import { _IteratorRange } from "./_IteratorRange.js";
import { _TriangulationCwCcw2 } from "./_TriangulationCwCcw2.js";
import { _TriangulationDsEdgeCirculator2 } from "./_TriangulationDsEdgeCirculator2.js";
import { _TriangulationDsEdgeIterator2 } from "./_TriangulationDsEdgeIterator2.js";
import { _TriangulationDsFaceCirculator2 } from "./_TriangulationDsFaceCirculator2.js";

type Vertex = _DelaunayMeshVertexBase2;
type Face = _DelaunayMeshFaceBase2;
type Edge = _HandlePair<Face, number>;

const ccw = _TriangulationCwCcw2.ccw;
const cw = _TriangulationCwCcw2.cw;

/**
Combinatorial part of the triangulations: the triangulation data structure of section
[BOIS2002].4.1, that is the container of the faces and the vertices, and has all the operations
that do not depend on the positions. It is the middle layer of section [BOIS2002].4.2 (figure
[BOIS2002].3): its faces and vertices derive from the base classes, `_TriangulationDsFaceBase2` and
`_TriangulationDsVertexBase2`.

The representation is the one of section [BOIS2002].3, based on faces and vertices:
- A face has its three vertices and its three neighbors, both in counterclockwise order. The
  neighbor i is opposite to the vertex i (figure [BOIS2002].2).
- A vertex has one of its incident faces. The circulators reach the others from it.
- The edges are implicit. An `Edge` (f,i) is the one opposite to the vertex i in the face f, so
  each edge has two names. `mirrorEdge` converts one to the other.

The faces are always a triangulated sphere, because the triangulations add an infinite vertex
(figure [BOIS2002].1). It is also true for `dimension()` 1 and 0, where the faces only use their
two first vertices or the first one, and for -1, with a single vertex.

The handle of a face or a vertex is the object itself.
*/
export class _TriangulationDataStructure2 extends _TriangulationCwCcw2 {
    protected currentDimension = -2;
    protected readonly faceContainer: _CompactContainer<Face> = new _CompactContainer(
        (): Face => new _DelaunayMeshFaceBase2(),
    );
    protected readonly vertexContainer: _CompactContainer<Vertex> = new _CompactContainer(
        (): Vertex => new _DelaunayMeshVertexBase2(),
    );

    //ACCESS FUNCTIONS
    public faces(): _CompactContainer<Face> {
        return this.faceContainer;
    }

    public vertices(): _CompactContainer<Vertex> {
        return this.vertexContainer;
    }

    public dimension(): number {
        return this.currentDimension;
    }

    public numberOfVertices(): number {
        return this.vertices().size();
    }

    public numberOfFaces(): number {
        if (this.dimension() < 2) {
            return 0;
        }
        return this.faces().size();
    }

    /**
    assume va is a vertex of t
    returns the edge ab, with its face on the right of a->b,
    or null if the line segment ab is not an edge of t
    */
    public isEdge(va: Vertex, vb: Vertex): Edge | null {
        let fc = va.face();
        const start = fc;
        if (fc === null) {
            return null;
        }
        let inda: number;
        let indb: number;
        do {
            inda = fc.index(va);
            indb = this.dimension() === 2 ? cw(inda) : 1 - inda;
            if (fc.vertex(indb) === vb) {
                return new _HandlePair(fc, 3 - inda - indb); //works in dim 1 or 2
            }
            fc = fc.neighbor(indb); //turns ccw around va
        } while (fc !== start);
        return null;
    }

    // ITERATORS AND CIRCULATORS

    /**
    The faceIteratorBaseBegin  gives the possibility to iterate over all
    faces in the container  independently of the dimension.
    */
    public faceIteratorBaseBegin(): _CompactContainerIterator<Face> {
        return this.faces().begin();
    }

    public faceIteratorBaseEnd(): _CompactContainerIterator<Face> {
        return this.faces().end();
    }

    public facesBegin(): _CompactContainerIterator<Face> {
        if (this.dimension() < 2) {
            return this.facesEnd();
        }
        return this.faces().begin();
    }

    public facesEnd(): _CompactContainerIterator<Face> {
        return this.faces().end();
    }

    public faceHandles(): _IteratorRange<Face> {
        return new _IteratorRange(this.facesBegin(), this.facesEnd());
    }

    public verticesBegin(): _CompactContainerIterator<Vertex> {
        return this.vertices().begin();
    }

    public verticesEnd(): _CompactContainerIterator<Vertex> {
        return this.vertices().end();
    }

    public edgesBegin(): _TriangulationDsEdgeIterator2 {
        return _TriangulationDsEdgeIterator2.begin(this);
    }

    public edgesEnd(): _TriangulationDsEdgeIterator2 {
        return _TriangulationDsEdgeIterator2.end(this);
    }

    public incidentFaces(v: Vertex, f: Face | null = null): _TriangulationDsFaceCirculator2 {
        return new _TriangulationDsFaceCirculator2(v, f);
    }

    public incidentEdges(v: Vertex, f: Face | null = null): _TriangulationDsEdgeCirculator2 {
        return new _TriangulationDsEdgeCirculator2(v, f);
    }

    public mirrorVertex(f: Face, i: number): Vertex {
        return f.neighbor(i).vertex(this.mirrorIndex(f, i));
    }

    public mirrorIndex(f: Face, i: number): number {
        // return the index of opposite vertex in neighbor(i);
        if (f.dimension() === 1) {
            const j = f.neighbor(i).index(f.vertex(i === 0 ? 1 : 0));
            return j === 0 ? 1 : 0;
        }
        return ccw(f.neighbor(i).index(f.vertex(ccw(i))));
    }

    public mirrorEdge(e: Edge): Edge {
        return new _HandlePair(e.first.neighbor(e.second), this.mirrorIndex(e.first, e.second));
    }

    // MODIFY

    /**
    Replaces the edge (f,i) by the other diagonal of the quadrilateral that its two faces form. The
    faces are reused, so it only changes their vertices and the adjacencies of section [BOIS2002].3.
    */
    public flip(f: Face, i: number): void {
        const n = f.neighbor(i);
        const ni = this.mirrorIndex(f, i); //ni = n->index(f);

        const vCw = f.vertex(cw(i));
        const vCcw = f.vertex(ccw(i));

        // bl == bottom left, tr == top right
        const tr = f.neighbor(ccw(i));
        const tri = this.mirrorIndex(f, ccw(i));
        const bl = n.neighbor(ccw(ni));
        const bli = this.mirrorIndex(n, ccw(ni));

        f.setVertex(cw(i), n.vertex(ni));
        n.setVertex(cw(ni), f.vertex(i));

        // update the neighborhood relations
        this.setAdjacency(f, i, bl, bli);
        this.setAdjacency(f, ccw(i), n, ccw(ni));
        this.setAdjacency(n, ni, tr, tri);

        if (vCw.face() === f) {
            vCw.setFace(n);
        }

        if (vCcw.face() === n) {
            vCcw.setFace(f);
        }
    }

    public insertFirst(): Vertex {
        return this.insertDimUp();
    }

    public insertSecond(): Vertex {
        return this.insertDimUp();
    }

    /** Divides a face in three, joining its vertices with a new one (section [BOIS2002].2.1). */
    public insertInFace(f: Face): Vertex {
        // New vertex will replace f->vertex(0) in face f
        const v = this.createVertex();

        const v0 = f.vertex(0);
        const v2 = f.vertex(2);
        const v1 = f.vertex(1);

        const n1 = f.neighbor(1);
        const n2 = f.neighbor(2);

        const f1 = this.createFace(v0, v, v2, f, n1, null);
        const f2 = this.createFace(v0, v1, v, f, null, n2);

        this.setAdjacency(f1, 2, f2, 1);
        if (n1 !== null) {
            const i1 = this.mirrorIndex(f, 1); //int i1 = n1->index(f);
            n1.setNeighbor(i1, f1);
        }
        if (n2 !== null) {
            const i2 = this.mirrorIndex(f, 2); //int i2 = n2->index(f);
            n2.setNeighbor(i2, f2);
        }

        f.setVertex(0, v);
        f.setNeighbor(1, f1);
        f.setNeighbor(2, f2);

        if (v0.face() === f) {
            v0.setFace(f2);
        }
        v.setFace(f);

        return v;
    }

    /** Divides in two each one of the faces of an edge (section [BOIS2002].2.1). */
    public insertInEdge(f: Face, i: number): Vertex {
        //insert in the edge opposite to vertex i of face f
        let v: Vertex;
        if (this.dimension() === 1) {
            v = this.createVertex();
            const ff = f.neighbor(0);
            const vv = f.vertex(1);
            const g = this.createFace(v, vv, null, ff, f, null);
            f.setVertex(1, v);
            f.setNeighbor(0, g);
            ff.setNeighbor(1, g);
            v.setFace(g);
            vv.setFace(ff);
        } else {
            //dimension() ==2
            const n = f.neighbor(i);
            const ni = this.mirrorIndex(f, i); //n->index(f);
            v = this.insertInFace(f);
            this.flip(n, ni);
        }

        return v;
    }

    /**
    Adds a vertex that increases the dimension of the triangulated sphere from section [BOIS2002].3:
    each face is extended with the new vertex, and a copy of it with the infinite one. It handles in
    the same way the first steps of an incremental construction and the collinear points.
    */
    public insertDimUp(w: Vertex | null = null, orient = true): Vertex {
        // the following function insert
        // a vertex  v which is outside the affine  hull of Tds
        // The triangulation will be starred from  v and w
        // ( geometrically w=  // the infinite vertex )
        // w=nullptr for first and second insertions
        // orient governs the orientation of the resulting triangulation

        const v = this.createVertex();
        this.setDimension(this.dimension() + 1);

        const dim = this.dimension(); //it is the resulting dimension

        switch (dim) {
            case -1: {
                const f1 = this.createFace(v, null, null);
                v.setFace(f1);
                break;
            }
            case 0: {
                const f1 = this.faceIteratorBaseBegin().get();
                const f2 = this.createFace(v, null, null);
                this.setAdjacency(f1, 0, f2, 0);
                v.setFace(f2);
                break;
            }
            case 1:
            case 2: {
                const facesList: Face[] = [];
                const ib = this.faceIteratorBaseBegin();
                const ibEnd = this.faceIteratorBaseEnd();
                for (; !ib.equals(ibEnd); ib.increment()) {
                    facesList.push(ib.get());
                }

                const toDelete: Face[] = [];

                for (const f of facesList) {
                    const g = this.createFace(
                        f.vertex(0),
                        f.vertex(1),
                        f.vertex(2),
                        f.neighbor(0),
                        f.neighbor(1),
                        f.neighbor(2),
                    );

                    f.setVertex(dim, v);
                    g.setVertex(dim, w);
                    this.setAdjacency(f, dim, g, dim);
                    if (f.hasVertex(w)) {
                        toDelete.push(g); // flat face to delete
                    }
                }

                for (const f of facesList) {
                    const g = f.neighbor(dim);
                    for (let j = 0; j < dim; ++j) {
                        g.setNeighbor(j, f.neighbor(j).neighbor(dim));
                    }
                }

                // couldn't unify the code for reorientation matter
                if (dim === 1) {
                    if (orient) {
                        facesList[0]!.reorient();
                        facesList[1]!.neighbor(1).reorient();
                    } else {
                        facesList[0]!.neighbor(1).reorient();
                        facesList[1]!.reorient();
                    }
                } else {
                    // dimension == 2
                    for (const f of facesList) {
                        if (orient) {
                            f.neighbor(2).reorient();
                        } else {
                            f.reorient();
                        }
                    }
                }

                for (const f of toDelete) {
                    let j: number;
                    if (f.vertex(0) === w) {
                        j = 0;
                    } else {
                        j = 1;
                    }
                    const f1 = f.neighbor(dim);
                    const i1 = this.mirrorIndex(f, dim); //f1->index(f);
                    const f2 = f.neighbor(j);
                    const i2 = this.mirrorIndex(f, j); //f2->index(f);
                    this.setAdjacency(f1, i1, f2, i2);
                    this.deleteFace(f);
                }

                v.setFace(facesList[0]!);
                break;
            }
            default:
                break;
        }
        return v;
    }

    public remove1D(v: Vertex): void {
        let f = v.face();
        const i = f.index(v);
        if (i === 0) {
            f = f.neighbor(1);
        }
        const g = f.neighbor(0);
        f.setVertex(1, g.vertex(1));
        this.setAdjacency(f, 0, g.neighbor(0), 1);
        g.vertex(1).setFace(f);
        this.deleteFace(g);
        this.deleteVertex(v);
    }

    public removeSecond(v: Vertex): void {
        this.removeDimDown(v);
    }

    /**
    Inverse of `insertDimUp`: the triangulated sphere loses a dimension when the vertex is removed
    (section [BOIS2002].3).
    */
    public removeDimDown(v: Vertex): void {
        switch (this.dimension()) {
            case -1:
                this.deleteFace(v.face());
                break;
            case 0:
                v.face().neighbor(0).setNeighbor(0, null);
                this.deleteFace(v.face());
                break;
            case 1:
            case 2: {
                // the faces incident to v are down graded one dimension
                // the other faces are deleted
                const toDelete: Face[] = [];
                const toDowngrade: Face[] = [];
                const ib = this.faceIteratorBaseBegin();
                for (; !ib.equals(this.faceIteratorBaseEnd()); ib.increment()) {
                    if (!ib.get().hasVertex(v)) {
                        toDelete.push(ib.get());
                    } else {
                        toDowngrade.push(ib.get());
                    }
                }

                for (const f of toDowngrade) {
                    const j = f.index(v);
                    if (this.dimension() === 1) {
                        if (j === 0) {
                            f.reorient();
                        }
                        f.setVertex(1, null);
                        f.setNeighbor(1, null);
                    } else {
                        //dimension() == 2
                        if (j === 0) {
                            f.cwPermute();
                        } else if (j === 1) {
                            f.ccwPermute();
                        }
                        f.setVertex(2, null);
                        f.setNeighbor(2, null);
                    }
                    f.vertex(0).setFace(f);
                }

                for (const f of toDelete) {
                    this.deleteFace(f);
                }
                break;
            }
            default:
                break;
        }
        this.deleteVertex(v);
        this.setDimension(this.dimension() - 1);
    }

    public createVertex(): Vertex {
        return this.vertices().emplace();
    }

    public createFace(): Face;
    public createFace(f1: Face, i1: number, f2: Face, i2: number, f3: Face, i3: number): Face;
    public createFace(f1: Face, i1: number, f2: Face, i2: number): Face;
    public createFace(f1: Face, i1: number, v: Vertex): Face;
    public createFace(v1: Vertex, v2: Vertex | null, v3: Vertex | null): Face;
    public createFace(
        v1: Vertex,
        v2: Vertex | null,
        v3: Vertex | null,
        f1: Face | null,
        f2: Face | null,
        f3: Face | null,
    ): Face;
    public createFace(
        a?: Face | Vertex,
        b?: number | Vertex | null,
        c?: Face | Vertex | null,
        d?: number | Face | null,
        e?: Face | null,
        f?: number | Face | null,
    ): Face {
        const newf = this.faces().emplace();
        if (a === undefined) {
            return newf;
        }
        if (typeof b !== "number") {
            newf.setVertices(a as Vertex, b, c as Vertex | null);
            if (d !== undefined) {
                newf.setNeighbors(d as Face | null, e, f as Face | null);
            }
            return newf;
        }

        const f1 = a as Face;
        const i1 = b;
        if (d === undefined) {
            newf.setVertices(f1.vertex(cw(i1)), f1.vertex(ccw(i1)), c as Vertex);
            newf.setNeighbors(null, null, f1);
            f1.setNeighbor(i1, newf);
            return newf;
        }
        const f2 = c as Face;
        const i2 = d as number;
        if (e === undefined) {
            newf.setVertices(f1.vertex(cw(i1)), f2.vertex(cw(i2)), f2.vertex(ccw(i2)));
            newf.setNeighbors(f2, null, f1);
            f1.setNeighbor(i1, newf);
            f2.setNeighbor(i2, newf);
            return newf;
        }
        const f3 = e!;
        const i3 = f as number;
        newf.setVertices(f1.vertex(cw(i1)), f2.vertex(cw(i2)), f3.vertex(cw(i3)));
        newf.setNeighbors(f2, f3, f1);
        f1.setNeighbor(i1, newf);
        f2.setNeighbor(i2, newf);
        f3.setNeighbor(i3, newf);
        return newf;
    }

    public setAdjacency(f0: Face, i0: number, f1: Face, i1: number): void {
        f0.setNeighbor(i0, f1);
        f1.setNeighbor(i1, f0);
    }

    public deleteFace(f: Face): void {
        this.faces().erase(f);
    }

    public deleteVertex(v: Vertex): void {
        this.vertices().erase(v);
    }

    // HELPING

    public clear(): void {
        this.faces().clear();
        this.vertices().clear();
        this.setDimension(-2);
    }

    /** SETTING (had to make them public for use in remove from Triangulations) */
    public setDimension(n: number): void {
        this.currentDimension = n;
    }

    /**
    Last step of the Bowyer-Watson algorithm (see _ConstrainedDelaunayTriangulation2):
    creates a new vertex
    and stars from it
    the hole described by the list boundary
    reusing the faces in the list reusable
    the triangulation is assumed to have dim=2
    the hole is supposed to be ccw oriented
    */
    public starHole(boundary: readonly Edge[], reusable: readonly Face[]): Vertex {
        const newv = this.createVertex();
        const reused = [0];

        let fn = boundary[0]!.first;
        let ni = boundary[0]!.second;
        fn.vertex(cw(ni)).setFace(fn);
        const firstF = this.resetOrCreateFace(fn, ni, newv, reusable, reused);
        let previousF = firstF;
        let nextF = firstF;

        for (let i = 1; i < boundary.length; ++i) {
            fn = boundary[i]!.first;
            ni = boundary[i]!.second;
            fn.vertex(cw(ni)).setFace(fn);
            nextF = this.resetOrCreateFace(fn, ni, newv, reusable, reused);
            this.setAdjacency(nextF, 1, previousF, 0);
            previousF = nextF;
        }

        this.setAdjacency(nextF, 0, firstF, 1);
        newv.setFace(firstF);
        return newv;
    }

    private resetOrCreateFace(fn: Face, ni: number, v: Vertex, reusable: readonly Face[], reused: number[]): Face {
        if (reused[0] === reusable.length) {
            return this.createFace(fn, ni, v);
        }
        const f = reusable[reused[0]!]!;
        ++reused[0]!;
        f.setVertices(fn.vertex(cw(ni)), fn.vertex(ccw(ni)), v);
        f.setNeighbors(null, null, fn);
        fn.setNeighbor(ni, f);
        return f;
    }
}

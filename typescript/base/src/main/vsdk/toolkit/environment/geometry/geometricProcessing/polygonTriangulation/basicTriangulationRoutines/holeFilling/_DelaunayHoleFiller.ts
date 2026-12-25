// Copyright (c) 1997-2010  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s)     : Olivier Devillers, Mariette Yvinec

// References:
// [DEVI1999] Devillers, O. "On Deletion in Delaunay Triangulations". Proc. 15th
//     Annual Symposium on Computational Geometry, ACM, 1999, pp. 181-188.

import type { _DelaunayMeshFaceBase2 } from "../constrainedDelaunay/_DelaunayMeshFaceBase2.js";
import type { _DelaunayMeshVertexBase2 } from "../constrainedDelaunay/_DelaunayMeshVertexBase2.js";
import { _Sign } from "../constrainedDelaunay/_Sign.js";
import type { _Triangulation2 } from "../constrainedDelaunay/_Triangulation2.js";
import { _HandlePair } from "../triangulationDataStructure/_HandlePair.js";
import { _TriangulationCwCcw2 } from "../triangulationDataStructure/_TriangulationCwCcw2.js";

type Vertex = _DelaunayMeshVertexBase2;
type Face = _DelaunayMeshFaceBase2;
type Edge = _HandlePair<Face, number>;

const ccw = _TriangulationCwCcw2.ccw;
const cw = _TriangulationCwCcw2.cw;

/**
Deletion of a vertex of a Delaunay triangulation, as described in section [DEVI1999].2. It has
two steps: `makeHole` removes the triangles incident to the vertex, and `fillHole` triangulates
the polygon that they leave.
*/
export class _DelaunayHoleFiller {
    private readonly triangulation: _Triangulation2;

    public constructor(triangulation: _Triangulation2) {
        this.triangulation = triangulation;
    }

    /**
    First step of a deletion, as described in section [DEVI1999].2: removes the vertex and the
    triangles incident to it, which leaves a star-shaped polygon to be triangulated. `hole` has its
    edges in counterclockwise order, each one with its face outside of the hole.
    */
    public makeHole(v: Vertex, hole: Edge[]): void {
        const toDelete: Face[] = [];

        const fc = this.triangulation.incidentFaces(v);
        const done = fc.copy();
        do {
            const f = fc.get();
            fc.increment();
            const i = f.index(v);
            const fn = f.neighbor(i);
            const ni = fn.index(f);
            let vv = f.vertex(cw(i));
            vv.setFace(fn);
            vv = f.vertex(ccw(i));
            vv.setFace(fn);
            fn.setNeighbor(ni, null);
            hole.push(new _HandlePair(fn, ni));
            toDelete.push(f);
        } while (!fc.equals(done));

        for (const f of toDelete) {
            this.triangulation.deleteFace(f);
        }
    }

    /**
    Delaunay triangulation of the hole that is left by a vertex. It is the "Edge completion" of
    section [DEVI1999].4.1: given an edge q0 q1 of the hole, finds the vertex q_i that completes its
    Delaunay triangle, with an incircle test for each one of the other vertices. The triangle
    divides the polygon in two holes, that are filled in the same way.

    `q0` and `q1` are the ones of the article, `qi` is the best candidate to q_i, and `cutAfter` its
    position.

    With respect to the article, there is a stack of holes, `holeList`, instead of recursion. The
    hole may also have the infinite vertex, when the deleted one was in the convex hull: it is only
    chosen when there is not any finite vertex at the left side of the edge.

    The cost is quadratic in the degree of the vertex, but for degrees less than 9 it needs fewer
    incircle tests than the main algorithm of the article, a priority queue of ears (section
    [DEVI1999].4.1).
    */
    public fillHole(firstHole: readonly Edge[]): void {
        /// BORROW: attribute `triangulation`; valid in this function
        const triangulationRef = this.triangulation;
        const i = [0];

        // The last hole is the next one to be filled.
        const holeList: Edge[][] = [];
        holeList.push(firstHole.map((edge) => edge.copy()));

        while (holeList.length > 0) {
            const hole = holeList[holeList.length - 1]!;

            // if the hole has only three edges, create the triangle
            if (hole.length === 3) {
                triangulationRef.createFace(
                    hole[0]!.getFirst()!,
                    hole[0]!.getSecond()!,
                    hole[1]!.getFirst()!,
                    hole[1]!.getSecond()!,
                    hole[2]!.getFirst()!,
                    hole[2]!.getSecond()!,
                );
                holeList.pop();
                continue;
            }

            // else find an edge with two finite vertices
            // on the hole boundary
            // and the new triangle adjacent to that edge
            // cut the hole and push it back

            // first, ensure that a neighboring face
            // whose vertices on the hole boundary are finite
            // is the first of the hole
            let finite = false;
            while (!finite) {
                const face = hole[0]!.getFirst()!;
                const index = hole[0]!.getSecond()!;
                if (
                    triangulationRef.isInfinite(face.vertex(cw(index))) ||
                    triangulationRef.isInfinite(face.vertex(ccw(index)))
                ) {
                    hole.push(hole.shift()!);
                } else {
                    finite = true;
                }
            }

            // take the first neighboring face and pop it;
            const ff = hole[0]!.getFirst()!;
            const ii = hole[0]!.getSecond()!;
            hole.shift();

            const q0 = ff.vertex(cw(ii));
            const q1 = ff.vertex(ccw(ii));
            let qi = triangulationRef.infiniteVertex();
            const p0 = q0.point();
            const p1 = q1.point();

            let cutAfter = 0;

            // if tested vertex is c with respect to the vertex opposite
            // to nullptr neighbor,
            // stop at the before last face;
            for (let hit = 0; hit < hole.length - 1; ++hit) {
                const vv = hole[hit]!.getFirst()!.vertex(ccw(hole[hit]!.getSecond()!));
                if (triangulationRef.isInfinite(vv)) {
                    if (triangulationRef.isInfinite(qi)) {
                        cutAfter = hit;
                    }
                } else {
                    // vv is a finite vertex
                    const p = vv.point();
                    if (triangulationRef.orientation(p0, p1, p) === _Sign.COUNTERCLOCKWISE) {
                        if (triangulationRef.isInfinite(qi)) {
                            qi = vv;
                            cutAfter = hit;
                        } else if (
                            triangulationRef.sideOfOrientedCircle(p0, p1, qi.point(), p, true) ===
                            _Sign.ON_POSITIVE_SIDE
                        ) {
                            qi = vv;
                            cutAfter = hit;
                        }
                    }
                }
            }

            // create new triangle and update adjacency relations
            let newf: Face;

            //update the hole and push back in the HoleList stack
            // if qi belongs to the neighbor following or preceding *f
            // the hole remain a single hole
            // otherwise it is split in two holes

            let fn = hole[0]!.getFirst()!;
            let ni = hole[0]!.getSecond()!;
            if (fn.hasVertex(qi, i) && i[0] === ccw(ni)) {
                newf = triangulationRef.createFace(ff, ii, fn, ni);
                hole[0] = new _HandlePair(newf, 1);
            } else {
                const last = hole.length - 1;
                fn = hole[last]!.getFirst()!;
                ni = hole[last]!.getSecond()!;
                if (fn.hasVertex(qi, i) && i[0] === cw(ni)) {
                    newf = triangulationRef.createFace(fn, ni, ff, ii);
                    hole[last] = new _HandlePair(newf, 1);
                } else {
                    // split the hole in two holes
                    newf = triangulationRef.createFace(ff, ii, qi);
                    const newHole: Edge[] = [];
                    newHole.push(new _HandlePair(newf, 0));
                    for (let k = 0; k <= cutAfter; ++k) {
                        newHole.push(hole[k]!);
                    }

                    const rest: Edge[] = [];
                    rest.push(new _HandlePair(newf, 1));
                    for (let k = cutAfter + 1; k < hole.length; ++k) {
                        rest.push(hole[k]!);
                    }
                    holeList[holeList.length - 1] = rest;
                    holeList.push(newHole);
                }
            }
        }
    }
}

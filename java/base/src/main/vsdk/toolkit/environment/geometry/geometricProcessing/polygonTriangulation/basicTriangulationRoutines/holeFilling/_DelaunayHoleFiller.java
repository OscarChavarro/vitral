// Copyright (c) 1997-2010  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s)     : Olivier Devillers, Mariette Yvinec

// References:
// [DEVI1999] Devillers, O. "On Deletion in Delaunay Triangulations". Proc. 15th
//     Annual Symposium on Computational Geometry, ACM, 1999, pp. 181-188.

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.holeFilling;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._ConstrainedDelaunayTriangulation2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshFaceBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshVertexBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._Sign;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._HandlePair;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._TriangulationCwCcw2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._TriangulationDsFaceCirculator2;

/**
Deletion of a vertex of a Delaunay triangulation, as described in section [DEVI1999].2. It has
two steps: `makeHole` removes the triangles incident to the vertex, and `fillHole` triangulates
the polygon that they leave.
*/
public class _DelaunayHoleFiller {
    private final _ConstrainedDelaunayTriangulation2 triangulation;

    public _DelaunayHoleFiller(_ConstrainedDelaunayTriangulation2 triangulation) {
        this.triangulation = triangulation;
    }

    /**
    First step of a deletion, as described in section [DEVI1999].2: removes the vertex and the
    triangles incident to it, which leaves a star-shaped polygon to be triangulated. `hole` has its
    edges in counterclockwise order, each one with its face outside of the hole.
    */
    public void makeHole(
        _DelaunayMeshVertexBase2 v, ArrayList<_HandlePair<_DelaunayMeshFaceBase2, Integer>> hole) {
        ArrayList<_DelaunayMeshFaceBase2> toDelete = new ArrayList<>();

        _DelaunayMeshFaceBase2 f = null, fn = null;
        int i, in;
        _DelaunayMeshVertexBase2 vv = null;

        _TriangulationDsFaceCirculator2 fc = triangulation.incidentFaces(v);
        _TriangulationDsFaceCirculator2 done = new _TriangulationDsFaceCirculator2(fc);
        do {
            f = fc.handle();
            fc.increment();
            i = f.index(v);
            fn = f.neighbor(i);
            in = fn.index(f);
            vv = f.vertex(_TriangulationCwCcw2.cw(i));
            vv.setFace(fn);
            vv = f.vertex(_TriangulationCwCcw2.ccw(i));
            vv.setFace(fn);
            fn.setNeighbor(in, null);
            hole.add(new _HandlePair<_DelaunayMeshFaceBase2, Integer>(fn, in));
            toDelete.add(f);
        } while (!fc.equals(done));

        for (int k = 0; k < toDelete.size(); ++k) {
            triangulation.deleteFace(toDelete.get(k));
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
    public void fillHole(ArrayList<_HandlePair<_DelaunayMeshFaceBase2, Integer>> firstHole) {
        _DelaunayMeshFaceBase2 ff = null, fn = null;
        int[] i = new int[1];
        int ii, in;

        // The last hole is the next one to be filled.
        ArrayList<ArrayList<_HandlePair<_DelaunayMeshFaceBase2, Integer>>> holeList = new ArrayList<>();
        holeList.add(new ArrayList<>(firstHole));

        while (!holeList.isEmpty()) {
            ArrayList<_HandlePair<_DelaunayMeshFaceBase2, Integer>> hole = holeList.get(holeList.size() - 1);

            // if the hole has only three edges, create the triangle
            if (hole.size() == 3) {
                triangulation.createFace(hole.get(0).getFirst(), hole.get(0).getSecond(), hole.get(1).getFirst(),
                    hole.get(1).getSecond(), hole.get(2).getFirst(), hole.get(2).getSecond());
                holeList.remove(holeList.size() - 1);
                continue;
            }

            // else find an edge with two finite vertices
            // on the hole boundary
            // and the new triangle adjacent to that edge
            // cut the hole and push it back

            // first, ensure that a neighboring face
            // whose vertices on the hole boundary are finite
            // is the first of the hole
            boolean finite = false;
            while (!finite) {
                ff = hole.get(0).getFirst();
                ii = hole.get(0).getSecond();
                if (triangulation.isInfinite(ff.vertex(_TriangulationCwCcw2.cw(ii))) ||
                    triangulation.isInfinite(ff.vertex(_TriangulationCwCcw2.ccw(ii)))) {
                    hole.add(hole.get(0));
                    hole.remove(0);
                } else
                    finite = true;
            }

            // take the first neighboring face and pop it;
            ff = hole.get(0).getFirst();
            ii = hole.get(0).getSecond();
            hole.remove(0);

            _DelaunayMeshVertexBase2 q0 = ff.vertex(_TriangulationCwCcw2.cw(ii));
            _DelaunayMeshVertexBase2 q1 = ff.vertex(_TriangulationCwCcw2.ccw(ii));
            _DelaunayMeshVertexBase2 qi = triangulation.infiniteVertex();
            Vector2Dd p0 = q0.point();
            Vector2Dd p1 = q1.point();

            int cutAfter = 0;

            // if tested vertex is c with respect to the vertex opposite
            // to null neighbor,
            // stop at the before last face;
            for (int hit = 0; hit < hole.size() - 1; ++hit) {
                fn = hole.get(hit).getFirst();
                in = hole.get(hit).getSecond();
                _DelaunayMeshVertexBase2 vv = fn.vertex(_TriangulationCwCcw2.ccw(in));
                if (triangulation.isInfinite(vv)) {
                    if (triangulation.isInfinite(qi))
                        cutAfter = hit;
                } else { // vv is a finite vertex
                    Vector2Dd p = vv.point();
                    if (triangulation.orientation(p0, p1, p) == _Sign.COUNTERCLOCKWISE) {
                        if (triangulation.isInfinite(qi)) {
                            qi = vv;
                            cutAfter = hit;
                        } else if (triangulation.sideOfOrientedCircle(p0, p1, qi.point(), p, true) ==
                            _Sign.ON_POSITIVE_SIDE) {
                            qi = vv;
                            cutAfter = hit;
                        }
                    }
                }
            }

            // create new triangle and update adjacency relations
            _DelaunayMeshFaceBase2 newf = null;

            // update the hole and push back in the HoleList stack
            // if qi belongs to the neighbor following or preceding *f
            // the hole remain a single hole
            // otherwise it is split in two holes

            fn = hole.get(0).getFirst();
            in = hole.get(0).getSecond();
            if (fn.hasVertex(qi, i) && i[0] == _TriangulationCwCcw2.ccw(in)) {
                newf = triangulation.createFace(ff, ii, fn, in);
                hole.set(0, new _HandlePair<_DelaunayMeshFaceBase2, Integer>(newf, 1));
            } else {
                int last = hole.size() - 1;
                fn = hole.get(last).getFirst();
                in = hole.get(last).getSecond();
                if (fn.hasVertex(qi, i) && i[0] == _TriangulationCwCcw2.cw(in)) {
                    newf = triangulation.createFace(fn, in, ff, ii);
                    hole.set(last, new _HandlePair<_DelaunayMeshFaceBase2, Integer>(newf, 1));
                } else {
                    // split the hole in two holes
                    newf = triangulation.createFace(ff, ii, qi);
                    ArrayList<_HandlePair<_DelaunayMeshFaceBase2, Integer>> newHole = new ArrayList<>();
                    newHole.add(new _HandlePair<_DelaunayMeshFaceBase2, Integer>(newf, 0));
                    for (int k = 0; k <= cutAfter; ++k)
                        newHole.add(hole.get(k));

                    ArrayList<_HandlePair<_DelaunayMeshFaceBase2, Integer>> rest = new ArrayList<>();
                    rest.add(new _HandlePair<_DelaunayMeshFaceBase2, Integer>(newf, 1));
                    for (int k = cutAfter + 1; k < hole.size(); ++k)
                        rest.add(hole.get(k));
                    holeList.set(holeList.size() - 1, rest);
                    holeList.add(newHole);
                }
            }
        }
    }
}

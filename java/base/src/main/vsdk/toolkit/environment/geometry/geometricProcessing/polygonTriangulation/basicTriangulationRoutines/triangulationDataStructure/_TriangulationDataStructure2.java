// Copyright (c) 1997-2010  INRIA Sophia-Antipolis (France).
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

import java.util.ArrayList;

import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshFaceBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshVertexBase2;

/**
Combinatorial part of the triangulations: the triangulation data structure of section
[BOIS2002].4.1, that is the container of the faces and the vertices, and has all the operations
that do not depend on the positions. It is the middle layer of section [BOIS2002].4.2 (figure
[BOIS2002].3): its faces and vertices are
`_DelaunayMeshFaceBase2` and `_DelaunayMeshVertexBase2`.

The representation is the one of section [BOIS2002].3, based on faces and vertices:
- A face has its three vertices and its three neighbors, both in counterclockwise order. The
  neighbor i is opposite to the vertex i (figure [BOIS2002].2).
- A vertex has one of its incident faces. The circulators reach the others from it.
- The edges are implicit. An `Edge` (f,i) is the one opposite to the vertex i in the face f, so
  each edge has two names. `mirrorEdge` converts one to the other.

The faces are always a triangulated sphere, because the triangulations add an infinite vertex
(figure [BOIS2002].1). It is also true for `dimension()` 1 and 0, where the faces only use their
two first vertices or the first one, and for -1, with a single vertex.
*/
public class _TriangulationDataStructure2 extends _TriangulationCwCcw2 {
    protected int currentDimension;
    protected final _CompactContainer<_DelaunayMeshFaceBase2> faceContainer;
    protected final _CompactContainer<_DelaunayMeshVertexBase2> vertexContainer;

    // CREATORS
    public _TriangulationDataStructure2() {
        currentDimension = -2;
        faceContainer = new _CompactContainer<>(_DelaunayMeshFaceBase2::new);
        vertexContainer = new _CompactContainer<>(_DelaunayMeshVertexBase2::new);
    }

    // ACCESS FUNCTIONS
    public _CompactContainer<_DelaunayMeshFaceBase2> faces() {
        return faceContainer;
    }

    public _CompactContainer<_DelaunayMeshVertexBase2> vertices() {
        return vertexContainer;
    }

    public int dimension() {
        return currentDimension;
    }

    public int numberOfVertices() {
        return vertices().size();
    }

    public int numberOfFaces() {
        if (dimension() < 2)
            return 0;
        return faces().size();
    }

    /**
    assume va is a vertex of t
    returns true (false) if the line segment ab is (is not) an edge of t
    if true is returned (fr,i) is the edge ab
    with face fr on the right of a->b
    */
    public boolean isEdge(
        _DelaunayMeshVertexBase2 va, _DelaunayMeshVertexBase2 vb, _DelaunayMeshFaceBase2[] fr, int[] i) {
        _DelaunayMeshFaceBase2 fc = va.face();
        _DelaunayMeshFaceBase2 start = fc;
        if (fc == null)
            return false;
        int inda, indb;
        do {
            inda = fc.index(va);
            indb = (dimension() == 2 ? cw(inda) : 1 - inda);
            if (fc.vertex(indb) == vb) {
                fr[0] = fc;
                i[0] = 3 - inda - indb; // works in dim 1 or 2
                return true;
            }
            fc = fc.neighbor(indb); // turns ccw around va
        } while (fc != start);
        return false;
    }

    // ITERATORS AND CIRCULATORS

    /**
    The faceIteratorBaseBegin  gives the possibility to iterate over all
    faces in the container  independently of the dimension.
    */
    public _CompactContainerIterator<_DelaunayMeshFaceBase2> faceIteratorBaseBegin() {
        return faces().begin();
    }

    public _CompactContainerIterator<_DelaunayMeshFaceBase2> faceIteratorBaseEnd() {
        return faces().end();
    }

    public _CompactContainerIterator<_DelaunayMeshFaceBase2> facesBegin() {
        if (dimension() < 2)
            return facesEnd();
        return faces().begin();
    }

    public _CompactContainerIterator<_DelaunayMeshFaceBase2> facesEnd() {
        return faces().end();
    }

    public _IteratorRange<_DelaunayMeshFaceBase2> faceHandles() {
        return new _IteratorRange<>(facesBegin(), facesEnd());
    }

    public _CompactContainerIterator<_DelaunayMeshVertexBase2> verticesBegin() {
        return vertices().begin();
    }

    public _CompactContainerIterator<_DelaunayMeshVertexBase2> verticesEnd() {
        return vertices().end();
    }

    public _TriangulationDsEdgeIterator2 edgesBegin() {
        return new _TriangulationDsEdgeIterator2(this);
    }

    public _TriangulationDsEdgeIterator2 edgesEnd() {
        return new _TriangulationDsEdgeIterator2(this, 1);
    }

    public _TriangulationDsFaceCirculator2 incidentFaces(
        _DelaunayMeshVertexBase2 v, _DelaunayMeshFaceBase2 f) {
        return new _TriangulationDsFaceCirculator2(v, f);
    }

    public _TriangulationDsFaceCirculator2 incidentFaces(_DelaunayMeshVertexBase2 v) {
        return incidentFaces(v, null);
    }

    public _TriangulationDsEdgeCirculator2 incidentEdges(
        _DelaunayMeshVertexBase2 v, _DelaunayMeshFaceBase2 f) {
        return new _TriangulationDsEdgeCirculator2(v, f);
    }

    public _TriangulationDsEdgeCirculator2 incidentEdges(_DelaunayMeshVertexBase2 v) {
        return incidentEdges(v, null);
    }

    public _DelaunayMeshVertexBase2 mirrorVertex(_DelaunayMeshFaceBase2 f, int i) {
        return f.neighbor(i).vertex(mirrorIndex(f, i));
    }

    public int mirrorIndex(_DelaunayMeshFaceBase2 f, int i) {
        // return the index of opposite vertex in neighbor(i);
        if (f.dimension() == 1) {
            int j = f.neighbor(i).index(f.vertex((i == 0) ? 1 : 0));
            return (j == 0) ? 1 : 0;
        }
        return ccw(f.neighbor(i).index(f.vertex(ccw(i))));
    }

    public _HandlePair<_DelaunayMeshFaceBase2, Integer> mirrorEdge(
        _HandlePair<_DelaunayMeshFaceBase2, Integer> e) {
        return new _HandlePair<_DelaunayMeshFaceBase2, Integer>(
            e.first.neighbor(e.second), mirrorIndex(e.first, e.second));
    }

    // MODIFY

    /**
    Replaces the edge (f,i) by the other diagonal of the quadrilateral that its two faces form. The
    faces are reused, so it only changes their vertices and the adjacencies of section [BOIS2002].3.
    */
    public void flip(_DelaunayMeshFaceBase2 f, int i) {
        _DelaunayMeshFaceBase2 n = f.neighbor(i);
        int ni = mirrorIndex(f, i); // ni = n.index(f);

        _DelaunayMeshVertexBase2 vCw = f.vertex(cw(i));
        _DelaunayMeshVertexBase2 vCcw = f.vertex(ccw(i));

        // bl == bottom left, tr == top right
        _DelaunayMeshFaceBase2 tr = f.neighbor(ccw(i));
        int tri = mirrorIndex(f, ccw(i));
        _DelaunayMeshFaceBase2 bl = n.neighbor(ccw(ni));
        int bli = mirrorIndex(n, ccw(ni));

        f.setVertex(cw(i), n.vertex(ni));
        n.setVertex(cw(ni), f.vertex(i));

        // update the neighborhood relations
        setAdjacency(f, i, bl, bli);
        setAdjacency(f, ccw(i), n, ccw(ni));
        setAdjacency(n, ni, tr, tri);

        if (vCw.face() == f) {
            vCw.setFace(n);
        }

        if (vCcw.face() == n) {
            vCcw.setFace(f);
        }
    }

    public _DelaunayMeshVertexBase2 insertFirst() {
        return insertDimUp();
    }

    public _DelaunayMeshVertexBase2 insertSecond() {
        return insertDimUp();
    }

    /** Divides a face in three, joining its vertices with a new one (section [BOIS2002].2.1). */
    public _DelaunayMeshVertexBase2 insertInFace(_DelaunayMeshFaceBase2 f) {
        // New vertex will replace f.vertex(0) in face f
        _DelaunayMeshVertexBase2 v = createVertex();

        _DelaunayMeshVertexBase2 v0 = f.vertex(0);
        _DelaunayMeshVertexBase2 v2 = f.vertex(2);
        _DelaunayMeshVertexBase2 v1 = f.vertex(1);

        _DelaunayMeshFaceBase2 n1 = f.neighbor(1);
        _DelaunayMeshFaceBase2 n2 = f.neighbor(2);

        _DelaunayMeshFaceBase2 f1 = createFace(v0, v, v2, f, n1, null);
        _DelaunayMeshFaceBase2 f2 = createFace(v0, v1, v, f, null, n2);

        setAdjacency(f1, 2, f2, 1);
        if (n1 != null) {
            int i1 = mirrorIndex(f, 1); // int i1 = n1.index(f);
            n1.setNeighbor(i1, f1);
        }
        if (n2 != null) {
            int i2 = mirrorIndex(f, 2); // int i2 = n2.index(f);
            n2.setNeighbor(i2, f2);
        }

        f.setVertex(0, v);
        f.setNeighbor(1, f1);
        f.setNeighbor(2, f2);

        if (v0.face() == f) {
            v0.setFace(f2);
        }
        v.setFace(f);

        return v;
    }

    /** Divides in two each one of the faces of an edge (section [BOIS2002].2.1). */
    public _DelaunayMeshVertexBase2 insertInEdge(_DelaunayMeshFaceBase2 f, int i) {
        // insert in the edge opposite to vertex i of face f
        _DelaunayMeshVertexBase2 v = null;
        if (dimension() == 1) {
            v = createVertex();
            _DelaunayMeshFaceBase2 ff = f.neighbor(0);
            _DelaunayMeshVertexBase2 vv = f.vertex(1);
            _DelaunayMeshFaceBase2 g = createFace(v, vv, null, ff, f, null);
            f.setVertex(1, v);
            f.setNeighbor(0, g);
            ff.setNeighbor(1, g);
            v.setFace(g);
            vv.setFace(ff);
        }

        else { // dimension() ==2
            _DelaunayMeshFaceBase2 n = f.neighbor(i);
            int in = mirrorIndex(f, i); // n.index(f);
            v = insertInFace(f);
            flip(n, in);
        }

        return v;
    }

    public _DelaunayMeshVertexBase2 insertDimUp() {
        return insertDimUp(null, true);
    }

    /**
    Adds a vertex that increases the dimension of the triangulated sphere from section [BOIS2002].3:
    each face is extended with the new vertex, and a copy of it with the infinite one. It handles in
    the same way the first steps of an incremental construction and the collinear points.
    */
    public _DelaunayMeshVertexBase2 insertDimUp(_DelaunayMeshVertexBase2 w, boolean orient) {
        // the following function insert
        // a vertex  v which is outside the affine  hull of Tds
        // The triangulation will be starred from  v and w
        // ( geometrically w=  // the infinite vertex )
        // w=null for first and second insertions
        // orient governs the orientation of the resulting triangulation

        _DelaunayMeshVertexBase2 v = createVertex();
        setDimension(dimension() + 1);
        _DelaunayMeshFaceBase2 f1 = null;
        _DelaunayMeshFaceBase2 f2 = null;

        int dim = dimension(); // it is the resulting dimension

        switch (dim) {
            case -1:
                f1 = createFace(v, null, null);
                v.setFace(f1);
                break;
            case 0:
                f1 = faceIteratorBaseBegin().get();
                f2 = createFace(v, null, null);
                setAdjacency(f1, 0, f2, 0);
                v.setFace(f2);
                break;
            case 1:
            case 2: {
                ArrayList<_DelaunayMeshFaceBase2> facesList = new ArrayList<>();
                _CompactContainerIterator<_DelaunayMeshFaceBase2> ib = faceIteratorBaseBegin();
                _CompactContainerIterator<_DelaunayMeshFaceBase2> ibEnd = faceIteratorBaseEnd();
                for (; !ib.equals(ibEnd); ib.increment()) {
                    facesList.add(ib.get());
                }

                ArrayList<_DelaunayMeshFaceBase2> toDelete = new ArrayList<>();
                _DelaunayMeshFaceBase2 f = null, g = null;

                for (int k = 0; k < facesList.size(); ++k) {
                    f = facesList.get(k);
                    g = createFace(
                        f.vertex(0), f.vertex(1), f.vertex(2), f.neighbor(0), f.neighbor(1), f.neighbor(2));

                    f.setVertex(dim, v);
                    g.setVertex(dim, w);
                    setAdjacency(f, dim, g, dim);
                    if (f.hasVertex(w))
                        toDelete.add(g); // flat face to delete
                }

                for (int k = 0; k < facesList.size(); ++k) {
                    f = facesList.get(k);
                    g = f.neighbor(dim);
                    for (int j = 0; j < dim; ++j) {
                        g.setNeighbor(j, f.neighbor(j).neighbor(dim));
                    }
                }

                // couldn't unify the code for reorientation matter
                if (dim == 1) {
                    if (orient) {
                        facesList.get(0).reorient();
                        facesList.get(1).neighbor(1).reorient();
                    } else {
                        facesList.get(0).neighbor(1).reorient();
                        facesList.get(1).reorient();
                    }
                } else { // dimension == 2
                    for (int k = 0; k < facesList.size(); ++k) {
                        if (orient) {
                            facesList.get(k).neighbor(2).reorient();
                        } else {
                            facesList.get(k).reorient();
                        }
                    }
                }

                int i1, i2;
                for (int k = 0; k < toDelete.size(); ++k) {
                    f = toDelete.get(k);
                    int j;
                    if (f.vertex(0) == w) {
                        j = 0;
                    } else {
                        j = 1;
                    }
                    f1 = f.neighbor(dim);
                    i1 = mirrorIndex(f, dim); // f1.index(f);
                    f2 = f.neighbor(j);
                    i2 = mirrorIndex(f, j); // f2.index(f);
                    setAdjacency(f1, i1, f2, i2);
                    deleteFace(f);
                }

                v.setFace(facesList.get(0));
            } break;
            default:
                break;
        }
        return v;
    }

    /**
    Inverse of `insertDimUp`: the triangulated sphere loses a dimension when the vertex is removed
    (section [BOIS2002].3).
    */
    public void removeDimDown(_DelaunayMeshVertexBase2 v) {
        _DelaunayMeshFaceBase2 f = null;
        switch (dimension()) {
            case -1:
                deleteFace(v.face());
                break;
            case 0:
                f = v.face();
                f.neighbor(0).setNeighbor(0, null);
                deleteFace(v.face());
                break;
            case 1:
            case 2:
                //  CGAL_precondition (
                //           (dimension() == 1 &&  numberOfVertices() == 3) ||
                //           (dimension() == 2 && numberOfVertices() > 3) );
                // the faces incident to v are down graded one dimension
                // the other faces are deleted
                ArrayList<_DelaunayMeshFaceBase2> toDelete = new ArrayList<>();
                ArrayList<_DelaunayMeshFaceBase2> toDowngrade = new ArrayList<>();
                _CompactContainerIterator<_DelaunayMeshFaceBase2> ib = faceIteratorBaseBegin();
                for (; !ib.equals(faceIteratorBaseEnd()); ib.increment()) {
                    if (!ib.get().hasVertex(v)) {
                        toDelete.add(ib.get());
                    } else {
                        toDowngrade.add(ib.get());
                    }
                }

                int j;
                for (int k = 0; k < toDowngrade.size(); ++k) {
                    f = toDowngrade.get(k);
                    j = f.index(v);
                    if (dimension() == 1) {
                        if (j == 0)
                            f.reorient();
                        f.setVertex(1, null);
                        f.setNeighbor(1, null);
                    } else { // dimension() == 2
                        if (j == 0)
                            f.cwPermute();
                        else if (j == 1)
                            f.ccwPermute();
                        f.setVertex(2, null);
                        f.setNeighbor(2, null);
                    }
                    f.vertex(0).setFace(f);
                }

                for (int k = 0; k < toDelete.size(); ++k) {
                    deleteFace(toDelete.get(k));
                }
        }
        deleteVertex(v);
        setDimension(dimension() - 1);
        return;
    }

    public void remove1D(_DelaunayMeshVertexBase2 v) {
        _DelaunayMeshFaceBase2 f = v.face();
        int i = f.index(v);
        if (i == 0) {
            f = f.neighbor(1);
        }
        _DelaunayMeshFaceBase2 g = f.neighbor(0);
        f.setVertex(1, g.vertex(1));
        setAdjacency(f, 0, g.neighbor(0), 1);
        g.vertex(1).setFace(f);
        deleteFace(g);
        deleteVertex(v);
        return;
    }

    public void removeSecond(_DelaunayMeshVertexBase2 v) {
        removeDimDown(v);
        return;
    }

    public _DelaunayMeshVertexBase2 createVertex() {
        return vertices().emplace();
    }

    public _DelaunayMeshFaceBase2 createFace() {
        return faces().emplace();
    }

    public _DelaunayMeshFaceBase2 createFace(_DelaunayMeshFaceBase2 f1, int i1, _DelaunayMeshFaceBase2 f2,
        int i2, _DelaunayMeshFaceBase2 f3, int i3) {
        _DelaunayMeshFaceBase2 newf = faces().emplace();
        newf.setVertices(f1.vertex(cw(i1)), f2.vertex(cw(i2)), f3.vertex(cw(i3)));
        newf.setNeighbors(f2, f3, f1);
        f1.setNeighbor(i1, newf);
        f2.setNeighbor(i2, newf);
        f3.setNeighbor(i3, newf);
        return newf;
    }

    public _DelaunayMeshFaceBase2 createFace(
        _DelaunayMeshFaceBase2 f1, int i1, _DelaunayMeshFaceBase2 f2, int i2) {
        _DelaunayMeshFaceBase2 newf = faces().emplace();
        newf.setVertices(f1.vertex(cw(i1)), f2.vertex(cw(i2)), f2.vertex(ccw(i2)));
        newf.setNeighbors(f2, null, f1);
        f1.setNeighbor(i1, newf);
        f2.setNeighbor(i2, newf);
        return newf;
    }

    public _DelaunayMeshFaceBase2 createFace(_DelaunayMeshFaceBase2 f1, int i1, _DelaunayMeshVertexBase2 v) {
        _DelaunayMeshFaceBase2 newf = createFace();
        newf.setVertices(f1.vertex(cw(i1)), f1.vertex(ccw(i1)), v);
        newf.setNeighbors(null, null, f1);
        f1.setNeighbor(i1, newf);
        return newf;
    }

    public _DelaunayMeshFaceBase2 createFace(
        _DelaunayMeshVertexBase2 v1, _DelaunayMeshVertexBase2 v2, _DelaunayMeshVertexBase2 v3) {
        _DelaunayMeshFaceBase2 newf = faces().emplace();
        newf.setVertices(v1, v2, v3);
        return newf;
    }

    public _DelaunayMeshFaceBase2 createFace(_DelaunayMeshVertexBase2 v1, _DelaunayMeshVertexBase2 v2,
        _DelaunayMeshVertexBase2 v3, _DelaunayMeshFaceBase2 f1, _DelaunayMeshFaceBase2 f2,
        _DelaunayMeshFaceBase2 f3) {
        _DelaunayMeshFaceBase2 newf = faces().emplace();
        newf.setVertices(v1, v2, v3);
        newf.setNeighbors(f1, f2, f3);
        return newf;
    }

    public void setAdjacency(_DelaunayMeshFaceBase2 f0, int i0, _DelaunayMeshFaceBase2 f1, int i1) {
        f0.setNeighbor(i0, f1);
        f1.setNeighbor(i1, f0);
    }

    public void deleteFace(_DelaunayMeshFaceBase2 f) {
        faces().erase(f);
    }

    public void deleteVertex(_DelaunayMeshVertexBase2 v) {
        vertices().erase(v);
    }

    // HELPING
    public void clear() {
        faces().clear();
        vertices().clear();
        setDimension(-2);
        return;
    }

    // SETTING (had to make them public for use in remove from Triangulations)
    public void setDimension(int n) {
        currentDimension = n;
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
    public _DelaunayMeshVertexBase2 starHole(ArrayList<_HandlePair<_DelaunayMeshFaceBase2, Integer>> boundary,
        ArrayList<_DelaunayMeshFaceBase2> reusable) {
        _DelaunayMeshVertexBase2 newv = createVertex();
        int[] reused = {0};

        _DelaunayMeshFaceBase2 fn = boundary.get(0).first;
        int in = boundary.get(0).second;
        fn.vertex(cw(in)).setFace(fn);
        _DelaunayMeshFaceBase2 firstF = resetOrCreateFace(fn, in, newv, reusable, reused);
        _DelaunayMeshFaceBase2 previousF = firstF, nextF = null;

        for (int i = 1; i < boundary.size(); ++i) {
            fn = boundary.get(i).first;
            in = boundary.get(i).second;
            fn.vertex(cw(in)).setFace(fn);
            nextF = resetOrCreateFace(fn, in, newv, reusable, reused);
            setAdjacency(nextF, 1, previousF, 0);
            previousF = nextF;
        }

        setAdjacency(nextF, 0, firstF, 1);
        newv.setFace(firstF);
        return newv;
    }

    private _DelaunayMeshFaceBase2 resetOrCreateFace(_DelaunayMeshFaceBase2 fn, int in,
        _DelaunayMeshVertexBase2 v, ArrayList<_DelaunayMeshFaceBase2> reusable, int[] reused) {
        if (reused[0] == reusable.size())
            return createFace(fn, in, v);
        _DelaunayMeshFaceBase2 f = reusable.get(reused[0]);
        ++reused[0];
        f.setVertices(fn.vertex(cw(in)), fn.vertex(ccw(in)), v);
        f.setNeighbors(null, null, fn);
        fn.setNeighbor(in, f);
        return f;
    }
}

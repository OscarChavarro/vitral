// Copyright (c) 1997-2010  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s)     : Olivier Devillers, Mariette Yvinec

// References:
// [BOIS2002] Boissonnat, J.-D. et al. "Triangulations in CGAL". Computational
//     Geometry 22(1-3), 2002, pp. 5-19.
// [DEVI2011] Devillers, O. and Teillaud, M. "Perturbations for Delaunay and
//     weighted Delaunay 3D triangulations". Computational Geometry 44(3), 2011,
//     pp. 160-168.

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay;

import java.util.ArrayList;

import vsdk.toolkit.common.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar._PlanarConstructions;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar._PlanarPredicates;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar._PlanarSegment;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar._PlanarTriangle;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.pointLocation._PointLocator;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._CompactContainerIterator;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._FilterIterator;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._HandlePair;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._IteratorRange;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._TriangulationCwCcw2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._TriangulationDataStructure2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._TriangulationDsEdgeCirculator2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._TriangulationDsEdgeIterator2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._TriangulationDsFaceCirculator2;

/**
Triangulation of a set of points: basic triangulation of section [BOIS2002].2.1. The faces cover
the convex hull of the points.

The outside is also covered by faces: each one joins an edge of the convex hull with the infinite
vertex, that does not have a position (section [BOIS2002].3). That way each edge has two faces,
and the combinatorial part is always a triangulated sphere. See figure [BOIS2002].1.

From the three layers of section [BOIS2002].4.2, this class is the top one: it adds the geometry
to the combinatorial part, `_TriangulationDataStructure2`, that does not know the positions of its vertices. The
geometric traits of CGAL, that are the other parameter of the original class, have been replaced
by `_PlanarPredicates` and `_PlanarConstructions`.

The algorithms that only use a triangulation are in their own classes: `_PointLocator` for the
point location, and `_DelaunayHoleFiller` for the deletion of vertices. The test that the
Delaunay subclasses share, `sideOfOrientedCircle`, is in this one.
*/
public class _Triangulation2 extends _TriangulationCwCcw2 {
    /** This class is used to generate the Finite_*_iterators. */
    public static class InfiniteTester {
        private final _Triangulation2 triangulation;

        public InfiniteTester(_Triangulation2 tr) {
            triangulation = tr;
        }

        public boolean testVertex(_DelaunayMeshVertexBase2 vit) {
            return triangulation.isInfinite(vit);
        }

        public boolean testFace(_DelaunayMeshFaceBase2 fit) {
            return triangulation.isInfinite(fit);
        }

        public boolean testEdge(_HandlePair<_DelaunayMeshFaceBase2, Integer> eit) {
            return triangulation.isInfinite(eit);
        }
    }

    public enum LocateType { VERTEX, EDGE, FACE, OUTSIDE_CONVEX_HULL, OUTSIDE_AFFINE_HULL }

    protected final _TriangulationDataStructure2 dataStructure;
    protected _DelaunayMeshVertexBase2 infiniteVertexHandle;

    // CONSTRUCTORS
    public _Triangulation2() {
        dataStructure = new _TriangulationDataStructure2();
        infiniteVertexHandle = dataStructure.insertFirst();
    }

    // ACCESS FUNCTION
    public _TriangulationDataStructure2 tds() {
        return dataStructure;
    }

    public int dimension() {
        return dataStructure.dimension();
    }

    public int numberOfVertices() {
        return dataStructure.numberOfVertices() - 1;
    }

    public int numberOfFaces() {
        int count = dataStructure.numberOfFaces();
        _TriangulationDsFaceCirculator2 fc = incidentFaces(infiniteVertex()),
                                        done = new _TriangulationDsFaceCirculator2(fc);
        if (!fc.isEmpty()) {
            do {
                --count;
                fc.increment();
            } while (!fc.equals(done));
        }
        return count;
    }

    public _DelaunayMeshVertexBase2 infiniteVertex() {
        return infiniteVertexHandle;
    }

    public _DelaunayMeshVertexBase2 finiteVertex() {
        return finiteVerticesBegin().get();
    }

    public _DelaunayMeshFaceBase2 infiniteFace() {
        return infiniteVertex().face();
    }

    public InfiniteTester infiniteTester() {
        return new InfiniteTester(this);
    }

    // TEST INFINITE FEATURES AND OTHER FEATURES
    public boolean isInfinite(_DelaunayMeshFaceBase2 f) {
        return f.hasVertex(infiniteVertex());
    }

    public boolean isInfinite(_DelaunayMeshVertexBase2 v) {
        return v == infiniteVertex();
    }

    public boolean isInfinite(_DelaunayMeshFaceBase2 f, int i) {
        return isInfinite(f.vertex(ccw(i))) || isInfinite(f.vertex(cw(i)));
    }

    public boolean isInfinite(_HandlePair<_DelaunayMeshFaceBase2, Integer> e) {
        return isInfinite(e.first, e.second);
    }

    public boolean isEdge(
        _DelaunayMeshVertexBase2 va, _DelaunayMeshVertexBase2 vb, _DelaunayMeshFaceBase2[] fr, int[] i) {
        return dataStructure.isEdge(va, vb, fr, i);
    }

    /**
    returns true if the line segment ab contains an edge e of t
    incident to a, false otherwise
    if true, vbb becomes the vertex of e distinct from a
    fr is the face incident to e and e=(fr,i)
    fr is on the right side of a->b
    */
    public boolean includesEdge(_DelaunayMeshVertexBase2 va, _DelaunayMeshVertexBase2 vb,
        _DelaunayMeshVertexBase2[] vbb, _DelaunayMeshFaceBase2[] fr, int[] i) {
        _DelaunayMeshVertexBase2 v = null;
        int orient;
        int indv;
        _TriangulationDsEdgeCirculator2 ec = incidentEdges(va),
                                        done = new _TriangulationDsEdgeCirculator2(ec);
        if (!ec.isEmpty()) {
            do {
                // find the index of the other vertex of ec.get()
                _HandlePair<_DelaunayMeshFaceBase2, Integer> edge = ec.get();
                indv = 3 - edge.first.index(va) - edge.second;
                v = edge.first.vertex(indv);
                if (!isInfinite(v)) {
                    if (v == vb) {
                        vbb[0] = vb;
                        fr[0] = edge.first;
                        i[0] = edge.second;
                        return true;
                    } else {
                        orient = orientation(va.point(), vb.point(), v.point());
                        if ((orient == _Sign.COLLINEAR) &&
                            (collinearBetween(va.point(), v.point(), vb.point()))) {
                            vbb[0] = v;
                            fr[0] = edge.first;
                            i[0] = edge.second;
                            return true;
                        }
                    }
                }
                ec.increment();
            } while (!ec.equals(done));
        }
        return false;
    }

    // GEOMETRIC FEATURES AND CONSTRUCTION
    public Vector2Dd point(_DelaunayMeshFaceBase2 f, int i) {
        return f.vertex(i).point();
    }

    public _PlanarSegment segment(_HandlePair<_DelaunayMeshFaceBase2, Integer> e) {
        return new _PlanarSegment(
            e.first.vertex(ccw(e.second)).point(), e.first.vertex(cw(e.second)).point());
    }

    public _PlanarTriangle triangle(_DelaunayMeshFaceBase2 f) {
        return new _PlanarTriangle(f.vertex(0).point(), f.vertex(1).point(), f.vertex(2).point());
    }

    public Vector2Dd circumcenter(_DelaunayMeshFaceBase2 f) {
        return _PlanarConstructions.circumcenter(
            f.vertex(0).point(), f.vertex(1).point(), f.vertex(2).point());
    }

    public _PlanarSegment geometry(_HandlePair<_DelaunayMeshFaceBase2, Integer> e) {
        return segment(e);
    }

    public _PlanarTriangle geometry(_DelaunayMeshFaceBase2 f) {
        return triangle(f);
    }

    // MOVE - INSERTION - DELETION - Flip
    public _DelaunayMeshVertexBase2 insertFirst(Vector2Dd p) {
        _DelaunayMeshVertexBase2 v = dataStructure.insertSecond();
        v.setPoint(p);
        return v;
    }

    public _DelaunayMeshVertexBase2 insertSecond(Vector2Dd p) {
        _DelaunayMeshVertexBase2 v = dataStructure.insertDimUp(infiniteVertex(), true);
        v.setPoint(p);
        return v;
    }

    /** Second case of `insert`: the two faces of the edge are split in two. */
    public _DelaunayMeshVertexBase2 insertInEdge(Vector2Dd p, _DelaunayMeshFaceBase2 f, int i) {
        _DelaunayMeshVertexBase2 v = dataStructure.insertInEdge(f, i);
        v.setPoint(p);
        return v;
    }

    /** First case of `insert`: the face is split in three. */
    public _DelaunayMeshVertexBase2 insertInFace(Vector2Dd p, _DelaunayMeshFaceBase2 f) {
        _DelaunayMeshVertexBase2 v = dataStructure.insertInFace(f);
        v.setPoint(p);
        return v;
    }

    /** Third case of `insert`. The face is the infinite one that contains the point. */
    public _DelaunayMeshVertexBase2 insertOutsideConvexHull(Vector2Dd p, _DelaunayMeshFaceBase2 f) {
        _DelaunayMeshVertexBase2 v = null;
        if (dimension() == 1)
            v = insertOutsideConvexHull1(p, f);
        else
            v = insertOutsideConvexHull2(p, f);

        v.setPoint(p);
        return v;
    }

    private _DelaunayMeshVertexBase2 insertOutsideConvexHull1(Vector2Dd p, _DelaunayMeshFaceBase2 f) {
        _DelaunayMeshVertexBase2 v = dataStructure.insertInEdge(f, 2);
        v.setPoint(p);
        return v;
    }

    /**
    Links a point to the edges of the convex hull that it sees, as described in section
    [BOIS2002].2.1 for the points outside of the hull. `ccwlist` and `cwlist` are the infinite faces
    of those edges, at each side of `f`. The point is inserted in `f`, and then each one of the
    others is joined to it with a flip.
    */
    private _DelaunayMeshVertexBase2 insertOutsideConvexHull2(Vector2Dd p, _DelaunayMeshFaceBase2 f) {
        int li = f.index(infiniteVertex());

        ArrayList<_DelaunayMeshFaceBase2> ccwlist = new ArrayList<>();
        ArrayList<_DelaunayMeshFaceBase2> cwlist = new ArrayList<>();

        _TriangulationDsFaceCirculator2 fc = incidentFaces(infiniteVertex(), f);
        boolean done = false;
        while (!done) {
            fc.decrement();
            li = fc.handle().index(infiniteVertex());
            Vector2Dd q = fc.handle().vertex(ccw(li)).point();
            Vector2Dd r = fc.handle().vertex(cw(li)).point();
            if (orientation(p, q, r) == _Sign.LEFT_TURN) {
                ccwlist.add(fc.handle());
            } else {
                done = true;
            }
        }

        fc = incidentFaces(infiniteVertex(), f);
        done = false;
        while (!done) {
            fc.increment();
            li = fc.handle().index(infiniteVertex());
            Vector2Dd q = fc.handle().vertex(ccw(li)).point();
            Vector2Dd r = fc.handle().vertex(cw(li)).point();
            if (orientation(p, q, r) == _Sign.LEFT_TURN) {
                cwlist.add(fc.handle());
            } else {
                done = true;
            }
        }

        _DelaunayMeshVertexBase2 v = dataStructure.insertInFace(f);
        v.setPoint(p);

        _DelaunayMeshFaceBase2 fh = null;
        for (int i = 0; i < ccwlist.size(); ++i) {
            fh = ccwlist.get(i);
            li = ccw(fh.index(infiniteVertex()));
            dataStructure.flip(fh, li);
        }

        for (int i = 0; i < cwlist.size(); ++i) {
            fh = cwlist.get(i);
            li = cw(fh.index(infiniteVertex()));
            dataStructure.flip(fh, li);
        }

        // reset infiniteVertex().face();
        fc = incidentFaces(v);
        while (!isInfinite(fc.handle())) {
            fc.increment();
        }
        infiniteVertex().setFace(fc.handle());

        return v;
    }

    /**
    The point increases the dimension of the triangulation, that also exists for points that are
    collinear (section [BOIS2002].3).
    */
    public _DelaunayMeshVertexBase2 insertOutsideAffineHull(Vector2Dd p) {
        boolean conform = false;
        if (dimension() == 1) {
            _DelaunayMeshFaceBase2 f = finiteEdgesBegin().get().first;
            int orient = orientation(f.vertex(0).point(), f.vertex(1).point(), p);
            conform = (orient == _Sign.COUNTERCLOCKWISE);
        }
        _DelaunayMeshVertexBase2 v = dataStructure.insertDimUp(infiniteVertex(), conform);
        v.setPoint(p);
        return v;
    }

    /**
    Insertion of a point, with the cases of section [BOIS2002].2.1: it is in a face, that is split in
    three; it is on an edge, whose two faces are split in two; or it is outside of the convex hull,
    and then it is linked to the edges that it sees. The result is any triangulation: the subclasses
    restore their properties after it.
    */
    public _DelaunayMeshVertexBase2 insert(Vector2Dd p, LocateType lt, _DelaunayMeshFaceBase2 loc, int li) {
        // insert a point p, whose localization is known (lt, f, i)
        if (numberOfVertices() == 0) {
            return (insertFirst(p));
        }

        if (numberOfVertices() == 1) {
            if (lt == LocateType.VERTEX)
                return finiteVertex();
            else
                return (insertSecond(p));
        }

        switch (lt) {
            case FACE:
                return insertInFace(p, loc);
            case EDGE:
                return insertInEdge(p, loc, li);
            case OUTSIDE_CONVEX_HULL:
                return insertOutsideConvexHull(p, loc);
            case OUTSIDE_AFFINE_HULL:
                return insertOutsideAffineHull(p);
            case VERTEX:
                return loc.vertex(li);
        }
        // locate step failed
        return null;
    }

    public void removeFirst(_DelaunayMeshVertexBase2 v) {
        dataStructure.removeSecond(v);
        return;
    }

    public void removeSecond(_DelaunayMeshVertexBase2 v) {
        dataStructure.removeDimDown(v);
        return;
    }

    // POINT LOCATION

    /** Face of p, and place of p in it (see `_PointLocator`). The search begins at `start`. */
    public _DelaunayMeshFaceBase2 locate(
        Vector2Dd p, LocateType[] lt, int[] li, _DelaunayMeshFaceBase2 start) {
        return new _PointLocator(this).locate(p, lt, li, start);
    }

    public _DelaunayMeshFaceBase2 locate(Vector2Dd p, _DelaunayMeshFaceBase2 start) {
        LocateType[] lt = new LocateType[1];
        int[] li = new int[1];
        return locate(p, lt, li, start);
    }

    // TRAVERSING : ITERATORS AND CIRCULATORS
    public _FilterIterator<_DelaunayMeshFaceBase2> finiteFacesBegin() {
        if (dimension() < 2)
            return finiteFacesEnd();
        return new _FilterIterator<>(allFacesEnd(), infiniteTester()::testFace, allFacesBegin());
    }

    public _FilterIterator<_DelaunayMeshFaceBase2> finiteFacesEnd() {
        return new _FilterIterator<>(allFacesEnd(), infiniteTester()::testFace);
    }

    public _IteratorRange<_DelaunayMeshFaceBase2> finiteFaceHandles() {
        return new _IteratorRange<>(finiteFacesBegin(), finiteFacesEnd());
    }

    public _FilterIterator<_DelaunayMeshVertexBase2> finiteVerticesBegin() {
        if (numberOfVertices() <= 0)
            return finiteVerticesEnd();
        return new _FilterIterator<>(allVerticesEnd(), infiniteTester()::testVertex, allVerticesBegin());
    }

    public _FilterIterator<_DelaunayMeshVertexBase2> finiteVerticesEnd() {
        return new _FilterIterator<>(allVerticesEnd(), infiniteTester()::testVertex);
    }

    public _FilterIterator<_HandlePair<_DelaunayMeshFaceBase2, Integer>> finiteEdgesBegin() {
        if (dimension() < 1)
            return finiteEdgesEnd();
        return new _FilterIterator<>(allEdgesEnd(), infiniteTester()::testEdge, allEdgesBegin());
    }

    public _FilterIterator<_HandlePair<_DelaunayMeshFaceBase2, Integer>> finiteEdgesEnd() {
        return new _FilterIterator<>(allEdgesEnd(), infiniteTester()::testEdge);
    }

    public _IteratorRange<_HandlePair<_DelaunayMeshFaceBase2, Integer>> finiteEdges() {
        return new _IteratorRange<>(finiteEdgesBegin(), finiteEdgesEnd());
    }

    public _CompactContainerIterator<_DelaunayMeshFaceBase2> allFacesBegin() {
        return dataStructure.facesBegin();
    }

    public _CompactContainerIterator<_DelaunayMeshFaceBase2> allFacesEnd() {
        return dataStructure.facesEnd();
    }

    public _IteratorRange<_DelaunayMeshFaceBase2> allFaceHandles() {
        return dataStructure.faceHandles();
    }

    public _CompactContainerIterator<_DelaunayMeshVertexBase2> allVerticesBegin() {
        return dataStructure.verticesBegin();
    }

    public _CompactContainerIterator<_DelaunayMeshVertexBase2> allVerticesEnd() {
        return dataStructure.verticesEnd();
    }

    public _TriangulationDsEdgeIterator2 allEdgesBegin() {
        return dataStructure.edgesBegin();
    }

    public _TriangulationDsEdgeIterator2 allEdgesEnd() {
        return dataStructure.edgesEnd();
    }

    public _TriangulationDsFaceCirculator2 incidentFaces(
        _DelaunayMeshVertexBase2 v, _DelaunayMeshFaceBase2 f) {
        return dataStructure.incidentFaces(v, f);
    }

    public _TriangulationDsFaceCirculator2 incidentFaces(_DelaunayMeshVertexBase2 v) {
        return incidentFaces(v, null);
    }

    public _TriangulationDsEdgeCirculator2 incidentEdges(
        _DelaunayMeshVertexBase2 v, _DelaunayMeshFaceBase2 f) {
        return dataStructure.incidentEdges(v, f);
    }

    public _TriangulationDsEdgeCirculator2 incidentEdges(_DelaunayMeshVertexBase2 v) {
        return incidentEdges(v, null);
    }

    public int mirrorIndex(_DelaunayMeshFaceBase2 f, int i) {
        return dataStructure.mirrorIndex(f, i);
    }

    public _HandlePair<_DelaunayMeshFaceBase2, Integer> mirrorEdge(
        _HandlePair<_DelaunayMeshFaceBase2, Integer> e) {
        return dataStructure.mirrorEdge(e);
    }

    /**
    Side of the circle through p0, p1 and p2 where p is, with an optional symbolic perturbation that
    never answers that it is on the boundary. Four points of the same circle have more than one
    Delaunay triangulation, and the perturbation chooses one of them in a coherent way.

    The perturbation is the version for two dimensions, mentioned in section [DEVI2011].5, of the
    one of section [DEVI2011].3.2. The incircle test is an orientation of the points lifted to a
    paraboloid, and a power of ε is added to the lifted coordinate of each point. The points do not
    move, so the orientations of the triangles are not perturbed. The determinant is then a
    polynomial in ε, and the answer is the sign of its first coefficient that is not null.

    The exponents follow the lexicographic order of the points (section [DEVI2011].3.3), so the
    triangulation does not depend on the order of insertion. In a square grid, all of the diagonals
    have the same direction (section [DEVI2011].5).

    The loop looks for that coefficient, from the largest point to the smallest one. The coefficient
    of a point is the orientation of the other three.
    */
    public int sideOfOrientedCircle(Vector2Dd p0, Vector2Dd p1, Vector2Dd p2, Vector2Dd p, boolean perturb) {
        // no reason for such precondition and it invalidates fast removal in Delaunay

        int os = (_PlanarPredicates.sideOfOrientedCircle(p0, p1, p2, p));

        if ((os != _Sign.ON_ORIENTED_BOUNDARY) || (!perturb))
            return os;

        // We are now in a degenerate case => we do a symbolic perturbation.

        // We sort the points lexicographically.
        Vector2Dd[] points = {p0, p1, p2, p};
        for (int i = 1; i < 4; ++i) {
            for (int j = i; j > 0 && compareXy(points[j], points[j - 1]) == _Sign.SMALLER; --j) {
                Vector2Dd previous = points[j - 1];
                points[j - 1] = points[j];
                points[j] = previous;
            }
        }

        // We successively look whether the leading monomial, then 2nd monomial
        // of the determinant has non null coefficient.
        // 2 iterations are enough if p0p1p2 is positive: at most one of the
        // coefficients is null (section [DEVI2011].3.2)
        for (int i = 3; i > 0; --i) {
            if (points[i] == p)
                return _Sign.ON_NEGATIVE_SIDE; // since p0 p1 p2 are non collinear
            // and "conceptually" positively oriented
            int o;
            if (points[i] == p2 && (o = orientation(p0, p1, p)) != _Sign.COLLINEAR)
                return (o);
            if (points[i] == p1 && (o = orientation(p0, p, p2)) != _Sign.COLLINEAR)
                return (o);
            if (points[i] == p0 && (o = orientation(p, p1, p2)) != _Sign.COLLINEAR)
                return (o);
        }
        // no reason for such precondition and it invalidates fast removal in Delaunay
        return _Sign.ON_NEGATIVE_SIDE;
    }

    /**
    The same test for the circle of a face. The circle of an infinite face is the half-plane outside
    of its edge of the convex hull: it is the version for two dimensions of the infinite cells of
    section [DEVI2011].4.2.
    */
    public int sideOfOrientedCircle(_DelaunayMeshFaceBase2 f, Vector2Dd p, boolean perturb) {
        if (!isInfinite(f)) {
            return this.sideOfOrientedCircle(
                f.vertex(0).point(), f.vertex(1).point(), f.vertex(2).point(), p, perturb);
        }

        int i = f.index(infiniteVertex());
        int o = orientation(f.vertex(ccw(i)).point(), f.vertex(cw(i)).point(), p);
        return (o == _Sign.NEGATIVE) ? _Sign.ON_NEGATIVE_SIDE :
            (o == _Sign.POSITIVE)    ? _Sign.ON_POSITIVE_SIDE :
                                       _Sign.ON_ORIENTED_BOUNDARY;
    }

    public int sideOfOrientedCircle(_DelaunayMeshFaceBase2 f, Vector2Dd p) {
        return sideOfOrientedCircle(f, p, false);
    }

    public boolean collinearBetween(Vector2Dd p, Vector2Dd q, Vector2Dd r) {
        // return true if point q is strictly between p and r
        // p,q and r are supposed to be collinear points
        int cPr = compareX(p, r);
        int cPq;
        int cQr;
        if (cPr == _Sign.EQUAL) {
            cPq = compareY(p, q);
            cQr = compareY(q, r);
        } else {
            cPq = compareX(p, q);
            cQr = compareX(q, r);
        }
        return ((cPq == _Sign.SMALLER) && (cQr == _Sign.SMALLER)) ||
            ((cPq == _Sign.LARGER) && (cQr == _Sign.LARGER));
    }

    public int compareX(Vector2Dd p, Vector2Dd q) {
        return _PlanarPredicates.compareX(p, q);
    }

    public int compareXy(Vector2Dd p, Vector2Dd q) {
        return _PlanarPredicates.compareXY(p, q);
    }

    public int compareY(Vector2Dd p, Vector2Dd q) {
        return _PlanarPredicates.compareY(p, q);
    }

    public boolean xyEqual(Vector2Dd p, Vector2Dd q) {
        return compareX(p, q) == _Sign.EQUAL && compareY(p, q) == _Sign.EQUAL;
    }

    public int orientation(Vector2Dd p, Vector2Dd q, Vector2Dd r) {
        return _PlanarPredicates.orientation(p, q, r);
    }

    protected void remove1D(_DelaunayMeshVertexBase2 v) {
        dataStructure.remove1D(v);
    }

    protected boolean testDimDown(_DelaunayMeshVertexBase2 v) {
        // test the dimensionality of the resulting triangulation
        // upon removing of vertex v
        // it goes down to 1 iff
        //  1) any finite face is incident to v
        //  2) all vertices are collinear
        boolean dim1 = true;
        _FilterIterator<_DelaunayMeshFaceBase2> fit = finiteFacesBegin();
        while (dim1 == true && !fit.equals(finiteFacesEnd())) {
            dim1 = dim1 && fit.get().hasVertex(v);
            fit.increment();
        }
        _TriangulationDsFaceCirculator2 fic = incidentFaces(v);
        while (isInfinite(fic.handle())) {
            fic.increment();
        }
        _TriangulationDsFaceCirculator2 done = new _TriangulationDsFaceCirculator2(fic);
        _DelaunayMeshFaceBase2 start = fic.handle();
        int iv = start.index(v);
        Vector2Dd p = start.vertex(cw(iv)).point();
        Vector2Dd q = start.vertex(ccw(iv)).point();
        while (dim1) {
            fic.increment();
            if (fic.equals(done)) {
                break;
            }
            iv = fic.handle().index(v);
            if (fic.handle().vertex(ccw(iv)) != infiniteVertex()) {
                dim1 = dim1 && orientation(p, q, fic.handle().vertex(ccw(iv)).point()) == _Sign.COLLINEAR;
            }
        }
        return dim1;
    }

    public _DelaunayMeshFaceBase2 createFace(_DelaunayMeshFaceBase2 f1, int i1, _DelaunayMeshFaceBase2 f2,
        int i2, _DelaunayMeshFaceBase2 f3, int i3) {
        return dataStructure.createFace(f1, i1, f2, i2, f3, i3);
    }

    public _DelaunayMeshFaceBase2 createFace(
        _DelaunayMeshFaceBase2 f1, int i1, _DelaunayMeshFaceBase2 f2, int i2) {
        return dataStructure.createFace(f1, i1, f2, i2);
    }

    public _DelaunayMeshFaceBase2 createFace(_DelaunayMeshFaceBase2 f, int i, _DelaunayMeshVertexBase2 v) {
        return dataStructure.createFace(f, i, v);
    }

    public _DelaunayMeshFaceBase2 createFace(
        _DelaunayMeshVertexBase2 v1, _DelaunayMeshVertexBase2 v2, _DelaunayMeshVertexBase2 v3) {
        return dataStructure.createFace(v1, v2, v3);
    }

    public void deleteFace(_DelaunayMeshFaceBase2 f) {
        dataStructure.deleteFace(f);
    }

    public void deleteVertex(_DelaunayMeshVertexBase2 v) {
        dataStructure.deleteVertex(v);
    }

    public _DelaunayMeshVertexBase2 starHole(Vector2Dd p,
        ArrayList<_HandlePair<_DelaunayMeshFaceBase2, Integer>> boundary,
        ArrayList<_DelaunayMeshFaceBase2> reusable) {
        _DelaunayMeshVertexBase2 v = dataStructure.starHole(boundary, reusable);
        v.setPoint(p);
        return v;
    }
}

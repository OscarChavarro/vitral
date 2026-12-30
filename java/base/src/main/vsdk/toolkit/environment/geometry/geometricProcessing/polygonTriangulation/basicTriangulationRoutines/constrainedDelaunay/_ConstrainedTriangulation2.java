// Copyright (c) 1997  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s)     : Mariette Yvinec, Jean-Daniel Boissonnat

// References:
// [BOIS2002] Boissonnat, J.-D. et al. "Triangulations in CGAL". Computational
//     Geometry 22(1-3), 2002, pp. 5-19.
// [LEE1986] Lee, D. T. and Lin, A. K. "Generalized Delaunay Triangulation for
//     Planar Graphs". Discrete & Computational Geometry 1, 1986, pp. 201-217.
// [SHEW2015] Shewchuk, J. R. and Brown, B. C. "Fast Segment Insertion and
//     Incremental Construction of Constrained Delaunay Triangulations".
//     Computational Geometry 48(8), 2015, pp. 554-574.

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay;

import java.util.ArrayDeque;
import java.util.ArrayList;
import java.util.function.Predicate;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay.internal._TriangulationLineFaceCirculator2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar._PlanarBox;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar._PlanarConstructions;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar._PlanarLine;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar._PlanarPredicates;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar._PlanarSegment;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._FilterIterator;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._HandlePair;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._TriangulationDsEdgeCirculator2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._TriangulationDsFaceCirculator2;

/**
Constrained triangulation, as described in section [BOIS2002].2.1: some of its edges, the
constraints, are part of the input. They are only divided when a vertex is inserted on them, or
when they cross each other.

The status of an edge is stored in its two faces (section [BOIS2002].3), so most of the methods
of this class extend the ones of `_Triangulation2` to keep both copies.

The constraints are inserted one by one, as described in sections [SHEW2015].1 and [SHEW2015].3
(see `insertConstraint`). The result is any triangulation with those edges, that is, a
triangulation T(G) of a planar straight-line graph G, from definition 1 of section [LEE1986].2.
The subclass `_ConstrainedDelaunayTriangulation2` makes it the generalized Delaunay one, from
definition 2 of the same section.
*/
public class _ConstrainedTriangulation2 extends _Triangulation2 {
    /**
    Point where the segments cross each other. It is an end of the segments when it is as close to it
    as the rounding errors. It is not in the articles, that do not allow segments that cross.
    */
    public static boolean intersection(Vector2Dd pa, Vector2Dd pb, Vector2Dd pc, Vector2Dd pd, Vector2Dd pi) {
        if (!_PlanarConstructions.intersect(new _PlanarSegment(pa, pb), new _PlanarSegment(pc, pd), pi)) {
            return false;
        }
        if (_PlanarPredicates.areEqual(pi, pa) || _PlanarPredicates.areEqual(pi, pb) ||
            _PlanarPredicates.areEqual(pi, pc) || _PlanarPredicates.areEqual(pi, pd)) {
            return true;
        }

        _PlanarBox box = new _PlanarBox(pi);
        box.dilate(4);
        if (box.contains(pa))
            pi.set(pa);
        if (box.contains(pb))
            pi.set(pb);
        if (box.contains(pc))
            pi.set(pc);
        if (box.contains(pd))
            pi.set(pd);
        return true;
    }

    /** Index of the end that is the closest one to the other segment. */
    public static int limitIntersection(Vector2Dd pa, Vector2Dd pb, Vector2Dd pc, Vector2Dd pd) {
        _PlanarLine l1 = new _PlanarLine(pa, pb);
        _PlanarLine l2 = new _PlanarLine(pc, pd);
        int i = 0;
        double dx = _PlanarConstructions.squaredDistance(pa, l2);
        double db = _PlanarConstructions.squaredDistance(pb, l2);
        double dc = _PlanarConstructions.squaredDistance(pc, l1);
        double dd = _PlanarConstructions.squaredDistance(pd, l1);
        if (db < dx) {
            dx = db;
            i = 1;
        }
        if (dc < dx) {
            dx = dc;
            i = 2;
        }
        if (dd < dx) {
            i = 3;
        }
        return i;
    }

    // INSERTION

    /**
    inserts point a
    in addition to what is done for non constrained triangulations
    constrained edges are updated
    */
    public _DelaunayMeshVertexBase2 insert(Vector2Dd a, _DelaunayMeshFaceBase2 start) {
        _DelaunayMeshFaceBase2 loc = null;
        int[] li = new int[1];
        LocateType[] lt = new LocateType[1];
        loc = locate(a, lt, li, start);
        return insertInConstrainedTriangulation(a, lt[0], loc, li[0]);
    }

    public _DelaunayMeshVertexBase2 insert(Vector2Dd a) {
        return insert(a, null);
    }

    @Override
    public _DelaunayMeshVertexBase2 insert(Vector2Dd a, LocateType lt, _DelaunayMeshFaceBase2 loc, int li) {
        return insertInConstrainedTriangulation(a, lt, loc, li);
    }

    /**
    insert a point p, whose localization is known (lt, f, i)
    in addition to what is done for non constrained triangulations
    constrained edges are updated

    It is the `insert` of this class, that the subclasses do not override.
    */
    private _DelaunayMeshVertexBase2 insertInConstrainedTriangulation(
        Vector2Dd a, LocateType lt, _DelaunayMeshFaceBase2 loc, int li) {
        _DelaunayMeshVertexBase2 va = null;
        _DelaunayMeshVertexBase2 v1 = null, v2 = null;
        boolean insertInConstrainedEdge = false;

        ArrayList<_HandlePair<_DelaunayMeshVertexBase2, _DelaunayMeshVertexBase2>> constrainedEdges =
            new ArrayList<>();
        boolean oneDimensional = false;
        if (dimension() == 1) {
            oneDimensional = true;
            for (_FilterIterator<_HandlePair<_DelaunayMeshFaceBase2, Integer>> it = finiteEdgesBegin();
                 !it.equals(finiteEdgesEnd()); it.increment()) {
                _HandlePair<_DelaunayMeshFaceBase2, Integer> edge = it.get();
                if (isConstrained(edge)) {
                    constrainedEdges.add(new _HandlePair<>(
                        edge.getFirst().vertex(cw(edge.getSecond())), edge.getFirst().vertex(ccw(edge.getSecond()))));
                }
            }
        }
        if (lt == LocateType.EDGE && loc.isConstrained(li)) {
            insertInConstrainedEdge = true;
            v1 = loc.vertex(ccw(li)); // endpoint of the constraint
            v2 = loc.vertex(cw(li)); // endpoint of the constraint
        }

        va = super.insert(a, lt, loc, li);

        if (oneDimensional && (dimension() == 2)) {
            for (int k = 0; k < constrainedEdges.size(); ++k) {
                _HandlePair<_DelaunayMeshVertexBase2, _DelaunayMeshVertexBase2> vp = constrainedEdges.get(k);
                _DelaunayMeshFaceBase2[] fh = new _DelaunayMeshFaceBase2[1];
                int[] i = new int[1];
                if (isEdge(vp.getFirst(), vp.getSecond(), fh, i)) {
                    fh[0].setConstraint(i[0], true);
                    _HandlePair<_DelaunayMeshFaceBase2, Integer> mirrored =
                        mirrorEdge(new _HandlePair<_DelaunayMeshFaceBase2, Integer>(fh[0], i[0]));
                    mirrored.getFirst().setConstraint(mirrored.getSecond(), true);
                }
            }
        }

        if (insertInConstrainedEdge)
            updateConstraintsIncident(va, v1, v2);
        else if (lt != LocateType.VERTEX)
            clearConstraintsIncident(va);

        if (dimension() == 2)
            updateConstraintsOpposite(va);

        return va;
    }

    /**
    Insertion of a constraint between two vertices, with the steps of section [SHEW2015].3:
    - If the segment is already an edge, it is only marked (`includesEdge`, `markConstraint`).
    - Otherwise, the triangles that it crosses are found (`findIntersectedFaces`), and they are
      replaced by a triangulation of the two cavities that remain at its sides
      (`triangulateHole`).

    The article requires that the relative interior of the segment does not have any other vertex or
    constraint. With respect to it, current implementation divides the segment at each vertex that
    is on it, and divides it and the other constraint at the point where they cross each other
    (`intersect`). The parts that have not been inserted yet are kept in `stack`.
    */
    public void insertConstraint(_DelaunayMeshVertexBase2 vaa, _DelaunayMeshVertexBase2 vbb) {
        // forces the constraint [va,vb]
        // [va,vb] will eventually be split into several edges
        // if a vertex vc of t lies on segment ab
        // or if ab intersect some constrained edges
        if (vaa == vbb) {
            return;
        }
        ArrayDeque<_HandlePair<_DelaunayMeshVertexBase2, _DelaunayMeshVertexBase2>> stack =
            new ArrayDeque<>();
        stack.push(new _HandlePair<>(vaa, vbb));

        while (!stack.isEmpty()) {
            _HandlePair<_DelaunayMeshVertexBase2, _DelaunayMeshVertexBase2> constraint = stack.pop();
            vaa = constraint.getFirst();
            vbb = constraint.getSecond();
            _DelaunayMeshVertexBase2[] vi = new _DelaunayMeshVertexBase2[1];

            _DelaunayMeshFaceBase2[] fr = new _DelaunayMeshFaceBase2[1];
            int[] i = new int[1];
            if (includesEdge(vaa, vbb, vi, fr, i)) {
                markConstraint(fr[0], i[0]);
                if (vi[0] != vbb) {
                    stack.push(new _HandlePair<>(vi[0], vbb));
                }
                continue;
            }

            ArrayList<_DelaunayMeshFaceBase2> intersectedFaces = new ArrayList<>();
            ArrayList<_HandlePair<_DelaunayMeshFaceBase2, Integer>> conflictBoundaryAb = new ArrayList<>(),
                                                                    conflictBoundaryBa = new ArrayList<>();
            boolean intersection =
                findIntersectedFaces(vaa, vbb, intersectedFaces, conflictBoundaryAb, conflictBoundaryBa, vi);
            if (intersection) {
                if (vi[0] != vaa && vi[0] != vbb) {
                    stack.push(new _HandlePair<>(vaa, vi[0]));
                    stack.push(new _HandlePair<>(vi[0], vbb));
                } else {
                    stack.push(new _HandlePair<>(vaa, vbb));
                }
                continue;
            }

            // no intersection
            triangulateHole(intersectedFaces, conflictBoundaryAb, conflictBoundaryBa);

            if (vi[0] != vbb) {
                stack.push(new _HandlePair<>(vi[0], vbb));
            }
        }
    }

    /**
    remove a vertex and updates the constrained edges of the new faces
    precondition : there is no incident constraints, and the dimension is at most 1
    */
    public void remove(_DelaunayMeshVertexBase2 v) {
        if (numberOfVertices() == 1)
            removeFirst(v);
        else if (numberOfVertices() == 2)
            removeSecond(v);
        else
            remove1D(v);
    }

    public void removeConstrainedEdge(_DelaunayMeshFaceBase2 f, int i) {
        f.setConstraint(i, false);
        if (dimension() == 2)
            (f.neighbor(i)).setConstraint(mirrorIndex(f, i), false);
        return;
    }

    // QUERY
    public boolean isConstrained(_HandlePair<_DelaunayMeshFaceBase2, Integer> e) {
        return e.getFirst().isConstrained(e.getSecond());
    }

    public boolean areThereIncidentConstraints(_DelaunayMeshVertexBase2 v) {
        _TriangulationDsEdgeCirculator2 ec = incidentEdges(v), done = new _TriangulationDsEdgeCirculator2(ec);
        if (ec.isEmpty())
            return false;
        do {
            if (isConstrained(ec.get()))
                return true;
            ec.increment();
        } while (!ec.equals(done));
        return false;
    }

    protected _DelaunayMeshVertexBase2 virtualInsert(Vector2Dd a, _DelaunayMeshFaceBase2 start) {
        return insert(a, start);
    }

    protected _DelaunayMeshVertexBase2 virtualInsert(
        Vector2Dd a, LocateType lt, _DelaunayMeshFaceBase2 loc, int li) {
        return insert(a, lt, loc, li);
    }

    protected void updateConstraintsIncident(
        _DelaunayMeshVertexBase2 va, _DelaunayMeshVertexBase2 c1, _DelaunayMeshVertexBase2 c2) {
        // update status of edges incident to a
        // after insertion in the  constrained edge c1c2
        if (dimension() == 0)
            return;
        if (dimension() == 1) {
            _TriangulationDsEdgeCirculator2 ec = incidentEdges(va),
                                            done = new _TriangulationDsEdgeCirculator2(ec);
            do {
                ec.get().getFirst().setConstraint(2, true);
                ec.increment();
            } while (!ec.equals(done));
        } else {
            // dimension() ==2
            int cwi, ccwi, indf;
            _TriangulationDsFaceCirculator2 fc = incidentFaces(va),
                                            done = new _TriangulationDsFaceCirculator2(fc);
            do {
                _DelaunayMeshFaceBase2 f = fc.handle();
                indf = f.index(va);
                cwi = cw(indf);
                ccwi = ccw(indf);
                if ((f.vertex(cwi) == c1) || (f.vertex(cwi) == c2)) {
                    f.setConstraint(ccwi, true);
                    f.setConstraint(cwi, false);
                } else {
                    f.setConstraint(ccwi, false);
                    f.setConstraint(cwi, true);
                }
                fc.increment();
            } while (!fc.equals(done));
        }
    }

    protected void clearConstraintsIncident(_DelaunayMeshVertexBase2 va) {
        // make the edges incident to a newly created vertex unconstrained
        _TriangulationDsEdgeCirculator2 ec = incidentEdges(va),
                                        done = new _TriangulationDsEdgeCirculator2(ec);
        _DelaunayMeshFaceBase2 f = null;
        int indf;
        if (!ec.isEmpty()) {
            do {
                f = ec.get().getFirst();
                indf = ec.get().getSecond();
                f.setConstraint(indf, false);
                if (dimension() == 2) {
                    f.neighbor(indf).setConstraint(mirrorIndex(f, indf), false);
                }
                ec.increment();
            } while (!ec.equals(done));
        }
    }

    protected void updateConstraintsOpposite(_DelaunayMeshVertexBase2 va) {
        // update status of edges opposite to a
        // after insertion of a
        _DelaunayMeshFaceBase2 f = va.face(), start = f;
        int indf;
        do {
            indf = f.index(va);
            if (f.neighbor(indf).isConstrained(mirrorIndex(f, indf))) {
                f.setConstraint(indf, true);
            } else {
                f.setConstraint(indf, false);
            }
            f = f.neighbor(ccw(indf)); // turns ccw around va
        } while (f != start);
        return;
    }

    protected void updateConstraints(ArrayList<_HandlePair<_DelaunayMeshFaceBase2, Integer>> hole) {
        for (int k = 0; k < hole.size(); ++k) {
            _DelaunayMeshFaceBase2 f = hole.get(k).getFirst();
            int i = hole.get(k).getSecond();
            if (f.isConstrained(i))
                (f.neighbor(i)).setConstraint(mirrorIndex(f, i), true);
            else
                (f.neighbor(i)).setConstraint(mirrorIndex(f, i), false);
        }
    }

    protected void markConstraint(_DelaunayMeshFaceBase2 fr, int i) {
        if (dimension() == 1)
            fr.setConstraint(2, true);
        else {
            fr.setConstraint(i, true);
            fr.neighbor(i).setConstraint(mirrorIndex(fr, i), true);
        }
        return;
    }

    /** Replaces a constraint by its two parts, at each side of the segment that crosses it. */
    protected _DelaunayMeshVertexBase2 intersect(
        _DelaunayMeshFaceBase2 f, int i, _DelaunayMeshVertexBase2 vaa, _DelaunayMeshVertexBase2 vbb) {
        _DelaunayMeshVertexBase2 vcc = null, vdd = null;
        vcc = f.vertex(cw(i));
        vdd = f.vertex(ccw(i));

        Vector2Dd pa = vaa.point();
        Vector2Dd pb = vbb.point();
        Vector2Dd pc = vcc.point();
        Vector2Dd pd = vdd.point();

        _DelaunayMeshVertexBase2 vi = insertIntersection(f, i, vaa, vbb, vcc, vdd, pa, pb, pc, pd);

        // vi == vc or vi == vd may happen even if intersection==true
        // due to approximate construction of the intersection
        if (vi != vcc && vi != vdd) {
            insertConstraint(vcc, vi);
            insertConstraint(vi, vdd);
        } else {
            insertConstraint(vcc, vdd);
        }
        return vi;
    }

    /**
    Inserts the vertex where the segment ab crosses the constraint cd, which is the edge (f,i). The
    position of the intersection is rounded, so it may be outside of the two faces of the edge, and
    then inserting it would invert some of them. In that case, the closest position that can be
    represented is used, or else one of the ends of cd.

    It is a treatment of the rounding errors that is CGAL's own. The articles do not need it because
    they do not allow constraints that cross.
    */
    protected _DelaunayMeshVertexBase2 insertIntersection(_DelaunayMeshFaceBase2 f, int i,
        _DelaunayMeshVertexBase2 vaa, _DelaunayMeshVertexBase2 vbb, _DelaunayMeshVertexBase2 vcc,
        _DelaunayMeshVertexBase2 vdd, Vector2Dd pa, Vector2Dd pb, Vector2Dd pc, Vector2Dd pd) {
        Vector2Dd pi = new Vector2Dd();
        boolean ok = intersection(pa, pb, pc, pd, pi);

        Predicate<Vector2Dd> intersectionNotInTheTwoTriangles = point -> {
            if (orientation(pc, pd, point) == _Sign.RIGHT_TURN) {
                // check if `point` is in the triangle (pc, pd, p0)
                Vector2Dd p0 = f.vertex(i).point();
                if (orientation(p0, pc, point) == _Sign.LEFT_TURN ||
                    orientation(pd, p0, point) == _Sign.LEFT_TURN) {
                    return true;
                }
            } else {
                // orientation(pd, pc, point) != LEFT_TURN
                _HandlePair<_DelaunayMeshFaceBase2, Integer> edge =
                    mirrorEdge(new _HandlePair<_DelaunayMeshFaceBase2, Integer>(f, i));
                // check if `point` is in the triangle (pd, pc, p1)
                Vector2Dd p1 = edge.getFirst().vertex(edge.getSecond()).point();
                if (orientation(pc, p1, point) == _Sign.LEFT_TURN ||
                    orientation(p1, pd, point) == _Sign.LEFT_TURN) {
                    return true;
                }
            }
            return false;
        };

        _DelaunayMeshVertexBase2 vi = null;
        if (!ok) { // intersection detected but not computed
            int intIndex = limitIntersection(pa, pb, pc, pd);
            switch (intIndex) {
                case 0:
                    vi = vaa;
                    break;
                case 1:
                    vi = vbb;
                    break;
                case 2:
                    vi = vcc;
                    break;
                case 3:
                    vi = vdd;
                    break;
            }
            if (vi == vaa || vi == vbb) {
                removeConstrainedEdge(f, i);
            }
        } else { // intersection computed
            if (intersectionNotInTheTwoTriangles.test(pi)) {
                // now compute the exact intersection point
                pi = _PlanarConstructions.closestToCrossing(
                    new _PlanarSegment(pa, pb), new _PlanarSegment(pc, pd));
                if (intersectionNotInTheTwoTriangles.test(pi)) {
                    // If the most-exact intersection point is not in the union of the two
                    // triangles, then snap to `pc` or `pd`...
                    if (_PlanarPredicates.compareDistance(pi, pc, pd) < 0) {
                        vi = vcc;
                    } else {
                        vi = vdd;
                    }
                }
            }
            if (vi != vcc && vi != vdd) {
                removeConstrainedEdge(f, i);
                vi = virtualInsert(pi, f);
            }
        }
        return vi;
    }

    /**
    Finds the triangles that a segment crosses, and the boundaries of the cavities that they leave.
    Following section [SHEW2015].3, the first one is located by turning around an end of the segment,
    and the others with a walk along it, whose cost is linear in their number.

    `intersectedFaces` are the deleted triangles, and `listAb` and `listBa` are the boundaries of
    the two cavities P and P̂ (figure [SHEW2015].3) without the segment.

    With respect to the article, that turns around the end with the lesser degree (section
    [SHEW2015].8), here it is always done around `vaa`, in the constructor of
    `_TriangulationLineFaceCirculator2`. The walk also stops at the first constraint that it finds.
    */
    public boolean findIntersectedFaces(_DelaunayMeshVertexBase2 vaa, _DelaunayMeshVertexBase2 vbb,
        ArrayList<_DelaunayMeshFaceBase2> intersectedFaces,
        ArrayList<_HandlePair<_DelaunayMeshFaceBase2, Integer>> listAb,
        ArrayList<_HandlePair<_DelaunayMeshFaceBase2, Integer>> listBa, _DelaunayMeshVertexBase2[] vi) {
        // vi is set to the first vertex of the triangulation on [vaa,vbb].
        // Return true if an intersection with a constrained edge is
        // encountered, false otherwise
        // When false :
        // intersectedFaces contains the list if faces intersected by [va,vi]
        // listAb and listBa represents the boundary of the union
        // of the intersected faces oriented cw
        // listAb consists of the edges from vaa to vi (i.e. on the left of a->b)
        // listBa    "         "        from vi to vaa (i.e. on the right of a->b)
        Vector2Dd aa = vaa.point();
        Vector2Dd bb = vbb.point();
        _TriangulationLineFaceCirculator2 currentFace = new _TriangulationLineFaceCirculator2(vaa, this, bb);
        int ind = currentFace.handle().index(vaa);

        // to deal with the case where the first crossed edge
        // is constrained

        if (currentFace.handle().isConstrained(ind)) {
            vi[0] = intersect(currentFace.handle(), ind, vaa, vbb);
            return true;
        }

        _DelaunayMeshFaceBase2 lf = currentFace.handle().neighbor(ccw(ind));
        _DelaunayMeshFaceBase2 rf = currentFace.handle().neighbor(cw(ind));
        int orient;
        _DelaunayMeshFaceBase2 previousFace = null;
        _DelaunayMeshVertexBase2 currentVertex = null;

        listAb.add(new _HandlePair<_DelaunayMeshFaceBase2, Integer>(lf, lf.index(currentFace.handle())));
        listBa.add(new _HandlePair<_DelaunayMeshFaceBase2, Integer>(rf, rf.index(currentFace.handle())));
        intersectedFaces.add(currentFace.handle());

        // initcd
        previousFace = currentFace.handle();
        currentFace.increment();
        ind = currentFace.handle().index(previousFace);
        currentVertex = currentFace.handle().vertex(ind);

        // loop over triangles intersected by ab
        boolean done = false;
        while (currentVertex != vbb && !done) {
            orient = orientation(aa, bb, currentVertex.point());
            int i1, i2;
            switch (orient) {
                case _Sign.COLLINEAR:
                    done = true; // currentVertex is the new endpoint
                    break;
                case _Sign.LEFT_TURN:
                case _Sign.RIGHT_TURN:
                    if (orient == _Sign.LEFT_TURN) {
                        i1 = ccw(ind); // index of second intersected edge of currentFace
                        i2 = cw(ind); // index of non intersected edge of currentFace
                    } else {
                        i1 = cw(ind); // index of second intersected edge of currentFace
                        i2 = ccw(ind); // index of non intersected edge of currentFace
                    }
                    if (currentFace.handle().isConstrained(i1)) {
                        vi[0] = intersect(currentFace.handle(), i1, vaa, vbb);
                        return true;
                    } else {
                        lf = currentFace.handle().neighbor(i2);
                        intersectedFaces.add(currentFace.handle());
                        if (orient == _Sign.LEFT_TURN)
                            listAb.add(new _HandlePair<_DelaunayMeshFaceBase2, Integer>(
                                lf, lf.index(currentFace.handle())));
                        else // orient == RIGHT_TURN
                            listBa.add(new _HandlePair<_DelaunayMeshFaceBase2, Integer>(
                                lf, lf.index(currentFace.handle())));
                        previousFace = currentFace.handle();
                        currentFace.increment();
                        ind = currentFace.handle().index(previousFace);
                        currentVertex = currentFace.handle().vertex(ind);
                    }
                    break;
            }
        }

        // last triangle
        vi[0] = currentVertex;
        intersectedFaces.add(currentFace.handle());
        lf = currentFace.handle().neighbor(cw(ind));
        listAb.add(new _HandlePair<_DelaunayMeshFaceBase2, Integer>(lf, lf.index(currentFace.handle())));
        rf = currentFace.handle().neighbor(ccw(ind));
        listBa.add(new _HandlePair<_DelaunayMeshFaceBase2, Integer>(rf, rf.index(currentFace.handle())));

        // from vi to vaa
        for (int first = 0, last = listBa.size() - 1; first < last; ++first, --last) {
            _HandlePair<_DelaunayMeshFaceBase2, Integer> edge = listBa.get(first);
            listBa.set(first, listBa.get(last));
            listBa.set(last, edge);
        }
        return false;
    }

    protected void triangulateHole(ArrayList<_DelaunayMeshFaceBase2> intersectedFaces,
        ArrayList<_HandlePair<_DelaunayMeshFaceBase2, Integer>> conflictBoundaryAb,
        ArrayList<_HandlePair<_DelaunayMeshFaceBase2, Integer>> conflictBoundaryBa) {
        ArrayList<_HandlePair<_DelaunayMeshFaceBase2, Integer>> newEdges = new ArrayList<>();
        triangulateHole(intersectedFaces, conflictBoundaryAb, conflictBoundaryBa, newEdges);
    }

    /**
    Triangulates the two cavities P and P̂ at the sides of a new constraint, and then joins them
    through it, as described in section [SHEW2015].3.
    */
    protected void triangulateHole(ArrayList<_DelaunayMeshFaceBase2> intersectedFaces,
        ArrayList<_HandlePair<_DelaunayMeshFaceBase2, Integer>> conflictBoundaryAb,
        ArrayList<_HandlePair<_DelaunayMeshFaceBase2, Integer>> conflictBoundaryBa,
        ArrayList<_HandlePair<_DelaunayMeshFaceBase2, Integer>> newEdges) {
        // triangulate the hole limited by conflictBoundaryAb
        // and conflictBoundaryBa
        // insert the new edges in new-edges
        // delete the faces of intersectedFaces
        if (!conflictBoundaryAb.isEmpty()) {
            triangulateHalfHole(conflictBoundaryAb, newEdges);
            triangulateHalfHole(conflictBoundaryBa, newEdges);

            // the two faces that share edge ab are neighbors
            // their common edge ab is a constraint
            _DelaunayMeshFaceBase2 fr = null, fl = null;
            fl = conflictBoundaryAb.get(0).getFirst();
            fr = conflictBoundaryBa.get(0).getFirst();
            fl.setNeighbor(2, fr);
            fr.setNeighbor(2, fl);
            fl.setConstraint(2, true);
            fr.setConstraint(2, true);

            // delete intersected faces, the last one first
            for (int k = intersectedFaces.size() - 1; k >= 0; --k) {
                deleteFace(intersectedFaces.get(k));
            }
            intersectedFaces.clear();
        }
    }

    /**
    Triangulates one of the cavities of a new constraint. It goes along the boundary, and each time
    that three consecutive vertices turn to the inside, it joins the first one with the third one.
    After that it goes back one vertex.

    It is not the algorithm CavityCDT of section [SHEW2015].3, that inserts the vertices of the
    cavity in random order and gives its constrained Delaunay triangulation in expected linear time
    (theorem 2 of section [SHEW2015].4). Here the time is always linear, but the result is any
    triangulation of the cavity. `_ConstrainedDelaunayTriangulation2` then makes it Delaunay with
    flips.
    */
    protected void triangulateHalfHole(ArrayList<_HandlePair<_DelaunayMeshFaceBase2, Integer>> listEdges,
        ArrayList<_HandlePair<_DelaunayMeshFaceBase2, Integer>> newEdges) {
        // triangulates the  polygon whose boundary consists of listEdges
        // plus the edge ab joining the two endpoints of listEdges
        // the orientation of the polygon (as provided by listEdges) must
        // be cw
        // the edges of listEdges are assumed to be edges of a
        // triangulation that will be updated by the procedure
        // the edges that are created are put in list newEdges
        // takes linear time
        _DelaunayMeshVertexBase2 va = null; // first vertex of listEdges
        _DelaunayMeshFaceBase2 newlf = null;
        _DelaunayMeshFaceBase2 n1 = null, n2 = null, n = null;
        int ind1, ind2, ind;
        int orient;

        // The edges that remain are the ones from the first one to current, and the
        // ones from next to the last one.
        int current = 0;
        int next = 1;

        va = (listEdges.get(0).getFirst()).vertex(ccw(listEdges.get(0).getSecond()));

        do {
            n1 = listEdges.get(current).getFirst();
            ind1 = listEdges.get(current).getSecond();
            // in case n1 is no longer a triangle of the new triangulation
            if (n1.neighbor(ind1) != null) {
                n = n1.neighbor(ind1);
                // ind=mirrorIndex(n1,ind1);
                // mirrorIndex does not work in this case
                ind = cw(n.index(n1.vertex(cw(ind1))));
                n1 = n.neighbor(ind);
                ind1 = mirrorIndex(n, ind);
            }
            n2 = listEdges.get(next).getFirst();
            ind2 = listEdges.get(next).getSecond();
            // in case n2 is no longer a triangle of the new triangulation
            if (n2.neighbor(ind2) != null) {
                n = n2.neighbor(ind2);
                // ind=mirrorIndex(n2,ind2);
                // mirrorIndex does not work in this case
                ind = cw(n.index(n2.vertex(cw(ind2))));
                n2 = n.neighbor(ind);
                ind2 = mirrorIndex(n, ind);
            }

            _DelaunayMeshVertexBase2 v0 = n1.vertex(ccw(ind1));
            _DelaunayMeshVertexBase2 v1 = n1.vertex(cw(ind1));
            _DelaunayMeshVertexBase2 v2 = n2.vertex(cw(ind2));
            orient = orientation(v0.point(), v1.point(), v2.point());
            switch (orient) {
                case _Sign.RIGHT_TURN:
                    // creates the new triangle v0v1v2
                    // updates the neighbors, the constraints
                    // and the list of new edges
                    newlf = createFace(v0, v2, v1);
                    newEdges.add(new _HandlePair<_DelaunayMeshFaceBase2, Integer>(newlf, 2));
                    newlf.setNeighbor(1, n1);
                    newlf.setNeighbor(0, n2);
                    n1.setNeighbor(ind1, newlf);
                    n2.setNeighbor(ind2, newlf);
                    if (n1.isConstrained(ind1)) {
                        newlf.setConstraint(1, true);
                    }
                    if (n2.isConstrained(ind2)) {
                        newlf.setConstraint(0, true);
                    }
                    // v0, v1 or v2.face() may have been removed
                    v0.setFace(newlf);
                    v1.setFace(newlf);
                    v2.setFace(newlf);
                    // update listEdges
                    listEdges.set(current, new _HandlePair<_DelaunayMeshFaceBase2, Integer>(newlf, 2));
                    ++next;
                    if (v0 != va) {
                        --next;
                        listEdges.set(next, listEdges.get(current));
                        --current;
                    }
                    break;
                case _Sign.LEFT_TURN:
                case _Sign.COLLINEAR:
                    ++current;
                    listEdges.set(current, listEdges.get(next));
                    ++next;
                    break;
            }
        } while (next != listEdges.size());
    }

    @Override
    protected void remove1D(_DelaunayMeshVertexBase2 v) {
        _TriangulationDsEdgeCirculator2 ec = incidentEdges(v), done = new _TriangulationDsEdgeCirculator2(ec);
        do {
            ec.get().getFirst().setConstraint(2, false);
            ec.increment();
        } while (!ec.equals(done));
        super.remove1D(v);
    }

    @Override
    public _DelaunayMeshVertexBase2 starHole(Vector2Dd p,
        ArrayList<_HandlePair<_DelaunayMeshFaceBase2, Integer>> boundary,
        ArrayList<_DelaunayMeshFaceBase2> reusable) {
        _DelaunayMeshVertexBase2 v = super.starHole(p, boundary, reusable);
        // restore constraint status for new faces.
        int vindex;
        _DelaunayMeshFaceBase2 fh = null;
        int ih;
        _TriangulationDsFaceCirculator2 fc = incidentFaces(v), done = new _TriangulationDsFaceCirculator2(fc);
        do {
            _DelaunayMeshFaceBase2 f = fc.handle();
            vindex = f.index(v);
            f.setConstraint(cw(vindex), false);
            f.setConstraint(ccw(vindex), false);
            fh = f.neighbor(vindex);
            ih = mirrorIndex(f, vindex);
            f.setConstraint(vindex, fh.isConstrained(ih));
            fc.increment();
        } while (!fc.equals(done));
        return v;
    }
}

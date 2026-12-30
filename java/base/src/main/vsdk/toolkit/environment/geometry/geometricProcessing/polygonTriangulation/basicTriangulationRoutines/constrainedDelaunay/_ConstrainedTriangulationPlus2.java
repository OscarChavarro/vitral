// Copyright (c) 2012  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s)     : Andreas Fabri, Mariette Yvinec

// References:
// [SHEW2015] Shewchuk, J. R. and Brown, B. C. "Fast Segment Insertion and
//     Incremental Construction of Constrained Delaunay Triangulations".
//     Computational Geometry 48(8), 2015, pp. 554-574.

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay;

import java.util.ArrayDeque;
import java.util.ArrayList;
import java.util.TreeMap;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines._ConstrainedMesh;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar._PlanarPredicates;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._HandlePair;

/**
Constrained triangulation that remembers how many of the inserted constraints cover each
constrained edge. It is not in an article. The insertion of the constraints is the one of
`_ConstrainedTriangulation2.insertConstraint`, that follows section [SHEW2015].3, and it keeps
the count when a constraint is divided.

Segments, inserted with `insertSegmentConstraint`, are not counted: each constrained edge
remembers the lowest segment that covers it, if any. It is the role of the constraint ids of
CGAL's `Constrained_triangulation_plus_2`, reduced to what the triangulators need.
*/
public class _ConstrainedTriangulationPlus2 extends _ConstrainedMesh {
    /**
    Constrained edge, regardless of its orientation. There is at most one
    vertex at each position.
    */
    private static class Subconstraint implements Comparable<Subconstraint> {
        private final Vector2Dd first;
        private final Vector2Dd second;

        Subconstraint(Vector2Dd p, Vector2Dd q) {
            first = _PlanarPredicates.compareXY(p, q) < 0 ? p : q;
            second = _PlanarPredicates.compareXY(p, q) < 0 ? q : p;
        }

        @Override
        public int compareTo(Subconstraint other) {
            int order = _PlanarPredicates.compareXY(first, other.first);
            return order != 0 ? order : _PlanarPredicates.compareXY(second, other.second);
        }
    }

    // Number of constraints that cover each subconstraint.
    private final TreeMap<Subconstraint, Integer> multiplicities;

    // Lowest segment that covers each subconstraint, if one does.
    private final TreeMap<Subconstraint, Integer> lowestSegments;

    public _ConstrainedTriangulationPlus2() {
        multiplicities = new TreeMap<>();
        lowestSegments = new TreeMap<>();
    }

    // INSERTION
    @Override
    public _DelaunayMeshVertexBase2 insert(Vector2Dd a, _DelaunayMeshFaceBase2 start) {
        LocateType[] lt = new LocateType[1];
        int[] li = new int[1];
        _DelaunayMeshFaceBase2 loc = locate(a, lt, li, start);
        return insert(a, lt[0], loc, li[0]);
    }

    @Override
    public _DelaunayMeshVertexBase2 insert(Vector2Dd a, LocateType lt, _DelaunayMeshFaceBase2 loc, int li) {
        _DelaunayMeshVertexBase2 v1 = null, v2 = null;
        boolean insertInConstrainedEdge = false;

        if (lt == LocateType.EDGE && loc.isConstrained(li)) {
            insertInConstrainedEdge = true;
            v1 = loc.vertex(ccw(li)); // endpoint of the constraint
            v2 = loc.vertex(cw(li)); // endpoint of the constraint
        }

        _DelaunayMeshVertexBase2 va = super.insert(a, lt, loc, li);
        if (insertInConstrainedEdge) {
            splitConstraint(v1, v2, va);
        }
        return va;
    }

    @Override
    public void insertConstraint(_DelaunayMeshVertexBase2 va, _DelaunayMeshVertexBase2 vb) {
        // protects against inserting a zero length constraint
        if (va == vb) {
            return;
        }
        addMultiplicity(va, vb, 1);
        insertSubconstraint(va, vb);
    }

    /** Inserts the segment [va, vb] without counting it, and remembers its index. */
    public void insertSegmentConstraint(_DelaunayMeshVertexBase2 va, _DelaunayMeshVertexBase2 vb, int segment) {
        if (va == vb) {
            return;
        }
        addSegment(va, vb, segment);
        insertSubconstraint(va, vb);
    }

    @Override
    public _DelaunayMeshVertexBase2 intersect(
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
            splitConstraint(vcc, vdd, vi);
            insertSubconstraint(vcc, vi);
            insertSubconstraint(vi, vdd);
        } else {
            insertSubconstraint(vcc, vdd);
        }
        return vi;
    }

    /** Number of constraints that cover the constrained edge [va, vb]. */
    public int numberOfEnclosingConstraints(_DelaunayMeshVertexBase2 va, _DelaunayMeshVertexBase2 vb) {
        return multiplicities.getOrDefault(new Subconstraint(va.point(), vb.point()), 0);
    }

    /** Lowest segment that covers the constrained edge [va, vb], or -1. */
    public int lowestEnclosingSegment(_DelaunayMeshVertexBase2 va, _DelaunayMeshVertexBase2 vb) {
        return lowestSegments.getOrDefault(new Subconstraint(va.point(), vb.point()), -1);
    }

    /**
    insert the subconstraint [vaa vbb]
    it will eventually be split into several subconstraints
    */
    protected void insertSubconstraint(_DelaunayMeshVertexBase2 vaa, _DelaunayMeshVertexBase2 vbb) {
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
                    splitConstraint(vaa, vbb, vi[0]);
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
                    splitConstraint(vaa, vbb, vi[0]);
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
                splitConstraint(vaa, vbb, vi[0]);
                stack.push(new _HandlePair<>(vi[0], vbb));
            }
        }
    }

    private void addMultiplicity(_DelaunayMeshVertexBase2 va, _DelaunayMeshVertexBase2 vb, int count) {
        Subconstraint subconstraint = new Subconstraint(va.point(), vb.point());
        multiplicities.put(subconstraint, multiplicities.getOrDefault(subconstraint, 0) + count);
    }

    private void addSegment(_DelaunayMeshVertexBase2 va, _DelaunayMeshVertexBase2 vb, int segment) {
        Subconstraint subconstraint = new Subconstraint(va.point(), vb.point());
        Integer lowest = lowestSegments.putIfAbsent(subconstraint, segment);
        if (lowest != null && segment < lowest) {
            lowestSegments.put(subconstraint, segment);
        }
    }

    /** Replaces the subconstraint [va, vb], if there is one, by [va, vc] and [vc, vb]. */
    private void splitConstraint(
        _DelaunayMeshVertexBase2 va, _DelaunayMeshVertexBase2 vb, _DelaunayMeshVertexBase2 vc) {
        Subconstraint whole = new Subconstraint(va.point(), vb.point());
        int segment = lowestSegments.getOrDefault(whole, -1);
        if (segment >= 0) {
            lowestSegments.remove(whole);
            addSegment(va, vc, segment);
            addSegment(vc, vb, segment);
        }
        int count = multiplicities.getOrDefault(whole, 0);
        if (count == 0) {
            return;
        }
        multiplicities.remove(whole);
        addMultiplicity(va, vc, count);
        addMultiplicity(vc, vb, count);
    }
}

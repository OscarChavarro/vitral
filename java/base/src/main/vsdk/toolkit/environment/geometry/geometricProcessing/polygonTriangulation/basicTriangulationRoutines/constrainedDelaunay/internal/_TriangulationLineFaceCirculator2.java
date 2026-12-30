// Copyright (c) 1997  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s)     : Mariette Yvinec

// References:
// [SHEW2015] Shewchuk, J. R. and Brown, B. C. "Fast Segment Insertion and
//     Incremental Construction of Constrained Delaunay Triangulations".
//     Computational Geometry 48(8), 2015, pp. 554-574.
// [DEVI2002] Devillers, O., Pion, S. and Teillaud, M. "Walking in a
//     Triangulation". International Journal of Foundations of Computer Science
//     13(2), 2002, pp. 181-199.

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay.internal;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshFaceBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshVertexBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._Sign;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._Triangulation2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._TriangulationCwCcw2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._TriangulationDsFaceCirculator2;

/**
Walk through the faces that are crossed by the ray from a vertex to a point. It is the one that
section [SHEW2015].3 uses to find the triangles that a new constraint crosses. It is the straight
walk of section [DEVI2002].3.1.

`State` says how the line enters in the face and how it leaves it, through a vertex or through
an edge. That way it also handles the degenerate cases, where the line goes through a vertex or
along an edge (section [DEVI2002].3.3).
*/
public class _TriangulationLineFaceCirculator2 extends _TriangulationCwCcw2 {
    public enum State { UNDEFINED, VERTEX_VERTEX, VERTEX_EDGE, EDGE_VERTEX, EDGE_EDGE }

    private _DelaunayMeshFaceBase2 pos;
    /// BORROW: triangulation of the caller; must outlive this object.
    private _Triangulation2 triangulationRef;
    private State state;
    private int vertexIndex;
    private Vector2Dd origin;
    private Vector2Dd target;

    /**
    Finds the first face with a turn around the vertex: it is the "rotary traversal" of section
    [SHEW2015].3, and the initialization step of section [DEVI2002].3.1.
    */
    /// BORROW: `trRef`: kept in attribute `triangulationRef` (see its owner).
    public _TriangulationLineFaceCirculator2(_DelaunayMeshVertexBase2 v, _Triangulation2 trRef, Vector2Dd dir) {
        // begin at the face incident to v, traversed by the ray from v to
        // dir
        // or null iterator
        pos = null;
        triangulationRef = trRef;
        state = State.UNDEFINED;
        origin = v.point();
        target = new Vector2Dd(dir);

        // find a finite vertex to the left of the line
        // if there is no, the line_face_circulator is null
        _TriangulationDsFaceCirculator2 fc = triangulationRef.incidentFaces(v);
        _TriangulationDsFaceCirculator2 done = new _TriangulationDsFaceCirculator2(fc);
        int ic = fc.handle().index(v);
        _DelaunayMeshVertexBase2 vt = fc.handle().vertex(cw(ic));
        while (triangulationRef.isInfinite(vt) ||
            triangulationRef.orientation(origin, target, vt.point()) != _Sign.LEFT_TURN) {
            fc.increment();
            ic = fc.handle().index(v);
            vt = fc.handle().vertex(cw(ic));
            if (fc.equals(done)) {
                triangulationRef = null;
                return;
            }
        }

        // now vt is finite and to the left of the line
        _DelaunayMeshVertexBase2 vr = fc.handle().vertex(ccw(ic));
        int pqr = _Sign.RIGHT_TURN; // warning "pqr might be used uninitialized"
        while ((!triangulationRef.isInfinite(vr)) &&
            (pqr = triangulationRef.orientation(origin, target, vr.point())) == _Sign.LEFT_TURN) {
            fc.decrement();
            ic = fc.handle().index(v);
            vr = fc.handle().vertex(ccw(ic));
        }

        // vr can be infinite or finite.
        // If finite [pqr] is COLLINEAR or RIGHT_TURN
        // reset vt and conclude.  vt is still finite and [pqt] still LEFT_TURN
        ic = fc.handle().index(v);
        vt = fc.handle().vertex(cw(ic));
        if (triangulationRef.isInfinite(vr)) {
            fc.decrement();
            ic = fc.handle().index(v);
            vr = fc.handle().vertex(ccw(ic));
            pqr = triangulationRef.orientation(origin, target, vr.point());
            switch (pqr) {
                case _Sign.RIGHT_TURN:
                case _Sign.COLLINEAR:
                    fc.increment();
                    ic = fc.handle().index(triangulationRef.infiniteVertex());
                    pos = fc.handle();
                    state = State.VERTEX_VERTEX;
                    vertexIndex = ic;
                    break;
                case _Sign.LEFT_TURN:
                    triangulationRef = null;
                    break;
            }
        } else if (pqr == _Sign.COLLINEAR) {
            pos = fc.handle();
            state = State.VERTEX_VERTEX;
            vertexIndex = ccw(ic);
        } else { // pqr==RIGHT_TURN
            pos = fc.handle();
            state = State.VERTEX_EDGE;
            vertexIndex = ic;
        }
    }

    /**
    Goes to the next face. When the line enters through an edge, the orientation of the opposite
    vertex decides through which of the other two edges, or through that vertex, it leaves. When the
    line goes through a vertex, there is a turn around it to find the next face.
    */
    public void increment() {
        if (state == State.VERTEX_VERTEX || state == State.EDGE_VERTEX) {
            int o;
            do {
                _DelaunayMeshFaceBase2 n = pos.neighbor(cw(vertexIndex));
                vertexIndex = n.index(pos);
                pos = n;
                if (pos.vertex(vertexIndex) == triangulationRef.infiniteVertex()) {
                    o = _Sign.COLLINEAR;
                    vertexIndex = cw(vertexIndex);
                    break;
                }
                o = triangulationRef.orientation(origin, target, pos.vertex(vertexIndex).point());
                vertexIndex = cw(vertexIndex);
            } while (o == _Sign.LEFT_TURN);

            if (o == _Sign.COLLINEAR) {
                state = State.VERTEX_VERTEX;
                vertexIndex = ccw(vertexIndex);
            } else {
                state = State.VERTEX_EDGE;
            }
        } else {
            _DelaunayMeshFaceBase2 n = pos.neighbor(vertexIndex);
            int ni = n.index(pos);
            pos = n;
            int o = triangulationRef.isInfinite(pos.vertex(ni)) ?
                _Sign.COLLINEAR :
                triangulationRef.orientation(origin, target, pos.vertex(ni).point());

            switch (o) {
                case _Sign.LEFT_TURN:
                    state = State.EDGE_EDGE;
                    vertexIndex = ccw(ni);
                    break;
                case _Sign.RIGHT_TURN:
                    state = State.EDGE_EDGE;
                    vertexIndex = cw(ni);
                    break;
                default:
                    state = State.EDGE_VERTEX;
                    vertexIndex = ni;
            }
        }
    }

    public _DelaunayMeshFaceBase2 handle() {
        return pos;
    }
}

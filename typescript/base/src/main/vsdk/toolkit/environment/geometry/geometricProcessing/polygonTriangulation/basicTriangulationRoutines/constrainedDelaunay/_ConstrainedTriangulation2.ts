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
// Author(s)     : Mariette Yvinec, Jean-Daniel Boissonnat

// References:
// [BOIS2002] Boissonnat, J.-D. et al. "Triangulations in CGAL". Computational
//     Geometry 22(1-3), 2002, pp. 5-19.
// [LEE1986] Lee, D. T. and Lin, A. K. "Generalized Delaunay Triangulation for
//     Planar Graphs". Discrete & Computational Geometry 1, 1986, pp. 201-217.
// [SHEW2015] Shewchuk, J. R. and Brown, B. C. "Fast Segment Insertion and
//     Incremental Construction of Constrained Delaunay Triangulations".
//     Computational Geometry 48(8), 2015, pp. 554-574.

import { ArrayDeque } from "../../../../../../../../java/util/ArrayDeque.js";
import { Vector2Dd } from "../../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import { _PlanarBox } from "../planar/_PlanarBox.js";
import { _PlanarConstructions } from "../planar/_PlanarConstructions.js";
import { _PlanarLine } from "../planar/_PlanarLine.js";
import { _PlanarPredicates } from "../planar/_PlanarPredicates.js";
import { _PlanarSegment } from "../planar/_PlanarSegment.js";
import { _HandlePair } from "../triangulationDataStructure/_HandlePair.js";
import { _TriangulationCwCcw2 } from "../triangulationDataStructure/_TriangulationCwCcw2.js";
import { _TriangulationLineFaceCirculator2 } from "./internal/_TriangulationLineFaceCirculator2.js";
import type { _DelaunayMeshFaceBase2 } from "./_DelaunayMeshFaceBase2.js";
import type { _DelaunayMeshVertexBase2 } from "./_DelaunayMeshVertexBase2.js";
import { _Sign } from "./_Sign.js";
import { _Triangulation2 } from "./_Triangulation2.js";

type Vertex = _DelaunayMeshVertexBase2;
type Face = _DelaunayMeshFaceBase2;
type Edge = _HandlePair<Face, number>;
type VertexPair = _HandlePair<Vertex, Vertex>;

const ccw = _TriangulationCwCcw2.ccw;
const cw = _TriangulationCwCcw2.cw;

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

In C++ the insertion methods are not virtual, except `virtualInsert`. So the calls that must not
arrive to the ones of the subclasses are done through the prototype of the class.
*/
export class _ConstrainedTriangulation2 extends _Triangulation2 {
    /**
    Point where the segments cross each other. It is an end of the segments when it is as close to it
    as the rounding errors. It is not in the articles, that do not allow segments that cross.

    @param pi receives the point
    */
    public static intersection(pa: Vector2Dd, pb: Vector2Dd, pc: Vector2Dd, pd: Vector2Dd, pi: Vector2Dd): boolean {
        if (!_PlanarConstructions.intersect(new _PlanarSegment(pa, pb), new _PlanarSegment(pc, pd), pi)) {
            return false;
        }
        if (
            _PlanarPredicates.compareXY(pi, pa) === 0 ||
            _PlanarPredicates.compareXY(pi, pb) === 0 ||
            _PlanarPredicates.compareXY(pi, pc) === 0 ||
            _PlanarPredicates.compareXY(pi, pd) === 0
        ) {
            return true;
        }

        const box = new _PlanarBox(pi);
        box.dilate(4);
        if (box.contains(pa)) {
            pi.set(pa);
        }
        if (box.contains(pb)) {
            pi.set(pb);
        }
        if (box.contains(pc)) {
            pi.set(pc);
        }
        if (box.contains(pd)) {
            pi.set(pd);
        }
        return true;
    }

    /** Index of the end that is the closest one to the other segment. */
    public static limitIntersection(pa: Vector2Dd, pb: Vector2Dd, pc: Vector2Dd, pd: Vector2Dd): number {
        const l1 = new _PlanarLine(pa, pb);
        const l2 = new _PlanarLine(pc, pd);
        let i = 0;
        let smallest = _PlanarConstructions.squaredDistance(pa, l2);
        const distanceB = _PlanarConstructions.squaredDistance(pb, l2);
        const distanceC = _PlanarConstructions.squaredDistance(pc, l1);
        const distanceD = _PlanarConstructions.squaredDistance(pd, l1);
        if (distanceB < smallest) {
            smallest = distanceB;
            i = 1;
        }
        if (distanceC < smallest) {
            smallest = distanceC;
            i = 2;
        }
        if (distanceD < smallest) {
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
    public insert(a: Vector2Dd, start: Face | null = null): Vertex {
        const place = new _Triangulation2.LocatePlace();
        const loc = this.locate(a, start, place);
        return _ConstrainedTriangulation2.prototype.insertInPlace.call(this, a, place, loc);
    }

    /**
    insert a point p, whose localization is known (lt, f, i)
    in addition to what is done for non constrained triangulations
    constrained edges are updated
    */
    public override insertInPlace(a: Vector2Dd, place: _Triangulation2.LocatePlace, loc: Face | null): Vertex {
        let v1: Vertex | null = null;
        let v2: Vertex | null = null;
        let insertInConstrainedEdge = false;

        const constrainedEdges: VertexPair[] = [];
        let oneDimensional = false;
        if (this.dimension() === 1) {
            oneDimensional = true;
            for (const edge of this.finiteEdges()) {
                if (this.isConstrained(edge)) {
                    constrainedEdges.push(
                        new _HandlePair(
                            edge.getFirst()!.vertex(cw(edge.getSecond()!)),
                            edge.getFirst()!.vertex(ccw(edge.getSecond()!)),
                        ),
                    );
                }
            }
        }
        if (place.getType() === _Triangulation2.LocateType.EDGE && loc!.isConstrained(place.getIndex())) {
            insertInConstrainedEdge = true;
            v1 = loc!.vertex(ccw(place.getIndex())); //endpoint of the constraint
            v2 = loc!.vertex(cw(place.getIndex())); // endpoint of the constraint
        }

        const va = super.insertInPlace(a, place, loc);

        if (oneDimensional && this.dimension() === 2) {
            for (const vp of constrainedEdges) {
                const edge = this.isEdge(vp.getFirst()!, vp.getSecond()!);
                if (edge !== null) {
                    edge.getFirst()!.setConstraint(edge.getSecond()!, true);
                    const mirrored = this.mirrorEdge(edge);
                    mirrored.getFirst()!.setConstraint(mirrored.getSecond()!, true);
                }
            }
        }

        if (insertInConstrainedEdge) {
            this.updateConstraintsIncident(va, v1!, v2!);
        } else if (place.getType() !== _Triangulation2.LocateType.VERTEX) {
            this.clearConstraintsIncident(va);
        }

        if (this.dimension() === 2) {
            this.updateConstraintsOpposite(va);
        }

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
    public insertConstraint(vaa: Vertex, vbb: Vertex): void {
        // forces the constraint [va,vb]
        // [va,vb] will eventually be split into several edges
        // if a vertex vc of t lies on segment ab
        // or if ab intersect some constrained edges
        if (vaa === vbb) {
            return;
        }
        const stack = new ArrayDeque<VertexPair>();
        stack.push(new _HandlePair(vaa, vbb));

        while (!stack.isEmpty()) {
            const constraint = stack.pop();
            vaa = constraint.getFirst()!;
            vbb = constraint.getSecond()!;

            const included = this.includesEdge(vaa, vbb);
            if (included !== null) {
                this.markConstraint(included.getSecond()!.getFirst()!, included.getSecond()!.getSecond()!);
                if (included.getFirst() !== vbb) {
                    stack.push(new _HandlePair(included.getFirst()!, vbb));
                }
                continue;
            }

            const intersectedFaces: Face[] = [];
            const conflictBoundaryAb: Edge[] = [];
            const conflictBoundaryBa: Edge[] = [];
            const reached: Vertex[] = [];
            const intersection = this.findIntersectedFaces(
                vaa,
                vbb,
                intersectedFaces,
                conflictBoundaryAb,
                conflictBoundaryBa,
                reached,
            );
            const vi = reached[0]!;
            if (intersection) {
                if (vi !== vaa && vi !== vbb) {
                    stack.push(new _HandlePair(vaa, vi));
                    stack.push(new _HandlePair(vi, vbb));
                } else {
                    stack.push(new _HandlePair(vaa, vbb));
                }
                continue;
            }

            //no intersection
            this.triangulateHole(intersectedFaces, conflictBoundaryAb, conflictBoundaryBa);

            if (vi !== vbb) {
                stack.push(new _HandlePair(vi, vbb));
            }
        }
    }

    /**
    remove a vertex and updates the constrained edges of the new faces
    precondition : there is no incident constraints, and the dimension is at most 1
    */
    public remove(v: Vertex): void {
        if (this.numberOfVertices() === 1) {
            this.removeFirst(v);
        } else if (this.numberOfVertices() === 2) {
            this.removeSecond(v);
        } else {
            this.remove1D(v);
        }
    }

    public removeConstrainedEdge(f: Face, i: number): void {
        f.setConstraint(i, false);
        if (this.dimension() === 2) {
            f.neighbor(i).setConstraint(this.mirrorIndex(f, i), false);
        }
    }

    // QUERY
    public isConstrained(e: Edge): boolean {
        return e.getFirst()!.isConstrained(e.getSecond()!);
    }

    public areThereIncidentConstraints(v: Vertex): boolean {
        const ec = this.incidentEdges(v);
        const done = ec.copy();
        if (ec.isEmpty()) {
            return false;
        }
        do {
            if (this.isConstrained(ec.get())) {
                return true;
            }
            ec.increment();
        } while (!ec.equals(done));
        return false;
    }

    /** virtual version of insert */
    protected virtualInsert(a: Vector2Dd, start: Face | null = null): Vertex {
        return _ConstrainedTriangulation2.prototype.insert.call(this, a, start);
    }

    /** virtual version of insertInPlace */
    protected virtualInsertInPlace(a: Vector2Dd, place: _Triangulation2.LocatePlace, loc: Face | null): Vertex {
        return _ConstrainedTriangulation2.prototype.insertInPlace.call(this, a, place, loc);
    }

    protected updateConstraintsIncident(va: Vertex, c1: Vertex, c2: Vertex): void {
        // update status of edges incident to a
        // after insertion in the  constrained edge c1c2
        if (this.dimension() === 0) {
            return;
        }
        if (this.dimension() === 1) {
            const ec = this.incidentEdges(va);
            const done = ec.copy();
            do {
                ec.get().getFirst()!.setConstraint(2, true);
                ec.increment();
            } while (!ec.equals(done));
        } else {
            //dimension() ==2
            const fc = this.incidentFaces(va);
            const done = fc.copy();
            do {
                const face = fc.get();
                const indf = face.index(va);
                const cwi = cw(indf);
                const ccwi = ccw(indf);
                if (face.vertex(cwi) === c1 || face.vertex(cwi) === c2) {
                    face.setConstraint(ccwi, true);
                    face.setConstraint(cwi, false);
                } else {
                    face.setConstraint(ccwi, false);
                    face.setConstraint(cwi, true);
                }
                fc.increment();
            } while (!fc.equals(done));
        }
    }

    protected clearConstraintsIncident(va: Vertex): void {
        // make the edges incident to a newly created vertex unconstrained
        const ec = this.incidentEdges(va);
        const done = ec.copy();
        if (!ec.isEmpty()) {
            do {
                const f = ec.get().getFirst()!;
                const indf = ec.get().getSecond()!;
                f.setConstraint(indf, false);
                if (this.dimension() === 2) {
                    f.neighbor(indf).setConstraint(this.mirrorIndex(f, indf), false);
                }
                ec.increment();
            } while (!ec.equals(done));
        }
    }

    protected updateConstraintsOpposite(va: Vertex): void {
        // update status of edges opposite to a
        // after insertion of a
        let f = va.face();
        const start = f;
        do {
            const indf = f.index(va);
            if (f.neighbor(indf).isConstrained(this.mirrorIndex(f, indf))) {
                f.setConstraint(indf, true);
            } else {
                f.setConstraint(indf, false);
            }
            f = f.neighbor(ccw(indf)); // turns ccw around va
        } while (f !== start);
    }

    protected updateConstraints(hole: readonly Edge[]): void {
        for (const edge of hole) {
            const f = edge.getFirst()!;
            const i = edge.getSecond()!;
            if (f.isConstrained(i)) {
                f.neighbor(i).setConstraint(this.mirrorIndex(f, i), true);
            } else {
                f.neighbor(i).setConstraint(this.mirrorIndex(f, i), false);
            }
        }
    }

    protected markConstraint(fr: Face, i: number): void {
        if (this.dimension() === 1) {
            fr.setConstraint(2, true);
        } else {
            fr.setConstraint(i, true);
            fr.neighbor(i).setConstraint(this.mirrorIndex(fr, i), true);
        }
    }

    /** Replaces a constraint by its two parts, at each side of the segment that crosses it. */
    protected intersect(f: Face, i: number, vaa: Vertex, vbb: Vertex): Vertex {
        const vcc = f.vertex(cw(i));
        const vdd = f.vertex(ccw(i));

        const pa = vaa.point();
        const pb = vbb.point();
        const pc = vcc.point();
        const pd = vdd.point();

        const vi = this.insertIntersection(f, i, vaa, vbb, vcc, vdd, pa, pb, pc, pd);

        // vi == vc or vi == vd may happen even if intersection==true
        // due to approximate construction of the intersection
        if (vi !== vcc && vi !== vdd) {
            this.insertConstraint(vcc, vi);
            this.insertConstraint(vi, vdd);
        } else {
            this.insertConstraint(vcc, vdd);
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
    protected insertIntersection(
        f: Face,
        i: number,
        vaa: Vertex,
        vbb: Vertex,
        vcc: Vertex,
        vdd: Vertex,
        pa: Vector2Dd,
        pb: Vector2Dd,
        pc: Vector2Dd,
        pd: Vector2Dd,
    ): Vertex {
        let pi = new Vector2Dd();
        const ok = _ConstrainedTriangulation2.intersection(pa, pb, pc, pd, pi);

        const intersectionNotInTheTwoTriangles = (crossing: Vector2Dd): boolean => {
            if (this.orientation(pc, pd, crossing) === _Sign.RIGHT_TURN) {
                // check if `pi` is in the triangle (pc, pd, p0)
                const p0 = f.vertex(i).point();
                if (
                    this.orientation(p0, pc, crossing) === _Sign.LEFT_TURN ||
                    this.orientation(pd, p0, crossing) === _Sign.LEFT_TURN
                ) {
                    return true;
                }
            } else {
                // orientation(pd, pc, pi) != LEFT_TURN
                const edge = this.mirrorEdge(new _HandlePair(f, i));
                // check if `pi` is in the triangle (pd, pc, p1)
                const p1 = edge.getFirst()!.vertex(edge.getSecond()!).point();
                if (
                    this.orientation(pc, p1, crossing) === _Sign.LEFT_TURN ||
                    this.orientation(p1, pd, crossing) === _Sign.LEFT_TURN
                ) {
                    return true;
                }
            }
            return false;
        };

        let vi: Vertex | null = null;
        if (!ok) {
            //intersection detected but not computed
            const intIndex = _ConstrainedTriangulation2.limitIntersection(pa, pb, pc, pd);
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
                default:
                    break;
            }
            if (vi === vaa || vi === vbb) {
                this.removeConstrainedEdge(f, i);
            }
        } else {
            //intersection computed
            if (intersectionNotInTheTwoTriangles(pi)) {
                // now compute the exact intersection point
                pi = _PlanarConstructions.closestToCrossing(new _PlanarSegment(pa, pb), new _PlanarSegment(pc, pd));
                if (intersectionNotInTheTwoTriangles(pi)) {
                    // If the most-exact intersection point is not in the union of the two
                    // triangles, then snap to `pc` or `pd`...
                    if (_PlanarPredicates.compareDistance(pi, pc, pd) < 0) {
                        vi = vcc;
                    } else {
                        vi = vdd;
                    }
                }
            }
            if (vi !== vcc && vi !== vdd) {
                this.removeConstrainedEdge(f, i);
                vi = this.virtualInsert(pi, f);
            }
        }
        return vi!;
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

    made public for Laurent  to find out deleted faces
    when inserting a constraint with most probably
    no intersection
    */
    public findIntersectedFaces(
        vaa: Vertex,
        vbb: Vertex,
        intersectedFaces: Face[],
        listAb: Edge[],
        listBa: Edge[],
        vi: Vertex[],
    ): boolean {
        // vi[0] is set to the first vertex of the triangulation on [vaa,vbb].
        // Return true if an intersection with a constrained edge is
        // encountered, false otherwise
        // When false :
        // intersectedFaces contains the list if faces intersected by [va,vi]
        // listAb and listBa represents the boundary of the union
        // of the intersected faces oriented cw
        // listAb consists of the edges from vaa to vi (i.e. on the left of a->b)
        // listBa    "         "        from vi to vaa (i.e. on the right of a->b)
        const aa = vaa.point();
        const bb = vbb.point();
        const currentFace = new _TriangulationLineFaceCirculator2(vaa, this, bb);
        let ind = currentFace.get().index(vaa);

        // to deal with the case where the first crossed edge
        // is constrained

        if (currentFace.get().isConstrained(ind)) {
            vi[0] = this.intersect(currentFace.get(), ind, vaa, vbb);
            return true;
        }

        let lf = currentFace.get().neighbor(ccw(ind));
        let rf = currentFace.get().neighbor(cw(ind));

        listAb.push(new _HandlePair(lf, lf.index(currentFace.get())));
        listBa.push(new _HandlePair(rf, rf.index(currentFace.get())));
        intersectedFaces.push(currentFace.get());

        // initcd
        let previousFace = currentFace.get();
        currentFace.increment();
        ind = currentFace.get().index(previousFace);
        let currentVertex = currentFace.get().vertex(ind);

        // loop over triangles intersected by ab
        let done = false;
        while (currentVertex !== vbb && !done) {
            const orient = this.orientation(aa, bb, currentVertex.point());
            let i1: number;
            let i2: number;
            switch (orient) {
                case _Sign.COLLINEAR:
                    done = true; // currentVertex is the new endpoint
                    break;
                case _Sign.LEFT_TURN:
                case _Sign.RIGHT_TURN:
                    if (orient === _Sign.LEFT_TURN) {
                        i1 = ccw(ind); //index of second intersected edge of currentFace
                        i2 = cw(ind); //index of non intersected edge of currentFace
                    } else {
                        i1 = cw(ind); //index of second intersected edge of currentFace
                        i2 = ccw(ind); //index of non intersected edge of currentFace
                    }
                    if (currentFace.get().isConstrained(i1)) {
                        vi[0] = this.intersect(currentFace.get(), i1, vaa, vbb);
                        return true;
                    } else {
                        lf = currentFace.get().neighbor(i2);
                        intersectedFaces.push(currentFace.get());
                        if (orient === _Sign.LEFT_TURN) {
                            listAb.push(new _HandlePair(lf, lf.index(currentFace.get())));
                        } else {
                            // orient == RIGHT_TURN
                            listBa.push(new _HandlePair(lf, lf.index(currentFace.get())));
                        }
                        previousFace = currentFace.get();
                        currentFace.increment();
                        ind = currentFace.get().index(previousFace);
                        currentVertex = currentFace.get().vertex(ind);
                    }
                    break;
                default:
                    break;
            }
        }

        // last triangle
        vi[0] = currentVertex;
        intersectedFaces.push(currentFace.get());
        lf = currentFace.get().neighbor(cw(ind));
        listAb.push(new _HandlePair(lf, lf.index(currentFace.get())));
        rf = currentFace.get().neighbor(ccw(ind));
        listBa.push(new _HandlePair(rf, rf.index(currentFace.get())));

        // from vi to vaa
        for (let first = 0, last = listBa.length - 1; first < last; ++first, --last) {
            const edge = listBa[first]!;
            listBa[first] = listBa[last]!;
            listBa[last] = edge;
        }
        return false;
    }

    /**
    Triangulates the two cavities P and P̂ at the sides of a new constraint, and then joins them
    through it, as described in section [SHEW2015].3.
    */
    protected triangulateHole(
        intersectedFaces: Face[],
        conflictBoundaryAb: Edge[],
        conflictBoundaryBa: Edge[],
        newEdges: Edge[] = [],
    ): void {
        // triangulate the hole limited by conflictBoundaryAb
        // and conflictBoundaryBa
        // insert the new edges in new-edges
        // delete the faces of intersectedFaces
        if (conflictBoundaryAb.length > 0) {
            this.triangulateHalfHole(conflictBoundaryAb, newEdges);
            this.triangulateHalfHole(conflictBoundaryBa, newEdges);

            // the two faces that share edge ab are neighbors
            // their common edge ab is a constraint
            const fl = conflictBoundaryAb[0]!.getFirst()!;
            const fr = conflictBoundaryBa[0]!.getFirst()!;
            fl.setNeighbor(2, fr);
            fr.setNeighbor(2, fl);
            fl.setConstraint(2, true);
            fr.setConstraint(2, true);

            // delete intersected faces, the last one first
            for (let k = intersectedFaces.length - 1; k >= 0; --k) {
                this.deleteFace(intersectedFaces[k]!);
            }
            intersectedFaces.length = 0;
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
    protected triangulateHalfHole(listEdges: Edge[], newEdges: Edge[]): void {
        // triangulates the  polygon whose boundary consists of listEdges
        // plus the edge ab joining the two endpoints of listEdges
        // the orientation of the polygon (as provided by listEdges) must
        // be cw
        // the edges of listEdges are assumed to be edges of a
        // triangulation that will be updated by the procedure
        // the edges that are created are put in list newEdges
        // takes linear time

        // The edges that remain are the ones from the first one to current, and the
        // ones from next to the last one.
        let current = 0;
        let next = 1;

        // first vertex of listEdges
        const va = listEdges[0]!.getFirst()!.vertex(ccw(listEdges[0]!.getSecond()!));

        do {
            let n1 = listEdges[current]!.getFirst()!;
            let ind1 = listEdges[current]!.getSecond()!;
            // in case n1 is no longer a triangle of the new triangulation
            if (n1.neighbor(ind1) !== null) {
                const n = n1.neighbor(ind1);
                //ind=mirrorIndex(n1,ind1);
                // mirrorIndex does not work in this case
                const ind = cw(n.index(n1.vertex(cw(ind1))));
                n1 = n.neighbor(ind);
                ind1 = this.mirrorIndex(n, ind);
            }
            let n2 = listEdges[next]!.getFirst()!;
            let ind2 = listEdges[next]!.getSecond()!;
            // in case n2 is no longer a triangle of the new triangulation
            if (n2.neighbor(ind2) !== null) {
                const n = n2.neighbor(ind2);
                // ind=mirrorIndex(n2,ind2);
                // mirrorIndex does not work in this case
                const ind = cw(n.index(n2.vertex(cw(ind2))));
                n2 = n.neighbor(ind);
                ind2 = this.mirrorIndex(n, ind);
            }

            const v0 = n1.vertex(ccw(ind1));
            const v1 = n1.vertex(cw(ind1));
            const v2 = n2.vertex(cw(ind2));
            const orient = this.orientation(v0.point(), v1.point(), v2.point());
            switch (orient) {
                case _Sign.RIGHT_TURN: {
                    // creates the new triangle v0v1v2
                    // updates the neighbors, the constraints
                    //and the list of new edges
                    const newlf = this.createFace(v0, v2, v1);
                    newEdges.push(new _HandlePair(newlf, 2));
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
                    listEdges[current] = new _HandlePair(newlf, 2);
                    ++next;
                    if (v0 !== va) {
                        --next;
                        listEdges[next] = listEdges[current]!;
                        --current;
                    }
                    break;
                }
                case _Sign.LEFT_TURN:
                case _Sign.COLLINEAR:
                    ++current;
                    listEdges[current] = listEdges[next]!;
                    ++next;
                    break;
                default:
                    break;
            }
        } while (next !== listEdges.length);
    }

    protected override remove1D(v: Vertex): void {
        const ec = this.incidentEdges(v);
        const done = ec.copy();
        do {
            ec.get().getFirst()!.setConstraint(2, false);
            ec.increment();
        } while (!ec.equals(done));
        super.remove1D(v);
    }

    public override starHole(p: Vector2Dd, boundary: readonly Edge[], reusable: readonly Face[]): Vertex {
        const v = super.starHole(p, boundary, reusable);
        // restore constraint status for new faces.
        const fc = this.incidentFaces(v);
        const done = fc.copy();
        do {
            const face = fc.get();
            const vindex = face.index(v);
            face.setConstraint(cw(vindex), false);
            face.setConstraint(ccw(vindex), false);
            const fh = face.neighbor(vindex);
            const ih = this.mirrorIndex(face, vindex);
            face.setConstraint(vindex, fh.isConstrained(ih));
            fc.increment();
        } while (!fc.equals(done));
        return v;
    }
}

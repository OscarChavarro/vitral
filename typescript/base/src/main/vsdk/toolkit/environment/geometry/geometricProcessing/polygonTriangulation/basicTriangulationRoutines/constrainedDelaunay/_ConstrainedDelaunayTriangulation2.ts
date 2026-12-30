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
// Author(s)     : Mariette Yvinec, Jean Daniel Boissonnat

// References:
// [BOIS2002] Boissonnat, J.-D. et al. "Triangulations in CGAL". Computational
//     Geometry 22(1-3), 2002, pp. 5-19.
// [LEE1986] Lee, D. T. and Lin, A. K. "Generalized Delaunay Triangulation for
//     Planar Graphs". Discrete & Computational Geometry 1, 1986, pp. 201-217.
// [CHEW1987] Chew, L. P. "Constrained Delaunay Triangulations". Proc. 3rd
//     Annual Symposium on Computational Geometry, ACM, 1987, pp. 215-222.
// [LAWS1977] Lawson, C. L. "Software for C1 Surface Interpolation". JPL
//     Publication 77-30, 1977. Also in Mathematical Software III, Academic
//     Press, 1977, pp. 161-194.
// [GUIB1985] Guibas, L. and Stolfi, J. "Primitives for the Manipulation of
//     General Subdivisions and the Computation of Voronoi Diagrams". ACM
//     Transactions on Graphics 4(2), 1985, pp. 74-123.
// [SHEW2002] Shewchuk, J. R. "Delaunay Refinement Algorithms for Triangular
//     Mesh Generation". Computational Geometry 22(1-3), 2002, pp. 21-74.
// [SHEW2015] Shewchuk, J. R. and Brown, B. C. "Fast Segment Insertion and
//     Incremental Construction of Constrained Delaunay Triangulations".
//     Computational Geometry 48(8), 2015, pp. 554-574.
// [DEVI1999] Devillers, O. "On Deletion in Delaunay Triangulations". Proc. 15th
//     Annual Symposium on Computational Geometry, ACM, 1999, pp. 181-188.
// [DEVI2011] Devillers, O. and Teillaud, M. "Perturbations for Delaunay and
//     weighted Delaunay 3D triangulations". Computational Geometry 44(3), 2011,
//     pp. 160-168.

import { ArrayDeque } from "../../../../../../../../java/util/ArrayDeque.js";
import { TreeSet } from "../../../../../../../../java/util/TreeSet.js";
import { Vector2Dd } from "../../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import { _DelaunayHoleFiller } from "../holeFilling/_DelaunayHoleFiller.js";
import { _PlanarPredicates } from "../planar/_PlanarPredicates.js";
import { _HandlePair } from "../triangulationDataStructure/_HandlePair.js";
import { _TriangulationCwCcw2 } from "../triangulationDataStructure/_TriangulationCwCcw2.js";
import { _ConstrainedTriangulation2 } from "./_ConstrainedTriangulation2.js";
import type { _DelaunayMeshFaceBase2 } from "./_DelaunayMeshFaceBase2.js";
import type { _DelaunayMeshVertexBase2 } from "./_DelaunayMeshVertexBase2.js";
import { _Sign } from "./_Sign.js";
import { _Triangulation2 } from "./_Triangulation2.js";

type Vertex = _DelaunayMeshVertexBase2;
type Face = _DelaunayMeshFaceBase2;
type Edge = _HandlePair<Face, number>;

const ccw = _TriangulationCwCcw2.ccw;
const cw = _TriangulationCwCcw2.cw;

/**
Constrained Delaunay triangulation: it has all of the constrained edges, and it is as close as
possible to the Delaunay one. It is the generalized Delaunay triangulation GDT(G) of a planar
straight-line graph G = (V, E), that was introduced in section [LEE1986].2. Its current name is
the one of [CHEW1987], pages 215 and 216.

Correspondence with section [LEE1986].2:
- Sides, the edges of E: the constrained edges.
- Delaunay edges: all the others. They are the only ones that can be flipped.
- Definition 2, circle criterion: the circle of each triangle does not contain in its interior
  any other vertex that is visible from the three vertices of the triangle. Two vertices are
  visible from each other if the segment between them does not intersect a side at an interior
  point. It is the constrained empty circle property from section [BOIS2002].2.1, that looks from
  the inside of the triangle.
- Lemma 4: it is enough to test each edge with its two triangles. When all the edges are locally
  optimal, the triangulation is GDT(G). The sides are locally optimal by default. See
  `isFlippable`.
- Theorem 1: among all the triangulations with those sides, GDT(G) has the largest sorted vector
  of the smallest angles of its triangles. In particular, its smallest angle is the largest one
  possible.
- Corollary 1: it is unique if there are not four cocircular vertices. Otherwise, the ties are
  broken as described below.

The algorithms of sections [LEE1986].3 and [LEE1986].4, that use the visibility graph and divide
and conquer, are not the ones used here.

It is built incrementally, and there are two ways to restore its property after an insertion.
Both of them are adapted to the constraints as described in section [SHEW2002].3.1, "simply by
never flipping or removing any subsegment":
- With flips. `insert` uses the ones of section [GUIB1985].10.1 around the new vertex, and
  `triangulateHole` uses the local optimization procedure of section [LAWS1977].3.1.5 on the
  triangles at the sides of a new constraint.
- With the Bowyer-Watson algorithm. `getConflictsAndBoundary` finds the triangles to be
  removed, and `starHole` joins the boundary of the hole with the new vertex. It is the one used
  by the Delaunay refinement, that needs to know those triangles before the insertion.

The deletions follow sections [DEVI1999].2 and [DEVI1999].4.1 (see `remove2D`).

The ties between cocircular points are broken with the symbolic perturbation of section
[DEVI2011].3.2 (see `_Triangulation2.sideOfOrientedCircle`).
*/
export class _ConstrainedDelaunayTriangulation2 extends _ConstrainedTriangulation2 {
    // FLIPS

    /**
    Decision of the local optimization procedure of section [LAWS1977].3.1.5, with the circle
    criterion of section [LAWS1977].3.1.2: the edge is flipped when the vertex at one of its sides is
    inside of the circle of the triangle at the other one. It is the InCircle test of section
    [GUIB1985].8, with the determinant of its lemma 8.1.

    As section [LAWS1977].3.1.5 explains, with that circle it is not necessary to test that the
    quadrilateral is convex. The constrained edges are never flipped: they are locally optimal by
    default (section [LEE1986].2, and also section [SHEW2002].3.1).

    From lemma 2 of section [LEE1986].2, the flip increases the smallest angle of the two triangles,
    so the circle criterion and the one of the maximum smallest angle are equivalent.
    */
    public isFlippable(f: Face, i: number, perturb = true): boolean {
        // determines if edge (f,i) can be flipped
        const ni = f.neighbor(i);
        if (this.isInfinite(f) || this.isInfinite(ni)) {
            return false;
        }
        if (f.isConstrained(i)) {
            return false;
        }
        return this.sideOfOrientedCircle(ni, f.vertex(i).point(), perturb) === _Sign.ON_POSITIVE_SIDE;
    }

    /**
    Replaces an edge by the other diagonal of its quadrilateral (figure [GUIB1985].26), and keeps the
    constraints of the four edges around it.
    */
    public flip(f: Face, i: number): void {
        const g = f.neighbor(i);
        const j = this.mirrorIndex(f, i);

        // save wings neighbors to be able to restore constraint status
        const f1 = f.neighbor(cw(i));
        const i1 = this.mirrorIndex(f, cw(i));
        const f2 = f.neighbor(ccw(i));
        const i2 = this.mirrorIndex(f, ccw(i));
        const f3 = g.neighbor(cw(j));
        const i3 = this.mirrorIndex(g, cw(j));
        const f4 = g.neighbor(ccw(j));
        const i4 = this.mirrorIndex(g, ccw(j));

        // The following precondition prevents the test suit
        // of triangulation to work on constrained Delaunay triangulation
        this.dataStructure.flip(f, i);

        // restore constraint status
        f.setConstraint(f.index(g), false);
        g.setConstraint(g.index(f), false);
        f1.neighbor(i1).setConstraint(this.mirrorIndex(f1, i1), f1.isConstrained(i1));
        f2.neighbor(i2).setConstraint(this.mirrorIndex(f2, i2), f2.isConstrained(i2));
        f3.neighbor(i3).setConstraint(this.mirrorIndex(f3, i3), f3.isConstrained(i3));
        f4.neighbor(i4).setConstraint(this.mirrorIndex(f4, i4), f4.isConstrained(i4));
    }

    /**
    Restores the Delaunay property after the insertion of a vertex, following the incremental
    algorithm of section [GUIB1985].10.1. The edges that are opposite to the new vertex X = `va` are
    the "suspect" ones. Each of them is tested, and when one is flipped, the two edges behind it
    become suspect (figure [GUIB1985].26). Once there are no suspect edges left, all the edges pass
    the circle test (lemma 10.4 of section [GUIB1985].10.1).

    It is equivalent to the loop of the procedure InsertSite of section [GUIB1985].10.2, with
    recursion instead of a traversal of the chain of suspect edges. Section [LEE1986].2 describes the
    same process with the local optimization procedure: it is repeated on the new quadrilaterals
    until all the edges are locally optimal.
    */
    public flipAround(va: Vertex): void {
        // makes the triangles incident to vertex va Delaunay using flips
        if (this.dimension() <= 1) {
            return;
        }
        let f = va.face();
        const start = f;
        let next: Face;
        do {
            const i = f.index(va); // FRAGILE : DIM 1
            next = f.neighbor(ccw(i)); // turns ccw around a
            this.flipSuspectEdge(f, i);
            f = next;
        } while (next !== start);
    }

    /** The same as `flipSuspectEdge`, with a stack of suspect edges for the deep recursions. */
    public flipSuspectEdgesWithStack(f: Face, i: number): void {
        const edges = new ArrayDeque<Edge>();
        const vp = f.vertex(i);
        edges.push(new _HandlePair(f, i));

        while (!edges.isEmpty()) {
            const e = edges.peekFirst()!;
            f = e.getFirst()!;
            i = e.getSecond()!;

            const ni = f.neighbor(i);
            this.flip(f, i);
            if (!this.isFlippable(f, i)) {
                edges.pop();
            }

            i = ni.index(vp);
            if (this.isFlippable(ni, i)) {
                edges.push(new _HandlePair(ni, i));
            }
        }
    }

    /**
    Tests a suspect edge of section [GUIB1985].10.1. The edge is the one opposite to the new vertex
    in the face f. After a flip, the two recursive calls are the edges that become suspect.
    */
    public flipSuspectEdge(f: Face, i: number, depth = 0): void {
        if (!this.isFlippable(f, i)) {
            return;
        }
        const maxDepth = 100;
        if (depth === maxDepth) {
            this.flipSuspectEdgesWithStack(f, i);
            return;
        }

        const ni = f.neighbor(i);
        this.flip(f, i); // flip for constrained triangulations
        this.flipSuspectEdge(f, i, depth + 1);
        i = ni.index(f.vertex(i));
        this.flipSuspectEdge(ni, i, depth + 1);
    }

    /**
    Whether a face has to be removed when p is inserted. For the infinite faces, it is the version
    for two dimensions of section [DEVI2011].4.2: the open half-plane outside of the edge of the
    convex hull, and also the points on that edge, without its ends.
    */
    public testConflict(p: Vector2Dd, fh: Face): boolean {
        // true if point P lies inside the circle circumscribing face fh

        // return true  if P is inside the circumcircle of fh
        // if fh is infinite, return true when p is in the positive
        // halfspace or on the boundary and in the  finite edge of fh
        const os = this.sideOfOrientedCircle(fh, p, true);
        if (os === _Sign.ON_POSITIVE_SIDE) {
            return true;
        }

        if (os === _Sign.ON_ORIENTED_BOUNDARY && this.isInfinite(fh)) {
            const i = fh.index(this.infiniteVertex());
            return this.collinearBetween(fh.vertex(cw(i)).point(), p, fh.vertex(ccw(i)).point());
        }

        return false;
    }

    // INSERTION-REMOVAL

    /**
    inserts a in the triangulation
    constrained edges are updated
    Delaunay property is restored
    */
    public override insert(a: Vector2Dd, start: Face | null = null): Vertex {
        const va = super.insert(a, start);
        this.flipAround(va);
        return va;
    }

    /**
    insert a point p, whose localization is known (lt, f, i)
    constrained edges are updated
    Delaunay property is restored
    */
    public override insertInPlace(a: Vector2Dd, place: _Triangulation2.LocatePlace, loc: Face | null): Vertex {
        const va = super.insertInPlace(a, place, loc);
        this.flipAround(va);
        return va;
    }

    /**
    remove a vertex and updates the constrained edges of the new faces
    precondition : there is no incident constraints
    */
    public override remove(v: Vertex): void {
        if (this.dimension() <= 1) {
            super.remove(v);
        } else {
            this.remove2D(v);
        }
    }

    public override insertConstraint(va: Vertex, vb: Vertex): void {
        super.insertConstraint(va, vb);
    }

    /** virtual version of the insertion */
    protected override virtualInsert(a: Vector2Dd, start: Face | null = null): Vertex {
        return _ConstrainedDelaunayTriangulation2.prototype.insert.call(this, a, start);
    }

    /** virtual version of insertInPlace */
    protected override virtualInsertInPlace(
        a: Vector2Dd,
        place: _Triangulation2.LocatePlace,
        loc: Face | null,
    ): Vertex {
        return _ConstrainedDelaunayTriangulation2.prototype.insertInPlace.call(this, a, place, loc);
    }

    /**
    Deletion of a vertex without incident constraints, as described in section [DEVI1999].2: the
    triangles incident to it are removed, and the hole is triangulated with the method of section
    [DEVI1999].4.1 (see `_DelaunayHoleFiller`). The article only considers triangulations without
    constraints. Here they can only be in the boundary of the hole, and they are copied to the new
    faces from the ones outside of it.
    */
    protected remove2D(v: Vertex): void {
        if (this.testDimDown(v)) {
            this.dataStructure.removeDimDown(v);
        } else {
            const hole: Edge[] = [];
            const holeFiller = new _DelaunayHoleFiller(this);
            holeFiller.makeHole(v, hole);
            holeFiller.fillHole(hole);
            this.updateConstraints(hole);
            this.deleteVertex(v);
        }
    }

    /**
    Adds to the one of `_ConstrainedTriangulation2` the flips that make Delaunay the two cavities at
    the sides of a new constraint. All the other triangles remain constrained Delaunay (section
    [SHEW2015].3), so only the new edges have to be tested. The cavities may begin with any
    triangulation, because the flips end in the Delaunay one (lemmas 3 and 4 of section [LEE1986].2).
    */
    protected override triangulateHole(
        intersectedFaces: Face[],
        conflictBoundaryAb: Edge[],
        conflictBoundaryBa: Edge[],
    ): void {
        const newEdges: Edge[] = [];
        super.triangulateHole(intersectedFaces, conflictBoundaryAb, conflictBoundaryBa, newEdges);
        this.optimizeLocally(newEdges);
    }

    // MESHING
    // suppressed meshing functions from here

    /**
    First part of the Bowyer-Watson algorithm for constrained triangulations, from section
    [SHEW2002].3.1. Adds to `faces` the ones in conflict with p, and to `boundary` the edges of the
    boundary of the hole that they form, seen from the outside. `starHole` is the second part.
    */
    public getConflictsAndBoundary(p: Vector2Dd, faces: Face[], boundary: Edge[], start: Face | null = null): void {
        const place = new _Triangulation2.LocatePlace();
        const fh = this.locate(p, start, place);
        switch (place.getType()) {
            case _Triangulation2.LocateType.OUTSIDE_AFFINE_HULL:
            case _Triangulation2.LocateType.VERTEX:
                return;
            case _Triangulation2.LocateType.FACE:
            case _Triangulation2.LocateType.EDGE:
            case _Triangulation2.LocateType.OUTSIDE_CONVEX_HULL:
                faces.push(fh!);
                this.propagateConflicts(p, fh!, 0, faces, boundary);
                this.propagateConflicts(p, fh!, 1, faces, boundary);
                this.propagateConflicts(p, fh!, 2, faces, boundary);
        }
    }

    // made  public for the need of mesh2
    // but not documented

    /** The same as `propagateConflicts`, with a stack for the deep recursions. */
    public nonRecursivePropagateConflicts(
        p: Vector2Dd,
        face: Face,
        index: number,
        faces: Face[],
        boundary: Edge[],
    ): void {
        const stack = new ArrayDeque<Edge>();
        stack.push(new _HandlePair(face, index));
        while (!stack.isEmpty()) {
            const edge = stack.pop();
            const fh = edge.getFirst()!;
            const i = edge.getSecond()!;
            const fn = fh.neighbor(i);
            if (fh.isConstrained(i) || !this.testConflict(p, fn)) {
                boundary.push(new _HandlePair(fn, fn.index(fh)));
            } else {
                faces.push(fn);
                const j = fn.index(fh);
                stack.push(new _HandlePair(fn, cw(j)));
                stack.push(new _HandlePair(fn, ccw(j)));
            }
        }
    }

    /**
    Continues the search of the triangles whose circle contains the point through the edge (fh,i).
    It does not cross the constrained edges: "a new vertex cannot cause a triangle to be deleted if
    a subsegment occludes the visibility between the vertex and the triangle" (section
    [SHEW2002].3.1).
    */
    public propagateConflicts(p: Vector2Dd, fh: Face, i: number, faces: Face[], boundary: Edge[], depth = 0): void {
        if (depth === 100) {
            this.nonRecursivePropagateConflicts(p, fh, i, faces, boundary);
            return;
        }
        const fn = fh.neighbor(i);

        if (fh.isConstrained(i) || !this.testConflict(p, fn)) {
            boundary.push(new _HandlePair(fn, fn.index(fh)));
        } else {
            faces.push(fn);
            const j = fn.index(fh);
            this.propagateConflicts(p, fn, ccw(j), faces, boundary, depth + 1);
            this.propagateConflicts(p, fn, cw(j), faces, boundary, depth + 1);
        }
    }

    /** The edge as seen from one of its two faces, always the same one. */
    private canonicalEdge(f: Face, i: number): _ConstrainedDelaunayTriangulation2.PositionedEdge {
        const e = new _ConstrainedDelaunayTriangulation2.PositionedEdge(new _HandlePair(f, i));
        const mirrored = new _ConstrainedDelaunayTriangulation2.PositionedEdge(
            new _HandlePair(f.neighbor(i), this.mirrorIndex(f, i)),
        );
        return e.compareTo(mirrored) < 0 ? e : mirrored;
    }

    /**
    Makes the triangulation Delaunay by flipping edges until all of them are locally optimal, as
    described in section [LAWS1977].3.2.1. Each flip ("swap" in the article) advances in a linear
    order of the triangulations, and they are a finite number, so the process ends (theorem
    [LAWS1977].3.2.1.1). Then no circle encloses a point of the set (theorem [LAWS1977].3.2.1.2).

    Section [LEE1986].2 proves that the same procedure is valid for constrained triangulations,
    where the sides are never flipped. Lemma 3 is the one of the linear order, whose vectors have
    the smallest angle of each triangle. From lemma 4, at the end no circle encloses a visible
    point.

    `edgeSet` has the edges that are not locally optimal. A flip may only change the status of the
    four edges of the quadrilateral around it.
    */
    public optimizeLocally(edges: readonly Edge[]): void {
        // makes the triangulation Delaunay by flipping
        // List edges contains an initial list of edges to be flipped
        // Precondition : the output triangulation is Delaunay if the list
        // edges contains all edges of the input triangulation that need to be
        // flipped (plus possibly others)
        const edgeSet = new TreeSet<_ConstrainedDelaunayTriangulation2.PositionedEdge>();

        // initialization of the set of edges to be flip
        for (const edge of edges) {
            if (this.isFlippable(edge.getFirst()!, edge.getSecond()!)) {
                edgeSet.add(this.canonicalEdge(edge.getFirst()!, edge.getSecond()!));
            }
        }

        // flip edges and updates the set of edges to be flipped
        while (!edgeSet.isEmpty()) {
            const f = edgeSet.first().getEdge().getFirst()!;
            const indf = edgeSet.first().getEdge().getSecond()!;

            // erase from edgeSet the 4 edges of the wing of the edge to be
            // flipped (the first one), i.e. the edges of the faces f and
            // f->neighbor(indf) that are distinct from the edge to be flipped

            const ni = f.neighbor(indf);
            const indn = this.mirrorIndex(f, indf);
            edgeSet.remove(new _ConstrainedDelaunayTriangulation2.PositionedEdge(new _HandlePair(f, indf)));
            let e: Edge[] = [
                new _HandlePair(f, cw(indf)),
                new _HandlePair(f, ccw(indf)),
                new _HandlePair(ni, cw(indn)),
                new _HandlePair(ni, ccw(indn)),
            ];

            for (let i = 0; i < 4; i++) {
                edgeSet.remove(this.canonicalEdge(e[i]!.getFirst()!, e[i]!.getSecond()!));
            }

            // here is the flip
            this.flip(f, indf);

            //insert in edgeSet the 4 edges of the wing of the edge that
            //have been flipped
            e = [
                new _HandlePair(f, indf),
                new _HandlePair(f, cw(indf)),
                new _HandlePair(ni, indn),
                new _HandlePair(ni, cw(indn)),
            ];

            for (let i = 0; i < 4; i++) {
                if (this.isFlippable(e[i]!.getFirst()!, e[i]!.getSecond()!)) {
                    edgeSet.add(this.canonicalEdge(e[i]!.getFirst()!, e[i]!.getSecond()!));
                }
            }
        }
    }
}

export namespace _ConstrainedDelaunayTriangulation2 {
    /**
    Edge with the positions of its ends when it was created, that give its place among the edges to
    be flipped. The order is an implementation detail: section [LAWS1977].3.2.1 ends with any.
    */
    export class PositionedEdge {
        private readonly edge: Edge;
        private readonly first: Vector2Dd;
        private readonly second: Vector2Dd;

        public constructor(e: Edge) {
            this.edge = e;
            this.first = new Vector2Dd(e.getFirst()!.vertex(ccw(e.getSecond()!)).point());
            this.second = new Vector2Dd(e.getFirst()!.vertex(cw(e.getSecond()!)).point());
        }

        public getEdge(): Edge {
            return this.edge;
        }

        public compareTo(other: PositionedEdge): number {
            const order = _PlanarPredicates.compareXY(this.first, other.first);
            return order !== 0 ? order : _PlanarPredicates.compareXY(this.second, other.second);
        }
    }
}

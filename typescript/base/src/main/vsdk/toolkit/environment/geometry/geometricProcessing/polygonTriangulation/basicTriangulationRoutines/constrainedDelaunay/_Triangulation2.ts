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
// [BOIS2002] Boissonnat, J.-D. et al. "Triangulations in CGAL". Computational
//     Geometry 22(1-3), 2002, pp. 5-19.
// [DEVI2011] Devillers, O. and Teillaud, M. "Perturbations for Delaunay and
//     weighted Delaunay 3D triangulations". Computational Geometry 44(3), 2011,
//     pp. 160-168.

import { Vector2Dd } from "../../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import { _PlanarConstructions } from "../planar/_PlanarConstructions.js";
import { _PlanarPredicates } from "../planar/_PlanarPredicates.js";
import { _PlanarSegment } from "../planar/_PlanarSegment.js";
import { _PlanarTriangle } from "../planar/_PlanarTriangle.js";
import { _PointLocator } from "../pointLocation/_PointLocator.js";
import type { _CompactContainerIterator } from "../triangulationDataStructure/_CompactContainerIterator.js";
import { _FilterIterator } from "../triangulationDataStructure/_FilterIterator.js";
import { _HandlePair } from "../triangulationDataStructure/_HandlePair.js";
import { _IteratorRange } from "../triangulationDataStructure/_IteratorRange.js";
import { _TriangulationCwCcw2 } from "../triangulationDataStructure/_TriangulationCwCcw2.js";
import { _TriangulationDataStructure2 } from "../triangulationDataStructure/_TriangulationDataStructure2.js";
import type { _TriangulationDsEdgeCirculator2 } from "../triangulationDataStructure/_TriangulationDsEdgeCirculator2.js";
import type { _TriangulationDsEdgeIterator2 } from "../triangulationDataStructure/_TriangulationDsEdgeIterator2.js";
import type { _TriangulationDsFaceCirculator2 } from "../triangulationDataStructure/_TriangulationDsFaceCirculator2.js";
import { _DelaunayMeshFaceBase2 } from "./_DelaunayMeshFaceBase2.js";
import type { _DelaunayMeshVertexBase2 } from "./_DelaunayMeshVertexBase2.js";
import { _Sign } from "./_Sign.js";

type Vertex = _DelaunayMeshVertexBase2;
type Face = _DelaunayMeshFaceBase2;
type Edge = _HandlePair<Face, number>;

const ccw = _TriangulationCwCcw2.ccw;
const cw = _TriangulationCwCcw2.cw;

/**
Triangulation of a set of points: basic triangulation of section [BOIS2002].2.1. The faces cover
the convex hull of the points.

The outside is also covered by faces: each one joins an edge of the convex hull with the infinite
vertex, that does not have a position (section [BOIS2002].3). That way each edge has two faces,
and the combinatorial part is always a triangulated sphere. See figure [BOIS2002].1.

From the three layers of section [BOIS2002].4.2, this class is the top one: it adds the geometry
to the combinatorial part, `_TriangulationDataStructure2`, that does not know the positions of its
vertices. The geometric traits of CGAL, that are the other parameter of the original class, have
been replaced by `_PlanarPredicates` and `_PlanarConstructions`.

The algorithms that only use a triangulation are in their own classes: `_PointLocator` for the
point location, and `_DelaunayHoleFiller` for the deletion of vertices. The test that the
Delaunay subclasses share, `sideOfOrientedCircle`, is in this one.
*/
export class _Triangulation2 extends _TriangulationCwCcw2 {
    protected readonly dataStructure: _TriangulationDataStructure2 = new _TriangulationDataStructure2();
    protected readonly infiniteVertexHandle: Vertex;

    // CONSTRUCTORS
    public constructor() {
        super();
        this.infiniteVertexHandle = this.dataStructure.insertFirst();
    }

    //ACCESS FUNCTION
    public tds(): _TriangulationDataStructure2 {
        return this.dataStructure;
    }

    public dimension(): number {
        return this.dataStructure.dimension();
    }

    public numberOfVertices(): number {
        return this.dataStructure.numberOfVertices() - 1;
    }

    public infiniteVertex(): Vertex {
        return this.infiniteVertexHandle;
    }

    public finiteVertex(): Vertex {
        return this.finiteVerticesBegin().get();
    }

    public infiniteFace(): Face {
        return this.infiniteVertex().face();
    }

    public infiniteTester(): _Triangulation2.InfiniteTester {
        return new _Triangulation2.InfiniteTester(this);
    }

    // TEST INFINITE FEATURES AND OTHER FEATURES
    public isInfinite(f: Face): boolean;
    public isInfinite(v: Vertex): boolean;
    public isInfinite(f: Face, i: number): boolean;
    public isInfinite(e: Edge): boolean;
    public isInfinite(element: Face | Vertex | Edge, i?: number): boolean;
    public isInfinite(element: Face | Vertex | Edge, i?: number): boolean {
        if (element instanceof _DelaunayMeshFaceBase2) {
            if (i === undefined) {
                return element.hasVertex(this.infiniteVertexHandle);
            }
            return this.isInfinite(element.vertex(ccw(i))) || this.isInfinite(element.vertex(cw(i)));
        }
        if (element instanceof _HandlePair) {
            return this.isInfinite(element.getFirst()!, element.getSecond()!);
        }
        return element === this.infiniteVertexHandle;
    }

    public isEdge(va: Vertex, vb: Vertex): Edge | null {
        return this.dataStructure.isEdge(va, vb);
    }

    /**
    if the line segment ab contains an edge e of t incident to a,
    returns the vertex of e distinct from a, and e itself, as the
    face incident to it that is on the right side of a->b.
    null otherwise
    */
    public includesEdge(va: Vertex, vb: Vertex): _HandlePair<Vertex, Edge> | null {
        const ec = this.incidentEdges(va);
        const done = ec.copy();
        if (!ec.isEmpty()) {
            do {
                //find the index of the other vertex of *ec
                const edge = ec.get();
                const indv = 3 - edge.getFirst()!.index(va) - edge.getSecond()!;
                const v = edge.getFirst()!.vertex(indv);
                if (!this.isInfinite(v)) {
                    if (v === vb) {
                        return new _HandlePair(vb, edge);
                    } else {
                        const orient = this.orientation(va.point(), vb.point(), v.point());
                        if (orient === _Sign.COLLINEAR && this.collinearBetween(va.point(), v.point(), vb.point())) {
                            return new _HandlePair(v, edge);
                        }
                    }
                }
                ec.increment();
            } while (!ec.equals(done));
        }
        return null;
    }

    // GEOMETRIC FEATURES AND CONSTRUCTION
    public segment(e: Edge): _PlanarSegment {
        return new _PlanarSegment(
            e.getFirst()!.vertex(ccw(e.getSecond()!)).point(),
            e.getFirst()!.vertex(cw(e.getSecond()!)).point(),
        );
    }

    public triangle(f: Face): _PlanarTriangle {
        return new _PlanarTriangle(f.vertex(0).point(), f.vertex(1).point(), f.vertex(2).point());
    }

    public circumcenter(f: Face): Vector2Dd {
        return _PlanarConstructions.circumcenter(f.vertex(0).point(), f.vertex(1).point(), f.vertex(2).point());
    }

    public geometry(e: Edge): _PlanarSegment;
    public geometry(f: Face): _PlanarTriangle;
    public geometry(element: Edge | Face): _PlanarSegment | _PlanarTriangle {
        return element instanceof _HandlePair ? this.segment(element) : this.triangle(element);
    }

    //MOVE - INSERTION - DELETION - Flip

    public insertFirst(p: Vector2Dd): Vertex {
        const v = this.dataStructure.insertSecond();
        v.setPoint(p);
        return v;
    }

    public insertSecond(p: Vector2Dd): Vertex {
        const v = this.dataStructure.insertDimUp(this.infiniteVertex(), true);
        v.setPoint(p);
        return v;
    }

    /** Second case of `insert`: the two faces of the edge are split in two. */
    public insertInEdge(p: Vector2Dd, f: Face, i: number): Vertex {
        const v = this.dataStructure.insertInEdge(f, i);
        v.setPoint(p);
        return v;
    }

    /** First case of `insert`: the face is split in three. */
    public insertInFace(p: Vector2Dd, f: Face): Vertex {
        const v = this.dataStructure.insertInFace(f);
        v.setPoint(p);
        return v;
    }

    /** Third case of `insert`. The face is the infinite one that contains the point. */
    public insertOutsideConvexHull(p: Vector2Dd, f: Face): Vertex {
        let v: Vertex;
        if (this.dimension() === 1) {
            v = this.insertOutsideConvexHull1(p, f);
        } else {
            v = this.insertOutsideConvexHull2(p, f);
        }

        v.setPoint(p);
        return v;
    }

    private insertOutsideConvexHull1(p: Vector2Dd, f: Face): Vertex {
        const v = this.dataStructure.insertInEdge(f, 2);
        v.setPoint(p);
        return v;
    }

    /**
    Links a point to the edges of the convex hull that it sees, as described in section
    [BOIS2002].2.1 for the points outside of the hull. `ccwlist` and `cwlist` are the infinite faces
    of those edges, at each side of `f`. The point is inserted in `f`, and then each one of the
    others is joined to it with a flip.
    */
    private insertOutsideConvexHull2(p: Vector2Dd, f: Face): Vertex {
        let li: number;

        const ccwlist: Face[] = [];
        const cwlist: Face[] = [];

        let fc = this.incidentFaces(this.infiniteVertex(), f);
        let done = false;
        while (!done) {
            fc.decrement();
            li = fc.get().index(this.infiniteVertex());
            const q = fc.get().vertex(ccw(li)).point();
            const r = fc.get().vertex(cw(li)).point();
            if (this.orientation(p, q, r) === _Sign.LEFT_TURN) {
                ccwlist.push(fc.get());
            } else {
                done = true;
            }
        }

        fc = this.incidentFaces(this.infiniteVertex(), f);
        done = false;
        while (!done) {
            fc.increment();
            li = fc.get().index(this.infiniteVertex());
            const q = fc.get().vertex(ccw(li)).point();
            const r = fc.get().vertex(cw(li)).point();
            if (this.orientation(p, q, r) === _Sign.LEFT_TURN) {
                cwlist.push(fc.get());
            } else {
                done = true;
            }
        }

        const v = this.dataStructure.insertInFace(f);
        v.setPoint(p);

        for (const fh of ccwlist) {
            li = ccw(fh.index(this.infiniteVertex()));
            this.dataStructure.flip(fh, li);
        }

        for (const fh of cwlist) {
            li = cw(fh.index(this.infiniteVertex()));
            this.dataStructure.flip(fh, li);
        }

        //reset infiniteVertex()->face();
        fc = this.incidentFaces(v);
        while (!this.isInfinite(fc.get())) {
            fc.increment();
        }
        this.infiniteVertex().setFace(fc.get());

        return v;
    }

    /**
    The point increases the dimension of the triangulation, that also exists for points that are
    collinear (section [BOIS2002].3).
    */
    public insertOutsideAffineHull(p: Vector2Dd): Vertex {
        let conform = false;
        if (this.dimension() === 1) {
            const f = this.finiteEdgesBegin().get().getFirst()!;
            const orient = this.orientation(f.vertex(0).point(), f.vertex(1).point(), p);
            conform = orient === _Sign.COUNTERCLOCKWISE;
        }
        const v = this.dataStructure.insertDimUp(this.infiniteVertex(), conform);
        v.setPoint(p);
        return v;
    }

    /**
    Insertion of a point, with the cases of section [BOIS2002].2.1: it is in a face, that is split in
    three; it is on an edge, whose two faces are split in two; or it is outside of the convex hull,
    and then it is linked to the edges that it sees. The result is any triangulation: the subclasses
    restore their properties after it.
    */
    public insertInPlace(p: Vector2Dd, place: _Triangulation2.LocatePlace, loc: Face | null): Vertex {
        // insert a point p, whose localization is known (lt, f, i)
        if (this.numberOfVertices() === 0) {
            return this.insertFirst(p);
        }

        if (this.numberOfVertices() === 1) {
            if (place.getType() === _Triangulation2.LocateType.VERTEX) {
                return this.finiteVertex();
            } else {
                return this.insertSecond(p);
            }
        }

        switch (place.getType()) {
            case _Triangulation2.LocateType.FACE:
                return this.insertInFace(p, loc!);
            case _Triangulation2.LocateType.EDGE:
                return this.insertInEdge(p, loc!, place.getIndex());
            case _Triangulation2.LocateType.OUTSIDE_CONVEX_HULL:
                return this.insertOutsideConvexHull(p, loc!);
            case _Triangulation2.LocateType.OUTSIDE_AFFINE_HULL:
                return this.insertOutsideAffineHull(p);
            case _Triangulation2.LocateType.VERTEX:
                return loc!.vertex(place.getIndex());
        }
    }

    public removeFirst(v: Vertex): void {
        this.dataStructure.removeSecond(v);
    }

    public removeSecond(v: Vertex): void {
        this.dataStructure.removeDimDown(v);
    }

    // POINT LOCATION

    /** Face of p, and place of p in it (see `_PointLocator`). The search begins at `start`. */
    public locate(
        p: Vector2Dd,
        start: Face | null = null,
        place: _Triangulation2.LocatePlace = new _Triangulation2.LocatePlace(),
    ): Face | null {
        return new _PointLocator(this).locate(p, place, start);
    }

    //TRAVERSING : ITERATORS AND CIRCULATORS
    public finiteFacesBegin(): _FilterIterator<Face> {
        if (this.dimension() < 2) {
            return this.finiteFacesEnd();
        }
        return new _FilterIterator<Face>(this.allFacesEnd(), this.infiniteTester(), this.allFacesBegin());
    }

    public finiteFacesEnd(): _FilterIterator<Face> {
        return new _FilterIterator<Face>(this.allFacesEnd(), this.infiniteTester());
    }

    public finiteFaceHandles(): _IteratorRange<Face> {
        return new _IteratorRange(this.finiteFacesBegin(), this.finiteFacesEnd());
    }

    public finiteVerticesBegin(): _FilterIterator<Vertex> {
        if (this.numberOfVertices() <= 0) {
            return this.finiteVerticesEnd();
        }
        return new _FilterIterator<Vertex>(this.allVerticesEnd(), this.infiniteTester(), this.allVerticesBegin());
    }

    public finiteVerticesEnd(): _FilterIterator<Vertex> {
        return new _FilterIterator<Vertex>(this.allVerticesEnd(), this.infiniteTester());
    }

    public finiteEdgesBegin(): _FilterIterator<Edge> {
        if (this.dimension() < 1) {
            return this.finiteEdgesEnd();
        }
        return new _FilterIterator<Edge>(this.allEdgesEnd(), this.infiniteTester(), this.allEdgesBegin());
    }

    public finiteEdgesEnd(): _FilterIterator<Edge> {
        return new _FilterIterator<Edge>(this.allEdgesEnd(), this.infiniteTester());
    }

    public finiteEdges(): _IteratorRange<Edge> {
        return new _IteratorRange(this.finiteEdgesBegin(), this.finiteEdgesEnd());
    }

    public allFacesBegin(): _CompactContainerIterator<Face> {
        return this.dataStructure.facesBegin();
    }

    public allFacesEnd(): _CompactContainerIterator<Face> {
        return this.dataStructure.facesEnd();
    }

    public allFaceHandles(): _IteratorRange<Face> {
        return this.dataStructure.faceHandles();
    }

    public allVerticesBegin(): _CompactContainerIterator<Vertex> {
        return this.dataStructure.verticesBegin();
    }

    public allVerticesEnd(): _CompactContainerIterator<Vertex> {
        return this.dataStructure.verticesEnd();
    }

    public allEdgesBegin(): _TriangulationDsEdgeIterator2 {
        return this.dataStructure.edgesBegin();
    }

    public allEdgesEnd(): _TriangulationDsEdgeIterator2 {
        return this.dataStructure.edgesEnd();
    }

    public incidentFaces(v: Vertex, f: Face | null = null): _TriangulationDsFaceCirculator2 {
        return this.dataStructure.incidentFaces(v, f);
    }

    public incidentEdges(v: Vertex, f: Face | null = null): _TriangulationDsEdgeCirculator2 {
        return this.dataStructure.incidentEdges(v, f);
    }

    public mirrorIndex(f: Face, i: number): number {
        return this.dataStructure.mirrorIndex(f, i);
    }

    public mirrorEdge(e: Edge): Edge {
        return this.dataStructure.mirrorEdge(e);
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
    public sideOfOrientedCircle(p0: Vector2Dd, p1: Vector2Dd, p2: Vector2Dd, p: Vector2Dd, perturb: boolean): number;
    /**
    The same test for the circle of a face. The circle of an infinite face is the half-plane outside
    of its edge of the convex hull: it is the version for two dimensions of the infinite cells of
    section [DEVI2011].4.2.
    */
    public sideOfOrientedCircle(f: Face, p: Vector2Dd, perturb?: boolean): number;
    public sideOfOrientedCircle(
        a: Vector2Dd | Face,
        b: Vector2Dd,
        c?: Vector2Dd | boolean,
        p?: Vector2Dd,
        perturb?: boolean,
    ): number {
        if (a instanceof _DelaunayMeshFaceBase2) {
            return this.sideOfOrientedCircleOfFace(a, b, c === true);
        }
        return this.sideOfOrientedCircleOfPoints(a, b, c as Vector2Dd, p!, perturb!);
    }

    private sideOfOrientedCircleOfPoints(
        p0: Vector2Dd,
        p1: Vector2Dd,
        p2: Vector2Dd,
        p: Vector2Dd,
        perturb: boolean,
    ): number {
        // no reason for such precondition and it invalidates fast removal in Delaunay

        const os = _PlanarPredicates.sideOfOrientedCircle(p0, p1, p2, p);

        if (os !== _Sign.ON_ORIENTED_BOUNDARY || !perturb) {
            return os;
        }

        // We are now in a degenerate case => we do a symbolic perturbation.

        // We sort the points lexicographically.
        const points: Vector2Dd[] = [p0, p1, p2, p];
        for (let i = 1; i < 4; ++i) {
            for (let j = i; j > 0 && this.compareXy(points[j]!, points[j - 1]!) === _Sign.SMALLER; --j) {
                const previous = points[j - 1]!;
                points[j - 1] = points[j]!;
                points[j] = previous;
            }
        }

        // We successively look whether the leading monomial, then 2nd monomial
        // of the determinant has non null coefficient.
        // 2 iterations are enough if p0p1p2 is positive: at most one of the
        // coefficients is null (section [DEVI2011].3.2)
        for (let i = 3; i > 0; --i) {
            if (points[i] === p) {
                return _Sign.ON_NEGATIVE_SIDE; // since p0 p1 p2 are non collinear
            }
            // and "conceptually" positively oriented
            let o: number;
            if (points[i] === p2 && (o = this.orientation(p0, p1, p)) !== _Sign.COLLINEAR) {
                return o;
            }
            if (points[i] === p1 && (o = this.orientation(p0, p, p2)) !== _Sign.COLLINEAR) {
                return o;
            }
            if (points[i] === p0 && (o = this.orientation(p, p1, p2)) !== _Sign.COLLINEAR) {
                return o;
            }
        }
        //no reason for such precondition and it invalidates fast removal in Delaunay
        return _Sign.ON_NEGATIVE_SIDE;
    }

    private sideOfOrientedCircleOfFace(f: Face, p: Vector2Dd, perturb: boolean): number {
        if (!this.isInfinite(f)) {
            return this.sideOfOrientedCircle(f.vertex(0).point(), f.vertex(1).point(), f.vertex(2).point(), p, perturb);
        }

        const i = f.index(this.infiniteVertex());
        const o = this.orientation(f.vertex(ccw(i)).point(), f.vertex(cw(i)).point(), p);
        return o === _Sign.NEGATIVE
            ? _Sign.ON_NEGATIVE_SIDE
            : o === _Sign.POSITIVE
              ? _Sign.ON_POSITIVE_SIDE
              : _Sign.ON_ORIENTED_BOUNDARY;
    }

    public collinearBetween(p: Vector2Dd, q: Vector2Dd, r: Vector2Dd): boolean {
        // return true if point q is strictly between p and r
        // p,q and r are supposed to be collinear points
        const cPr = this.compareX(p, r);
        let cPq: number;
        let cQr: number;
        if (cPr === _Sign.EQUAL) {
            cPq = this.compareY(p, q);
            cQr = this.compareY(q, r);
        } else {
            cPq = this.compareX(p, q);
            cQr = this.compareX(q, r);
        }
        return (cPq === _Sign.SMALLER && cQr === _Sign.SMALLER) || (cPq === _Sign.LARGER && cQr === _Sign.LARGER);
    }

    public compareX(p: Vector2Dd, q: Vector2Dd): number {
        return _PlanarPredicates.compareX(p, q);
    }

    public compareXy(p: Vector2Dd, q: Vector2Dd): number {
        return _PlanarPredicates.compareXY(p, q);
    }

    public compareY(p: Vector2Dd, q: Vector2Dd): number {
        return _PlanarPredicates.compareY(p, q);
    }

    public xyEqual(p: Vector2Dd, q: Vector2Dd): boolean {
        return this.compareX(p, q) === _Sign.EQUAL && this.compareY(p, q) === _Sign.EQUAL;
    }

    public orientation(p: Vector2Dd, q: Vector2Dd, r: Vector2Dd): number {
        return _PlanarPredicates.orientation(p, q, r);
    }

    protected remove1D(v: Vertex): void {
        this.dataStructure.remove1D(v);
    }

    protected testDimDown(v: Vertex): boolean {
        //test the dimensionality of the resulting triangulation
        //upon removing of vertex v
        //it goes down to 1 iff
        // 1) any finite face is incident to v
        // 2) all vertices are collinear
        let dim1 = true;
        const fit = this.finiteFacesBegin();
        while (dim1 && !fit.equals(this.finiteFacesEnd())) {
            dim1 = dim1 && fit.get().hasVertex(v);
            fit.increment();
        }
        const fic = this.incidentFaces(v);
        while (this.isInfinite(fic.get())) {
            fic.increment();
        }
        const done = fic.copy();
        const start = fic.get();
        let iv = start.index(v);
        const p = start.vertex(cw(iv)).point();
        const q = start.vertex(ccw(iv)).point();
        while (dim1) {
            fic.increment();
            if (fic.equals(done)) {
                break;
            }
            iv = fic.get().index(v);
            if (fic.get().vertex(ccw(iv)) !== this.infiniteVertex()) {
                dim1 = dim1 && this.orientation(p, q, fic.get().vertex(ccw(iv)).point()) === _Sign.COLLINEAR;
            }
        }
        return dim1;
    }

    public createFace(f1: Face, i1: number, f2: Face, i2: number, f3: Face, i3: number): Face;
    public createFace(f1: Face, i1: number, f2: Face, i2: number): Face;
    public createFace(f: Face, i: number, v: Vertex): Face;
    public createFace(v1: Vertex, v2: Vertex, v3: Vertex): Face;
    public createFace(
        a: Face | Vertex,
        b: number | Vertex,
        c: Face | Vertex,
        i2?: number,
        f3?: Face,
        i3?: number,
    ): Face {
        if (typeof b !== "number") {
            return this.dataStructure.createFace(a as Vertex, b, c as Vertex);
        }
        if (i2 === undefined) {
            return this.dataStructure.createFace(a as Face, b, c as Vertex);
        }
        if (f3 === undefined) {
            return this.dataStructure.createFace(a as Face, b, c as Face, i2);
        }
        return this.dataStructure.createFace(a as Face, b, c as Face, i2, f3, i3!);
    }

    public deleteFace(f: Face): void {
        this.dataStructure.deleteFace(f);
    }

    public deleteVertex(v: Vertex): void {
        this.dataStructure.deleteVertex(v);
    }

    public starHole(p: Vector2Dd, boundary: readonly Edge[], reusable: readonly Face[]): Vertex {
        const v = this.dataStructure.starHole(boundary, reusable);
        v.setPoint(p);
        return v;
    }
}

export namespace _Triangulation2 {
    /** This class is used to generate the finite iterators. */
    export class InfiniteTester implements _FilterIterator.Predicate<Face | Vertex | Edge> {
        /// BORROW: triangulation of the caller; must outlive this object
        private readonly triangulationRef: _Triangulation2;

        /// BORROW: `trRef`: kept in attribute `triangulationRef`
        public constructor(trRef: _Triangulation2) {
            this.triangulationRef = trRef;
        }

        public test(element: Face | Vertex | Edge): boolean {
            return this.triangulationRef.isInfinite(element);
        }
    }

    export enum LocateType {
        VERTEX = 0,
        EDGE, //1
        FACE, //2
        OUTSIDE_CONVEX_HULL, //3
        OUTSIDE_AFFINE_HULL, //4
    }

    /** Place of a point in the face that `locate` returns: the index is the one of the vertex, or of the edge. */
    export class LocatePlace {
        private type: LocateType;
        private index: number;

        public constructor(type: LocateType = LocateType.OUTSIDE_AFFINE_HULL, index = 4) {
            this.type = type;
            this.index = index;
        }

        public getType(): LocateType {
            return this.type;
        }

        public setType(value: LocateType): void {
            this.type = value;
        }

        public getIndex(): number {
            return this.index;
        }

        public setIndex(value: number): void {
            this.index = value;
        }
    }
}

// Copyright (c) 2012  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
//
// Author(s)     : Andreas Fabri, Mariette Yvinec

// References:
// [SHEW2015] Shewchuk, J. R. and Brown, B. C. "Fast Segment Insertion and
//     Incremental Construction of Constrained Delaunay Triangulations".
//     Computational Geometry 48(8), 2015, pp. 554-574.

import { ArrayDeque } from "../../../../../../../../java/util/ArrayDeque.js";
import { TreeMap } from "../../../../../../../../java/util/TreeMap.js";
import { Vector2Dd } from "../../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import { _ConstrainedMesh } from "../_ConstrainedMesh.js";
import { _PlanarPredicates } from "../planar/_PlanarPredicates.js";
import { _HandlePair } from "../triangulationDataStructure/_HandlePair.js";
import { _TriangulationCwCcw2 } from "../triangulationDataStructure/_TriangulationCwCcw2.js";
import type { _DelaunayMeshFaceBase2 } from "./_DelaunayMeshFaceBase2.js";
import type { _DelaunayMeshVertexBase2 } from "./_DelaunayMeshVertexBase2.js";
import { _Triangulation2 } from "./_Triangulation2.js";

type Vertex = _DelaunayMeshVertexBase2;
type Face = _DelaunayMeshFaceBase2;
type Edge = _HandlePair<Face, number>;
type VertexPair = _HandlePair<Vertex, Vertex>;

const ccw = _TriangulationCwCcw2.ccw;
const cw = _TriangulationCwCcw2.cw;

/**
Constrained triangulation that remembers how many of the inserted constraints cover each
constrained edge. It is not in an article. The insertion of the constraints is the one of
`_ConstrainedTriangulation2.insertConstraint`, that follows section [SHEW2015].3, and it keeps
the count when a constraint is divided.

Segments, inserted with `insertSegmentConstraint`, are not counted: each constrained edge
remembers the lowest segment that covers it, if any. It is the role of the constraint ids of
CGAL's `Constrained_triangulation_plus_2`, reduced to what the triangulators need.
*/
export class _ConstrainedTriangulationPlus2 extends _ConstrainedMesh {
    /** Number of constraints that cover each subconstraint. */
    private readonly multiplicities: TreeMap<_ConstrainedTriangulationPlus2.Subconstraint, number> = new TreeMap();

    /** Lowest segment that covers each subconstraint, if one does. */
    private readonly lowestSegments: TreeMap<_ConstrainedTriangulationPlus2.Subconstraint, number> = new TreeMap();

    // INSERTION
    public override insert(a: Vector2Dd, start: Face | null = null): Vertex {
        const place = new _Triangulation2.LocatePlace();
        const loc = this.locate(a, start, place);
        return this.insertInPlace(a, place, loc);
    }

    public override insertInPlace(a: Vector2Dd, place: _Triangulation2.LocatePlace, loc: Face | null): Vertex {
        let v1: Vertex | null = null;
        let v2: Vertex | null = null;
        let insertInConstrainedEdge = false;

        if (place.getType() === _Triangulation2.LocateType.EDGE && loc!.isConstrained(place.getIndex())) {
            insertInConstrainedEdge = true;
            v1 = loc!.vertex(ccw(place.getIndex())); //endpoint of the constraint
            v2 = loc!.vertex(cw(place.getIndex())); // endpoint of the constraint
        }

        const va = super.insertInPlace(a, place, loc);
        if (insertInConstrainedEdge) {
            this.splitConstraint(v1!, v2!, va);
        }
        return va;
    }

    public override insertConstraint(va: Vertex, vb: Vertex): void {
        // protects against inserting a zero length constraint
        if (va === vb) {
            return;
        }
        this.addMultiplicity(va, vb, 1);
        this.insertSubconstraint(va, vb);
    }

    /** Inserts the segment [va, vb] without counting it, and remembers its index. */
    public insertSegmentConstraint(va: Vertex, vb: Vertex, segment: number): void {
        if (va === vb) {
            return;
        }
        this.addSegment(va, vb, segment);
        this.insertSubconstraint(va, vb);
    }

    public override intersect(f: Face, i: number, vaa: Vertex, vbb: Vertex): Vertex {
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
            this.splitConstraint(vcc, vdd, vi);
            this.insertSubconstraint(vcc, vi);
            this.insertSubconstraint(vi, vdd);
        } else {
            this.insertSubconstraint(vcc, vdd);
        }
        return vi;
    }

    /** Number of constraints that cover the constrained edge [va, vb]. */
    public numberOfEnclosingConstraints(va: Vertex, vb: Vertex): number {
        return this.multiplicities.getOrDefault(
            new _ConstrainedTriangulationPlus2.Subconstraint(va.point(), vb.point()),
            0,
        );
    }

    /** Lowest segment that covers the constrained edge [va, vb], or -1. */
    public lowestEnclosingSegment(va: Vertex, vb: Vertex): number {
        return this.lowestSegments.getOrDefault(
            new _ConstrainedTriangulationPlus2.Subconstraint(va.point(), vb.point()),
            -1,
        );
    }

    protected insertSubconstraint(vaa: Vertex, vbb: Vertex): void {
        // insert the subconstraint [vaa vbb]
        // it will eventually be split into several subconstraints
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
                    this.splitConstraint(vaa, vbb, included.getFirst()!);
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
                    this.splitConstraint(vaa, vbb, vi);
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
                this.splitConstraint(vaa, vbb, vi);
                stack.push(new _HandlePair(vi, vbb));
            }
        }
    }

    private addMultiplicity(va: Vertex, vb: Vertex, count: number): void {
        const subconstraint = new _ConstrainedTriangulationPlus2.Subconstraint(va.point(), vb.point());
        this.multiplicities.put(subconstraint, this.multiplicities.getOrDefault(subconstraint, 0) + count);
    }

    private addSegment(va: Vertex, vb: Vertex, segment: number): void {
        const subconstraint = new _ConstrainedTriangulationPlus2.Subconstraint(va.point(), vb.point());
        const lowest = this.lowestSegments.putIfAbsent(subconstraint, segment) ?? segment;
        if (segment < lowest) {
            this.lowestSegments.put(subconstraint, segment);
        }
    }

    /** Replaces the subconstraint [va, vb], if there is one, by [va, vc] and [vc, vb]. */
    private splitConstraint(va: Vertex, vb: Vertex, vc: Vertex): void {
        const whole = new _ConstrainedTriangulationPlus2.Subconstraint(va.point(), vb.point());
        const segment = this.lowestSegments.getOrDefault(whole, -1);
        if (segment >= 0) {
            this.lowestSegments.remove(whole);
            this.addSegment(va, vc, segment);
            this.addSegment(vc, vb, segment);
        }
        const count = this.multiplicities.getOrDefault(whole, 0);
        if (count === 0) {
            return;
        }
        this.multiplicities.remove(whole);
        this.addMultiplicity(va, vc, count);
        this.addMultiplicity(vc, vb, count);
    }
}

export namespace _ConstrainedTriangulationPlus2 {
    /**
    Constrained edge, regardless of its orientation. There is at most one
    vertex at each position.
    */
    export class Subconstraint {
        private readonly first: Vector2Dd;
        private readonly second: Vector2Dd;

        public constructor(p: Vector2Dd, q: Vector2Dd) {
            this.first = new Vector2Dd(_PlanarPredicates.compareXY(p, q) < 0 ? p : q);
            this.second = new Vector2Dd(_PlanarPredicates.compareXY(p, q) < 0 ? q : p);
        }

        public compareTo(other: Subconstraint): number {
            const order = _PlanarPredicates.compareXY(this.first, other.first);
            return order !== 0 ? order : _PlanarPredicates.compareXY(this.second, other.second);
        }

        public getFirst(): Vector2Dd {
            return this.first;
        }

        public getSecond(): Vector2Dd {
            return this.second;
        }
    }
}

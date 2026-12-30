// Copyright (c) 2004-2006  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
//
// Author(s)     : Laurent RINEAU

// References:
// [RUPP1995] Ruppert, J. "A Delaunay Refinement Algorithm for Quality
//     2-Dimensional Mesh Generation". Journal of Algorithms 18(3), 1995,
//     pp. 548-585.
// [SHEW2002] Shewchuk, J. R. "Delaunay Refinement Algorithms for Triangular
//     Mesh Generation". Computational Geometry 22(1-3), 2002, pp. 21-74.
// [RINE2007] Rineau, L. and Yvinec, M. "A generic software design for Delaunay
//     refinement meshing". Computational Geometry 38(1-2), 2007, pp. 100-110.

import { ArrayDeque } from "../../../../../../../../java/util/ArrayDeque.js";
import { Vector2Dd } from "../../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import type { _ConstrainedMesh } from "../_ConstrainedMesh.js";
import type { _DelaunayMeshFaceBase2 } from "../constrainedDelaunay/_DelaunayMeshFaceBase2.js";
import type { _DelaunayMeshVertexBase2 } from "../constrainedDelaunay/_DelaunayMeshVertexBase2.js";
import { _Triangulation2 } from "../constrainedDelaunay/_Triangulation2.js";
import { _FilteredQueueContainer } from "../mesherLevel/_FilteredQueueContainer.js";
import type { _PreviousMesherLevel } from "../mesherLevel/_PreviousMesherLevel.js";
import { _TriangulationMesherLevelTraits2 } from "../mesherLevel/_TriangulationMesherLevelTraits2.js";
import { _PlanarBox } from "../planar/_PlanarBox.js";
import { _PlanarConstructions } from "../planar/_PlanarConstructions.js";
import { _PlanarPredicates } from "../planar/_PlanarPredicates.js";
import { _PlanarSegment } from "../planar/_PlanarSegment.js";
import { _HandlePair } from "../triangulationDataStructure/_HandlePair.js";
import { _TriangulationCwCcw2 } from "../triangulationDataStructure/_TriangulationCwCcw2.js";
import { _DiametralCircleCriterion } from "./_DiametralCircleCriterion.js";
import { _EncroachedSubsegmentsLevelBaseTypes } from "./_EncroachedSubsegmentsLevelBaseTypes.js";
import type { _EncroachmentCriterion } from "./_EncroachmentCriterion.js";

type Vertex = _DelaunayMeshVertexBase2;
type Face = _DelaunayMeshFaceBase2;
type Edge = _HandlePair<Face, number>;
type Zone = _TriangulationMesherLevelTraits2.Zone;

const ccw = _TriangulationCwCcw2.ccw;
const cw = _TriangulationCwCcw2.cw;

/**
Base of the first level of the mesher, that is the one of the encroached subsegments. It does not
handle clusters.

It is the rule that splits the encroached segments, "while any segment s is encroached upon,
SplitSeg(s)", of the algorithm DelaunayRefine in section [RUPP1995].2. As the level Edges_level
of section [RINE2007].3.2, it has the primitive methods of section [RINE2007].3.1 (see
`_MesherLevel`). It is also the subroutine SplitEncroachedSubsegments of figure [SHEW2002].39,
with the diametral circles, and the container is its queue of encroached subsegments: a filtered
queue of pairs of vertices (see `_FilteredQueueContainer`).

The criterion defines which edges are encroached: `_DiametralCircleCriterion`, or
`_CircleTestCriterion`.
*/
export abstract class _EncroachedSubsegmentsLevelBase extends _TriangulationMesherLevelTraits2<Edge, _PlanarSegment> {
    /* --- protected data --- */

    /// OWN: part of this object; released with it
    private readonly container: _FilteredQueueContainer<_EncroachedSubsegmentsLevelBaseTypes.ConstrainedEdge, Edge>;

    /** Says which edges are encroached. */
    protected readonly encroachmentCriterion: _EncroachmentCriterion;

    protected startVertex: Vertex | null = null;
    protected endVertex: Vertex | null = null;

    protected isTriangleOversized = false;

    protected splitSubsegment: _EncroachedSubsegmentsLevelBase.SplitSubsegment =
        new _EncroachedSubsegmentsLevelBase.SplitSubsegment();

    // CONSTRUCTORS

    /// BORROW: `previousRef`: valid during the call
    /// BORROW: `encroachmentCriterionRef`: kept in attribute `encroachmentCriterion`; must outlive this object
    public constructor(
        constrainedTriangulation: _ConstrainedMesh,
        encroachmentCriterionRef: _EncroachmentCriterion,
        previousRef: _PreviousMesherLevel,
    ) {
        super(constrainedTriangulation, previousRef);
        this.container = new _FilteredQueueContainer(
            new _EncroachedSubsegmentsLevelBaseTypes.IsAConstrainedEdge(constrainedTriangulation),
        );
        this.encroachmentCriterion = encroachmentCriterionRef;
    }

    public getSplitSubsegment(): _EncroachedSubsegmentsLevelBase.SplitSubsegment {
        return this.splitSubsegment;
    }

    public setSplitSubsegment(subsegment: _EncroachedSubsegmentsLevelBase.SplitSubsegment): void {
        this.splitSubsegment = subsegment;
    }

    /** Lines 3 to 5 of figure [SHEW2002].38: the edges that are encroached at the beginning. */
    protected scanSubsegments(): void {
        if (this.triangulationRefImpl().dimension() < 2) {
            return;
        }

        // general case (no constraint hierarchy)

        for (const edge of this.triangulationRefImpl().finiteEdges()) {
            if (
                edge.getFirst()!.isConstrained(edge.getSecond()!) &&
                this.encroachmentCriterion.isEncroached(
                    this.triangulationRefImpl(),
                    edge.getFirst()!,
                    edge.getSecond()!,
                )
            ) {
                this.addEncroachedSubsegment(edge);
            }
        }
    }

    // HELPING FUNCTIONS

    public clear(): void {
        this.container.clear();
    }

    /** Whether the face that is being refined is too large: condition B of section [SHEW2002].6.3. */
    public setTriangleOversized(b: boolean): void {
        this.isTriangleOversized = b; // used in _EncroachedSubsegmentsLevelBaseWithClusters
    }

    // Functions that this level must declare.

    protected override geometryImpl(e: Edge): _PlanarSegment {
        return this.triangulationRefImpl().geometry(e);
    }

    public isFlippable(fh: Face, i: number): boolean {
        return this.triangulationRefImpl().isFlippable(fh, i);
    }

    /**
    Triangles that the new vertex p of an edge will remove. It is the first part of the
    Bowyer-Watson insertion in a constrained triangulation (section [SHEW2002].3.1), that begins at
    the two faces of the edge, so p does not have to be searched in the whole triangulation
    (section [RUPP1995].6).

    The branch for a point that is already a vertex, after `maybeSnapToExistingVertex`, is not
    in the articles. The flips that restore the Delaunay property are done to find the triangles
    that change, and then they are undone. `insertImpl` repeats them.
    */
    public override conflictsZoneImpl(p: Vector2Dd, edge: Edge): Zone {
        const zone = new _TriangulationMesherLevelTraits2.Zone();
        const triangulation = this.triangulationRefImpl();

        const f = edge.getFirst()!;
        const i = edge.getSecond()!;
        const va = f.vertex(ccw(i));
        const vb = f.vertex(cw(i));

        zone.setLocatedFace(triangulation.locate(p, edge.getFirst()!, zone.getPlace()));

        const n = f.neighbor(i);

        const fDoesConflict =
            zone.getPlace().getType() === _Triangulation2.LocateType.EDGE || triangulation.testConflict(p, f);

        const nDoesConflict =
            zone.getPlace().getType() === _Triangulation2.LocateType.EDGE || triangulation.testConflict(p, n);

        if (zone.getPlace().getType() === _Triangulation2.LocateType.VERTEX) {
            const v = zone.getLocatedFace()!.vertex(zone.getPlace().getIndex());
            // restore the constrained Delaunay property by edge flips around v
            {
                // first: flip edges incident to v
                let fh = v.face();
                const start = fh;
                do {
                    let index = cw(fh.index(v));
                    const w = fh.vertex(cw(index));
                    if (w === va || w === vb) {
                        // do not flip the edges [va, v] and [vb, v]
                        break;
                    }
                    if (this.isFlippable(fh, index)) {
                        triangulation.flip(fh, index);
                        zone.getEdgesToFlip().push(new _HandlePair(fh, index));
                        fh = fh.neighbor(index);
                        index = cw(fh.index(v));
                    }
                    fh = fh.neighbor(index);
                } while (fh !== start);
            }
            // then collect the conflict zone by a BFS, trying to flip edges around v
            const edgesToFlip = new ArrayDeque<Edge>();
            const circ = triangulation.incidentFaces(v);
            const done = circ.copy();
            do {
                const face = circ.get();
                zone.getFaces().push(face);
                const index = face.index(v);
                if (this.isFlippable(face, index)) {
                    edgesToFlip.push(new _HandlePair(face, index));
                } else {
                    zone.getBoundaryEdges().push(new _HandlePair(face, index));
                }
                circ.increment();
            } while (!circ.equals(done));

            while (!edgesToFlip.isEmpty()) {
                const edgeToFlip = edgesToFlip.peekFirst()!;
                const face = edgeToFlip.getFirst()!;
                const index = edgeToFlip.getSecond()!;

                const neighbor = face.neighbor(index);
                zone.getFaces().push(neighbor);
                triangulation.flip(face, index);
                zone.getEdgesToFlip().push(new _HandlePair(face, index));
                if (!this.isFlippable(face, index)) {
                    edgesToFlip.pop();
                } else {
                    zone.getBoundaryEdges().push(new _HandlePair(face, index));
                }

                const neighborIndex = neighbor.index(face.vertex(index));
                if (this.isFlippable(neighbor, neighborIndex)) {
                    edgesToFlip.push(new _HandlePair(neighbor, neighborIndex));
                } else {
                    zone.getBoundaryEdges().push(new _HandlePair(neighbor, neighborIndex));
                }
            }
            for (let k = zone.getEdgesToFlip().length - 1; k >= 0; --k) {
                const face = zone.getEdgesToFlip()[k]!.getFirst()!;
                let newI = zone.getEdgesToFlip()[k]!.getSecond()!;
                for (let turn = 0; turn < 3 + 8; ++turn) {
                    newI = ccw(newI);
                    triangulation.flip(face, newI);
                }
            }
            return zone;
        }

        if (!fDoesConflict && !nDoesConflict) {
            return zone;
        }

        if (fDoesConflict) {
            zone.getFaces().push(f);
        }

        const ni = triangulation.tds().mirrorIndex(f, i);

        if (nDoesConflict) {
            zone.getFaces().push(n);
            if (!fDoesConflict) {
                zone.getBoundaryEdges().push(new _HandlePair(f, i));
            }
        } else {
            zone.getBoundaryEdges().push(new _HandlePair(n, ni));
        }

        if (fDoesConflict) {
            triangulation.propagateConflicts(p, f, ccw(i), zone.getFaces(), zone.getBoundaryEdges());
            triangulation.propagateConflicts(p, f, cw(i), zone.getFaces(), zone.getBoundaryEdges());
        }

        if (nDoesConflict) {
            triangulation.propagateConflicts(p, n, ccw(ni), zone.getFaces(), zone.getBoundaryEdges());
            triangulation.propagateConflicts(p, n, cw(ni), zone.getFaces(), zone.getBoundaryEdges());
        }
        return zone;
    }

    /** Second part of the Bowyer-Watson insertion: joins the boundary of the hole with p. */
    public override insertImpl(p: Vector2Dd, zone: Zone): Vertex {
        if (zone.getPlace().getType() === _Triangulation2.LocateType.VERTEX) {
            for (const edgeToFlip of zone.getEdgesToFlip()) {
                this.triangulationRefImpl().flip(edgeToFlip.getFirst()!, edgeToFlip.getSecond()!);
            }
            return zone.getLocatedFace()!.vertex(zone.getPlace().getIndex());
        }
        return this.triangulationRefImpl().starHole(p, zone.getBoundaryEdges(), zone.getFaces());
    }

    /**
    Scans all constrained edges and put them in the queue if they are
    encroached. It is the primitive scan_triangulation of section
    [RINE2007].3.1.
    */
    public override scanTriangulationImpl(): void {
        this.clear();
        this.scanSubsegments();
    }

    /** Tells if the queue of encroached subsegments is empty or not. */
    public override isToBeRefinedEmptyImpl(): boolean {
        return this.container.isToBeRefinedEmptyImpl();
    }

    /** Get the next encroached subsegment. */
    public override getNextElementImpl(): Edge {
        return this.container.getNextElementImpl();
    }

    /** Pop the first edge of the queue. */
    public override popNextElementImpl(): void {
        this.container.popNextElementImpl();
    }

    /**
    This version computes the refinement point without handling
    clusters. The refinement point of an edge is just the middle point of
    the segment, as in the subroutine SplitSeg of section [RUPP1995].2.
    Saves the handles of the edge that will be split.
    This function is overridden in `_EncroachedSubsegmentsLevelBaseWithClusters`.
    */
    public override refinementPointImpl(edge: Edge): Vector2Dd {
        this.startVertex = edge.getFirst()!.vertex(cw(edge.getSecond()!));
        this.endVertex = edge.getFirst()!.vertex(ccw(edge.getSecond()!));

        const p = _PlanarConstructions.midpoint(this.startVertex.point(), this.endVertex.point());

        return this.maybeSnapToExistingVertex(edge, p);
    }

    /** The vertex is null if the edge is not encroached by its neighbors. */
    public getClosestEncroachingVertex(edge: Edge): _EncroachedSubsegmentsLevelBase.EncroachingVertex {
        let result = new _EncroachedSubsegmentsLevelBase.EncroachingVertex(null, 0);
        const diametralCircleCriterion = new _DiametralCircleCriterion();

        let e = edge;
        for (let i = 0; i < 2; ++i, e = this.triangulationRefImpl().mirrorEdge(e)) {
            const c = e.getFirst()!;
            const index = e.getSecond()!;
            if (this.triangulationRefImpl().isInfinite(c)) {
                continue;
            }
            const v = c.vertex(index);
            const p = v.point();
            if (!diametralCircleCriterion.isEncroached(this.triangulationRefImpl(), c, index, p)) {
                continue;
            }
            const va = e.getFirst()!.vertex(cw(e.getSecond()!));
            const vb = e.getFirst()!.vertex(ccw(e.getSecond()!));
            const ab = new _PlanarSegment(va.point(), vb.point());
            const heightSquared = _PlanarConstructions.squaredDistance(p, ab);
            if (result.getVertex() === null || heightSquared < result.getSquaredDistance()) {
                result = new _EncroachedSubsegmentsLevelBase.EncroachingVertex(c.vertex(index), heightSquared);
            }
        }
        return result;
    }

    /**
    Replaces the refinement point by the vertex that encroaches upon the edge, when that vertex is
    on the edge except for the rounding errors. It avoids new vertices that are almost at the
    position of another one. It is not in the articles, that have exact coordinates.
    */
    public maybeSnapToExistingVertex(edge: Edge, p: Vector2Dd): Vector2Dd {
        const va = edge.getFirst()!.vertex(cw(edge.getSecond()!));
        const vb = edge.getFirst()!.vertex(ccw(edge.getSecond()!));

        const closestEncroachingVertex = this.getClosestEncroachingVertex(edge);
        if (closestEncroachingVertex.getVertex() === null) {
            return p;
        }
        const edgeLengthSquared = _PlanarConstructions.squaredDistance(va.point(), vb.point());
        if (closestEncroachingVertex.getSquaredDistance() * 10000 > edgeLengthSquared) {
            return p;
        }

        // here, the angle is smaller than approx 0.5 degree, and the distance is very small
        // so we consider that the point is aligned with ab

        const box = new _PlanarBox(closestEncroachingVertex.getVertex()!.point());
        box.dilate(4);
        if (_PlanarPredicates.intersects(box, new _PlanarSegment(va.point(), vb.point()))) {
            return new Vector2Dd(closestEncroachingVertex.getVertex()!.point());
        }
        return p;
    }

    /** Unmark as constrained. */
    public override beforeConflictsImpl(e: Edge): void {
        this.setConstraintAtBothSides(e, false);
    }

    /** Remark as constrained. */
    public override afterNoInsertionImpl(e: Edge): void {
        this.setConstraintAtBothSides(e, true);
    }

    /** Does nothing. */
    public override beforeInsertionImpl(): void {}

    /**
    Scans the edges of the star boundary, and pushes the encroached ones in the queue.

    It is the primitive after_insertion of section [RINE2007].3.1. The edges that may be encroached
    by the new vertex v are the ones opposite to it in its triangles (lines 50 to 53 of the
    subroutine NewVertex in figure [SHEW2002].39). The two halves of the split edge are also tested
    (lines 46 to 49 of the same figure). It is a local update, as proposed in section [RUPP1995].6.
    */
    public override afterInsertionImpl(v: Vertex): void {
        // @todo Perhaps we should remove destroyed edges too.
        // @warning This code has been rewritten!
        const triangulation = this.triangulationRefImpl();

        const fc = triangulation.incidentFaces(v);
        const fcbegin = fc.copy();
        if (fc.isEmpty()) {
            return;
        }

        do {
            const face = fc.get();
            const i = face.index(v);
            if (face.isConstrained(i) && this.encroachmentCriterion.isEncroached(triangulation, face, i)) {
                this.addEncroachedSubsegment(new _HandlePair(face, i));
            }
            fc.increment();
        } while (!fc.equals(fcbegin));

        // We know that isEdge must find the two halves
        let half = triangulation.isEdge(this.startVertex!, v)!;

        half.getFirst()!.setConstraint(half.getSecond()!, true);
        half.getFirst()!
            .neighbor(half.getSecond()!)
            .setConstraint(this.triangulationRefImpl().tds().mirrorIndex(half.getFirst()!, half.getSecond()!), true);

        half = triangulation.isEdge(this.endVertex!, v) ?? half;

        half.getFirst()!.setConstraint(half.getSecond()!, true);
        half.getFirst()!
            .neighbor(half.getSecond()!)
            .setConstraint(this.triangulationRefImpl().tds().mirrorIndex(half.getFirst()!, half.getSecond()!), true);

        if (this.encroachmentCriterion.isEncroached(triangulation, this.startVertex!, v)) {
            this.addEncroachedSubsegment(this.startVertex!, v);
        }

        if (this.encroachmentCriterion.isEncroached(triangulation, this.endVertex!, v)) {
            this.addEncroachedSubsegment(this.endVertex!, v);
        }
    }

    // Auxiliary functions

    protected setConstraintAtBothSides(e: Edge, isConstrained: boolean): void {
        const mirror = this.triangulationRefImpl().mirrorEdge(e);
        e.getFirst()!.setConstraint(e.getSecond()!, isConstrained);
        mirror.getFirst()!.setConstraint(mirror.getSecond()!, isConstrained);
    }

    /** Add an edge `e` in the queue. */
    protected addEncroachedSubsegment(e: Edge): void;
    /** Add an edge `(va, vb)` in the queue. */
    protected addEncroachedSubsegment(va: Vertex, vb: Vertex): void;
    protected addEncroachedSubsegment(a: Edge | Vertex, vb?: Vertex): void {
        if (a instanceof _HandlePair) {
            this.addEncroachedSubsegment(
                a.getFirst()!.vertex(cw(a.getSecond()!)),
                a.getFirst()!.vertex(ccw(a.getSecond()!)),
            );
            return;
        }
        this.container.addBadElement(new _HandlePair(a, vb!));
    }
}

export namespace _EncroachedSubsegmentsLevelBase {
    /**
    Edge that is being split, and whether the faces at each side of it are in the domain.
    `_EncroachedSubsegmentsLevelVisitor` stores it here, because the visitors are copied.
    */
    export class SplitSubsegment {
        private startVertex: Vertex | null = null;
        private endVertex: Vertex | null = null;
        private leftInDomain = false;
        private rightInDomain = false;

        public getStartVertex(): Vertex | null {
            return this.startVertex;
        }

        public setStartVertex(value: Vertex | null): void {
            this.startVertex = value;
        }

        public getEndVertex(): Vertex | null {
            return this.endVertex;
        }

        public setEndVertex(value: Vertex | null): void {
            this.endVertex = value;
        }

        public isLeftInDomain(): boolean {
            return this.leftInDomain;
        }

        public setLeftInDomain(value: boolean): void {
            this.leftInDomain = value;
        }

        public isRightInDomain(): boolean {
            return this.rightInDomain;
        }

        public setRightInDomain(value: boolean): void {
            this.rightInDomain = value;
        }
    }

    /** Vertex that encroaches an edge and its squared distance to it. */
    export class EncroachingVertex {
        private readonly vertex: Vertex | null;
        private readonly squaredDistance: number;

        public constructor(vertex: Vertex | null, squaredDistance: number) {
            this.vertex = vertex;
            this.squaredDistance = squaredDistance;
        }

        public getVertex(): Vertex | null {
            return this.vertex;
        }

        public getSquaredDistance(): number {
            return this.squaredDistance;
        }
    }
}

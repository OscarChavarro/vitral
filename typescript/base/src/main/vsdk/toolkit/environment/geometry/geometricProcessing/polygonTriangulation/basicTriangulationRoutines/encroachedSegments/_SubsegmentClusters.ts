// Copyright (c) 2004-2005  INRIA Sophia-Antipolis (France).
// Copyright (c) 2010       GeometryFactory Sarl (France)
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
//
// Author(s)     : Laurent Rineau

// References:
// [SHEW2000] Shewchuk, J. R. "Mesh Generation for Domains with Small Angles".
//     Proc. 16th Annual Symposium on Computational Geometry, ACM, 2000, pp. 1-10.
// [SHEW2002] Shewchuk, J. R. "Delaunay Refinement Algorithms for Triangular
//     Mesh Generation". Computational Geometry 22(1-3), 2002, pp. 21-74.
// [RINE2007] Rineau, L. and Yvinec, M. "A generic software design for Delaunay
//     refinement meshing". Computational Geometry 38(1-2), 2007, pp. 100-110.

import type { Vector2Dd } from "../../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import type { _ConstrainedMesh } from "../_ConstrainedMesh.js";
import type { _DelaunayMeshVertexBase2 } from "../constrainedDelaunay/_DelaunayMeshVertexBase2.js";
import { _PlanarConstructions } from "../planar/_PlanarConstructions.js";
import { _PlanarPredicates } from "../planar/_PlanarPredicates.js";
import { _HandleMap } from "../triangulationDataStructure/_HandleMap.js";
import { _HandlePair } from "../triangulationDataStructure/_HandlePair.js";
import { _TriangulationCwCcw2 } from "../triangulationDataStructure/_TriangulationCwCcw2.js";
import type { _TriangulationDsEdgeCirculator2 } from "../triangulationDataStructure/_TriangulationDsEdgeCirculator2.js";
import { _FilterCirculator } from "./_FilterCirculator.js";
import { _IsEdgeConstrained } from "./_IsEdgeConstrained.js";

type Vertex = _DelaunayMeshVertexBase2;

/** Special type: filtered circulator that returns only constrained edges. */
type ConstrainedEdgeCirculator = _FilterCirculator<_TriangulationDsEdgeCirculator2>;

/**
Subsegment clusters of section [SHEW2000].6: sets of constrained edges with a common end, the
apex, where each one is separated from some other by less than 60 degrees. An apex may have
several independent clusters (figure [SHEW2000].14).

All the edges of a cluster are split to the same length, because otherwise they would encroach
upon each other endlessly (figure [SHEW2000].11). Then, when one of them is split in half, the
others follow. The clusters are the first of the two features against the small angles of the
input that section [RINE2007].4.1 describes.

Only the constraints that are present before the refinement have clusters. Afterwards,
`updateCluster` follows their divisions.

With respect to section [SHEW2002].6.3, that ignores the small angles that are outside of the
domain, here all of them are considered.
*/
export class _SubsegmentClusters {
    /* --- protected data --- */

    /** The triangulation itself. */
    private readonly triangulation: _ConstrainedMesh;

    /**
    Map `Vertex -> list of Cluster`
    Each vertex can have several clusters.
    */
    private readonly clusterMap: _HandleMap<Vertex, _SubsegmentClusters.Cluster[]> = new _HandleMap(
        (): _SubsegmentClusters.Cluster[] => [],
    );

    public constructor(triangulation: _ConstrainedMesh) {
        this.triangulation = triangulation;
    }

    /** For all vertices, calls createClustersOfVertex(). */
    public createClusters(): void {
        this.clusterMap.clear();
        const vit = this.triangulation.finiteVerticesBegin();
        for (; !vit.equals(this.triangulation.finiteVerticesEnd()); vit.increment()) {
            this.createClustersOfVertex(vit.get());
        }
    }

    /**
    Computes clusters of the vertex `v`, using the auxiliary function
    constructCluster().

    Goes around the vertex, and groups the consecutive constrained edges that form angles of less
    than 60 degrees. It is the definition of section [RINE2007].4.1, where "two consecutive edges in
    a cluster form an angle smaller than 60 degrees", and it gives the same sets as the one of
    section [SHEW2000].6. The last part joins the cluster that is open at the end of the turn with
    the one of its beginning.
    */
    private createClustersOfVertex(v: Vertex): void {
        const test = new _IsEdgeConstrained(this.triangulation);

        const begin: ConstrainedEdgeCirculator = new _FilterCirculator(this.triangulation.incidentEdges(v), test);

        // This circulator represents all constrained edges around the
        // vertex v. An edge [v,v'] is represented by the vertex v'.

        if (begin.isEmpty()) {
            return; // if there is only one vertex
        }

        let current = begin.copy();
        const next = begin.copy();
        let clusterBegin = begin.copy();
        next.increment(); // next is always just after current.
        if (current.equals(next)) {
            return;
        }

        let inACluster = false;
        do {
            if (this.isSmallAngle(this.target(current).point(), v.point(), this.target(next).point())) {
                if (!inACluster) {
                    // at this point, current is the beginning of a cluster
                    inACluster = true;
                    clusterBegin = current.copy();
                }
            } else {
                if (inACluster) {
                    // at this point, current is the end of a cluster and
                    // clusterBegin is its beginning
                    this.constructCluster(v, clusterBegin, current);
                    inACluster = false;
                }
            }
            current = next.copy();
            next.increment();
        } while (!current.equals(begin));
        if (inACluster) {
            /// OWN: released at the end of this function
            const found = this.getCluster(v, this.target(begin));
            if (found !== null) {
                // get the cluster and erase it from the clusters map
                this.clusterMap.get(v).splice(found.getPosition(), 1);
                this.constructCluster(v, clusterBegin, begin, found.getCluster());
            } else {
                this.constructCluster(v, clusterBegin, current);
            }
        }
    }

    /**
    Adds the sequence `[begin, end]` to the cluster `c` and adds it
    to the clusters of the vertex `v`.

    Creates a cluster with the edges from `begin` to `end`, or adds them to `c`. It finds the
    smallest angle, that gives r_min (section [SHEW2000].6), and the length of the shortest edge,
    that is the unit of its shells.
    */
    private constructCluster(
        v: Vertex,
        begin: ConstrainedEdgeCirculator,
        end: ConstrainedEdgeCirculator,
        c: _SubsegmentClusters.Cluster = new _SubsegmentClusters.Cluster(),
    ): void {
        if (c.getMembers().length === 0) {
            c.setReduced(false);
            // c.squaredRmin is not initialized because
            // reduced=false!
            c.setMinimumSquaredLength(_PlanarConstructions.squaredDistance(v.point(), this.target(begin).point()));
            const second = begin.copy();
            second.increment();
            c.setSmallestAngle(new _HandlePair(this.target(begin), this.target(second)));
        }

        // tell if all incident edges
        // are in the cluster
        const allEdgesInCluster = begin.equals(end);
        const vp = v.point();

        let greatestCosine = this.squaredCosineOfAngleTimes4(
            c.getSmallestAngle()!.getFirst()!.point(),
            v.point(),
            c.getSmallestAngle()!.getSecond()!.point(),
        );

        let oneFullLoopIsNeeded = allEdgesInCluster;

        let stop = false;
        const circ = begin.copy();
        const next = begin.copy();
        while (!stop) {
            c.setReduced(this.target(circ), false);
            const squaredLength = _PlanarConstructions.squaredDistance(vp, this.target(circ).point());
            c.setMinimumSquaredLength(
                c.getMinimumSquaredLength() < squaredLength ? c.getMinimumSquaredLength() : squaredLength,
            );

            if (!circ.equals(end) || oneFullLoopIsNeeded) {
                const cosine = this.squaredCosineOfAngleTimes4(
                    this.target(circ).point(),
                    v.point(),
                    this.target(next).point(),
                );
                if (cosine > greatestCosine) {
                    greatestCosine = cosine;
                    c.setSmallestAngle(new _HandlePair(this.target(circ), this.target(next)));
                }
            }

            if (oneFullLoopIsNeeded) {
                oneFullLoopIsNeeded = false;
            } else {
                stop = circ.equals(end);
            }
            circ.increment();
            next.increment();
        }

        this.clusterMap.get(v).push(c.copy());
    }

    // Functions to manage clusters during the refinement process.

    /**
    Updates the cluster of `[va,vb]`, putting `vm` instead of `vb`.
    If reduction=false, the edge [va,vm] is not set reduced.
    */
    public updateCluster(
        c: _SubsegmentClusters.Cluster,
        it: number,
        va: Vertex,
        vb: Vertex,
        vm: Vertex,
        reduction = true,
    ): void {
        this.clusterMap.get(va).splice(it, 1);

        const vbIndex = c.indexOf(vb);
        if (vbIndex >= 0) {
            c.getMembers().splice(vbIndex, 1);
        }
        c.setReduced(vm, reduction);

        if (!reduction) {
            for (const member of c.getMembers()) {
                member.setReduced(false);
            }
        }

        if (vb === c.getSmallestAngle()!.getFirst()) {
            c.getSmallestAngle()!.setFirst(vm);
        }
        if (vb === c.getSmallestAngle()!.getSecond()) {
            c.getSmallestAngle()!.setSecond(vm);
        }

        const squaredLength = _PlanarConstructions.squaredDistance(va.point(), vm.point());
        if (squaredLength < c.getMinimumSquaredLength()) {
            c.setMinimumSquaredLength(squaredLength);
        }

        if (!c.isReduced() && c.areAllMembersReduced()) {
            c.setReduced(true);
        }

        // "Because all the subsegments in the cluster have the same length, r_min depends upon the
        // smallest angle in the subsegment cluster" (section [SHEW2000].6). It is half of the distance
        // between the ends of the two edges that form that angle.
        if (c.isReduced()) {
            c.setSquaredRmin(
                _PlanarConstructions.squaredDistance(
                    c.getSmallestAngle()!.getFirst()!.point(),
                    c.getSmallestAngle()!.getSecond()!.point(),
                ) / 4,
            );
        }
        this.clusterMap.get(va).push(c.copy());
    }

    /**
    Returns a copy of the cluster of `[va,vb]`, with its position
    among the clusters of `va`, or null if it is not in a cluster.
    */
    public getCluster(va: Vertex, vb: Vertex): _SubsegmentClusters.FoundCluster | null {
        const clusters = this.clusterMap.get(va);

        for (let it = 0; it < clusters.length; ++it) {
            if (clusters[it]!.indexOf(vb) >= 0) {
                return new _SubsegmentClusters.FoundCluster(clusters[it]!.copy(), it);
            }
        }
        return null;
    }

    // Auxiliary functions that return a boolean.

    /**
    Tells if the angle <pleft, pmiddle, pright> is less than 60 degrees.
    Uses squaredCosineOfAngleTimes4() and used by
    createClustersOfVertex().

    Whether two edges are in the same cluster, that is, they form an angle of less than 60 degrees
    (section [SHEW2000].6): its cosine is larger than 1/2, so 4 cos^2 > 1.
    */
    public isSmallAngle(pleft: Vector2Dd, pmiddle: Vector2Dd, pright: Vector2Dd): boolean {
        if (_PlanarPredicates.angle(pleft, pmiddle, pright) < 0) {
            return false;
        }
        if (_PlanarPredicates.orientation(pmiddle, pleft, pright) < 0) {
            return false;
        }

        const squaredCosineTimes4 = this.squaredCosineOfAngleTimes4(pleft, pmiddle, pright);

        if (squaredCosineTimes4 > 1) {
            return true; //the same cluster
        } else {
            return false; //another cluster
        }
    }

    // Helping computing functions

    /** Returns the squared cosine of the angle <pleft, pmiddle, pright> times 4. */
    private squaredCosineOfAngleTimes4(pb: Vector2Dd, pa: Vector2Dd, pc: Vector2Dd): number {
        const a = _PlanarConstructions.squaredDistance(pb, pc);
        const b = _PlanarConstructions.squaredDistance(pa, pb);
        const c = _PlanarConstructions.squaredDistance(pa, pc);

        const num = a - (b + c);

        return (num * num) / (b * c);
    }

    private target(ec: ConstrainedEdgeCirculator): Vertex {
        const edge = ec.base().get();
        return edge.getFirst()!.vertex(_TriangulationCwCcw2.ccw(edge.getSecond()!));
    }
}

export namespace _SubsegmentClusters {
    /**
    `Cluster` register information about clusters.
    A cluster is a set of vertices v_i adjacent to one vertex
    v_0, so that angles between segments [v_0, v_i] is less than 60
    degrees.

    It is "reduced" when all its edges have been split to the same length. In section
    [SHEW2000].6, that length is a power of two, common for all of the clusters. Here it depends on
    the shortest edge of each one (see `splitAtConcentricShell` in
    `_EncroachedSubsegmentsLevelBaseWithClusters`).
    */
    export class Cluster {
        /** Is the cluster reduced? */
        private reduced = false;

        /** the two vertices defining the smallest angle in the cluster. */
        private smallestAngle: _HandlePair<Vertex, Vertex> | null = null;

        /**
        Square of r_min from section [SHEW2000].6, that is the minimum insertion radius of the
        vertices that would be added if all the edges of the cluster were split: the length of the
        shortest edge that would appear between them.
        It has no meaning if reduced=false
        */
        private squaredRmin = 0.0;

        /** Of the edges of the cluster. */
        private minimumSquaredLength = 0.0;

        private readonly members: Cluster.Member[] = [];

        public copy(): Cluster {
            const result = new Cluster();
            result.reduced = this.reduced;
            result.smallestAngle = this.smallestAngle === null ? null : this.smallestAngle.copy();
            result.squaredRmin = this.squaredRmin;
            result.minimumSquaredLength = this.minimumSquaredLength;
            for (const member of this.members) {
                result.members.push(new Cluster.Member(member.getVertex(), member.isReduced()));
            }
            return result;
        }

        /** Position of `v` among the members, or -1 if it is not one of them. */
        public indexOf(v: Vertex): number {
            for (let i = 0; i < this.members.length; ++i) {
                if (this.members[i]!.getVertex() === v) {
                    return i;
                }
            }
            return -1;
        }

        public setReduced(value: boolean): void;
        /** Adds `v` if it is not a member yet. */
        public setReduced(v: Vertex, b: boolean): void;
        public setReduced(v: Vertex | boolean, b = false): void {
            if (typeof v === "boolean") {
                this.reduced = v;
                return;
            }
            const i = this.indexOf(v);
            if (i < 0) {
                this.members.push(new Cluster.Member(v, b));
            } else {
                this.members[i]!.setReduced(b);
            }
        }

        public areAllMembersReduced(): boolean {
            for (const member of this.members) {
                if (!member.isReduced()) {
                    return false;
                }
            }
            return true;
        }

        public isReduced(): boolean {
            return this.reduced;
        }

        public getSmallestAngle(): _HandlePair<Vertex, Vertex> | null {
            return this.smallestAngle;
        }

        public setSmallestAngle(value: _HandlePair<Vertex, Vertex> | null): void {
            this.smallestAngle = value;
        }

        public getSquaredRmin(): number {
            return this.squaredRmin;
        }

        public setSquaredRmin(value: number): void {
            this.squaredRmin = value;
        }

        public getMinimumSquaredLength(): number {
            return this.minimumSquaredLength;
        }

        public setMinimumSquaredLength(value: number): void {
            this.minimumSquaredLength = value;
        }

        public getMembers(): Cluster.Member[] {
            return this.members;
        }
    }

    export namespace Cluster {
        /** Vertex of the cluster. */
        export class Member {
            private readonly vertex: Vertex;

            /** Has the corresponding segment already been split? */
            private reduced: boolean;

            public constructor(vertex: Vertex, reduced: boolean) {
                this.vertex = vertex;
                this.reduced = reduced;
            }

            public getVertex(): Vertex {
                return this.vertex;
            }

            public isReduced(): boolean {
                return this.reduced;
            }

            public setReduced(value: boolean): void {
                this.reduced = value;
            }
        }
    }

    /** Result of `getCluster`. */
    export class FoundCluster {
        private readonly cluster: Cluster;
        private readonly position: number;

        public constructor(cluster: Cluster, position: number) {
            this.cluster = cluster;
            this.position = position;
        }

        public getCluster(): Cluster {
            return this.cluster;
        }

        public getPosition(): number {
            return this.position;
        }
    }
}

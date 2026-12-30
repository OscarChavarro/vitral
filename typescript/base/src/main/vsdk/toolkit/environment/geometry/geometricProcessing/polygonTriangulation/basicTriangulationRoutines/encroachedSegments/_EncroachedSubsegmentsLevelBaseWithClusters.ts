// Copyright (c) 2004-2005  INRIA Sophia-Antipolis (France).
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
// [SHEW2000] Shewchuk, J. R. "Mesh Generation for Domains with Small Angles".
//     Proc. 16th Annual Symposium on Computational Geometry, ACM, 2000, pp. 1-10.
// [SHEW2002] Shewchuk, J. R. "Delaunay Refinement Algorithms for Triangular
//     Mesh Generation". Computational Geometry 22(1-3), 2002, pp. 21-74.
// [RUPP1995] Ruppert, J. "A Delaunay Refinement Algorithm for Quality
//     2-Dimensional Mesh Generation". Journal of Algorithms 18(3), 1995,
//     pp. 548-585.
// [RINE2007] Rineau, L. and Yvinec, M. "A generic software design for Delaunay
//     refinement meshing". Computational Geometry 38(1-2), 2007, pp. 100-110.

import { Math } from "../../../../../../../../java/lang/Math.js";
import type { Vector2Dd } from "../../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import type { _ConstrainedMesh } from "../_ConstrainedMesh.js";
import type { _DelaunayMeshFaceBase2 } from "../constrainedDelaunay/_DelaunayMeshFaceBase2.js";
import type { _DelaunayMeshVertexBase2 } from "../constrainedDelaunay/_DelaunayMeshVertexBase2.js";
import type { _PreviousMesherLevel } from "../mesherLevel/_PreviousMesherLevel.js";
import { _RefinementPointStatus } from "../mesherLevel/_RefinementPointStatus.js";
import type { _TriangulationMesherLevelTraits2 } from "../mesherLevel/_TriangulationMesherLevelTraits2.js";
import { _PlanarConstructions } from "../planar/_PlanarConstructions.js";
import type { _HandlePair } from "../triangulationDataStructure/_HandlePair.js";
import { _TriangulationCwCcw2 } from "../triangulationDataStructure/_TriangulationCwCcw2.js";
import { _EncroachedSubsegmentsLevelBase } from "./_EncroachedSubsegmentsLevelBase.js";
import type { _EncroachmentCriterion } from "./_EncroachmentCriterion.js";
import { _SubsegmentClusters } from "./_SubsegmentClusters.js";

type Vertex = _DelaunayMeshVertexBase2;
type Face = _DelaunayMeshFaceBase2;
type Edge = _HandlePair<Face, number>;

const ccw = _TriangulationCwCcw2.ccw;
const cw = _TriangulationCwCcw2.cw;

/**
Base of the first level of the mesher, that is the one of the encroached subsegments. It handles
clusters, with the help of a `_SubsegmentClusters` object.

It is the level Edges_level_2 of section [RINE2007].4.1, that has two features for the small
angles of the input:
- The edges of the clusters are split at concentric shells, as described in section [RUPP1995].6
  (figure [RUPP1995].25) and section [SHEW2000].5 (figure [SHEW2000].11). See
  `refinementPointImpl` and `splitAtConcentricShell`.
- A cluster is not split when that would jeopardize the termination. It is the decision of the
  algorithm "Terminator" of section [SHEW2000].6. See `checkRefinementPointImpl`.
*/
export abstract class _EncroachedSubsegmentsLevelBaseWithClusters extends _EncroachedSubsegmentsLevelBase {
    /* --- private data --- */
    private readonly clusters: _SubsegmentClusters;

    private startVertexHasACluster = false;
    private endVertexHasACluster = false;
    private clusterSplit = false;
    private startCluster: _SubsegmentClusters.Cluster = new _SubsegmentClusters.Cluster();
    private endCluster: _SubsegmentClusters.Cluster = new _SubsegmentClusters.Cluster();
    private startClusterIndex = 0;
    private endClusterIndex = 0;

    // CONSTRUCTORS

    /// BORROW: `encroachmentCriterionRef`, `previousRef`: valid during the call
    public constructor(
        tr: _ConstrainedMesh,
        allClusters: _SubsegmentClusters,
        encroachmentCriterionRef: _EncroachmentCriterion,
        previousRef: _PreviousMesherLevel,
    ) {
        super(tr, encroachmentCriterionRef, previousRef);
        this.clusters = allClusters;
    }

    // FUNCTIONS NEEDED BY _MesherLevel OVERRIDDEN BY THIS CLASS.

    /**
    Point where an edge is split. It is the primitive `refinementPoint` of section [RINE2007].3.1,
    with the rule of section [SHEW2000].5: when one end of the edge is the apex of a cluster, the
    point is on one of the shells around it.

    When both ends are, the article chooses the shells of any of them. Here the edge is split at
    its midpoint, so each half only has one cluster.
    */
    public override refinementPointImpl(edge: Edge): Vector2Dd {
        this.startVertex = edge.getFirst()!.vertex(cw(edge.getSecond()!));
        this.endVertex = edge.getFirst()!.vertex(ccw(edge.getSecond()!));

        this.startVertexHasACluster = false;
        this.endVertexHasACluster = false;
        this.clusterSplit = false;

        // true below to remove startCluster and endCluster because they will
        // be restored by updateCluster(...).
        if (this.findStartCluster(this.startVertex, this.endVertex)) {
            if (this.findEndCluster(this.endVertex, this.startVertex)) {
                // both ends are clusters
                this.startVertexHasACluster = true;
                this.endVertexHasACluster = true;
                return this.maybeSnapToExistingVertex(
                    edge,
                    _PlanarConstructions.midpoint(this.startVertex.point(), this.endVertex.point()),
                );
            } else {
                // startVertex only is a cluster
                this.startVertexHasACluster = true;
                return this.maybeSnapToExistingVertex(
                    edge,
                    this.splitAtConcentricShell(this.startVertex, this.endVertex, this.startCluster),
                );
            }
        } else if (this.findEndCluster(this.endVertex, this.startVertex)) {
            // endVertex only is a cluster
            this.endVertexHasACluster = true;
            return this.maybeSnapToExistingVertex(
                edge,
                this.splitAtConcentricShell(this.endVertex, this.startVertex, this.endCluster),
            );
        } else {
            // no cluster

            return super.refinementPointImpl(edge);
        }
    }

    /**
    Adds to the one of the base class the update of the clusters of the edge: the half that is
    incident to the apex takes the place of the whole edge.
    */
    public override afterInsertionImpl(v: Vertex): void {
        super.afterInsertionImpl(v);
        if (this.startVertexHasACluster) {
            this.clusters.updateCluster(
                this.startCluster,
                this.startClusterIndex,
                this.startVertex!,
                this.endVertex!,
                v,
                this.clusterSplit,
            );
        }
        if (this.endVertexHasACluster) {
            this.clusters.updateCluster(
                this.endCluster,
                this.endClusterIndex,
                this.endVertex!,
                this.startVertex!,
                v,
                this.clusterSplit,
            );
        }
    }

    /**
    Tests if `p` encroaches upon the edges of the boundary of its zone, and pushes the encroached
    ones that can be split in the queue.

    `p` is the circumcenter of a bad triangle t = `z.parentFace`. If it encroaches upon some edge,
    it is rejected, and this method decides which of the encroached edges are split instead. It is
    the decision of the Terminator, from sections [SHEW2000].6 and [SHEW2002].6.3. In the
    pseudo-code of figure [SHEW2002].38, the method is lines 14 to 22 (see `isSplitPermitted`).

    r_g is the insertion radius of the grandparent of the new vertex. Line 19 of the pseudo-code
    also accepts the length of the shortest edge of t, that is simpler to find and is the one used
    here. It is never less than r_g, so it splits fewer clusters, and it may leave more skinny
    triangles.

    The results are the ones of section [RINE2007].4.1. With REJECTED, t stays in the queue for
    another try, as in line 24 of the pseudo-code. With REJECTED_FOREVER, t remains in the mesh. The
    article only drops it when no edge is split. Here the last encroached edge decides, so t may
    also be dropped when another one is split.

    With this decision the refinement always ends (theorem 3 of section [SHEW2000].6, and theorem
    11 of section [SHEW2002].6.3), and the angles that remain have a lower bound that depends on
    the smallest one of the input (theorem 4 of section [SHEW2000].6).
    */
    public override checkRefinementPointImpl(
        p: Vector2Dd,
        zone: _TriangulationMesherLevelTraits2.Zone,
    ): _RefinementPointStatus {
        let status = _RefinementPointStatus.PERMITTED;

        // r_g^2. p is the circumcenter of zone.parentFace.
        const squaredRg = this.shortestEdgeSquaredLength(zone.getParentFace()!);

        for (const boundaryEdge of zone.getBoundaryEdges()) {
            const fh = boundaryEdge.getFirst()!;
            const i = boundaryEdge.getSecond()!;

            if (fh.isConstrained(i) && this.encroachmentCriterion.isEncroached(this.triangulationRefImpl(), fh, i, p)) {
                const v1 = fh.vertex(cw(i));
                const v2 = fh.vertex(ccw(i));

                status = _RefinementPointStatus.REJECTED;

                const v1HasACluster = this.findStartCluster(v1, v2);
                const v2HasACluster = this.findEndCluster(v2, v1);

                if (
                    this.isSplitPermitted(
                        v1HasACluster,
                        v2HasACluster,
                        v2HasACluster ? this.endCluster : this.startCluster,
                        squaredRg,
                    )
                ) {
                    this.addEncroachedSubsegment(v1, v2);
                } else {
                    status = _RefinementPointStatus.REJECTED_FOREVER;
                }
            }
        }

        return status;
    }

    // Auxiliary functions to handle clusters.

    /** Puts the cluster of `[va,vb]` in `startCluster`, if there is one. */
    private findStartCluster(va: Vertex, vb: Vertex): boolean {
        /// OWN: released at the end of this function
        const found = this.clusters.getCluster(va, vb);
        if (found === null) {
            return false;
        }
        this.startCluster = found.getCluster();
        this.startClusterIndex = found.getPosition();
        return true;
    }

    /** Puts the cluster of `[va,vb]` in `endCluster`, if there is one. */
    private findEndCluster(va: Vertex, vb: Vertex): boolean {
        /// OWN: released at the end of this function
        const found = this.clusters.getCluster(va, vb);
        if (found === null) {
            return false;
        }
        this.endCluster = found.getCluster();
        this.endClusterIndex = found.getPosition();
        return true;
    }

    /**
    Whether an encroached edge is split. It is the subroutine SplitPermitted of figure
    [SHEW2002].38, lines 27 to 35, together with the test of the size of line 21. `cluster` is the
    one of the edge, when there is only one.

    The edge is split if one of these is true, with the names of section [SHEW2002].6.3:
    - Condition D: it does not belong to any cluster, or it has one at each end.
    - Condition B: the triangle is too large.
    - Conditions C and E: the edges of its cluster do not have the same length.
    - Condition A: r_min >= r_g, so the division does not create an edge shorter than the existing
      ones. Both are compared squared, and r_min is only known when the others are false.

    Condition F, that depends on the ancestors of the vertex, is optional in both articles, and it
    is not used.
    */
    private isSplitPermitted(
        v1HasACluster: boolean,
        v2HasACluster: boolean,
        cluster: _SubsegmentClusters.Cluster,
        squaredRg: number,
    ): boolean {
        const conditionD = v1HasACluster === v2HasACluster;
        if (conditionD) {
            return true;
        }

        const conditionB = this.isTriangleOversized;
        const conditionsCOrE = !cluster.isReduced();
        if (conditionB || conditionsCOrE) {
            return true;
        }

        const conditionA = cluster.getSquaredRmin() >= squaredRg;
        return conditionA;
    }

    private shortestEdgeSquaredLength(f: Face): number {
        const pa = f.vertex(0).point();
        const pb = f.vertex(1).point();
        const pc = f.vertex(2).point();

        const a = _PlanarConstructions.squaredDistance(pb, pc);
        const b = _PlanarConstructions.squaredDistance(pc, pa);
        const c = _PlanarConstructions.squaredDistance(pa, pb);

        const smallest = c < b ? c : b;
        return smallest < a ? smallest : a;
    }

    /**
    Point of the edge `va` `vb` that is on one of the concentric circular shells around the apex
    `va`. From section [RUPP1995].6, the radius of each shell doubles the one of the previous
    shell, and the edge is split at the one that is the nearest to its midpoint (figure
    [RUPP1995].25).

    `innerShellPoint` and `outerShellPoint` are on two consecutive shells, at each side of the
    midpoint, and `shellRadiusVector` goes from the apex to the one that is being found.

    The unit D of the radii D 2^i is a fixed constant in section [RUPP1995].6, and 1 in section
    [SHEW2000].5. Here it is the length of the shortest edge of the cluster, so the result does not
    depend on the unit of the coordinates. All the edges of the cluster get the same lengths, which
    is what the method needs. Once the cluster is reduced, its edges are split in half.
    */
    private splitAtConcentricShell(va: Vertex, vb: Vertex, c: _SubsegmentClusters.Cluster): Vector2Dd {
        this.clusterSplit = true;

        const a = va.point();
        const b = vb.point();

        if (c.isReduced()) {
            return _PlanarConstructions.midpoint(a, b);
        } else {
            const midpoint = _PlanarConstructions.midpoint(a, b);

            let shellRadiusVector = midpoint
                .subtract(a)
                .multiply(Math.sqrt(c.getMinimumSquaredLength() / _PlanarConstructions.squaredDistance(a, b)));

            let innerShellPoint: Vector2Dd;
            let outerShellPoint: Vector2Dd;

            do {
                innerShellPoint = a.add(shellRadiusVector);
                shellRadiusVector = shellRadiusVector.multiply(2);
                outerShellPoint = a.add(shellRadiusVector);
            } while (
                _PlanarConstructions.squaredDistance(a, outerShellPoint) <=
                _PlanarConstructions.squaredDistance(a, midpoint)
            );

            // The shell that is the closest one to the midpoint is the best one for splitting
            if (
                _PlanarConstructions.squaredDistance(innerShellPoint, midpoint) >
                _PlanarConstructions.squaredDistance(midpoint, outerShellPoint)
            ) {
                return outerShellPoint;
            }
            return innerShellPoint;
        }
    }
}

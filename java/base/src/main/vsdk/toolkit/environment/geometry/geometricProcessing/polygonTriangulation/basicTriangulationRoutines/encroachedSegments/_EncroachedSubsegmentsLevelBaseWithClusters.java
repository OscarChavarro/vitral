// Copyright (c) 2004-2005  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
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

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.encroachedSegments;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines._ConstrainedMesh;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshFaceBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshVertexBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.mesherLevel._RefinementPointStatus;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.mesherLevel._TriangulationMesherLevelTraits2.Zone;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar._PlanarConstructions;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._HandlePair;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._TriangulationCwCcw2;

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
public class _EncroachedSubsegmentsLevelBaseWithClusters extends _EncroachedSubsegmentsLevelBase {
    private final _SubsegmentClusters clusters;

    private boolean startVertexHasACluster;
    private boolean endVertexHasACluster;
    private boolean clusterSplit;
    private final _SubsegmentClusters.Cluster startCluster = new _SubsegmentClusters.Cluster();
    private final _SubsegmentClusters.Cluster endCluster = new _SubsegmentClusters.Cluster();
    private final int[] startClusterIndex = new int[1];
    private final int[] endClusterIndex = new int[1];

    public _EncroachedSubsegmentsLevelBaseWithClusters(
        _ConstrainedMesh tr, _SubsegmentClusters allClusters, _EncroachmentCriterion encroachmentCriterion) {
        super(tr, encroachmentCriterion);
        clusters = allClusters;
    }

    // FUNCTIONS NEEDED BY _MesherLevel OVERRIDDEN BY THIS CLASS.

    /**
    Point where an edge is split. It is the primitive `refinementPoint` of section [RINE2007].3.1,
    with the rule of section [SHEW2000].5: when one end of the edge is the apex of a cluster, the
    point is on one of the shells around it.

    When both ends are, the article chooses the shells of any of them. Here the edge is split at
    its midpoint, so each half only has one cluster.
    */
    @Override
    public Vector2Dd refinementPointImpl(_HandlePair<_DelaunayMeshFaceBase2, Integer> edge) {
        startVertex = edge.getFirst().vertex(_TriangulationCwCcw2.cw(edge.getSecond()));
        endVertex = edge.getFirst().vertex(_TriangulationCwCcw2.ccw(edge.getSecond()));

        startVertexHasACluster = false;
        endVertexHasACluster = false;
        clusterSplit = false;

        // true below to remove startCluster and endCluster because they will
        // be restored by updateCluster(...).
        if (clusters.getCluster(startVertex, endVertex, startCluster, startClusterIndex)) {
            if (clusters.getCluster(
                    endVertex, startVertex, endCluster, endClusterIndex)) { // both ends are clusters
                startVertexHasACluster = true;
                endVertexHasACluster = true;
                return maybeSnapToExistingVertex(
                    edge, _PlanarConstructions.midpoint(startVertex.point(), endVertex.point()));
            } else {
                // startVertex only is a cluster
                startVertexHasACluster = true;
                return maybeSnapToExistingVertex(
                    edge, splitAtConcentricShell(startVertex, endVertex, startCluster));
            }
        } else if (clusters.getCluster(endVertex, startVertex, endCluster, endClusterIndex)) {
            // endVertex only is a cluster
            endVertexHasACluster = true;
            return maybeSnapToExistingVertex(
                edge, splitAtConcentricShell(endVertex, startVertex, endCluster));
        } else {
            // no cluster

            return super.refinementPointImpl(edge);
        }
    }

    /**
    Adds to the one of the base class the update of the clusters of the edge: the half that is
    incident to the apex takes the place of the whole edge.
    */
    @Override
    public void afterInsertionImpl(_DelaunayMeshVertexBase2 v) {
        super.afterInsertionImpl(v);
        if (startVertexHasACluster)
            clusters.updateCluster(
                startCluster, startClusterIndex[0], startVertex, endVertex, v, clusterSplit);
        if (endVertexHasACluster)
            clusters.updateCluster(endCluster, endClusterIndex[0], endVertex, startVertex, v, clusterSplit);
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
    public _RefinementPointStatus checkRefinementPointImpl(Vector2Dd p, Zone z) {
        _RefinementPointStatus status = _RefinementPointStatus.PERMITTED;

        // r_g^2. p is the circumcenter of zone.parentFace.
        double squaredRg = shortestEdgeSquaredLength(z.getParentFace());

        for (int k = 0; k < z.getBoundaryEdges().size(); ++k) {
            _DelaunayMeshFaceBase2 fh = z.getBoundaryEdges().get(k).getFirst();
            int i = z.getBoundaryEdges().get(k).getSecond();

            if (fh.isConstrained(i) &&
                encroachmentCriterion.isEncroached(constrainedTriangulation, fh, i, p)) {
                _DelaunayMeshVertexBase2 v1 = fh.vertex(_TriangulationCwCcw2.cw(i));
                _DelaunayMeshVertexBase2 v2 = fh.vertex(_TriangulationCwCcw2.ccw(i));

                status = _RefinementPointStatus.REJECTED;

                boolean v1HasACluster = clusters.getCluster(v1, v2, startCluster, startClusterIndex);
                boolean v2HasACluster = clusters.getCluster(v2, v1, endCluster, endClusterIndex);

                if (isSplitPermitted(
                        v1HasACluster, v2HasACluster, v2HasACluster ? endCluster : startCluster, squaredRg))
                    addEncroachedSubsegment(v1, v2);
                else
                    status = _RefinementPointStatus.REJECTED_FOREVER;
            }
        }

        return status;
    }

    // Auxiliary functions to handle clusters.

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
    private boolean isSplitPermitted(
        boolean v1HasACluster, boolean v2HasACluster, _SubsegmentClusters.Cluster cluster, double squaredRg) {
        boolean conditionD = v1HasACluster == v2HasACluster;
        if (conditionD)
            return true;

        boolean conditionB = isTriangleOversized;
        boolean conditionsCOrE = !cluster.isReduced();
        if (conditionB || conditionsCOrE)
            return true;

        boolean conditionA = cluster.getSquaredRmin() >= squaredRg;
        return conditionA;
    }

    private double shortestEdgeSquaredLength(_DelaunayMeshFaceBase2 f) {
        Vector2Dd pa = f.vertex(0).point();
        Vector2Dd pb = f.vertex(1).point();
        Vector2Dd pc = f.vertex(2).point();

        double a = _PlanarConstructions.squaredDistance(pb, pc);
        double b = _PlanarConstructions.squaredDistance(pc, pa);
        double c = _PlanarConstructions.squaredDistance(pa, pb);

        double smallest = c < b ? c : b;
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
    private Vector2Dd splitAtConcentricShell(
        _DelaunayMeshVertexBase2 va, _DelaunayMeshVertexBase2 vb, _SubsegmentClusters.Cluster c) {
        clusterSplit = true;

        Vector2Dd a = va.point();
        Vector2Dd b = vb.point();

        if (c.isReduced()) {
            return _PlanarConstructions.midpoint(a, b);
        } else {
            Vector2Dd midpoint = _PlanarConstructions.midpoint(a, b);

            Vector2Dd shellRadiusVector = midpoint.subtract(a).multiply(
                Math.sqrt(c.getMinimumSquaredLength() / _PlanarConstructions.squaredDistance(a, b)));

            Vector2Dd innerShellPoint = a.add(shellRadiusVector);
            Vector2Dd outerShellPoint = new Vector2Dd(innerShellPoint);

            do {
                innerShellPoint = a.add(shellRadiusVector);
                shellRadiusVector = shellRadiusVector.multiply(2);
                outerShellPoint = a.add(shellRadiusVector);
            } while (_PlanarConstructions.squaredDistance(a, outerShellPoint) <=
                _PlanarConstructions.squaredDistance(a, midpoint));

            // The shell that is the closest one to the midpoint is the best one for splitting
            if (_PlanarConstructions.squaredDistance(innerShellPoint, midpoint) >
                _PlanarConstructions.squaredDistance(midpoint, outerShellPoint))
                return outerShellPoint;
            return innerShellPoint;
        }
    }
}

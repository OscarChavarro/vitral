// Copyright (c) 2004-2005  INRIA Sophia-Antipolis (France).
// Copyright (c) 2010       GeometryFactory Sarl (France)
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s)     : Laurent Rineau

// References:
// [SHEW2000] Shewchuk, J. R. "Mesh Generation for Domains with Small Angles".
//     Proc. 16th Annual Symposium on Computational Geometry, ACM, 2000, pp. 1-10.
// [SHEW2002] Shewchuk, J. R. "Delaunay Refinement Algorithms for Triangular
//     Mesh Generation". Computational Geometry 22(1-3), 2002, pp. 21-74.
// [RINE2007] Rineau, L. and Yvinec, M. "A generic software design for Delaunay
//     refinement meshing". Computational Geometry 38(1-2), 2007, pp. 100-110.

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.encroachedSegments;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines._ConstrainedMesh;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshFaceBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshVertexBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar._PlanarConstructions;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar._PlanarPredicates;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._FilterIterator;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._HandleMap;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._HandlePair;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._TriangulationCwCcw2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._TriangulationDsEdgeCirculator2;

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
public class _SubsegmentClusters {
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
    public static class Cluster {
        /** Is the cluster reduced? */
        private boolean reduced;

        /** the two vertices defining the smallest angle in the cluster. */
        private _HandlePair<_DelaunayMeshVertexBase2, _DelaunayMeshVertexBase2> smallestAngle;

        /**
        Square of r_min from section [SHEW2000].6, that is the minimum insertion radius of the
        vertices that would be added if all the edges of the cluster were split: the length of the
        shortest edge that would appear between them.
        */
        private double squaredRmin; // squaredRmin has no meaning if reduced=false

        /** Of the edges of the cluster. */
        private double minimumSquaredLength;

        /** Vertex of the cluster. */
        public static class Member {
            private final _DelaunayMeshVertexBase2 vertex;
            /** Has the corresponding segment already been split? */
            private boolean reduced;

            public Member(_DelaunayMeshVertexBase2 vertex, boolean reduced) {
                this.vertex = vertex;
                this.reduced = reduced;
            }

            public _DelaunayMeshVertexBase2 getVertex() {
                return vertex;
            }

            public boolean isReduced() {
                return reduced;
            }

            public void setReduced(boolean value) {
                reduced = value;
            }
        }

        private final ArrayList<Member> members;

        public Cluster() {
            reduced = false;
            smallestAngle = new _HandlePair<>(null, null);
            members = new ArrayList<>();
        }

        public Cluster(Cluster other) {
            this();
            set(other);
        }

        /** Copies another cluster, with new members. */
        public void set(Cluster other) {
            reduced = other.reduced;
            smallestAngle = other.smallestAngle;
            squaredRmin = other.squaredRmin;
            minimumSquaredLength = other.minimumSquaredLength;
            members.clear();
            for (int i = 0; i < other.members.size(); ++i) {
                Member member = other.members.get(i);
                members.add(new Member(member.getVertex(), member.isReduced()));
            }
        }

        /** Position of `v` among the members, or -1 if it is not one of them. */
        public int indexOf(_DelaunayMeshVertexBase2 v) {
            for (int i = 0; i < members.size(); ++i) {
                if (members.get(i).getVertex() == v)
                    return i;
            }
            return -1;
        }

        /** Adds `v` if it is not a member yet. */
        public void setReduced(_DelaunayMeshVertexBase2 v, boolean b) {
            int i = indexOf(v);
            if (i < 0)
                members.add(new Member(v, b));
            else
                members.get(i).setReduced(b);
        }

        public boolean areAllMembersReduced() {
            for (int i = 0; i < members.size(); ++i) {
                if (!members.get(i).isReduced())
                    return false;
            }
            return true;
        }

        public boolean isReduced() {
            return reduced;
        }

        public void setReduced(boolean value) {
            reduced = value;
        }

        public _HandlePair<_DelaunayMeshVertexBase2, _DelaunayMeshVertexBase2> getSmallestAngle() {
            return smallestAngle;
        }

        public void setSmallestAngle(_HandlePair<_DelaunayMeshVertexBase2, _DelaunayMeshVertexBase2> value) {
            smallestAngle = value;
        }

        public double getSquaredRmin() {
            return squaredRmin;
        }

        public void setSquaredRmin(double value) {
            squaredRmin = value;
        }

        public double getMinimumSquaredLength() {
            return minimumSquaredLength;
        }

        public void setMinimumSquaredLength(double value) {
            minimumSquaredLength = value;
        }

        public ArrayList<Member> getMembers() {
            return members;
        }
    }

    /** The triangulation itself. */
    private final _ConstrainedMesh triangulation;

    /**
    Map from a vertex to its list of Cluster.
    Each vertex can have several clusters.
    */
    private final _HandleMap<_DelaunayMeshVertexBase2, ArrayList<Cluster>> clusterMap;

    public _SubsegmentClusters(_ConstrainedMesh triangulation) {
        this.triangulation = triangulation;
        clusterMap = new _HandleMap<>(ArrayList::new);
    }

    /** For all vertices, calls createClustersOfVertex(). */
    public void createClusters() {
        clusterMap.clear();
        _FilterIterator<_DelaunayMeshVertexBase2> end = triangulation.finiteVerticesEnd();
        for (_FilterIterator<_DelaunayMeshVertexBase2> vit = triangulation.finiteVerticesBegin();
             !vit.equals(end); vit.increment()) {
            createClustersOfVertex(vit.get());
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
    private void createClustersOfVertex(_DelaunayMeshVertexBase2 v) {
        _IsEdgeConstrained test = new _IsEdgeConstrained(triangulation);

        _FilterCirculator begin = new _FilterCirculator(triangulation.incidentEdges(v), test);

        // This circulator represents all constrained edges around the
        // vertex v. An edge [v,v'] is represented by the vertex v'.

        if (begin.isNull())
            return; // if there is only one vertex

        _FilterCirculator current = new _FilterCirculator(begin);
        _FilterCirculator next = new _FilterCirculator(begin);
        _FilterCirculator clusterBegin = new _FilterCirculator(begin);
        next.increment(); // next is always just after current.
        if (current.equals(next))
            return;

        boolean inACluster = false;
        do {
            if (isSmallAngle(target(current).point(), v.point(), target(next).point())) {
                if (!inACluster) {
                    // at this point, current is the beginning of a cluster
                    inACluster = true;
                    clusterBegin = new _FilterCirculator(current);
                }
            } else {
                if (inACluster) {
                    // at this point, current is the end of a cluster and
                    // clusterBegin is its beginning
                    constructCluster(v, clusterBegin, current, new Cluster());
                    inACluster = false;
                }
            }
            current = new _FilterCirculator(next);
            next.increment();
        } while (!current.equals(begin));
        if (inACluster) {
            Cluster c = new Cluster();
            int[] it = new int[1];
            if (getCluster(v, target(begin), c, it)) {
                // get the cluster and erase it from the clusters map
                clusterMap.get(v).remove(it[0]);
                constructCluster(v, clusterBegin, begin, c);
            } else
                constructCluster(v, clusterBegin, current, new Cluster());
        }
    }

    /**
    Adds the sequence `[begin, end]` to the cluster `c` and adds it
    to the clusters of the vertex `v`.

    Creates a cluster with the edges from `begin` to `end`, or adds them to `c`. It finds the
    smallest angle, that gives r_min (section [SHEW2000].6), and the length of the shortest edge,
    that is the unit of its shells.
    */
    private void constructCluster(
        _DelaunayMeshVertexBase2 v, _FilterCirculator begin, _FilterCirculator end, Cluster initialCluster) {
        Cluster c = new Cluster(initialCluster);
        if (c.getMembers().isEmpty()) {
            c.setReduced(false);
            // c.squaredRmin is not initialized because
            // reduced=false!
            c.setMinimumSquaredLength(_PlanarConstructions.squaredDistance(v.point(), target(begin).point()));
            _FilterCirculator second = new _FilterCirculator(begin);
            second.increment();
            c.setSmallestAngle(new _HandlePair<>(target(begin), target(second)));
        }

        boolean allEdgesInCluster = begin.equals(end); // tell if all incident edges
            // are in the cluster
        Vector2Dd vp = v.point();

        double greatestCosine = squaredCosineOfAngleTimes4(
            c.getSmallestAngle().getFirst().point(), v.point(), c.getSmallestAngle().getSecond().point());

        boolean oneFullLoopIsNeeded = allEdgesInCluster;

        boolean stop = false;
        _FilterCirculator circ = new _FilterCirculator(begin);
        _FilterCirculator next = new _FilterCirculator(begin);
        while (!stop) {
            c.setReduced(target(circ), false);
            double l = _PlanarConstructions.squaredDistance(vp, target(circ).point());
            c.setMinimumSquaredLength(c.getMinimumSquaredLength() < l ? c.getMinimumSquaredLength() : l);

            if (!circ.equals(end) || oneFullLoopIsNeeded) {
                double cosine =
                    squaredCosineOfAngleTimes4(target(circ).point(), v.point(), target(next).point());
                if (cosine > greatestCosine) {
                    greatestCosine = cosine;
                    c.setSmallestAngle(new _HandlePair<>(target(circ), target(next)));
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

        clusterMap.get(v).add(c);
    }

    // Functions to manage clusters during the refinement process.

    /**
    Updates the cluster of `[va,vb]`, putting `vm` instead of `vb`.
    If reduction=false, the edge [va,vm] is not set reduced.
    */
    public void updateCluster(Cluster c, int it, _DelaunayMeshVertexBase2 va, _DelaunayMeshVertexBase2 vb,
        _DelaunayMeshVertexBase2 vm, boolean reduction) {
        clusterMap.get(va).remove(it);

        int vbIndex = c.indexOf(vb);
        if (vbIndex >= 0)
            c.getMembers().remove(vbIndex);
        c.setReduced(vm, reduction);

        if (!reduction) {
            for (int i = 0; i < c.getMembers().size(); ++i)
                c.getMembers().get(i).setReduced(false);
        }

        if (vb == c.getSmallestAngle().getFirst())
            c.setSmallestAngle(new _HandlePair<>(vm, c.getSmallestAngle().getSecond()));
        if (vb == c.getSmallestAngle().getSecond())
            c.setSmallestAngle(new _HandlePair<>(c.getSmallestAngle().getFirst(), vm));

        double l = _PlanarConstructions.squaredDistance(va.point(), vm.point());
        if (l < c.getMinimumSquaredLength())
            c.setMinimumSquaredLength(l);

        if (!c.isReduced() && c.areAllMembersReduced())
            c.setReduced(true);

        // "Because all the subsegments in the cluster have the same length, r_min depends upon the
        // smallest angle in the subsegment cluster" (section [SHEW2000].6). It is half of the distance
        // between the ends of the two edges that form that angle.
        if (c.isReduced())
            c.setSquaredRmin(_PlanarConstructions.squaredDistance(
                                c.getSmallestAngle().getFirst().point(), c.getSmallestAngle().getSecond().point()) /
                4);
        clusterMap.get(va).add(new Cluster(c));
    }

    /**
    Returns the cluster of `[va,vb]` in `c` and return true
    if it is in a cluster. Returns also in `it` its position
    among the clusters of `va`.
    */
    public boolean getCluster(_DelaunayMeshVertexBase2 va, _DelaunayMeshVertexBase2 vb, Cluster c, int[] it) {
        ArrayList<Cluster> clusters = clusterMap.get(va);

        for (it[0] = 0; it[0] < clusters.size(); ++it[0]) {
            if (clusters.get(it[0]).indexOf(vb) >= 0) {
                c.set(clusters.get(it[0]));
                return true;
            }
        }
        return false;
    }

    // Auxiliary functions that return a boolean.

    /**
    Tells if the angle <pleft, pmiddle, pright> is less than 60 degrees.
    Uses squaredCosineOfAngleTimes4() and used by
    createClustersOfVertex().

    Whether two edges are in the same cluster, that is, they form an angle of less than 60 degrees
    (section [SHEW2000].6): its cosine is larger than 1/2, so 4 cos^2 > 1.
    */
    public boolean isSmallAngle(Vector2Dd pleft, Vector2Dd pmiddle, Vector2Dd pright) {
        if (_PlanarPredicates.angle(pleft, pmiddle, pright) < 0)
            return false;
        if (_PlanarPredicates.orientation(pmiddle, pleft, pright) < 0)
            return false;

        double squaredCosineTimes4 = squaredCosineOfAngleTimes4(pleft, pmiddle, pright);

        if (squaredCosineTimes4 > 1) {
            return true; // the same cluster
        } else {
            return false; // another cluster
        }
    }

    // Helping computing functions

    /** Returns the squared cosine of the angle <pleft, pmiddle, pright> times 4. */
    private double squaredCosineOfAngleTimes4(Vector2Dd pb, Vector2Dd pa, Vector2Dd pc) {
        double a = _PlanarConstructions.squaredDistance(pb, pc);
        double b = _PlanarConstructions.squaredDistance(pa, pb);
        double c = _PlanarConstructions.squaredDistance(pa, pc);

        double num = a - (b + c);

        return (num * num) / (b * c);
    }

    private _DelaunayMeshVertexBase2 target(_TriangulationDsEdgeCirculator2 ec) {
        _HandlePair<_DelaunayMeshFaceBase2, Integer> edge = ec.get();
        return edge.getFirst().vertex(_TriangulationCwCcw2.ccw(edge.getSecond()));
    }
}

// Copyright (c) 2004-2006  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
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

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.encroachedSegments;

import java.util.ArrayDeque;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines._ConstrainedMesh;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshFaceBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshVertexBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._Triangulation2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.mesherLevel._FilteredQueueContainer;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.mesherLevel._NoOwnRefinementPointCheck;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.mesherLevel._RefinementPointStatus;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.mesherLevel._TriangulationMesherLevelTraits2.Zone;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar._PlanarBox;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar._PlanarConstructions;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar._PlanarPredicates;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar._PlanarSegment;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._FilterIterator;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._HandlePair;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._TriangulationCwCcw2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._TriangulationDsFaceCirculator2;

/**
Base of the first level of the mesher, that is the one of the encroached subsegments. It does not
handle clusters.

It is the rule that splits the encroached segments, "while any segment s is encroached upon,
SplitSeg(s)", of the algorithm DelaunayRefine in section [RUPP1995].2. As the level Edges_level
of section [RINE2007].3.2, it has the primitive methods of section [RINE2007].3.1 (see
`_MesherLevel`). It is also the subroutine SplitEncroachedSubsegments of figure [SHEW2002].39,
with the diametral circles, and the container is its queue of encroached subsegments.

The criterion defines which edges are encroached: `_DiametralCircleCriterion` or
`_CircleTestCriterion`. The container is a filtered queue of pairs of vertices (see
`_FilteredQueueContainer`).
*/
public class _EncroachedSubsegmentsLevelBase
    extends _FilteredQueueContainer<_HandlePair<_DelaunayMeshVertexBase2, _DelaunayMeshVertexBase2>,
        _HandlePair<_DelaunayMeshFaceBase2, Integer>> implements _NoOwnRefinementPointCheck {
    /**
    Edge that is being split, and whether the faces at each side of it are in the domain.
    `_EncroachedSubsegmentsLevelVisitor` stores it here, because the visitors are copied.
    */
    public static class SplitSubsegment {
        private _DelaunayMeshVertexBase2 startVertex;
        private _DelaunayMeshVertexBase2 endVertex;
        private boolean leftInDomain;
        private boolean rightInDomain;

        public SplitSubsegment() {
            startVertex = null;
            endVertex = null;
            leftInDomain = false;
            rightInDomain = false;
        }

        public SplitSubsegment(SplitSubsegment other) {
            startVertex = other.startVertex;
            endVertex = other.endVertex;
            leftInDomain = other.leftInDomain;
            rightInDomain = other.rightInDomain;
        }

        public _DelaunayMeshVertexBase2 getStartVertex() {
            return startVertex;
        }

        public void setStartVertex(_DelaunayMeshVertexBase2 value) {
            startVertex = value;
        }

        public _DelaunayMeshVertexBase2 getEndVertex() {
            return endVertex;
        }

        public void setEndVertex(_DelaunayMeshVertexBase2 value) {
            endVertex = value;
        }

        public boolean isLeftInDomain() {
            return leftInDomain;
        }

        public void setLeftInDomain(boolean value) {
            leftInDomain = value;
        }

        public boolean isRightInDomain() {
            return rightInDomain;
        }

        public void setRightInDomain(boolean value) {
            rightInDomain = value;
        }
    }

    /* --- protected data --- */

    /** The triangulation itself. */
    protected final _ConstrainedMesh constrainedTriangulation;

    /** Predicate to filter edges. */
    protected final _EncroachedSubsegmentsLevelBaseTypes.IsAConstrainedEdge isAConstrainedEdge;

    /** Says which edges are encroached. */
    protected final _EncroachmentCriterion encroachmentCriterion;

    protected _DelaunayMeshVertexBase2 startVertex;
    protected _DelaunayMeshVertexBase2 endVertex;

    protected boolean isTriangleOversized = false;

    protected SplitSubsegment splitSubsegment = new SplitSubsegment();

    public _EncroachedSubsegmentsLevelBase(
        _ConstrainedMesh constrainedTriangulation, _EncroachmentCriterion encroachmentCriterion) {
        super(new _EncroachedSubsegmentsLevelBaseTypes.IsAConstrainedEdge(constrainedTriangulation));
        this.constrainedTriangulation = constrainedTriangulation;
        isAConstrainedEdge =
            new _EncroachedSubsegmentsLevelBaseTypes.IsAConstrainedEdge(constrainedTriangulation);
        this.encroachmentCriterion = encroachmentCriterion;
    }

    public SplitSubsegment getSplitSubsegment() {
        return splitSubsegment;
    }

    public void setSplitSubsegment(SplitSubsegment subsegment) {
        splitSubsegment = new SplitSubsegment(subsegment);
    }

    /** Lines 3 to 5 of figure [SHEW2002].38: the edges that are encroached at the beginning. */
    protected void scanSubsegments() {
        if (constrainedTriangulation.dimension() < 2)
            return;

        // general case (no constraint hierarchy)

        _FilterIterator<_HandlePair<_DelaunayMeshFaceBase2, Integer>> end =
            constrainedTriangulation.finiteEdgesEnd();
        for (_FilterIterator<_HandlePair<_DelaunayMeshFaceBase2, Integer>> ei =
                 constrainedTriangulation.finiteEdgesBegin();
             !ei.equals(end); ei.increment()) {
            _HandlePair<_DelaunayMeshFaceBase2, Integer> edge = ei.get();
            if (edge.getFirst().isConstrained(edge.getSecond()) &&
                encroachmentCriterion.isEncroached(constrainedTriangulation, edge.getFirst(), edge.getSecond())) {
                addEncroachedSubsegment(edge);
            }
        }
    }

    // HELPING FUNCTIONS

    // void clear() // implemented in the container base class

    /** Whether the face that is being refined is too large: condition B of section [SHEW2002].6.3. */
    public void setTriangleOversized(boolean b) {
        isTriangleOversized = b; // used in _EncroachedSubsegmentsLevelBaseWithClusters
    }

    // Functions that this level must declare.

    public _ConstrainedMesh triangulationRefImpl() {
        return constrainedTriangulation;
    }

    public boolean isFlippable(_DelaunayMeshFaceBase2 fh, int i) {
        boolean result = constrainedTriangulation.isFlippable(fh, i);
        return result;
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
    public Zone conflictsZoneImpl(Vector2Dd p, _HandlePair<_DelaunayMeshFaceBase2, Integer> edge) {
        Zone zone = new Zone();

        _DelaunayMeshFaceBase2 f = edge.getFirst();
        int i = edge.getSecond();
        _DelaunayMeshVertexBase2 va = f.vertex(_TriangulationCwCcw2.ccw(i));
        _DelaunayMeshVertexBase2 vb = f.vertex(_TriangulationCwCcw2.cw(i));

        _Triangulation2.LocateType[] locateType = new _Triangulation2.LocateType[1];
        int[] locatedIndex = new int[1];
        zone.setLocatedFace(triangulationRefImpl().locate(p, locateType, locatedIndex, edge.getFirst()));
        zone.setLocateType(locateType[0]);
        zone.setLocatedIndex(locatedIndex[0]);

        _DelaunayMeshFaceBase2 n = f.neighbor(i);

        boolean fDoesConflict =
            (zone.getLocateType() == _Triangulation2.LocateType.EDGE) || triangulationRefImpl().testConflict(p, f);

        boolean nDoesConflict =
            (zone.getLocateType() == _Triangulation2.LocateType.EDGE) || triangulationRefImpl().testConflict(p, n);

        if (zone.getLocateType() == _Triangulation2.LocateType.VERTEX) {
            _DelaunayMeshVertexBase2 v = zone.getLocatedFace().vertex(zone.getLocatedIndex());
            // restore the constrained Delaunay property by edge flips around v
            { // first: flip edges incident to v
                _DelaunayMeshFaceBase2 fh = v.face();
                _DelaunayMeshFaceBase2 start = fh;
                do {
                    int edgeIndex = _TriangulationCwCcw2.cw(fh.index(v));
                    _DelaunayMeshVertexBase2 w = fh.vertex(_TriangulationCwCcw2.cw(edgeIndex));
                    if (w == va || w == vb) {
                        // do not flip the edges [va, v] and [vb, v]
                        break;
                    }
                    if (isFlippable(fh, edgeIndex)) {
                        triangulationRefImpl().flip(fh, edgeIndex);
                        zone.getEdgesToFlip().add(new _HandlePair<_DelaunayMeshFaceBase2, Integer>(fh, edgeIndex));
                        fh = fh.neighbor(edgeIndex);
                        edgeIndex = _TriangulationCwCcw2.cw(fh.index(v));
                    }
                    fh = fh.neighbor(edgeIndex);
                } while (fh != start);
            }
            // then collect the conflict zone by a BFS, trying to flip edges around v
            ArrayDeque<_HandlePair<_DelaunayMeshFaceBase2, Integer>> edgesToFlip = new ArrayDeque<>();
            _TriangulationDsFaceCirculator2 circ = triangulationRefImpl().incidentFaces(v);
            _TriangulationDsFaceCirculator2 done = new _TriangulationDsFaceCirculator2(circ);
            do {
                zone.getFaces().add(circ.handle());
                int edgeIndex = circ.handle().index(v);
                if (isFlippable(circ.handle(), edgeIndex)) {
                    edgesToFlip.push(
                        new _HandlePair<_DelaunayMeshFaceBase2, Integer>(circ.handle(), edgeIndex));
                } else {
                    zone.getBoundaryEdges().add(
                        new _HandlePair<_DelaunayMeshFaceBase2, Integer>(circ.handle(), edgeIndex));
                }
                circ.increment();
            } while (!circ.equals(done));

            while (!edgesToFlip.isEmpty()) {
                _HandlePair<_DelaunayMeshFaceBase2, Integer> edgeToFlip = edgesToFlip.peekFirst();
                _DelaunayMeshFaceBase2 face = edgeToFlip.getFirst();
                int edgeIndex = edgeToFlip.getSecond();

                _DelaunayMeshFaceBase2 neighbor = face.neighbor(edgeIndex);
                zone.getFaces().add(neighbor);
                triangulationRefImpl().flip(face, edgeIndex);
                zone.getEdgesToFlip().add(new _HandlePair<_DelaunayMeshFaceBase2, Integer>(face, edgeIndex));
                if (!isFlippable(face, edgeIndex)) {
                    edgesToFlip.pop();
                } else {
                    zone.getBoundaryEdges().add(new _HandlePair<_DelaunayMeshFaceBase2, Integer>(face, edgeIndex));
                }

                int neighborIndex = neighbor.index(face.vertex(edgeIndex));
                if (isFlippable(neighbor, neighborIndex)) {
                    edgesToFlip.push(
                        new _HandlePair<_DelaunayMeshFaceBase2, Integer>(neighbor, neighborIndex));
                } else {
                    zone.getBoundaryEdges().add(
                        new _HandlePair<_DelaunayMeshFaceBase2, Integer>(neighbor, neighborIndex));
                }
            }
            for (int k = zone.getEdgesToFlip().size() - 1; k >= 0; --k) {
                _DelaunayMeshFaceBase2 face = zone.getEdgesToFlip().get(k).getFirst();
                int edgeIndex = zone.getEdgesToFlip().get(k).getSecond();
                int newI = edgeIndex;
                for (int turn = 0; turn < 3 + 8; ++turn) {
                    newI = _TriangulationCwCcw2.ccw(newI);
                    triangulationRefImpl().flip(face, newI);
                }
            }
            return zone;
        }

        if (!fDoesConflict && !nDoesConflict) {
            return zone;
        }

        if (fDoesConflict) {
            zone.getFaces().add(f);
        }

        int ni = triangulationRefImpl().tds().mirrorIndex(f, i);

        if (nDoesConflict) {
            zone.getFaces().add(n);
            if (!fDoesConflict) {
                zone.getBoundaryEdges().add(new _HandlePair<_DelaunayMeshFaceBase2, Integer>(f, i));
            }
        } else {
            zone.getBoundaryEdges().add(new _HandlePair<_DelaunayMeshFaceBase2, Integer>(n, ni));
        }

        if (fDoesConflict) {
            triangulationRefImpl().propagateConflicts(
                p, f, _TriangulationCwCcw2.ccw(i), zone.getFaces(), zone.getBoundaryEdges());
            triangulationRefImpl().propagateConflicts(
                p, f, _TriangulationCwCcw2.cw(i), zone.getFaces(), zone.getBoundaryEdges());
        }

        if (nDoesConflict) {
            triangulationRefImpl().propagateConflicts(
                p, n, _TriangulationCwCcw2.ccw(ni), zone.getFaces(), zone.getBoundaryEdges());
            triangulationRefImpl().propagateConflicts(
                p, n, _TriangulationCwCcw2.cw(ni), zone.getFaces(), zone.getBoundaryEdges());
        }
        return zone;
    }

    /** Second part of the Bowyer-Watson insertion: joins the boundary of the hole with p. */
    public _DelaunayMeshVertexBase2 insertImpl(Vector2Dd p, Zone zone) {
        if (zone.getLocateType() == _Triangulation2.LocateType.VERTEX) {
            for (int k = 0; k < zone.getEdgesToFlip().size(); ++k) {
                _HandlePair<_DelaunayMeshFaceBase2, Integer> edgeToFlip = zone.getEdgesToFlip().get(k);
                triangulationRefImpl().flip(edgeToFlip.getFirst(), edgeToFlip.getSecond());
            }
            return zone.getLocatedFace().vertex(zone.getLocatedIndex());
        }
        _DelaunayMeshVertexBase2 v = triangulationRefImpl().starHole(p, zone.getBoundaryEdges(), zone.getFaces());
        return v;
    }

    /**
     Scans all constrained edges and put them in the queue if they are
          encroached. It is the primitive scan_triangulation of section
          [RINE2007].3.1.
    */
    public void scanTriangulationImpl() {
        clear();
        scanSubsegments();
    }

    // Tells if the queue of encroached subsegments is empty or not.
    // boolean isToBeRefinedEmptyImpl() // implemented in the container base class

    // Get the next encroached subsegment.
    // Edge getNextElementImpl() // implemented in the container base class

    // Pop the first edge of the queue.
    // void popNextElementImpl() // implemented in the container base class

    /**
     This version computes the refinement point without handling
          clusters. The refinement point of an edge is just the middle point of
          the segment, as in the subroutine SplitSeg of section [RUPP1995].2.
          Saves the handles of the edge that will be split.
          This function is overridden in `_EncroachedSubsegmentsLevelBaseWithClusters`.
    */
    public Vector2Dd refinementPointImpl(_HandlePair<_DelaunayMeshFaceBase2, Integer> edge) {
        startVertex = edge.getFirst().vertex(_TriangulationCwCcw2.cw(edge.getSecond()));
        endVertex = edge.getFirst().vertex(_TriangulationCwCcw2.ccw(edge.getSecond()));

        Vector2Dd p = _PlanarConstructions.midpoint(startVertex.point(), endVertex.point());

        return maybeSnapToExistingVertex(edge, p);
    }

    /** Vertex that encroaches an edge and its squared distance to it. */
    public static class EncroachingVertex {
        private final _DelaunayMeshVertexBase2 vertex;
        private final double squaredDistance;

        public EncroachingVertex(_DelaunayMeshVertexBase2 vertex, double squaredDistance) {
            this.vertex = vertex;
            this.squaredDistance = squaredDistance;
        }

        public _DelaunayMeshVertexBase2 getVertex() {
            return vertex;
        }

        public double getSquaredDistance() {
            return squaredDistance;
        }
    }

    /** The vertex is null if the edge is not encroached by its neighbors. */
    public EncroachingVertex getClosestEncroachingVertex(
        _HandlePair<_DelaunayMeshFaceBase2, Integer> initialEdge) {
        _HandlePair<_DelaunayMeshFaceBase2, Integer> e = initialEdge;
        EncroachingVertex result = new EncroachingVertex(null, 0);
        _DiametralCircleCriterion diametralCircleCriterion = new _DiametralCircleCriterion();

        for (int i = 0; i < 2; ++i, e = constrainedTriangulation.mirrorEdge(e)) {
            _DelaunayMeshFaceBase2 c = e.getFirst();
            int index = e.getSecond();
            if (constrainedTriangulation.isInfinite(c))
                continue;
            _DelaunayMeshVertexBase2 v = c.vertex(index);
            Vector2Dd p = v.point();
            if (!diametralCircleCriterion.isEncroached(constrainedTriangulation, c, index, p))
                continue;
            _DelaunayMeshVertexBase2 va = e.getFirst().vertex(_TriangulationCwCcw2.cw(e.getSecond()));
            _DelaunayMeshVertexBase2 vb = e.getFirst().vertex(_TriangulationCwCcw2.ccw(e.getSecond()));
            _PlanarSegment ab = new _PlanarSegment(va.point(), vb.point());
            double heightSquared = _PlanarConstructions.squaredDistance(p, ab);
            if (result.getVertex() == null || heightSquared < result.getSquaredDistance()) {
                result = new EncroachingVertex(c.vertex(index), heightSquared);
            }
        }
        return result;
    }

    /**
    Replaces the refinement point by the vertex that encroaches upon the edge, when that vertex is
    on the edge except for the rounding errors. It avoids new vertices that are almost at the
    position of another one. It is not in the articles, that have exact coordinates.
    */
    public Vector2Dd maybeSnapToExistingVertex(
        _HandlePair<_DelaunayMeshFaceBase2, Integer> edge, Vector2Dd p) {
        {
            _DelaunayMeshVertexBase2 va = edge.getFirst().vertex(_TriangulationCwCcw2.cw(edge.getSecond()));
            _DelaunayMeshVertexBase2 vb = edge.getFirst().vertex(_TriangulationCwCcw2.ccw(edge.getSecond()));

            EncroachingVertex closestEncroachingVertex = getClosestEncroachingVertex(edge);
            if (closestEncroachingVertex.getVertex() == null) {
                return p;
            }
            double edgeLengthSquared = _PlanarConstructions.squaredDistance(va.point(), vb.point());
            if (closestEncroachingVertex.getSquaredDistance() * 10000 > edgeLengthSquared) {
                return p;
            }

            // here, the angle is smaller than approx 0.5 degree, and the distance is very small
            // so we consider that the point is aligned with ab

            _PlanarBox box = new _PlanarBox(closestEncroachingVertex.getVertex().point());
            box.dilate(4);
            if (_PlanarPredicates.intersects(box, new _PlanarSegment(va.point(), vb.point()))) {
                return new Vector2Dd(closestEncroachingVertex.getVertex().point());
            }
        }
        return p;
    }

    /** Unmark as constrained. */
    public void beforeConflictsImpl(_HandlePair<_DelaunayMeshFaceBase2, Integer> e, Vector2Dd p) {
        setConstraintAtBothSides(e, false);
    }

    /** Remark as constrained. */
    public void afterNoInsertionImpl(_HandlePair<_DelaunayMeshFaceBase2, Integer> e, Vector2Dd p, Zone zone) {
        setConstraintAtBothSides(e, true);
    }

    /** Does nothing. */
    public void beforeInsertionImpl(_HandlePair<_DelaunayMeshFaceBase2, Integer> e, Vector2Dd p, Zone zone) {}

    /**
    Scans the edges of the star boundary, and pushes the encroached ones in the queue.

    It is the primitive after_insertion of section [RINE2007].3.1. The edges that may be encroached
    by the new vertex v are the ones opposite to it in its triangles (lines 50 to 53 of the
    subroutine NewVertex in figure [SHEW2002].39). The two halves of the split edge are also tested
    (lines 46 to 49 of the same figure). It is a local update, as proposed in section [RUPP1995].6.
    */
    public void afterInsertionImpl(_DelaunayMeshVertexBase2 v) {
        // @todo Perhaps we should remove destroyed edges too.
        // @warning This code has been rewritten!

        _TriangulationDsFaceCirculator2 fc = constrainedTriangulation.incidentFaces(v);
        _TriangulationDsFaceCirculator2 fcbegin = new _TriangulationDsFaceCirculator2(fc);
        if (fc.isEmpty())
            return;

        do {
            int i = fc.handle().index(v);
            if (fc.handle().isConstrained(i) &&
                encroachmentCriterion.isEncroached(constrainedTriangulation, fc.handle(), i))
                addEncroachedSubsegment(new _HandlePair<_DelaunayMeshFaceBase2, Integer>(fc.handle(), i));
            fc.increment();
        } while (!fc.equals(fcbegin));

        // We know that isEdge must return true, and that it will assign something to fh and index
        _DelaunayMeshFaceBase2[] fh = new _DelaunayMeshFaceBase2[1];
        int[] index = new int[1];

        constrainedTriangulation.isEdge(startVertex, v, fh, index);

        fh[0].setConstraint(index[0], true);
        fh[0].neighbor(index[0]).setConstraint(
            triangulationRefImpl().tds().mirrorIndex(fh[0], index[0]), true);

        constrainedTriangulation.isEdge(endVertex, v, fh, index);

        fh[0].setConstraint(index[0], true);
        fh[0].neighbor(index[0]).setConstraint(
            triangulationRefImpl().tds().mirrorIndex(fh[0], index[0]), true);

        if (encroachmentCriterion.isEncroached(constrainedTriangulation, startVertex, v))
            addEncroachedSubsegment(startVertex, v);

        if (encroachmentCriterion.isEncroached(constrainedTriangulation, endVertex, v))
            addEncroachedSubsegment(endVertex, v);
    }

    @Override
    public _RefinementPointStatus checkOwnRefinementPointImpl(Vector2Dd p, Zone zone) {
        return _NoOwnRefinementPointCheck.super.checkOwnRefinementPointImpl(p, zone);
    }

    public _PlanarSegment geometryImpl(_HandlePair<_DelaunayMeshFaceBase2, Integer> e) {
        return constrainedTriangulation.geometry(e);
    }

    public boolean areGeometriesEqualImpl(_PlanarSegment geometry, _PlanarSegment other) {
        return geometry.equals(other);
    }

    // Auxiliary functions

    protected void setConstraintAtBothSides(
        _HandlePair<_DelaunayMeshFaceBase2, Integer> e, boolean isConstrained) {
        _HandlePair<_DelaunayMeshFaceBase2, Integer> mirror = triangulationRefImpl().mirrorEdge(e);
        e.getFirst().setConstraint(e.getSecond(), isConstrained);
        mirror.getFirst().setConstraint(mirror.getSecond(), isConstrained);
    }

    /** Add an edge `e` in the queue. */
    protected void addEncroachedSubsegment(_HandlePair<_DelaunayMeshFaceBase2, Integer> e) {
        _DelaunayMeshVertexBase2 va = e.getFirst().vertex(_TriangulationCwCcw2.cw(e.getSecond()));
        _DelaunayMeshVertexBase2 vb = e.getFirst().vertex(_TriangulationCwCcw2.ccw(e.getSecond()));
        addBadElement(new _HandlePair<>(va, vb)); // see the container
    }

    /** Add an edge `(va, vb)` in the queue. */
    protected void addEncroachedSubsegment(_DelaunayMeshVertexBase2 va, _DelaunayMeshVertexBase2 vb) {
        addBadElement(new _HandlePair<>(va, vb)); // see the container
    }
}

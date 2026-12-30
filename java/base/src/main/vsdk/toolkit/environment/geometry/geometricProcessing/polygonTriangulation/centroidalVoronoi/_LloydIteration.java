// Copyright (c) 2009-2013 INRIA Sophia-Antipolis (France),
//               2014-2015 GeometryFactory (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s) : Jane Tournois, Raul Gallegos, Pierre Alliez, Stéphane Tayeb
//

// References:
// [LLOY1982] Lloyd, S. P. "Least Squares Quantization in PCM". IEEE
//     Transactions on Information Theory 28(2), 1982, pp. 129-137.
// [DU1999] Du, Q., Faber, V. and Gunzburger, M. "Centroidal Voronoi
//     Tessellations: Applications and Algorithms". SIAM Review 41(4), 1999,
//     pp. 637-676.
// [TOUR2010b] Tournois, J., Alliez, P. and Devillers, O. "2D Centroidal Voronoi
//     Tessellations with Constraints". Numerical Mathematics: Theory, Methods
//     and Applications 3(2), 2010, pp. 212-222.

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.centroidalVoronoi;

import java.util.ArrayList;
import java.util.TreeSet;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines._ConstrainedMesh;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines._PlanarPointKey;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshFaceBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshVertexBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar._PlanarPredicates;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._FilterIterator;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._TriangulationDsFaceCirculator2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.delaunayRefinement._DelaunayTerminator;

/**
Iterative optimizer of the positions of the vertices of a mesh. With `_CentroidRelocation` as its
move function, it is Lloyd's method as described in section [DU1999].5.2, applied to a
triangulation with constraints as described in section [TOUR2010b].3.

Correspondence with [DU1999].5.2:
- step 0, the initial points: the vertices of the mesh that is received.
- step 1, the Voronoi tessellation: `updateMesh`, that updates its dual, and
  `updateBlindFaces`. The cells are built one by one, when they are needed.
- step 2, the centroids are the new points: `computeMoves`.
- step 3, the convergence criterion: `checkConvergence`.

It is the "Method I" of section [LLOY1982].VI, that is defined in one dimension and alternates
two conditions: the generators are the centroids of their cells (section [LLOY1982].IV), and the
cells have the points that are closer to their generator than to the others (section
[LLOY1982].V), that is, they are the ones of the Voronoi diagram. Neither of the two steps
increases the energy, but its limit may be a local minimum, or even a saddle point, instead of
the absolute minimum (section [LLOY1982].VI, with examples in appendix B of the article).
*/
public class _LloydIteration {
    private static class Move {
        private final _DelaunayMeshVertexBase2 vertex;
        private final Vector2Dd position;

        public Move(_DelaunayMeshVertexBase2 vertex, Vector2Dd position) {
            this.vertex = vertex;
            this.position = position;
        }

        public _DelaunayMeshVertexBase2 getVertex()
        {
            return vertex;
        }

        public Vector2Dd getPosition()
        {
            return position;
        }
    }

    // -----------------------------------
    // Private data
    // -----------------------------------
    private final _ConstrainedMesh cdt;
    private final double squaredFreezeRatio;
    private final double convergenceRatio;
    private final _CentroidRelocation moveFunction;
    private final _MeshSizingField sizingField;
    private ArrayList<Vector2Dd> seeds;
    private boolean seedsMark;
    private final TreeSet<_PlanarPointKey> frozenPoints;

    private final ArrayList<Double> bigMoves;

    /** There is not any criterion when its ratio is 0. */
    public _LloydIteration(_ConstrainedMesh cdt, double convergenceRatio, double freezeRatio) {
        this.cdt = cdt;
        squaredFreezeRatio = freezeRatio * freezeRatio;
        this.convergenceRatio = convergenceRatio;
        moveFunction = new _CentroidRelocation();
        sizingField = new _MeshSizingField(cdt);
        seeds = new ArrayList<>();
        seedsMark = false;
        frozenPoints = new TreeSet<>();
        bigMoves = new ArrayList<>();
    }

    /** The components that contain a seed are marked with `mark`. */
    public void setSeeds(ArrayList<Vector2Dd> seeds, boolean mark) {
        this.seeds = new ArrayList<>(seeds);
        seedsMark = mark;
    }

    /** The vertices at these positions do not move. It is not in CGAL. */
    public void setFrozenPoints(ArrayList<Vector2Dd> points) {
        frozenPoints.clear();
        for (int i = 0; i < points.size(); ++i)
            frozenPoints.add(new _PlanarPointKey(points.get(i).x(), points.get(i).y()));
    }

    /**
    Alternates the relocation of all the vertices to the centroids of their cells and the update
    of the triangulation, as described in sections [DU1999].5.2 and [TOUR2010b].3. The vertices
    with incident constraints do not move.

    There are three stop criteria besides the number of iterations. `checkConvergence` is an
    adaptation of the one of section [TOUR2010b].3. The other two are not in the articles, and
    depend on the vertices that are frozen because they hardly move: the process stops when there
    is not any vertex left to move, or when the ones left are less than 1% and their number does
    not change.
    */
    public void apply(int numberOfIterations) {
        // Fill list containing moving vertices
        ArrayList<_DelaunayMeshVertexBase2> movingVertices = new ArrayList<>();
        _FilterIterator<_DelaunayMeshVertexBase2> end = cdt.finiteVerticesEnd();
        for (_FilterIterator<_DelaunayMeshVertexBase2> vit = cdt.finiteVerticesBegin(); !vit.equals(end);
             vit.increment()) {
            if (!cdt.areThereIncidentConstraints(vit.get()) &&
                !frozenPoints.contains(new _PlanarPointKey(vit.get().point().x(), vit.get().point().y())))
                movingVertices.add(vit.get());
        }

        double initialNumberOfVertices = (double) movingVertices.size();

        // Initialize big moves (stores the largest moves)
        bigMoves.clear();
        int bigMovesSize = Math.max(1, movingVertices.size() / 100);
        for (int i = 0; i < bigMovesSize; ++i)
            bigMoves.add(0.0);

        int numberOfMovedVertices = -1;

        // Iterate
        for (int i = 0; i < numberOfIterations; ++i) {
            beforeMove();

            // Compute move for each vertex
            ArrayList<Move> moves = computeMoves(movingVertices);

            // Pb with Freeze : sometimes a few vertices continue moving indefinitely
            // if the nb of moving vertices is < 2% of total nb AND does not decrease
            if (squaredFreezeRatio > 0. && numberOfMovedVertices >= 0 &&
                numberOfMovedVertices < 0.01 * initialNumberOfVertices &&
                numberOfMovedVertices == movingVertices.size()) {
                // we should stop because we are
                // probably entering an infinite instable loop
                break;
            }

            if (checkConvergence())
                break;

            // Update mesh with those moves
            updateMesh(moves);
            numberOfMovedVertices = movingVertices.size();

            afterMove();
        }

        afterAllMoves();
    }

    /**
    Returns moves for vertices of list `movingVertices`, that only keeps the ones that are still
    moving.
    */
    private ArrayList<Move> computeMoves(ArrayList<_DelaunayMeshVertexBase2> movingVertices) {
        // Store new location of points which have to move
        ArrayList<Move> moves = new ArrayList<>();
        moves.ensureCapacity(movingVertices.size());

        // reset worst_move list
        for (int i = 0; i < bigMoves.size(); ++i)
            bigMoves.set(i, 0.0);

        // Get move for each moving vertex
        ArrayList<_DelaunayMeshVertexBase2> stillMoving = new ArrayList<>();
        for (int i = 0; i < movingVertices.size(); ++i) {
            _DelaunayMeshVertexBase2 oldv = movingVertices.get(i);
            Vector2Dd move = computeMove(oldv);

            if (!_PlanarPredicates.areEqual(move, new Vector2Dd())) {
                moves.add(new Move(oldv, oldv.point().add(move)));
                stillMoving.add(oldv);
            } else if (!(squaredFreezeRatio > 0.)) // freezing OFF
                stillMoving.add(oldv);
        }
        movingVertices.clear();
        movingVertices.addAll(stillMoving);
        return moves;
    }

    /**
    Returns the move for vertex `v`.

    `squaredMoveRatio` is the square of the move ratio mr(x) = |x - x*| / diameter(V) from
    section [TOUR2010b].3, but relative to the smallest circumradius of the incident faces, that
    is cheaper to find than the diameter of the cell V. A vertex with a ratio under the freeze
    bound is not moved any more, which is not in the article.
    */
    private Vector2Dd computeMove(_DelaunayMeshVertexBase2 v) {
        // Get move from move function
        Vector2Dd move = moveFunction.apply(v, cdt, sizingField);

        double squaredLocalSize = minimumSquaredCircumradius(v);
        if (0 == squaredLocalSize)
            return new Vector2Dd();

        double squaredMoveRatio = move.lengthSquared() / squaredLocalSize;

        // Move point only if displacement is big enough w.r.t. local size
        if (squaredMoveRatio < squaredFreezeRatio)
            return new Vector2Dd();

        // Update big moves
        updateBigMoves(squaredMoveRatio);

        return move;
    }

    /** Returns the minimum cicumradius length of faces incident to `v`. */
    private double minimumSquaredCircumradius(_DelaunayMeshVertexBase2 v) {
        _TriangulationDsFaceCirculator2 face = cdt.incidentFaces(v);
        _TriangulationDsFaceCirculator2 end = new _TriangulationDsFaceCirculator2(face);

        // Get first face sq_circumradius_length
        // Initialize min
        double minimumSquaredRadius = Double.MAX_VALUE;
        // Find the minimum value
        do {
            if (!cdt.isInfinite(face.handle())) {
                double sqr = squaredCircumradius(face.handle());
                if (sqr < minimumSquaredRadius)
                    minimumSquaredRadius = sqr;
            }
            face.increment();
        } while (!face.equals(end));

        return minimumSquaredRadius;
    }

    private double squaredCircumradius(_DelaunayMeshFaceBase2 f) {
        Vector2Dd cc = cdt.circumcenter(f);
        Vector2Dd p0 = f.vertex(0).point();
        return cc.subtract(p0).lengthSquared();
    }

    /** update bigMoves list, from the largest to the smallest, with newSquaredMoveRatio value */
    private void updateBigMoves(double newSquaredMoveRatio) {
        int last = bigMoves.size() - 1;
        if (newSquaredMoveRatio > bigMoves.get(last)) {
            // Remove last value
            bigMoves.remove(last);

            // Insert value at the right place
            int position = 0;
            while (position < last && !(bigMoves.get(position) < newSquaredMoveRatio))
                ++position;

            bigMoves.add(position, newSquaredMoveRatio);
        }
    }

    /**
    Convergence criterion. The one of section [TOUR2010b].3 stops when the largest move ratio of
    all the generators is less than p, with a typical value of 1%. Here it is the mean of the 1%
    of the moves with the largest ratios that has to be less than `convergenceRatio`.
    */
    private boolean checkConvergence() {
        double sum = 0;
        for (int i = 0; i < bigMoves.size(); ++i)
            sum += Math.sqrt(bigMoves.get(i));

        return (sum / (double) bigMoves.size() < convergenceRatio);
    }

    /**
    Updates the triangulation after the relocation of its vertices. Each vertex is removed, and
    inserted again in its new position.
    */
    private void updateMesh(ArrayList<Move> moves) {
        // Apply moves in triangulation
        for (int i = 0; i < moves.size(); ++i) {
            _DelaunayMeshVertexBase2 v = moves.get(i).getVertex();
            Vector2Dd newPosition = moves.get(i).getPosition();
            double size = v.getSizingInfo();

            // cdt.move(v, newPosition);
            // function not available, see _ConstrainedTriangulation2
            cdt.remove(v);
            _DelaunayMeshVertexBase2 newV = cdt.insert(newPosition);

            newV.setSizingInfo(size);
        }
    }

    private void beforeMove() {
        updateBlindFaces();
    }

    private void afterMove() {
        // update inside/outside tags
        _DelaunayTerminator.markFacets(
            cdt, seeds, seedsMark /*faces that are not in domain are tagged false*/);
    }

    private void afterAllMoves() {
        updateBlindFaces();
    }

    /** Algorithm [TOUR2010b].1, that has to be repeated each time that the triangulation changes. */
    private void updateBlindFaces() {
        _BoundedVoronoiDiagram cvd = new _BoundedVoronoiDiagram(cdt);
        cvd.tagFacesBlind();
    }
}

// Copyright (c) 2009-2013 INRIA Sophia-Antipolis (France),
//               2014-2015 GeometryFactory (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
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

#ifndef CGAL_LLOYD_ITERATION_H
#define CGAL_LLOYD_ITERATION_H

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "java/util/TreeSet.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_ConstrainedMesh.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_PlanarPointKey.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/centroidalVoronoi/_CentroidRelocation.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/centroidalVoronoi/_MeshSizingField.h"

/**
 * Iterative optimizer of the positions of the vertices of a mesh. With `_CentroidRelocation` as its
 * `MoveFunction`, it is Lloyd's method as described in section [DU1999].5.2, applied to a
 * triangulation with constraints as described in section [TOUR2010b].3.
 *
 * Correspondence with [DU1999].5.2:
 * - step 0, the initial points: the vertices of the mesh that is received.
 * - step 1, the Voronoi tessellation: `updateMesh`, that updates its dual, and
 *   `updateBlindFaces`. The cells are built one by one, when they are needed.
 * - step 2, the centroids are the new points: `computeMoves`.
 * - step 3, the convergence criterion: `checkConvergence`.
 *
 * It is the "Method I" of section [LLOY1982].VI, that is defined in one dimension and alternates
 * two conditions: the generators are the centroids of their cells (section [LLOY1982].IV), and the
 * cells have the points that are closer to their generator than to the others (section
 * [LLOY1982].V), that is, they are the ones of the Voronoi diagram. Neither of the two steps
 * increases the energy, but its limit may be a local minimum, or even a saddle point, instead of
 * the absolute minimum (section [LLOY1982].VI, with examples in appendix B of the article).
 */
class _LloydIteration
{
public:
  // Types
  typedef Vector2Dd                        Point2;
  typedef _DelaunayMeshFaceBase2*          FaceHandle;
  typedef _DelaunayMeshVertexBase2*        VertexHandle;
  typedef _TriangulationDsFaceCirculator2  FaceCirculator;

  class Move {
  private:
    /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
    VertexHandle vertexRef;
    Point2 position;

  public:
    // Only used by ArrayList
    Move() : vertexRef(NULL), position() {}
    /// ARENA: `vRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
    /// erased.
    Move(VertexHandle vRef, const Point2& p) : vertexRef(vRef), position(p) {}

    /// ARENA (return): vertex of the `_CompactContainer` of the triangulation; valid until it is
    /// erased.
    VertexHandle getVertex() const { return vertexRef; }
    const Point2& getPosition() const { return position; }
  };

  typedef ArrayList<_DelaunayMeshVertexBase2*>  VertexList;
  typedef ArrayList<_LloydIteration::Move>      MoveList;

public:
  /**
   * Constructor
   */
  _LloydIteration(_ConstrainedMesh& mesh,
                  const double convergence = 0., //no criterion
                  const double freezeRatio = 0., //no criterion
                  const _CentroidRelocation& move = _CentroidRelocation());

  /// The components that contain a seed are marked with `mark`.
  void setSeeds(const ArrayList<Vector2Dd>& points, const BOOLEAN mark = FALSE)
  {
    seeds = points;
    seedsMark = mark;
  }

  /** The vertices at these positions do not move. It is not in CGAL. */
  void setFrozenPoints(const ArrayList<Vector2Dd>& points);

  /**
   * Alternates the relocation of all the vertices to the centroids of their cells and the update
   * of the triangulation, as described in sections [DU1999].5.2 and [TOUR2010b].3. The vertices
   * with incident constraints do not move.
   *
   * There are three stop criteria besides the number of iterations. `checkConvergence` is an
   * adaptation of the one of section [TOUR2010b].3. The other two are not in the articles, and
   * depend on the vertices that are frozen because they hardly move: the process stops when there
   * is not any vertex left to move, or when the ones left are less than 1% and their number does
   * not change.
   */
  void operator()(const long numberOfIterations);

private:
  /**
   * Returns moves for vertices of list `movingVertices`.
   */
  MoveList computeMoves(VertexList& movingVertices);

  /**
   * Returns the move for vertex `vRef`.
   *
   * `squaredMoveRatio` is the square of the move ratio mr(x) = |x - x*| / diameter(V) from
   * section [TOUR2010b].3, but relative to the smallest circumradius of the incident faces, that
   * is cheaper to find than the diameter of the cell V. A vertex with a ratio under the freeze
   * bound is not moved any more, which is not in the article.
   */
  /// ARENA: `vRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  Vector2Dd computeMove(const VertexHandle& vRef);

  /**
   * Returns the minimum cicumradius length of faces incident to `vRef`.
   */
  /// ARENA: `vRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  double minimumSquaredCircumradius(const VertexHandle& vRef) const;

  /// ARENA: `fRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  double squaredCircumradius(const FaceHandle& fRef) const
  {
    Point2 cc = cdt.circumcenter(fRef);
    Point2 p0 = fRef->vertex(0)->point();
    return cc.subtract(p0).lengthSquared();
  }

  /**
   * update bigMoves list, from the largest to the smallest, with newSquaredMoveRatio value
   */
  void updateBigMoves(const double newSquaredMoveRatio);

  /**
   * Convergence criterion. The one of section [TOUR2010b].3 stops when the largest move ratio of
   * all the generators is less than p, with a typical value of 1%. Here it is the mean of the 1%
   * of the moves with the largest ratios that has to be less than `convergenceRatio`.
   */
  BOOLEAN checkConvergence() const;

  /**
   * Updates the triangulation after the relocation of its vertices. Each vertex is removed, and
   * inserted again in its new position.
   */
  void updateMesh(const MoveList& moves);

  void beforeMove()
  {
    updateBlindFaces();
  }

  void afterMove();

  void afterAllMoves()
  {
    updateBlindFaces();
  }

  /** Algorithm [TOUR2010b].1, that has to be repeated each time that the triangulation changes. */
  void updateBlindFaces();

private:
  // -----------------------------------
  // Private data
  // -----------------------------------
  /// BORROW: triangulation of the caller; must outlive this object; never deleted here.
  _ConstrainedMesh& cdt;
  double squaredFreezeRatio;
  double convergenceRatio;
  _CentroidRelocation moveFunction;
  _MeshSizingField sizingField;
  ArrayList<Vector2Dd> seeds;
  BOOLEAN seedsMark;
  TreeSet<_PlanarPointKey> frozenPoints;

  ArrayList<double> bigMoves;
};

#endif // CGAL_LLOYD_ITERATION_H

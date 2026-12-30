// Copyright (c) 2013 INRIA Sophia-Antipolis (France),
//               2014-2015 GeometryFactory (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s) : Jane Tournois, Raul Gallegos, Pierre Alliez
//

// References:
// [TOUR2010b] Tournois, J., Alliez, P. and Devillers, O. "2D Centroidal Voronoi
//     Tessellations with Constraints". Numerical Mathematics: Theory, Methods
//     and Applications 3(2), 2010, pp. 212-222.

#ifndef CGAL_BOUNDED_VORONOI_DIAGRAM_H
#define CGAL_BOUNDED_VORONOI_DIAGRAM_H

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayDeque.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_ConstrainedMesh.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarLine.h"

/**
 * Bounded Voronoi diagram of a constrained Delaunay triangulation, as described in section
 * [TOUR2010b].2. The cell of a vertex has the points that are closer to it than to any other
 * vertex, where the distance is infinite when a constrained edge hides the point. The cells are
 * the ones of the ordinary diagram, clipped by the constrained edges, so they are convex and
 * simply connected, as the Lloyd iteration needs.
 *
 * It is the pseudo-dual of the triangulation: the vertex of the diagram that corresponds to a
 * triangle is its circumcenter, unless the triangle is blind. From definition [TOUR2010b].2.1, a
 * triangle is blind when a constrained edge separates it from its circumcenter. See figures
 * [TOUR2010b].4 and [TOUR2010b].5.
 *
 * Correspondence with [TOUR2010b]:
 * - algorithm [TOUR2010b].1, "Tag blind triangles": `tagFacesBlind`, with its inner loops in
 *   `tagNeighborsBlind` and `pushUnvisitedNeighbors`.
 * - predicate P of section [TOUR2010b].2: `segmentHidesCircumcenter`.
 * - algorithm [TOUR2010b].2, "Construct a BVD cell": `boundedCell`.
 * - not in the article: the test of flat triangles, and the cells that are not bounded, which
 *   are returned empty.
 */
class _BoundedVoronoiDiagram
{
public:
  // typedefs for basic primitives
  typedef _DelaunayMeshVertexBase2*             VertexHandle;
  typedef _DelaunayMeshFaceBase2*               FaceHandle;
  typedef _HandlePair<_DelaunayMeshFaceBase2*, int> Edge;
  typedef _Triangulation2::AllFacesIterator     AllFacesIterator;
  typedef _Triangulation2::FiniteEdgesIterator  FiniteEdgesIterator;
  typedef _TriangulationDsFaceCirculator2       FaceCirculator;

  typedef Vector2Dd                             Point;

protected:
  /// BORROW: triangulation of the caller; valid during the call that makes this object; never
  /// deleted here.
  const _ConstrainedMesh& cdt;

public:
  _BoundedVoronoiDiagram(const _ConstrainedMesh& mesh)
    : cdt(mesh)
  {
  }

  //----------------------------------------------------------------
  //--------------------ABOUT FACES SIGHT---------------------------
  //----------------------------------------------------------------

public:
  /**
   * First step of algorithm [TOUR2010b].1, "Tag all triangles non-blind by default".
   * blind = false IFF each face sees its circumcenter
   */
  void tagAllFacesBlind(const BOOLEAN blind);

  /**
   * Finds the blind triangles, and the constrained edge that blinds each of them, following
   * algorithm [TOUR2010b].1. Only the constrained edges are visited, because the triangles that
   * an edge blinds are a connected component that is incident to it (section [TOUR2010b].2).
   * The two calls of the loop are the ones "for both adjacent triangles f_e to e" of the
   * algorithm.
   */
  void tagFacesBlind();

private:
  /**
   * Innermost step of algorithm [TOUR2010b].1, "if f is blinded by e (use P) then tag f as
   * blinded by e".
   */
  /// ARENA: `fRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  void tagFaceBlind(FaceHandle& fRef, const Edge& constraint);

  /**
   * Predicate P from section [TOUR2010b].2, in the opposite sense: returns true if the triangle
   * tr and its circumcenter are on the opposite side of the segment seg. As in the article, the
   * circumcenter is never constructed. A circumcenter that is on the line of the segment is
   * hidden too.
   */
  BOOLEAN segmentHidesCircumcenter(const _PlanarSegment& seg,
                                const _PlanarTriangle& tr);

  /**
   * Tags the triangles that are blinded by the constraint, at the side of its face: a traversal
   * from that face, with a stack. It follows the loop "while triangles is non-empty" of algorithm
   * [TOUR2010b].1, where `seed` is f_e, `constraint` is e and `faces` is the stack "triangles".
   * With respect to the original algorithm, current implementation adds an extra check: the flat
   * triangles do not start a traversal.
   */
  void tagNeighborsBlind(const Edge& constraint);

  /**
   * Last loop of algorithm [TOUR2010b].1: puts in the stack the neighbors f' of f that are
   * finite, are not tagged as blind, and share with f an edge that is not constrained.
   */
  /// ARENA: `fRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  void pushUnvisitedNeighbors(const FaceHandle& fRef,
                              ArrayDeque<_DelaunayMeshFaceBase2*>& faces) const;

  /*--------------------------------------------------------------
  ---------------------- BVD CONSTRUCTION ------------------------
  --------------------------------------------------------------*/

public:
  /**
   * Vertices of the cell of v, in counterclockwise order, following algorithm [TOUR2010b].2:
   * a turn around the vertex that adds circumcenters, or intersections of the edges of the
   * ordinary diagram with the constrained edges (figure [TOUR2010b].5).
   *
   * Variables follow the ones of the algorithm: `polygon` is P, `face` is f, `next` is f_next,
   * `line` is L_(f,f_next), and the results of `getBlindingConstraint` are S_f and S_f_next. The
   * order of the cases is the same.
   *
   * There are two differences. The same constraint can be stored from each one of its two
   * faces, so S_f is also compared with the mirror edge of S_f_next. There are not any vertices
   * for the cells that are not bounded, which the article does not mention: it only builds the
   * cells of the vertices without constraints, that are the ones that the Lloyd iteration moves.
   */
  /// ARENA: `vRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  ArrayList<Vector2Dd> boundedCell(VertexHandle vRef) const;

private:
  /** Point L_(f,f_next) ∩ S of algorithm [TOUR2010b].2. */
  Point intersect(const _PlanarLine& line, const Edge& constraint) const;

  /** Returns true iff the generator's cell is on the convex hull. */
  /// ARENA: `generatorRef`: vertex of the `_CompactContainer` of the triangulation; valid until it
  /// is erased.
  BOOLEAN isCellUnbounded(const VertexHandle generatorRef) const;
}; // class ConstrainedVoronoiDiagram

#endif // CGAL_BOUNDED_VORONOI_DIAGRAM_H

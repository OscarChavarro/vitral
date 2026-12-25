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

#include <float.h>

#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/centroidalVoronoi/_LloydIteration.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/centroidalVoronoi/_BoundedVoronoiDiagram.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/_DelaunayTerminator.h"

_LloydIteration::
_LloydIteration(_ConstrainedMesh& mesh,
                const double convergence,
                const double freezeRatio,
                const _CentroidRelocation& move)
  : cdt(mesh)
  , squaredFreezeRatio(freezeRatio * freezeRatio)
  , convergenceRatio(convergence)
  , moveFunction(move)
  , sizingField(mesh)
  , seeds()
  , seedsMark(FALSE)
  , frozenPoints()
{
}

void
_LloydIteration::
setFrozenPoints(const ArrayList<Vector2Dd>& points)
{
  frozenPoints.clear();
  for(long i = 0; i < points.size(); ++i)
    frozenPoints.add(_PlanarPointKey(points.get(i).x(), points.get(i).y()));
}

void
_LloydIteration::
operator()(const long numberOfIterations)
{
  // Fill list containing moving vertices
  VertexList movingVertices;
  for(_Triangulation2::FiniteVerticesIterator
    vit = cdt.finiteVerticesBegin();
    vit != cdt.finiteVerticesEnd();
    ++vit )
  {
    if(!cdt.areThereIncidentConstraints((VertexHandle)vit) &&
       !frozenPoints.contains(_PlanarPointKey(((VertexHandle)vit)->point().x(), ((VertexHandle)vit)->point().y())))
      movingVertices.add((VertexHandle)vit);
  }

  double initialNumberOfVertices = (double)(movingVertices.size());

  // Initialize big moves (stores the largest moves)
  bigMoves.clear();
  const long bigMovesSize = Math::max(1L, movingVertices.size()/100);
  long i;
  for(i = 0; i < bigMovesSize; ++i)
    bigMoves.add(0.0);

  long numberOfMovedVertices = -1;

  // Iterate
  for(i = 0; i < numberOfIterations; ++i)
  {
    beforeMove();

    // Compute move for each vertex
    MoveList moves = computeMoves(movingVertices);

    //Pb with Freeze : sometimes a few vertices continue moving indefinitely
    //if the nb of moving vertices is < 2% of total nb AND does not decrease
    if(squaredFreezeRatio > 0.
      && numberOfMovedVertices >= 0
      && numberOfMovedVertices < 0.01 * initialNumberOfVertices
      && numberOfMovedVertices == movingVertices.size())
    {
      // we should stop because we are
      // probably entering an infinite instable loop
      break;
    }

    if ( checkConvergence() )
      break;

    // Update mesh with those moves
    updateMesh(moves);
    numberOfMovedVertices = movingVertices.size();

    afterMove();
  }

  afterAllMoves();
}

_LloydIteration::MoveList
_LloydIteration::
computeMoves(VertexList& movingVertices)
{
  // Store new location of points which have to move
  MoveList moves;
  moves.ensureCapacity(movingVertices.size());

  // reset worst_move list
  long i;
  for(i = 0; i < bigMoves.size(); ++i)
    bigMoves.set(i, 0.0);

  // Get move for each moving vertex
  VertexList stillMoving;
  for(i = 0; i < movingVertices.size(); ++i)
  {
    /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
    VertexHandle oldvRef = movingVertices.get(i);
    Vector2Dd move = computeMove(oldvRef);

    if ( ! move.equals(Vector2Dd()) )
    {
      moves.add(Move(oldvRef, oldvRef->point().add(move)));
      stillMoving.add(oldvRef);
    }
    else if(!(squaredFreezeRatio > 0.)) //freezing OFF
      stillMoving.add(oldvRef);
  }
  movingVertices = stillMoving;
  return moves;
}

Vector2Dd
_LloydIteration::
computeMove(const VertexHandle& vRef)
{
  // Get move from move function
  Vector2Dd move = moveFunction(vRef, cdt, sizingField);

  double squaredLocalSize = minimumSquaredCircumradius(vRef);
  if ( 0 == squaredLocalSize )
    return Vector2Dd();

  double squaredMoveRatio = move.lengthSquared() / squaredLocalSize;

  // Move point only if displacement is big enough w.r.t. local size
  if ( squaredMoveRatio < squaredFreezeRatio )
    return Vector2Dd();

  // Update big moves
  updateBigMoves(squaredMoveRatio);

  return move;
}

double
_LloydIteration::
minimumSquaredCircumradius(const VertexHandle& vRef) const
{
  FaceCirculator face = cdt.incidentFaces(vRef);
  FaceCirculator end = face;

  // Get first face sq_circumradius_length
  // Initialize min
  double minimumSquaredRadius = DBL_MAX;
  // Find the minimum value
  do
  {
    if (!cdt.isInfinite((FaceHandle)face))
    {
      const double sqr = squaredCircumradius((FaceHandle)face);
      if (sqr < minimumSquaredRadius)
        minimumSquaredRadius = sqr;
    }
    face++;
  }
  while(face != end);

  return minimumSquaredRadius;
}

void
_LloydIteration::
updateBigMoves(const double newSquaredMoveRatio)
{
  const long last = bigMoves.size() - 1;
  if ( newSquaredMoveRatio > bigMoves.get(last) )
  {
    // Remove last value
    bigMoves.remove(last);

    // Insert value at the right place
    long position = 0;
    while ( position < last && !(bigMoves.get(position) < newSquaredMoveRatio) )
      ++position;

    bigMoves.add(position, newSquaredMoveRatio);
  }
}

BOOLEAN
_LloydIteration::
checkConvergence() const
{
  double sum = 0;
  for(long i = 0; i < bigMoves.size(); ++i)
    sum += Math::sqrt(bigMoves.get(i));

  return ( sum/((double)(bigMoves.size())) < convergenceRatio );
}

void
_LloydIteration::
updateMesh(const MoveList& moves)
{
  // Apply moves in triangulation
  for(long i = 0; i < moves.size(); ++i)
  {
    /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
    const VertexHandle vRef = moves.get(i).getVertex();
    const Point2& newPosition = moves.get(i).getPosition();
    const double size = vRef->getSizingInfo();

    //cdt.move(v, newPosition);
    //function not available, see _ConstrainedTriangulation2
    cdt.remove(vRef);
    /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
    VertexHandle newVRef = cdt.insert(newPosition);

    newVRef->setSizingInfo(size);
  }
}

void
_LloydIteration::
afterMove()
{
  //update inside/outside tags
  _DelaunayTerminator::markFacets(cdt,
    seeds,
    seedsMark/*faces that are not in domain are tagged false*/);
}

void
_LloydIteration::
updateBlindFaces()
{
  _BoundedVoronoiDiagram cvd(cdt);
  cvd.tagFacesBlind();
}

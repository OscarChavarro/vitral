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

#include "java/util/ArrayDeque.h"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/encroachedSegments/_EncroachedSubsegmentsLevelBase.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarBox.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarConstructions.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarPredicates.h"

BOOLEAN
_EncroachmentCriterion::
isEncroached(const _ConstrainedMesh&,
             const FaceHandle&,
             const int,
             const Point&) const
{
  throw VSDKFatalException(
    "_EncroachmentCriterion::isEncroached(): "
    "the criterion does not test other points than the vertices!");
}

BOOLEAN
_DiametralCircleCriterion::
isEncroached(const _ConstrainedMesh& tr,
             const FaceHandle& fh,
             const int i) const
{
  const VertexHandle va = fh->vertex(tr. cw(i));
  const VertexHandle vb = fh->vertex(tr.ccw(i));

  const VertexHandle vi = fh->vertex(i);
  const VertexHandle mvi = tr.tds().mirrorVertex(fh, i);

  return ( !tr.isInfinite(vi) &&
           isEncroached(tr, va, vb, vi->point()) )
         ||
         ( !tr.isInfinite(mvi) &&
           isEncroached(tr, va, vb, mvi->point()) );
}

BOOLEAN
_DiametralCircleCriterion::
isEncroached(const _ConstrainedMesh& tr,
             const VertexHandle& va,
             const VertexHandle& vb) const
{
  FaceHandle fh = NULL;
  int i = 0;
  tr.isEdge(va, vb, fh, i);

  return isEncroached(tr, fh, i);
}

BOOLEAN
_DiametralCircleCriterion::
isEncroached(const _ConstrainedMesh& tr,
             const FaceHandle& fh,
             const int i,
             const Point& p) const
{
  return isEncroached(tr,
                      fh->vertex(tr. cw(i)),
                      fh->vertex(tr.ccw(i)),
                      p);
}

BOOLEAN
_DiametralCircleCriterion::
isEncroached(const _ConstrainedMesh&,
             const VertexHandle& va,
             const VertexHandle& vb,
             const Point& p) const
{
  return _PlanarPredicates::angle(va->point(), p, vb->point()) < 0;
}

_EncroachedSubsegmentsLevelBase::
_EncroachedSubsegmentsLevelBase(_ConstrainedMesh& tr,
                                const _EncroachmentCriterion& criterion,
                                _NullMesherLevel& previous)
  : Mesher(previous),
    Container(_IsAConstrainedEdge(tr)),
    constrainedTriangulation(tr), isAConstrainedEdge(tr),
    encroachmentCriterion(criterion), startVertex(NULL), endVertex(NULL),
    isTriangleOversized(FALSE)
{
}

void
_EncroachedSubsegmentsLevelBase::
scanSubsegments()
{
  if(constrainedTriangulation.dimension() < 2)
    return;

  // general case (no constraint hierarchy)

  for(FiniteEdgesIterator ei = constrainedTriangulation.finiteEdgesBegin();
      ei != constrainedTriangulation.finiteEdgesEnd();
      ++ei)
  {
    if((*ei).getFirst()->isConstrained((*ei).getSecond()) &&
       encroachmentCriterion.isEncroached(constrainedTriangulation, (*ei).getFirst(), (*ei).getSecond()) )
    {
      addEncroachedSubsegment(*ei);
    }
  }
}

void
_EncroachedSubsegmentsLevelBase::
setTriangleOversized(BOOLEAN b)
{
  isTriangleOversized = b; // used in _EncroachedSubsegmentsLevelBaseWithClusters
}

_EncroachedSubsegmentsLevelBase::Zone
_EncroachedSubsegmentsLevelBase::
conflictsZoneImpl(const Point& p, const Edge& edge)
{
  Zone zone;

  const FaceHandle f = edge.getFirst();
  const int i = edge.getSecond();
  const VertexHandle va = f->vertex(_TriangulationCwCcw2::ccw(i));
  const VertexHandle vb = f->vertex(_TriangulationCwCcw2:: cw(i));

  _Triangulation2::LocateType locateType = _Triangulation2::FACE;
  int locatedIndex = 0;
  zone.setLocatedFace(triangulationRefImpl().locate(p, locateType, locatedIndex, edge.getFirst()));
  zone.setLocateType(locateType);
  zone.setLocatedIndex(locatedIndex);

  const FaceHandle n = f->neighbor(i);

  const BOOLEAN fDoesConflict = (zone.getLocateType() == _Triangulation2::EDGE) ||
    triangulationRefImpl().testConflict(p, f);

  const BOOLEAN nDoesConflict = (zone.getLocateType() == _Triangulation2::EDGE) ||
    triangulationRefImpl().testConflict(p, n);

  if(zone.getLocateType() == _Triangulation2::VERTEX) {
    const VertexHandle v = zone.getLocatedFace()->vertex(zone.getLocatedIndex());
    // restore the constrained Delaunay property by edge flips around v
    { // first: flip edges incident to v
      FaceHandle fh = v->face();
      const FaceHandle start = fh;
      do {
        int i = _TriangulationCwCcw2::cw(fh->index(v));
        VertexHandle w = fh->vertex(_TriangulationCwCcw2::cw(i));
        if(w == va || w == vb) {
          // do not flip the edges [va, v] and [vb, v]
          break;
        }
        if(isFlippable(fh, i)) {
          triangulationRefImpl().flip(fh, i);
          zone.getEdgesToFlip().add(Edge(fh, i));
          fh = fh->neighbor(i);
          i = _TriangulationCwCcw2::cw(fh->index(v));
        }
        fh = fh->neighbor(i);
      } while(fh != start);
    }
    // then collect the conflict zone by a BFS, trying to flip edges around v
    ArrayDeque<_HandlePair<_DelaunayMeshFaceBase2*, int> > edgesToFlip;
    FaceCirculator circ = triangulationRefImpl().incidentFaces(v), done(circ);
    do {
      zone.getFaces().add(circ);
      const int i = circ->index(v);
      if(isFlippable(circ, i)) {
        edgesToFlip.push(Edge(circ, i));
      } else {
        zone.getBoundaryEdges().add(Edge(circ, i));
      }
    } while(++circ != done);

    while(!edgesToFlip.isEmpty()) {
      const Edge edgeToFlip = edgesToFlip.peekFirst();
      const FaceHandle f = edgeToFlip.getFirst();
      const int i = edgeToFlip.getSecond();

      const FaceHandle n = f->neighbor(i);
      zone.getFaces().add(n);
      triangulationRefImpl().flip(f, i);
      zone.getEdgesToFlip().add(Edge(f, i));
      if(!isFlippable(f, i)) {
        edgesToFlip.pop();
      } else {
        zone.getBoundaryEdges().add(Edge(f, i));
      }

      const int ni = n->index(f->vertex(i));
      if(isFlippable(n, ni)) {
        edgesToFlip.push(Edge(n, ni));
      } else {
        zone.getBoundaryEdges().add(Edge(n, ni));
      }
    }
    for(long k = zone.getEdgesToFlip().size() - 1; k >= 0; --k)
    {
      const FaceHandle f = zone.getEdgesToFlip().get(k).getFirst();
      const int i = zone.getEdgesToFlip().get(k).getSecond();
      int newI = i;
      for(int turn = 0; turn < 3 + 8; ++turn) {
        newI = _TriangulationCwCcw2::ccw(newI);
        triangulationRefImpl().flip(f, newI);
      }
    }
    return zone;
  }

  if(!fDoesConflict && !nDoesConflict) {
    return zone;
  }

  if(fDoesConflict) {
     zone.getFaces().add(f);
  }

  const int ni = triangulationRefImpl().tds().mirrorIndex(f, i);

  if(nDoesConflict) {
     zone.getFaces().add(n);
     if(!fDoesConflict) {
       zone.getBoundaryEdges().add(Edge(f, i));
     }
  } else {
    zone.getBoundaryEdges().add(Edge(n, ni));
  }

  if(fDoesConflict) {
    triangulationRefImpl().propagateConflicts(p,f,_TriangulationCwCcw2::ccw(i),zone.getFaces(),zone.getBoundaryEdges());
    triangulationRefImpl().propagateConflicts(p,f,_TriangulationCwCcw2:: cw(i),zone.getFaces(),zone.getBoundaryEdges());
  }

  if(nDoesConflict) {
    triangulationRefImpl().propagateConflicts(p,n,_TriangulationCwCcw2::ccw(ni),zone.getFaces(),zone.getBoundaryEdges());
    triangulationRefImpl().propagateConflicts(p,n,_TriangulationCwCcw2:: cw(ni),zone.getFaces(),zone.getBoundaryEdges());
  }
  return zone;
}

_EncroachedSubsegmentsLevelBase::VertexHandle
_EncroachedSubsegmentsLevelBase::
insertImpl(const Point& p, Zone& zone)
{
  if( zone.getLocateType() == _Triangulation2::VERTEX ) {
    for(long k = 0; k < zone.getEdgesToFlip().size(); ++k) {
      const Edge& edgeToFlip = zone.getEdgesToFlip().get(k);
      triangulationRefImpl().flip(edgeToFlip.getFirst(), edgeToFlip.getSecond());
    }
    return zone.getLocatedFace()->vertex(zone.getLocatedIndex());
  }
  VertexHandle v = triangulationRefImpl().starHole(p, zone.getBoundaryEdges(), zone.getFaces());
  return v;
}

_EncroachedSubsegmentsLevelBase::Point
_EncroachedSubsegmentsLevelBase::
refinementPointImpl(const Edge& edge)
{
  startVertex = edge.getFirst()->vertex(constrainedTriangulation.cw (edge.getSecond()));
  endVertex = edge.getFirst()->vertex(constrainedTriangulation.ccw(edge.getSecond()));

  Point p = _PlanarConstructions::midpoint(startVertex->point(), endVertex->point());

  return maybeSnapToExistingVertex(edge, p);
}

_EncroachedSubsegmentsLevelBase::EncroachingVertex
_EncroachedSubsegmentsLevelBase::
getClosestEncroachingVertex(Edge e) const
{
  EncroachingVertex result((VertexHandle)NULL, 0);
  _DiametralCircleCriterion diametralCircleCriterion;

  for(int i = 0; i < 2; ++i, e = constrainedTriangulation.mirrorEdge(e)) {
    const FaceHandle c = e.getFirst();
    const int index = e.getSecond();
    if(constrainedTriangulation.isInfinite(c))
      continue;
    VertexHandle v = c->vertex(index);
    Point p = v->point();
    if(!diametralCircleCriterion.isEncroached(constrainedTriangulation, c, index, p))
      continue;
    VertexHandle va = e.getFirst()->vertex(constrainedTriangulation.cw (e.getSecond()));
    VertexHandle vb = e.getFirst()->vertex(constrainedTriangulation.ccw(e.getSecond()));
    const _PlanarSegment ab(va->point(), vb->point());
    const double heightSquared = _PlanarConstructions::squaredDistance(p, ab);
    if(result.getVertex() == NULL || heightSquared < result.getSquaredDistance()) {
      result = EncroachingVertex(c->vertex(index), heightSquared);
    }
  }
  return result;
}

_EncroachedSubsegmentsLevelBase::Point
_EncroachedSubsegmentsLevelBase::
maybeSnapToExistingVertex(const Edge& edge, Point p) const
{
  {
    VertexHandle va = edge.getFirst()->vertex(constrainedTriangulation.cw (edge.getSecond()));
    VertexHandle vb = edge.getFirst()->vertex(constrainedTriangulation.ccw(edge.getSecond()));

    const EncroachingVertex closestEncroachingVertex = getClosestEncroachingVertex(edge);
    if(closestEncroachingVertex.getVertex() == NULL) {
      return p;
    }
    const double edgeLengthSquared = _PlanarConstructions::squaredDistance(va->point(), vb->point());
    if(closestEncroachingVertex.getSquaredDistance() * 10000 > edgeLengthSquared) {
      return p;
    }

    // here, the angle is smaller than approx 0.5 degree, and the distance is very small
    // so we consider that the point is aligned with ab

    _PlanarBox box(closestEncroachingVertex.getVertex()->point());
    box.dilate(4);
    if(_PlanarPredicates::intersects(box, _PlanarSegment(va->point(), vb->point())))
    {
      p = closestEncroachingVertex.getVertex()->point();
      return p;
    }
  }
  return p;
}

void
_EncroachedSubsegmentsLevelBase::
afterInsertionImpl(const VertexHandle& v)
{
  // @todo Perhaps we should remove destroyed edges too.
  // @warning This code has been rewritten!

  FaceCirculator fc = constrainedTriangulation.incidentFaces(v), fcbegin(fc);
  if( fc.isEmpty() ) return;

  do {
    const int i = fc->index(v);
    if( fc->isConstrained(i) &&
        encroachmentCriterion.isEncroached(constrainedTriangulation, (FaceHandle)fc, i) )
      addEncroachedSubsegment(Edge(fc, i));
    ++fc;
  } while( fc != fcbegin );

  FaceHandle fh = NULL;
  int index = 0; // Avoids a warning.
                 // We know that isEdge must return true, and isEdge will assign something to index
                 // but the compiler does not so it will issue a maybe-uninitialized warning

  constrainedTriangulation.isEdge(startVertex, v, fh, index);

  fh->setConstraint(index, TRUE);
  fh->neighbor(index)->setConstraint(triangulationRefImpl().tds().mirrorIndex(fh, index), TRUE);

  constrainedTriangulation.isEdge(endVertex, v, fh, index);

  fh->setConstraint(index, TRUE);
  fh->neighbor(index)->setConstraint(triangulationRefImpl().tds().mirrorIndex(fh, index), TRUE);

  if(encroachmentCriterion.isEncroached(constrainedTriangulation, startVertex, v))
    addEncroachedSubsegment(startVertex, v);

  if(encroachmentCriterion.isEncroached(constrainedTriangulation, endVertex, v))
    addEncroachedSubsegment(endVertex, v);
}

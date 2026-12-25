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

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/centroidalVoronoi/_BoundedVoronoiDiagram.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarConstructions.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarPredicates.h"

void
_BoundedVoronoiDiagram::
tagAllFacesBlind(const BOOLEAN blind)
{
  for(AllFacesIterator f = cdt.allFacesBegin();
       f != cdt.allFacesEnd();
       ++f)
    f->setBlind(blind);
}

void
_BoundedVoronoiDiagram::
tagFacesBlind()
{
  if(cdt.dimension() < 2)
    return;

  tagAllFacesBlind(FALSE);

  // for each constrained edge, mark blinded triangles
  for(FiniteEdgesIterator e = cdt.finiteEdgesBegin();
       e != cdt.finiteEdgesEnd();
       ++e)
  {
    Edge edge = *e;
    if(cdt.isConstrained(edge))
    {
      tagNeighborsBlind(edge);
      tagNeighborsBlind(cdt.mirrorEdge(edge));
    }
  }
}

void
_BoundedVoronoiDiagram::
tagFaceBlind(FaceHandle& fRef, const Edge& constraint)
{
  if(segmentHidesCircumcenter(cdt.segment(constraint),
                              cdt.triangle(fRef)))
  {
    fRef->setBlind(TRUE);
    fRef->setBlindingConstraint(constraint);
  }
}

BOOLEAN
_BoundedVoronoiDiagram::
segmentHidesCircumcenter(const _PlanarSegment& seg,
                      const _PlanarTriangle& tr)
{
  return _PlanarPredicates::sideOfCircumcenter(seg, tr) <= 0;
}

void
_BoundedVoronoiDiagram::
tagNeighborsBlind(const Edge& constraint)
{
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle seedRef = constraint.getFirst();

  if(!cdt.isInfinite(seedRef)
     && !seedRef->isBlind()
     && cdt.orientation(seedRef->vertex(0)->point(),
                        seedRef->vertex(1)->point(),
                        seedRef->vertex(2)->point()) != COLLINEAR )
     //to avoid flat triangles outside the domain
  {
    ArrayDeque<_DelaunayMeshFaceBase2*> faces;
    faces.push(seedRef);

    while(!faces.isEmpty())
    {
      /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
      FaceHandle fRef = faces.pop();
      tagFaceBlind(fRef, constraint);
      if(fRef->isBlind())
        pushUnvisitedNeighbors(fRef, faces);
    }
  }
}

void
_BoundedVoronoiDiagram::
pushUnvisitedNeighbors(const FaceHandle& fRef,
                       ArrayDeque<_DelaunayMeshFaceBase2*>& faces) const
{
  for(int i=0; i<3; ++i)
  {
    /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
    FaceHandle fiRef = fRef->neighbor(i);
    Edge edgeI = Edge(fRef, i);
    if(!cdt.isConstrained(edgeI) &&
        !fiRef->isBlind() &&
        !cdt.isInfinite(fiRef))
      faces.push(fiRef);
  }
}

ArrayList<Vector2Dd>
_BoundedVoronoiDiagram::
boundedCell(VertexHandle vRef) const
{
  ArrayList<Vector2Dd> polygon;
  if(isCellUnbounded(vRef))
    return polygon;

  FaceCirculator face = cdt.incidentFaces(vRef);
  FaceCirculator end = face;
  FaceCirculator next = face;

  do
  {
    next++;
    const _PlanarLine line(cdt.circumcenter((FaceHandle)face), cdt.circumcenter((FaceHandle)next));

    if(!face->isBlind()) //face sees
    {
      polygon.add(cdt.circumcenter((FaceHandle)face));
      if(next->isBlind())  //next doesn't
      {
        polygon.add(intersect(line, next->getBlindingConstraint()));
      }
    }
    else //face doesn't see
    {
      if(!next->isBlind()) //next sees
      {
        polygon.add(intersect(line, face->getBlindingConstraint()));
      }
      else //next doesn't
      {
        if(face->getBlindingConstraint() != next->getBlindingConstraint()
          && face->getBlindingConstraint() != cdt.mirrorEdge(next->getBlindingConstraint()))
          // the 2 blinding_constraints are different
        {
          polygon.add(intersect(line, face->getBlindingConstraint()));

          polygon.add(intersect(line, next->getBlindingConstraint()));
        }
      }
    }
  } while(++face != end);

  return polygon;
}

_BoundedVoronoiDiagram::Point
_BoundedVoronoiDiagram::
intersect(const _PlanarLine& line, const Edge& constraint) const
{
  const _PlanarSegment segment = cdt.segment(constraint);
  Point point;
  _PlanarConstructions::intersect(line, _PlanarLine(segment.getSource(), segment.getTarget()), point);
  return point;
}

BOOLEAN
_BoundedVoronoiDiagram::
isCellUnbounded(const VertexHandle generatorRef) const
{
  FaceCirculator face = cdt.incidentFaces(generatorRef);
  FaceCirculator begin = face;
  do {
    if(cdt.isInfinite((FaceHandle)face))
      return TRUE;
  } while(++face != begin);
  return FALSE;
}

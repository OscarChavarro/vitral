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
tagFaceBlind(FaceHandle& f, const Edge& constraint)
{
  if(segmentHidesCircumcenter(cdt.segment(constraint),
                              cdt.triangle(f)))
  {
    f->setBlind(TRUE);
    f->setBlindingConstraint(constraint);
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
  FaceHandle seed = constraint.getFirst();

  if(!cdt.isInfinite(seed)
     && !seed->isBlind()
     && cdt.orientation(seed->vertex(0)->point(),
                        seed->vertex(1)->point(),
                        seed->vertex(2)->point()) != COLLINEAR )
     //to avoid flat triangles outside the domain
  {
    ArrayDeque<_DelaunayMeshFaceBase2*> faces;
    faces.push(seed);

    while(!faces.isEmpty())
    {
      FaceHandle f = faces.pop();
      tagFaceBlind(f, constraint);
      if(f->isBlind())
        pushUnvisitedNeighbors(f, faces);
    }
  }
}

void
_BoundedVoronoiDiagram::
pushUnvisitedNeighbors(const FaceHandle& f,
                       ArrayDeque<_DelaunayMeshFaceBase2*>& faces) const
{
  for(int i=0; i<3; ++i)
  {
    FaceHandle fi = f->neighbor(i);
    Edge edgeI = Edge(f, i);
    if(!cdt.isConstrained(edgeI) &&
        !fi->isBlind() &&
        !cdt.isInfinite(fi))
      faces.push(fi);
  }
}

ArrayList<Vector2Dd>
_BoundedVoronoiDiagram::
boundedCell(VertexHandle v) const
{
  ArrayList<Vector2Dd> polygon;
  if(isCellUnbounded(v))
    return polygon;

  FaceCirculator face = cdt.incidentFaces(v);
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
isCellUnbounded(const VertexHandle generator) const
{
  FaceCirculator face = cdt.incidentFaces(generator);
  FaceCirculator begin = face;
  do {
    if(cdt.isInfinite((FaceHandle)face))
      return TRUE;
  } while(++face != begin);
  return FALSE;
}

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
//
// Author(s) : Jane Tournois, Pierre Alliez
//
// References:
// [TOUR2010b] Tournois, J., Alliez, P. and Devillers, O. "2D Centroidal Voronoi
//     Tessellations with Constraints". Numerical Mathematics: Theory, Methods
//     and Applications 3(2), 2010, pp. 212-222.

#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/centroidalVoronoi/_MeshSizingField.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarConstructions.h"

double
_MeshSizingField::
operator()(const Point2& p, const FaceHandle& c) const
{
  const FaceHandle fh = triangulation.locate(p,c);
  ((_MeshSizingField*)this)->lastFace = fh;

  if ( !triangulation.isInfinite(fh) )
    return interpolateOnFaceVertices(p,fh);
  else
    return interpolateOnEdgeVertices(p,fh);
}

void
_MeshSizingField::
init()
{
  for(_Triangulation2::FiniteVerticesIterator
      vit = triangulation.finiteVerticesBegin() ;
      vit != triangulation.finiteVerticesEnd() ;
      ++vit )
  {
    vit->setSizingInfo(averageIncidentEdgeLength((_DelaunayMeshVertexBase2 *)vit));
  }
}

double
_MeshSizingField::
interpolateOnFaceVertices(const Point2&
                         , const FaceHandle& f) const
{
  // Interpolate value using tet vertices values
  const double& sa = f->vertex(0)->getSizingInfo();
  const double& sb = f->vertex(1)->getSizingInfo();
  const double& sc = f->vertex(2)->getSizingInfo();

  return ((sa + sb + sc) / 3.);
}

double
_MeshSizingField::
interpolateOnEdgeVertices(const Point2&
                         , const FaceHandle& f) const
{
  int finiteI = -1;
  for(int i = 0; i < 3; ++i)
  {
    if(!triangulation.isInfinite(f, i))
      finiteI = i;
  }

  const double& sa = f->vertex(triangulation.cw(finiteI))->getSizingInfo();
  const double& sb = f->vertex(triangulation.ccw(finiteI))->getSizingInfo();

  return 0.5 * (sa + sb);
}

double
_MeshSizingField::
averageIncidentEdgeLength(const VertexHandle& v) const
{
  _TriangulationDsEdgeCirculator2 ec = triangulation.incidentEdges(v);
  _TriangulationDsEdgeCirculator2 end = ec;

  double sumOfLengths = 0.;
  unsigned int nb = 0;
  do
  {
    Edge e = *ec;
    if(triangulation.isInfinite(e))
      continue;

    FaceHandle f1 = e.getFirst();
    FaceHandle f2 = e.getFirst()->neighbor(e.getSecond());
    if(f1->isInDomain() || f2->isInDomain())
    {
      sumOfLengths += length(e);
      ++nb;
    }
  }
  while(++ec != end);
  // nb == 0 could happen if there is an isolated point.
  if( 0 != nb )
    return sumOfLengths/nb;
  else
   // Use outside faces to compute size of point
    return 1.;//todo
}

double
_MeshSizingField::
length(const Edge& e) const
{
  Point2 p1 = e.getFirst()->vertex(_TriangulationCwCcw2::cw(e.getSecond()))->point();
  Point2 p2 = e.getFirst()->vertex(_TriangulationCwCcw2::ccw(e.getSecond()))->point();
  return Math::sqrt(_PlanarConstructions::squaredDistance(p1, p2));
}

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
operator()(const Point2& p, const FaceHandle& cRef) const
{
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  const FaceHandle fhRef = triangulation.locate(p,cRef);
  ((_MeshSizingField*)this)->lastFaceRef = fhRef;

  if ( !triangulation.isInfinite(fhRef) )
    return interpolateOnFaceVertices(p,fhRef);
  else
    return interpolateOnEdgeVertices(p,fhRef);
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
                         , const FaceHandle& fRef) const
{
  // Interpolate value using tet vertices values
  const double& sa = fRef->vertex(0)->getSizingInfo();
  const double& sb = fRef->vertex(1)->getSizingInfo();
  const double& sc = fRef->vertex(2)->getSizingInfo();

  return ((sa + sb + sc) / 3.);
}

double
_MeshSizingField::
interpolateOnEdgeVertices(const Point2&
                         , const FaceHandle& fRef) const
{
  int finiteI = -1;
  for(int i = 0; i < 3; ++i)
  {
    if(!triangulation.isInfinite(fRef, i))
      finiteI = i;
  }

  const double& sa = fRef->vertex(triangulation.cw(finiteI))->getSizingInfo();
  const double& sb = fRef->vertex(triangulation.ccw(finiteI))->getSizingInfo();

  return 0.5 * (sa + sb);
}

double
_MeshSizingField::
averageIncidentEdgeLength(const VertexHandle& vRef) const
{
  _TriangulationDsEdgeCirculator2 ec = triangulation.incidentEdges(vRef);
  _TriangulationDsEdgeCirculator2 end = ec;

  double sumOfLengths = 0.;
  unsigned int nb = 0;
  do
  {
    Edge e = *ec;
    if(triangulation.isInfinite(e))
      continue;

    /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
    FaceHandle f1Ref = e.getFirst();
    /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
    FaceHandle f2Ref = e.getFirst()->neighbor(e.getSecond());
    if(f1Ref->isInDomain() || f2Ref->isInDomain())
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

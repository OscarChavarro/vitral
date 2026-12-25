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
// [LLOY1982] Lloyd, S. P. "Least Squares Quantization in PCM". IEEE
//     Transactions on Information Theory 28(2), 1982, pp. 129-137.
// [DU1999] Du, Q., Faber, V. and Gunzburger, M. "Centroidal Voronoi
//     Tessellations: Applications and Algorithms". SIAM Review 41(4), 1999,
//     pp. 637-676.
// [TOUR2010b] Tournois, J., Alliez, P. and Devillers, O. "2D Centroidal Voronoi
//     Tessellations with Constraints". Numerical Mathematics: Theory, Methods
//     and Applications 3(2), 2010, pp. 212-222.

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/centroidalVoronoi/_CentroidRelocation.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarConstructions.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/centroidalVoronoi/_BoundedVoronoiDiagram.h"

Vector2Dd
_CentroidRelocation::
operator()(VertexHandle vRef,
           const _ConstrainedMesh& cdt,
           const SizingField& sizingField) const
{
  if(cdt.areThereIncidentConstraints(vRef))
    return Vector2Dd();

  const Point2 x = vRef->point();
  Vector2Dd integralOfYRho;
  double integralOfRho = 0;

  const ArrayList<Vector2Dd> cell = _BoundedVoronoiDiagram(cdt).boundedCell(vRef);
  if(cell.isEmpty())
    return Vector2Dd(); //center of mass is at infinity!

  for(long i = 0; i < cell.size(); ++i)
  {
    const Point2& source = cell.get(i);
    const Point2& target = cell.get((i + 1) % cell.size());

    // Quadrature with one point, y, for the triangle x source target
    const Point2 y = _PlanarConstructions::centroid(x, source, target);
    const double area = Math::abs(
      _PlanarConstructions::signedArea(x, source, target));
    const double mass = area * rho(y, sizingField);

    integralOfYRho = integralOfYRho.add(y.subtract(x).multiply(mass));
    integralOfRho += mass;
  }

  // x* - x
  return Vector2Dd(integralOfYRho.x() / integralOfRho, integralOfYRho.y() / integralOfRho);
}

double
_CentroidRelocation::
rho(const Point2& y,
    const SizingField& sizingField) const
{
  const double mu = sizingField(y);

  // 1 / μ^(d+2), with d = 2
  return 1/(mu*mu*mu*mu);
}

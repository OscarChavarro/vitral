// Copyright (c) 2014-2015 GeometryFactory (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s) : Jane Tournois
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

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/centroidalVoronoi/_LloydMethod.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/centroidalVoronoi/_LloydIteration.h"

void
optimizeWithLloydMethod(_ConstrainedMesh& cdt,
                        const long maxIterations,
                        const ArrayList<Vector2Dd>& seeds,
                        const ArrayList<Vector2Dd>& frozenPoints)
{
  const double convergenceRatio = 0.001;
  const double freezeBound = 0.001;

  _LloydIteration lloyd(cdt, convergenceRatio, freezeBound);
  lloyd.setSeeds(seeds, TRUE);
  lloyd.setFrozenPoints(frozenPoints);
  lloyd(maxIterations);
}

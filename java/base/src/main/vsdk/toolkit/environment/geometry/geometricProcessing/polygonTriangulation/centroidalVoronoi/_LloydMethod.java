// Copyright (c) 2014-2015 GeometryFactory (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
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

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.centroidalVoronoi;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines._ConstrainedMesh;

public class _LloydMethod {
    /**
    The function `optimizeWithLloydMethod()` is a mesh optimization process
    based on the minimization of a global energy function.

    In `optimizeWithLloydMethod()`, the minimized global energy may be interpreted
    as the L^1-norm of the error achieved
    when the function x^2 is interpolated on the mesh domain
    using a piecewise linear function which is linear
    in each cell of the Voronoi diagram of the mesh vertices.

    The optimizer `optimizeWithLloydMethod()` works in iterative steps.
    At each iteration, mesh vertices are moved into
    positions that bring to zero the energy gradient
    and the Delaunay triangulation is updated.
    Vertices on the mesh boundaries are not moved.

    It is the "Method I" of section [LLOY1982].VI, that was defined for the quantization of signals
    in one dimension, as described for any dimension in section [DU1999].5.2. The energy is the
    functional E from section [TOUR2010b].3: the sum, for all the cells, of the integral of
    ρ(y) |y - x|^2, where x is the generator of the cell. A centroidal Voronoi tessellation, where
    each generator is the centroid of its cell, is a critical point of E.

    A vertex whose displacement is less than 0.001 times the length of its
    shortest incident edge is frozen, and the process stops when that happens to
    all of the vertices in the last iteration.

    See `_DelaunayTerminator.refineDelaunayMesh()`.

    @param cdt the initial mesh that will be modified by the algorithm to represent the final optimized mesh.
    @param maxIterations limit on the number of performed iterations, at least 1
    @param seeds points used to define the domain to mesh: the union of the
    bounded connected components including at least one seed
    @param frozenPoints positions of vertices that do not move, besides the ones
    with incident constraints (not in CGAL)
    */
    public static void optimizeWithLloydMethod(
        _ConstrainedMesh cdt, int maxIterations, ArrayList<Vector2Dd> seeds, ArrayList<Vector2Dd> frozenPoints) {
        double convergenceRatio = 0.001;
        double freezeBound = 0.001;

        _LloydIteration lloyd = new _LloydIteration(cdt, convergenceRatio, freezeBound);
        lloyd.setSeeds(seeds, true);
        lloyd.setFrozenPoints(frozenPoints);
        lloyd.apply(maxIterations);
    }
}

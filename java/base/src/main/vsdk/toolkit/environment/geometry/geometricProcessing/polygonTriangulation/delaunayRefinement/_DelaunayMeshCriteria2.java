// Copyright (c) 2003-2006  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s)     : Laurent RINEAU

// References:
// [SHEW2000] Shewchuk, J. R. "Mesh Generation for Domains with Small Angles".
//     Proc. 16th Annual Symposium on Computational Geometry, ACM, 2000, pp. 1-10.

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.delaunayRefinement;

/**
Bound for the shape of the faces, as the squared sine of their smallest angle. It is 1 / (4 B^2)
for the bound B of the ratio of the circumradius to the shortest edge, from section [SHEW2000].4.
*/
public class _DelaunayMeshCriteria2 {
    private final double minimumSquaredSine;

    public _DelaunayMeshCriteria2() {
        this(0.125);
    }

    public _DelaunayMeshCriteria2(double minimumSquaredSine) {
        this.minimumSquaredSine = minimumSquaredSine;
    }

    public double getMinimumSquaredSine() {
        return minimumSquaredSine;
    }

    public static class IsBad {
        protected final double minimumSquaredSine;

        public IsBad(double minimumSquaredSine) {
            this.minimumSquaredSine = minimumSquaredSine;
        }
    }
}

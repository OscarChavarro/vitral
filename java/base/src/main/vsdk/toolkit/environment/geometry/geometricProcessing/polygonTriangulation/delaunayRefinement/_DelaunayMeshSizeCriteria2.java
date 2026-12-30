// Copyright (c) 2003-2004  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s)     : Laurent RINEAU

// References:
// [RUPP1995] Ruppert, J. "A Delaunay Refinement Algorithm for Quality
//     2-Dimensional Mesh Generation". Journal of Algorithms 18(3), 1995,
//     pp. 548-585.
// [SHEW2000] Shewchuk, J. R. "Mesh Generation for Domains with Small Angles".
//     Proc. 16th Annual Symposium on Computational Geometry, ACM, 2000, pp. 1-10.
// [SHEW2002] Shewchuk, J. R. "Delaunay Refinement Algorithms for Triangular
//     Mesh Generation". Computational Geometry 22(1-3), 2002, pp. 21-74.

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.delaunayRefinement;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshFaceBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar._PlanarConstructions;

/**
Criteria for the faces: a bound for the smallest angle, and a bound for the length of the edges.

Section [SHEW2000].4 measures the quality of a triangle with the ratio of its circumradius to its
shortest edge, that is 1 / (2 sin(angle)) for its smallest angle. From theorem 2 of that section,
the refinement ends when the bound B of the ratio is at least sqrt(2), if the segments of the
input form angles of at least 60 degrees. The bound is given here as the squared sine of the
angle, that is 1 / (4 B^2). Its default value is the one for B = sqrt(2): 0.125, that is 20.7
degrees.

The bound for the size is proposed in section [RUPP1995].6, for the circumradius. Here it is for
the longest edge.
*/
public class _DelaunayMeshSizeCriteria2 extends _DelaunayMeshCriteria2 {
    /** For the length of the edges. There is not any if it is 0. */
    protected final double sizeBound;

    public _DelaunayMeshSizeCriteria2() {
        this(0.125, 0);
    }

    public _DelaunayMeshSizeCriteria2(double minimumSquaredSine, double sizeBound) {
        super(minimumSquaredSine);
        this.sizeBound = sizeBound;
    }

    public double getSizeBound() {
        return sizeBound;
    }

    /** Quality of a face, and priority of its division. */
    public static class Quality {
        private double squaredSine; // of the minimum angle
        private double relativeSize; // squared, 1 is the bound

        public Quality() {
            squaredSine = 0;
            relativeSize = 0;
        }

        public Quality(Quality other) {
            squaredSine = other.squaredSine;
            relativeSize = other.relativeSize;
        }

        public double size() {
            return relativeSize;
        }

        public double sine() {
            return squaredSine;
        }

        /**
        As proposed in section [RUPP1995].6, the triangle with the smallest angle is the
        first one to be split. Figure [SHEW2002].42 shows the importance of the order: 290
        triangles, instead of 450 with a simple queue. The triangles that are too large go
        before all the others, the largest one first, which is not in the articles.
        q1.isLessThan(q2) means q1 is prioritized over q2
        ( q1 == this, q2 == q )
        */
        public boolean isLessThan(Quality q) {
            if (size() > 1)
                if (q.size() > 1)
                    return (size() > q.size());
                else
                    return true; // this is big but not q
            else if (q.size() > 1)
                return false; // q is big but not this
            return (sine() < q.sine());
        }

        public void setSquaredSine(double value) {
            squaredSine = value;
        }

        public void setRelativeSize(double value) {
            relativeSize = value;
        }
    }

    public static class IsBad extends _DelaunayMeshCriteria2.IsBad {
        protected final double squaredSizeBound; // squared size bound on edge length

        public IsBad(double minimumSquaredSine, double sizeBound) {
            super(minimumSquaredSine);
            squaredSizeBound = sizeBound * sizeBound;
        }

        public _TriangleBadness test(Quality q) {
            if (q.size() > 1)
                return _TriangleBadness.OVERSIZED;
            if (q.sine() < minimumSquaredSine)
                return _TriangleBadness.SKINNY;
            else
                return _TriangleBadness.GOOD;
        }

        /**
        `squaredSine` is the one of the angle between the two longest edges, that is the smallest
        one of the triangle.
        */
        public _TriangleBadness test(_DelaunayMeshFaceBase2 fh, Quality q) {
            Vector2Dd pa = fh.vertex(0).point();
            Vector2Dd pb = fh.vertex(1).point();
            Vector2Dd pc = fh.vertex(2).point();

            double a = _PlanarConstructions.squaredDistance(pb, pc);
            double b = _PlanarConstructions.squaredDistance(pc, pa);
            double c = _PlanarConstructions.squaredDistance(pa, pb);

            double maximumSquaredLength; // squared max edge length
            double secondMaximumSquaredLength;

            if (a < b) {
                if (b < c) {
                    maximumSquaredLength = c;
                    secondMaximumSquaredLength = b;
                } else { // c<=b
                    maximumSquaredLength = b;
                    secondMaximumSquaredLength = (a < c ? c : a);
                }
            } else { // b<=a
                if (a < c) {
                    maximumSquaredLength = c;
                    secondMaximumSquaredLength = a;
                } else { // c<=a
                    maximumSquaredLength = a;
                    secondMaximumSquaredLength = (b < c ? c : b);
                }
            }

            q.setRelativeSize(0);
            if (squaredSizeBound != 0) {
                q.setRelativeSize(maximumSquaredLength / squaredSizeBound);
                // normalized by size bound to deal
                // with size field
                if (q.size() > 1) {
                    q.setSquaredSine(1); // (do not compute sine)
                    return _TriangleBadness.OVERSIZED;
                }
            }

            double area = 2 * _PlanarConstructions.signedArea(pa, pb, pc);

            q.setSquaredSine((area * area) / (maximumSquaredLength * secondMaximumSquaredLength)); // (sine)

            if (q.sine() < minimumSquaredSine)
                return _TriangleBadness.SKINNY;
            else
                return _TriangleBadness.GOOD;
        }
    }

    public IsBad isBadObject() {
        return new IsBad(getMinimumSquaredSine(), getSizeBound());
    }
}

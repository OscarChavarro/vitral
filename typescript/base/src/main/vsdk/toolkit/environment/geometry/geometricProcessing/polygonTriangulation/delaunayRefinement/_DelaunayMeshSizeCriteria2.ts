// Copyright (c) 2003-2004  INRIA Sophia-Antipolis (France).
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
// [SHEW2000] Shewchuk, J. R. "Mesh Generation for Domains with Small Angles".
//     Proc. 16th Annual Symposium on Computational Geometry, ACM, 2000, pp. 1-10.
// [SHEW2002] Shewchuk, J. R. "Delaunay Refinement Algorithms for Triangular
//     Mesh Generation". Computational Geometry 22(1-3), 2002, pp. 21-74.

import type { _DelaunayMeshFaceBase2 } from "../basicTriangulationRoutines/constrainedDelaunay/_DelaunayMeshFaceBase2.js";
import { _PlanarConstructions } from "../basicTriangulationRoutines/planar/_PlanarConstructions.js";
import { _DelaunayMeshCriteria2 } from "./_DelaunayMeshCriteria2.js";
import { _TriangleBadness } from "./_TriangleBadness.js";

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
export class _DelaunayMeshSizeCriteria2 extends _DelaunayMeshCriteria2 {
    /** For the length of the edges. There is not any if it is 0. */
    protected readonly sizeBound: number;

    public constructor(minimumSquaredSine = 0.125, sizeBound = 0) {
        super(minimumSquaredSine);
        this.sizeBound = sizeBound;
    }

    public getSizeBound(): number {
        return this.sizeBound;
    }

    public isBadObject(): _DelaunayMeshSizeCriteria2.IsBad {
        return new _DelaunayMeshSizeCriteria2.IsBad(this.getMinimumSquaredSine(), this.getSizeBound());
    }
}

export namespace _DelaunayMeshSizeCriteria2 {
    /** Quality of a face, and priority of its division. */
    export class Quality {
        /** of the minimum angle */
        private squaredSine = 0;

        /** squared, 1 is the bound */
        private relativeSize = 0;

        public size(): number {
            return this.relativeSize;
        }

        public sine(): number {
            return this.squaredSine;
        }

        /**
        As proposed in section [RUPP1995].6, the triangle with the smallest angle is the
        first one to be split. Figure [SHEW2002].42 shows the importance of the order: 290
        triangles, instead of 450 with a simple queue. The triangles that are too large go
        before all the others, the largest one first, which is not in the articles.
        q1.isLess(q2) means q1 is prioritized over q2
        ( q1 == this, q2 == q )
        */
        public isLess(q: Quality): boolean {
            if (this.size() > 1) {
                if (q.size() > 1) {
                    return this.size() > q.size();
                } else {
                    return true; // this is big but not q
                }
            } else if (q.size() > 1) {
                return false; // q is big but not this
            }
            return this.sine() < q.sine();
        }

        public getSquaredSine(): number {
            return this.squaredSine;
        }

        public setSquaredSine(value: number): void {
            this.squaredSine = value;
        }

        public getRelativeSize(): number {
            return this.relativeSize;
        }

        public setRelativeSize(value: number): void {
            this.relativeSize = value;
        }
    }

    export class IsBad extends _DelaunayMeshCriteria2.IsBad {
        /** squared size bound on edge length */
        protected readonly squaredSizeBound: number;

        public constructor(minimumSquaredSine: number, sizeBound = 0) {
            super(minimumSquaredSine);
            this.squaredSizeBound = sizeBound * sizeBound;
        }

        public testQuality(q: Quality): _TriangleBadness {
            if (q.size() > 1) {
                return _TriangleBadness.OVERSIZED;
            }
            if (q.sine() < this.minimumSquaredSine) {
                return _TriangleBadness.SKINNY;
            } else {
                return _TriangleBadness.GOOD;
            }
        }

        /**
        `squaredSine` is the one of the angle between the two longest edges, that is the smallest
        one of the triangle.

        @param q receives the quality of the face
        */
        public testFace(fh: _DelaunayMeshFaceBase2, q: Quality): _TriangleBadness {
            const pa = fh.vertex(0).point();
            const pb = fh.vertex(1).point();
            const pc = fh.vertex(2).point();

            const a = _PlanarConstructions.squaredDistance(pb, pc);
            const b = _PlanarConstructions.squaredDistance(pc, pa);
            const c = _PlanarConstructions.squaredDistance(pa, pb);

            let maximumSquaredLength: number; // squared max edge length
            let secondMaximumSquaredLength: number;

            if (a < b) {
                if (b < c) {
                    maximumSquaredLength = c;
                    secondMaximumSquaredLength = b;
                } else {
                    // c<=b
                    maximumSquaredLength = b;
                    secondMaximumSquaredLength = a < c ? c : a;
                }
            } else {
                // b<=a
                if (a < c) {
                    maximumSquaredLength = c;
                    secondMaximumSquaredLength = a;
                } else {
                    // c<=a
                    maximumSquaredLength = a;
                    secondMaximumSquaredLength = b < c ? c : b;
                }
            }

            q.setRelativeSize(0);
            if (this.squaredSizeBound !== 0) {
                q.setRelativeSize(maximumSquaredLength / this.squaredSizeBound);
                // normalized by size bound to deal
                // with size field
                if (q.size() > 1) {
                    q.setSquaredSine(1); // (do not compute sine)
                    return _TriangleBadness.OVERSIZED;
                }
            }

            const area = 2 * _PlanarConstructions.signedArea(pa, pb, pc);

            q.setSquaredSine((area * area) / (maximumSquaredLength * secondMaximumSquaredLength)); // (sine)

            if (q.sine() < this.minimumSquaredSine) {
                return _TriangleBadness.SKINNY;
            } else {
                return _TriangleBadness.GOOD;
            }
        }
    }
}

// Copyright (c) 1997-2010  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s)     : Olivier Devillers, Mariette Yvinec

// References:
// [BOIS2002] Boissonnat, J.-D. et al. "Triangulations in CGAL". Computational
//     Geometry 22(1-3), 2002, pp. 5-19.
// [DEVI2002] Devillers, O., Pion, S. and Teillaud, M. "Walking in a
//     Triangulation". International Journal of Foundations of Computer Science
//     13(2), 2002, pp. 181-199.
// [FUNK2005] Funke, S., Mehlhorn, K. and Naher, S. "Structural filtering: a
//     paradigm for efficient and exact geometric programs". Computational
//     Geometry 31(3), 2005, pp. 179-194.
// [LAWS1977] Lawson, C. L. "Software for C1 Surface Interpolation". JPL
//     Publication 77-30, 1977. Also in Mathematical Software III, Academic
//     Press, 1977, pp. 161-194.

import { Random } from "../../../../../../../../java/util/Random.js";
import type { Vector2Dd } from "../../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import type { _DelaunayMeshFaceBase2 } from "../constrainedDelaunay/_DelaunayMeshFaceBase2.js";
import { _Sign } from "../constrainedDelaunay/_Sign.js";
import { _Triangulation2 } from "../constrainedDelaunay/_Triangulation2.js";
import { _PlanarConstructions } from "../planar/_PlanarConstructions.js";

type Face = _DelaunayMeshFaceBase2;

/**
Point location in a triangulation: finds the face, the edge or the vertex where a point is. It
does not have any search structure besides the triangulation itself, where it walks from face to
face, as described in [DEVI2002]. The steps are the ones of section [FUNK2005].2: see `locate`.

Correspondence with the articles:
- stochastic walk, section [DEVI2002].5.1: `walkIn2D`, with exact predicates.
- remembering visibility walk, section [DEVI2002].5.1: `inexactLocate`, with cheap ones.
- structural filtering, section [FUNK2005].4.2: `locate`, that joins both of them.
*/
export class _PointLocator {
    /** For the walk with cheap predicates, that may cycle. */
    private static readonly MAXIMUM_STEPS: number = 2500;

    private readonly triangulation: _Triangulation2;

    public constructor(triangulation: _Triangulation2) {
        this.triangulation = triangulation;
    }

    /**
    Point location with structural filtering, as described in section [FUNK2005].2 and, for
    Delaunay triangulations, in section [FUNK2005].4.2. It is a search step: it does not change the
    triangulation, so its predicates may err as long as the final answer is right. It has two
    parts:
    - `inexactLocate` searches with the "cheap" predicates, that are evaluated with floating point
      arithmetic and without a bound of the error.
    - `exactLocate` checks the answer with the "expensive" predicates, that are always right. It
      is done with the orientations of the point with respect to the three sides of the triangle.
      When one of them fails, the repair is to walk across that side, until the right triangle is
      reached.

    The update steps, that are the insertions and the flips, only use exact predicates, so an error
    of the search never damages the triangulation.

    @param place receives the place of the point in the face
    @return null if the triangulation has less than two dimensions and the point is not in it
    */
    public locate(p: Vector2Dd, place: _Triangulation2.LocatePlace, start: Face | null): Face | null {
        return this.exactLocate(p, place, this.inexactLocate(p, start, _PointLocator.MAXIMUM_STEPS));
    }

    /**
    Point location for any dimension of the triangulation. In two dimensions, it is the walk with
    exact predicates, that is the check and the repair of section [FUNK2005].4.2 when it starts at
    the answer of `inexactLocate`.
    */
    private exactLocate(p: Vector2Dd, place: _Triangulation2.LocatePlace, start: Face | null): Face | null {
        /// BORROW: attribute `triangulation`; valid in this function
        const triangulationRef = this.triangulation;
        place.setIndex(4); //general init to avoid warnings.
        place.setType(_Triangulation2.LocateType.OUTSIDE_AFFINE_HULL); //same
        if (triangulationRef.dimension() < 0) {
            return null;
        }
        if (triangulationRef.dimension() === 0) {
            // Do not use finiteVertex directly because there can be hidden vertices
            // (regular triangulations)
            if (triangulationRef.xyEqual(p, triangulationRef.finiteVertex().face().vertex(0).point())) {
                place.setType(_Triangulation2.LocateType.VERTEX);
            }
            return null;
        }
        if (triangulationRef.dimension() === 1) {
            return this.locateIn1D(p, place);
        }

        if (start === null) {
            start = triangulationRef
                .infiniteFace()
                .neighbor(triangulationRef.infiniteFace().index(triangulationRef.infiniteVertex()));
        } else if (triangulationRef.isInfinite(start)) {
            start = start.neighbor(start.index(triangulationRef.infiniteVertex()));
        }

        return this.walkIn2D(start, p, place);
    }

    /**
    Walk with approximate orientations, to find a face that is close to the point: `walkIn2D`
    starts from it, so almost all of the steps are cheap and the answer is still exact. It is the
    search with cheap predicates of the structural filtering, from sections [FUNK2005].2 and
    [FUNK2005].4.2 (see `locate`). An error may be harmless, because there are several paths to the
    right triangle (figure [FUNK2005].1).

    With respect to the article, the search structure is another one. Section [FUNK2005].4.2 goes
    down the history graph of the insertions, that is acyclic, so the search always ends even if the
    predicates err. Here there is no history, and the search is a walk in the triangulation itself:
    the remembering visibility walk of section [DEVI2002].5.1, without the randomness of the
    stochastic one. It may cycle, because of the errors or because the triangulation is not Delaunay,
    so the number of its steps is limited to `remainingSteps`. Any face is a valid answer.
    */
    private inexactLocate(t: Vector2Dd, start: Face | null, remainingSteps: number): Face | null {
        /// BORROW: attribute `triangulation`; valid in this function
        const triangulationRef = this.triangulation;
        if (triangulationRef.dimension() < 2) {
            return start;
        }

        if (start === null) {
            start = triangulationRef
                .infiniteFace()
                .neighbor(triangulationRef.infiniteFace().index(triangulationRef.infiniteVertex()));
        } else if (triangulationRef.isInfinite(start)) {
            start = start.neighbor(start.index(triangulationRef.infiniteVertex()));
        }

        let previous: Face | null = null;
        let c: Face = start;
        let first = true;
        for (;;) {
            if (remainingSteps-- === 0) {
                return c;
            }

            if (triangulationRef.isInfinite(c)) {
                return c;
            }

            const p0 = c.vertex(0).point();
            const p1 = c.vertex(1).point();
            const p2 = c.vertex(2).point();

            if (first) {
                previous = c;
                first = false;
                if (this.hasInexactNegativeOrientation(p0, p1, t)) {
                    c = c.neighbor(2);
                    continue;
                }
                if (this.hasInexactNegativeOrientation(p1, p2, t)) {
                    c = c.neighbor(0);
                    continue;
                }
                if (this.hasInexactNegativeOrientation(p2, p0, t)) {
                    c = c.neighbor(1);
                    continue;
                }
            } else {
                if (c.neighbor(0) === previous) {
                    previous = c;
                    if (this.hasInexactNegativeOrientation(p0, p1, t)) {
                        c = c.neighbor(2);
                        continue;
                    }
                    if (this.hasInexactNegativeOrientation(p2, p0, t)) {
                        c = c.neighbor(1);
                        continue;
                    }
                } else if (c.neighbor(1) === previous) {
                    previous = c;
                    if (this.hasInexactNegativeOrientation(p0, p1, t)) {
                        c = c.neighbor(2);
                        continue;
                    }
                    if (this.hasInexactNegativeOrientation(p1, p2, t)) {
                        c = c.neighbor(0);
                        continue;
                    }
                } else {
                    previous = c;
                    if (this.hasInexactNegativeOrientation(p2, p0, t)) {
                        c = c.neighbor(1);
                        continue;
                    }
                    if (this.hasInexactNegativeOrientation(p1, p2, t)) {
                        c = c.neighbor(0);
                        continue;
                    }
                }
            }
            break;
        }
        return c;
    }

    /**
    The "cheap" evaluation of the orientation, from section [FUNK2005].2: only the first of the three
    stages of a filtered predicate, that is the sign of the floating point result. The "expensive"
    one is `orientation`, that also bounds the error, and repeats the computation when it has to.
    */
    private hasInexactNegativeOrientation(p: Vector2Dd, q: Vector2Dd, r: Vector2Dd): boolean {
        return _PlanarConstructions.determinant(q.x() - p.x(), q.y() - p.y(), r.x() - p.x(), r.y() - p.y()) < 0;
    }

    /** Point location among collinear points: the edges are visited one by one. */
    private locateIn1D(t: Vector2Dd, place: _Triangulation2.LocatePlace): Face | null {
        /// BORROW: attribute `triangulation`; valid in this function
        const triangulationRef = this.triangulation;
        let ff = triangulationRef.infiniteFace();
        let iv = ff.index(triangulationRef.infiniteVertex());
        let f = ff.neighbor(iv);
        const pqt = triangulationRef.orientation(f.vertex(0).point(), f.vertex(1).point(), t);
        if (pqt === _Sign.RIGHT_TURN || pqt === _Sign.LEFT_TURN) {
            place.setType(_Triangulation2.LocateType.OUTSIDE_AFFINE_HULL);
            place.setIndex(4); // should not be used
            return null;
        }

        let i = f.index(ff);
        if (triangulationRef.collinearBetween(t, f.vertex(1 - i).point(), f.vertex(i).point())) {
            place.setType(_Triangulation2.LocateType.OUTSIDE_CONVEX_HULL);
            place.setIndex(iv);
            return ff;
        }

        if (triangulationRef.xyEqual(t, f.vertex(1 - i).point())) {
            place.setType(_Triangulation2.LocateType.VERTEX);
            place.setIndex(1 - i);
            return f;
        }

        ff = ff.neighbor(1 - iv); //the other infinite face
        iv = ff.index(triangulationRef.infiniteVertex());
        f = ff.neighbor(iv);
        i = f.index(ff);
        if (triangulationRef.collinearBetween(t, f.vertex(1 - i).point(), f.vertex(i).point())) {
            place.setType(_Triangulation2.LocateType.OUTSIDE_CONVEX_HULL);
            place.setIndex(iv);
            return ff;
        }
        if (triangulationRef.xyEqual(t, f.vertex(1 - i).point())) {
            place.setType(_Triangulation2.LocateType.VERTEX);
            place.setIndex(1 - i);
            return f;
        }

        const eit = triangulationRef.finiteEdgesBegin();
        for (; !eit.equals(triangulationRef.finiteEdgesEnd()); eit.increment()) {
            const face = eit.get().getFirst()!;
            const u = face.vertex(0);
            const v = face.vertex(1);
            if (triangulationRef.xyEqual(t, v.point())) {
                place.setType(_Triangulation2.LocateType.VERTEX);
                place.setIndex(1);
                return face;
            }
            if (triangulationRef.collinearBetween(u.point(), t, v.point())) {
                place.setType(_Triangulation2.LocateType.EDGE);
                place.setIndex(2);
                return face;
            }
        }
        return null;
    }

    /**
    Walk from the face `c` to the one that contains `t`: the remembering stochastic walk of section
    [DEVI2002].5.1, whose pseudo-code is in the appendix of the article. At each triangle, the walk
    goes through an edge that separates it from `t`. The edge through which it arrived is not tested
    ("remembering"), and the order of the others is random ("stochastic").

    `previous` is the variable of the same name in the pseudo-code, and `leftFirst` is its random
    choice.

    The randomness is necessary: with a fixed order, as in section [LAWS1977].2.4, the walk may
    cycle in a triangulation that is not Delaunay, as the constrained ones (figure [DEVI2002].5).
    With it, theorem 2 of section [DEVI2002].5.2 proves that the walk ends with probability 1. The
    degenerate cases, where `t` is on an edge or on a vertex, only matter in the last triangle.
    Section [BOIS2002].5 also mentions this walk.

    Differences with the pseudo-code: the order in the first triangle is fixed; afterwards there are
    only two edges to choose from, so a coin is enough; and the random sequence starts again in each
    search, so the answer only depends on the triangulation, the start and the point.
    */
    private walkIn2D(c: Face, t: Vector2Dd, place: _Triangulation2.LocatePlace): Face {
        /// BORROW: attribute `triangulation`; valid in this function
        const triangulationRef = this.triangulation;

        // Same sequence as boost::rand48, the generator of the original code: the
        // walk is always the same for the same triangulation and point.
        // The seed is ((1 << 16) | 0x330E) ^ 0x5DEECE66D, that has more than 32 bits
        const coin = new Random(Number(((1n << 16n) | 0x330en) ^ 0x5deece66dn));

        let previous: Face | null = null;
        let first = true;
        for (;;) {
            if (triangulationRef.isInfinite(c)) {
                // c must contain t in its interior
                place.setType(_Triangulation2.LocateType.OUTSIDE_CONVEX_HULL);
                place.setIndex(c.index(triangulationRef.infiniteVertex()));
                return c;
            }

            // else c is finite
            // Instead of testing its edges in a random order we do the following
            // until we find a neighbor to go further:
            // As we come from previous we do not have to check the edge leading to previous
            // Now we flip a coin in order to decide if we start checking the
            // edge before or the edge after the edge leading to previous
            // We do loop unrolling in order to find out if this is faster.
            // In the very beginning we do not have a previous, but for the first step
            // we do not need randomness
            const leftFirst = ((coin.nextInt() >>> 1) & 1) !== 0;

            const p0 = c.vertex(0).point();
            const p1 = c.vertex(1).point();
            const p2 = c.vertex(2).point();
            let o0: number;
            let o1: number;
            let o2: number;

            if (first) {
                previous = c;
                first = false;
                o0 = triangulationRef.orientation(p0, p1, t);
                if (o0 === _Sign.NEGATIVE) {
                    c = c.neighbor(2);
                    continue;
                }
                o1 = triangulationRef.orientation(p1, p2, t);
                if (o1 === _Sign.NEGATIVE) {
                    c = c.neighbor(0);
                    continue;
                }
                o2 = triangulationRef.orientation(p2, p0, t);
                if (o2 === _Sign.NEGATIVE) {
                    c = c.neighbor(1);
                    continue;
                }
            } else if (leftFirst) {
                if (c.neighbor(0) === previous) {
                    previous = c;
                    o0 = triangulationRef.orientation(p0, p1, t);
                    if (o0 === _Sign.NEGATIVE) {
                        c = c.neighbor(2);
                        continue;
                    }
                    o2 = triangulationRef.orientation(p2, p0, t);
                    if (o2 === _Sign.NEGATIVE) {
                        c = c.neighbor(1);
                        continue;
                    }
                    o1 = _Sign.POSITIVE;
                } else if (c.neighbor(1) === previous) {
                    previous = c;
                    o1 = triangulationRef.orientation(p1, p2, t);
                    if (o1 === _Sign.NEGATIVE) {
                        c = c.neighbor(0);
                        continue;
                    }
                    o0 = triangulationRef.orientation(p0, p1, t);
                    if (o0 === _Sign.NEGATIVE) {
                        c = c.neighbor(2);
                        continue;
                    }
                    o2 = _Sign.POSITIVE;
                } else {
                    previous = c;
                    o2 = triangulationRef.orientation(p2, p0, t);
                    if (o2 === _Sign.NEGATIVE) {
                        c = c.neighbor(1);
                        continue;
                    }
                    o1 = triangulationRef.orientation(p1, p2, t);
                    if (o1 === _Sign.NEGATIVE) {
                        c = c.neighbor(0);
                        continue;
                    }
                    o0 = _Sign.POSITIVE;
                }
            } else {
                // the right one first
                if (c.neighbor(0) === previous) {
                    previous = c;
                    o2 = triangulationRef.orientation(p2, p0, t);
                    if (o2 === _Sign.NEGATIVE) {
                        c = c.neighbor(1);
                        continue;
                    }
                    o0 = triangulationRef.orientation(p0, p1, t);
                    if (o0 === _Sign.NEGATIVE) {
                        c = c.neighbor(2);
                        continue;
                    }
                    o1 = _Sign.POSITIVE;
                } else if (c.neighbor(1) === previous) {
                    previous = c;
                    o0 = triangulationRef.orientation(p0, p1, t);
                    if (o0 === _Sign.NEGATIVE) {
                        c = c.neighbor(2);
                        continue;
                    }
                    o1 = triangulationRef.orientation(p1, p2, t);
                    if (o1 === _Sign.NEGATIVE) {
                        c = c.neighbor(0);
                        continue;
                    }
                    o2 = _Sign.POSITIVE;
                } else {
                    previous = c;
                    o1 = triangulationRef.orientation(p1, p2, t);
                    if (o1 === _Sign.NEGATIVE) {
                        c = c.neighbor(0);
                        continue;
                    }
                    o2 = triangulationRef.orientation(p2, p0, t);
                    if (o2 === _Sign.NEGATIVE) {
                        c = c.neighbor(1);
                        continue;
                    }
                    o0 = _Sign.POSITIVE;
                }
            }

            // now p is in c or on its boundary
            const sum =
                (o0 === _Sign.COLLINEAR ? 1 : 0) + (o1 === _Sign.COLLINEAR ? 1 : 0) + (o2 === _Sign.COLLINEAR ? 1 : 0);
            switch (sum) {
                case 0:
                    place.setType(_Triangulation2.LocateType.FACE);
                    place.setIndex(4);
                    break;
                case 1:
                    place.setType(_Triangulation2.LocateType.EDGE);
                    place.setIndex(o0 === _Sign.COLLINEAR ? 2 : o1 === _Sign.COLLINEAR ? 0 : 1);
                    break;
                case 2:
                    place.setType(_Triangulation2.LocateType.VERTEX);
                    place.setIndex(o0 !== _Sign.COLLINEAR ? 2 : o1 !== _Sign.COLLINEAR ? 0 : 1);
                    break;
                default:
                    break;
            }
            return c;
        }
    }
}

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

import { ArrayDeque } from "../../../../../../../java/util/ArrayDeque.js";
import { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import type { _ConstrainedMesh } from "../basicTriangulationRoutines/_ConstrainedMesh.js";
import type { _DelaunayMeshFaceBase2 } from "../basicTriangulationRoutines/constrainedDelaunay/_DelaunayMeshFaceBase2.js";
import type { _DelaunayMeshVertexBase2 } from "../basicTriangulationRoutines/constrainedDelaunay/_DelaunayMeshVertexBase2.js";
import { _Sign } from "../basicTriangulationRoutines/constrainedDelaunay/_Sign.js";
import { _PlanarConstructions } from "../basicTriangulationRoutines/planar/_PlanarConstructions.js";
import { _PlanarLine } from "../basicTriangulationRoutines/planar/_PlanarLine.js";
import { _PlanarPredicates } from "../basicTriangulationRoutines/planar/_PlanarPredicates.js";
import type { _PlanarSegment } from "../basicTriangulationRoutines/planar/_PlanarSegment.js";
import type { _PlanarTriangle } from "../basicTriangulationRoutines/planar/_PlanarTriangle.js";
import { _HandlePair } from "../basicTriangulationRoutines/triangulationDataStructure/_HandlePair.js";

type Vertex = _DelaunayMeshVertexBase2;
type Face = _DelaunayMeshFaceBase2;
type Edge = _HandlePair<Face, number>;

/**
Bounded Voronoi diagram of a constrained Delaunay triangulation, as described in section
[TOUR2010b].2. The cell of a vertex has the points that are closer to it than to any other
vertex, where the distance is infinite when a constrained edge hides the point. The cells are
the ones of the ordinary diagram, clipped by the constrained edges, so they are convex and
simply connected, as the Lloyd iteration needs.

It is the pseudo-dual of the triangulation: the vertex of the diagram that corresponds to a
triangle is its circumcenter, unless the triangle is blind. From definition [TOUR2010b].2.1, a
triangle is blind when a constrained edge separates it from its circumcenter. See figures
[TOUR2010b].4 and [TOUR2010b].5.

Correspondence with [TOUR2010b]:
- algorithm [TOUR2010b].1, "Tag blind triangles": `tagFacesBlind`, with its inner loops in
  `tagNeighborsBlind` and `pushUnvisitedNeighbors`.
- predicate P of section [TOUR2010b].2: `segmentHidesCircumcenter`.
- algorithm [TOUR2010b].2, "Construct a BVD cell": `boundedCell`.
- not in the article: the test of flat triangles, and the cells that are not bounded, which
  are returned empty.
*/
export class _BoundedVoronoiDiagram {
    protected readonly cdt: _ConstrainedMesh;

    public constructor(cdt: _ConstrainedMesh) {
        this.cdt = cdt;
    }

    //----------------------------------------------------------------
    //--------------------ABOUT FACES SIGHT---------------------------
    //----------------------------------------------------------------

    /**
    First step of algorithm [TOUR2010b].1, "Tag all triangles non-blind by default".
    blind = false IFF each face sees its circumcenter
    */
    public tagAllFacesBlind(blind: boolean): void {
        for (const face of this.cdt.allFaceHandles()) {
            face.setBlind(blind);
        }
    }

    /**
    Finds the blind triangles, and the constrained edge that blinds each of them, following
    algorithm [TOUR2010b].1. Only the constrained edges are visited, because the triangles that
    an edge blinds are a connected component that is incident to it (section [TOUR2010b].2).
    The two calls of the loop are the ones "for both adjacent triangles f_e to e" of the
    algorithm.
    */
    public tagFacesBlind(): void {
        if (this.cdt.dimension() < 2) {
            return;
        }

        this.tagAllFacesBlind(false);

        // for each constrained edge, mark blinded triangles
        for (const edge of this.cdt.finiteEdges()) {
            if (this.cdt.isConstrained(edge)) {
                this.tagNeighborsBlind(edge);
                this.tagNeighborsBlind(this.cdt.mirrorEdge(edge));
            }
        }
    }

    /**
    Innermost step of algorithm [TOUR2010b].1, "if f is blinded by e (use P) then tag f as
    blinded by e".
    */
    private tagFaceBlind(f: Face, constraint: Edge): void {
        if (this.segmentHidesCircumcenter(this.cdt.segment(constraint), this.cdt.triangle(f))) {
            f.setBlind(true);
            f.setBlindingConstraint(constraint);
        }
    }

    /**
    Predicate P from section [TOUR2010b].2, in the opposite sense: returns true if the triangle
    tr and its circumcenter are on the opposite side of the segment seg. As in the article, the
    circumcenter is never constructed. A circumcenter that is on the line of the segment is
    hidden too.
    */
    private segmentHidesCircumcenter(seg: _PlanarSegment, tr: _PlanarTriangle): boolean {
        return _PlanarPredicates.sideOfCircumcenter(seg, tr) <= 0;
    }

    /**
    Tags the triangles that are blinded by the constraint, at the side of its face: a traversal
    from that face, with a stack. It follows the loop "while triangles is non-empty" of algorithm
    [TOUR2010b].1, where `seed` is f_e, `constraint` is e and `faces` is the stack "triangles".
    With respect to the original algorithm, current implementation adds an extra check: the flat
    triangles do not start a traversal.
    */
    private tagNeighborsBlind(constraint: Edge): void {
        const seed = constraint.getFirst()!;

        if (
            !this.cdt.isInfinite(seed) &&
            !seed.isBlind() &&
            this.cdt.orientation(seed.vertex(0).point(), seed.vertex(1).point(), seed.vertex(2).point()) !==
                _Sign.COLLINEAR
        ) {
            //to avoid flat triangles outside the domain
            const faces = new ArrayDeque<Face>();
            faces.push(seed);

            while (!faces.isEmpty()) {
                const f = faces.pop();
                this.tagFaceBlind(f, constraint);
                if (f.isBlind()) {
                    this.pushUnvisitedNeighbors(f, faces);
                }
            }
        }
    }

    /**
    Last loop of algorithm [TOUR2010b].1: puts in the stack the neighbors f' of f that are
    finite, are not tagged as blind, and share with f an edge that is not constrained.
    */
    private pushUnvisitedNeighbors(f: Face, faces: ArrayDeque<Face>): void {
        for (let i = 0; i < 3; ++i) {
            const fi = f.neighbor(i);
            const edgeI = new _HandlePair(f, i);
            if (!this.cdt.isConstrained(edgeI) && !fi.isBlind() && !this.cdt.isInfinite(fi)) {
                faces.push(fi);
            }
        }
    }

    /*--------------------------------------------------------------
    ---------------------- BVD CONSTRUCTION ------------------------
    --------------------------------------------------------------*/

    /**
    Vertices of the cell of v, in counterclockwise order, following algorithm [TOUR2010b].2:
    a turn around the vertex that adds circumcenters, or intersections of the edges of the
    ordinary diagram with the constrained edges (figure [TOUR2010b].5).

    Variables follow the ones of the algorithm: `polygon` is P, `face` is f, `next` is f_next,
    `line` is L_(f,f_next), and the results of `getBlindingConstraint` are S_f and S_f_next. The
    order of the cases is the same.

    There are two differences. The same constraint can be stored from each one of its two
    faces, so S_f is also compared with the mirror edge of S_f_next. There are not any vertices
    for the cells that are not bounded, which the article does not mention: it only builds the
    cells of the vertices without constraints, that are the ones that the Lloyd iteration moves.
    */
    public boundedCell(v: Vertex): Vector2Dd[] {
        const polygon: Vector2Dd[] = [];
        if (this.isCellUnbounded(v)) {
            return polygon;
        }

        const face = this.cdt.incidentFaces(v);
        const end = face.copy();
        const next = face.copy();

        do {
            next.increment();
            const line = new _PlanarLine(this.cdt.circumcenter(face.get()), this.cdt.circumcenter(next.get()));

            if (!face.get().isBlind()) {
                //face sees
                polygon.push(this.cdt.circumcenter(face.get()));
                if (next.get().isBlind()) {
                    //next doesn't
                    polygon.push(this.intersect(line, next.get().getBlindingConstraint()));
                }
            } else {
                //face doesn't see
                if (!next.get().isBlind()) {
                    //next sees
                    polygon.push(this.intersect(line, face.get().getBlindingConstraint()));
                } else {
                    //next doesn't
                    const faceConstraint = face.get().getBlindingConstraint();
                    const nextConstraint = next.get().getBlindingConstraint();
                    if (
                        !faceConstraint.equals(nextConstraint) &&
                        !faceConstraint.equals(this.cdt.mirrorEdge(nextConstraint))
                    ) {
                        // the 2 blinding_constraints are different
                        polygon.push(this.intersect(line, faceConstraint));

                        polygon.push(this.intersect(line, nextConstraint));
                    }
                }
            }
            face.increment();
        } while (!face.equals(end));

        return polygon;
    }

    /** Point L_(f,f_next) ∩ S of algorithm [TOUR2010b].2. */
    private intersect(line: _PlanarLine, constraint: Edge): Vector2Dd {
        const segment = this.cdt.segment(constraint);
        const point = new Vector2Dd();
        _PlanarConstructions.intersect(line, new _PlanarLine(segment.getSource(), segment.getTarget()), point);
        return point;
    }

    /** Returns true iff the generator's cell is on the convex hull. */
    private isCellUnbounded(generator: Vertex): boolean {
        const face = this.cdt.incidentFaces(generator);
        const begin = face.copy();
        do {
            if (this.cdt.isInfinite(face.get())) {
                return true;
            }
            face.increment();
        } while (!face.equals(begin));
        return false;
    }
}

// Copyright (c) 2009-2013 INRIA Sophia-Antipolis (France),
//               2014-2015 GeometryFactory (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s) : Jane Tournois, Raul Gallegos, Pierre Alliez, Stéphane Tayeb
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

import { Math } from "../../../../../../../java/lang/Math.js";
import { TreeSet } from "../../../../../../../java/util/TreeSet.js";
import { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import type { _ConstrainedMesh } from "../basicTriangulationRoutines/_ConstrainedMesh.js";
import { _PlanarPointKey } from "../basicTriangulationRoutines/_PlanarPointKey.js";
import type { _DelaunayMeshFaceBase2 } from "../basicTriangulationRoutines/constrainedDelaunay/_DelaunayMeshFaceBase2.js";
import type { _DelaunayMeshVertexBase2 } from "../basicTriangulationRoutines/constrainedDelaunay/_DelaunayMeshVertexBase2.js";
import { _DelaunayTerminator } from "../delaunayRefinement/_DelaunayTerminator.js";
import { _BoundedVoronoiDiagram } from "./_BoundedVoronoiDiagram.js";
import { _CentroidRelocation } from "./_CentroidRelocation.js";
import { _MeshSizingField } from "./_MeshSizingField.js";

type Vertex = _DelaunayMeshVertexBase2;

/**
Iterative optimizer of the positions of the vertices of a mesh. With `_CentroidRelocation` as its
`moveFunction`, it is Lloyd's method as described in section [DU1999].5.2, applied to a
triangulation with constraints as described in section [TOUR2010b].3.

Correspondence with [DU1999].5.2:
- step 0, the initial points: the vertices of the mesh that is received.
- step 1, the Voronoi tessellation: `updateMesh`, that updates its dual, and
  `updateBlindFaces`. The cells are built one by one, when they are needed.
- step 2, the centroids are the new points: `computeMoves`.
- step 3, the convergence criterion: `checkConvergence`.

It is the "Method I" of section [LLOY1982].VI, that is defined in one dimension and alternates
two conditions: the generators are the centroids of their cells (section [LLOY1982].IV), and the
cells have the points that are closer to their generator than to the others (section
[LLOY1982].V), that is, they are the ones of the Voronoi diagram. Neither of the two steps
increases the energy, but its limit may be a local minimum, or even a saddle point, instead of
the absolute minimum (section [LLOY1982].VI, with examples in appendix B of the article).
*/
export class _LloydIteration {
    // -----------------------------------
    // Private data
    // -----------------------------------
    private readonly cdt: _ConstrainedMesh;
    private readonly squaredFreezeRatio: number;
    private readonly convergenceRatio: number;
    private readonly moveFunction: _CentroidRelocation;
    private readonly sizingField: _MeshSizingField;
    private seeds: readonly Vector2Dd[];
    private seedsMark: boolean;
    private readonly frozenPoints: TreeSet<_PlanarPointKey> = new TreeSet();

    private readonly bigMoves: number[] = [];

    /**
    Constructor. There are no criteria when the ratios are zero.
    */
    public constructor(
        cdt: _ConstrainedMesh,
        convergenceRatio = 0, //no criterion
        freezeRatio = 0, //no criterion
        moveFunction: _CentroidRelocation = new _CentroidRelocation(),
    ) {
        this.cdt = cdt;
        this.squaredFreezeRatio = freezeRatio * freezeRatio;
        this.convergenceRatio = convergenceRatio;
        this.moveFunction = moveFunction;
        this.sizingField = new _MeshSizingField(cdt);
        this.seeds = [];
        this.seedsMark = false;
    }

    /** The components that contain a seed are marked with `mark`. */
    public setSeeds(seeds: readonly Vector2Dd[], mark = false): void {
        this.seeds = [...seeds];
        this.seedsMark = mark;
    }

    /** The vertices at these positions do not move. It is not in CGAL. */
    public setFrozenPoints(points: readonly Vector2Dd[]): void {
        this.frozenPoints.clear();
        for (const point of points) {
            this.frozenPoints.add(new _PlanarPointKey(point.x(), point.y()));
        }
    }

    /**
    Alternates the relocation of all the vertices to the centroids of their cells and the update
    of the triangulation, as described in sections [DU1999].5.2 and [TOUR2010b].3. The vertices
    with incident constraints do not move.

    There are three stop criteria besides the number of iterations. `checkConvergence` is an
    adaptation of the one of section [TOUR2010b].3. The other two are not in the articles, and
    depend on the vertices that are frozen because they hardly move: the process stops when there
    is not any vertex left to move, or when the ones left are less than 1% and their number does
    not change.
    */
    public run(numberOfIterations: number): void {
        // Fill list containing moving vertices
        const movingVertices: Vertex[] = [];
        /// OWN: released at the end of this function
        const vit = this.cdt.finiteVerticesBegin();
        for (; !vit.equals(this.cdt.finiteVerticesEnd()); vit.increment()) {
            if (
                !this.cdt.areThereIncidentConstraints(vit.get()) &&
                !this.frozenPoints.contains(new _PlanarPointKey(vit.get().point().x(), vit.get().point().y()))
            ) {
                movingVertices.push(vit.get());
            }
        }

        const initialNumberOfVertices = movingVertices.length;

        // Initialize big moves (stores the largest moves)
        this.bigMoves.length = 0;
        const bigMovesSize = Math.max(1, globalThis.Math.trunc(movingVertices.length / 100));
        for (let i = 0; i < bigMovesSize; ++i) {
            this.bigMoves.push(0.0);
        }

        let numberOfMovedVertices = -1;

        // Iterate
        for (let i = 0; i < numberOfIterations; ++i) {
            this.beforeMove();

            // Compute move for each vertex
            const moves = this.computeMoves(movingVertices);

            //Pb with Freeze : sometimes a few vertices continue moving indefinitely
            //if the nb of moving vertices is < 2% of total nb AND does not decrease
            if (
                this.squaredFreezeRatio > 0 &&
                numberOfMovedVertices >= 0 &&
                numberOfMovedVertices < 0.01 * initialNumberOfVertices &&
                numberOfMovedVertices === movingVertices.length
            ) {
                // we should stop because we are
                // probably entering an infinite instable loop
                break;
            }

            if (this.checkConvergence()) {
                break;
            }

            // Update mesh with those moves
            this.updateMesh(moves);
            numberOfMovedVertices = movingVertices.length;

            this.afterMove();
        }

        this.afterAllMoves();
    }

    /**
    Returns moves for vertices of list `movingVertices`, that is left with the ones that
    are still moving.
    */
    private computeMoves(movingVertices: Vertex[]): _LloydIteration.Move[] {
        // Store new location of points which have to move
        const moves: _LloydIteration.Move[] = [];

        // reset worst_move list
        for (let i = 0; i < this.bigMoves.length; ++i) {
            this.bigMoves[i] = 0.0;
        }

        // Get move for each moving vertex
        const stillMoving: Vertex[] = [];
        for (const oldv of movingVertices) {
            const move = this.computeMove(oldv);

            if (!(move.x() === 0 && move.y() === 0)) {
                moves.push(new _LloydIteration.Move(oldv, oldv.point().add(move)));
                stillMoving.push(oldv);
            } else if (!(this.squaredFreezeRatio > 0)) {
                //freezing OFF
                stillMoving.push(oldv);
            }
        }
        movingVertices.length = 0;
        for (const vertex of stillMoving) {
            movingVertices.push(vertex);
        }
        return moves;
    }

    /**
    Returns the move for vertex `v`.

    `squaredMoveRatio` is the square of the move ratio mr(x) = |x - x*| / diameter(V) from
    section [TOUR2010b].3, but relative to the smallest circumradius of the incident faces, that
    is cheaper to find than the diameter of the cell V. A vertex with a ratio under the freeze
    bound is not moved any more, which is not in the article.
    */
    private computeMove(v: Vertex): Vector2Dd {
        // Get move from move function
        const move = this.moveFunction.computeMove(v, this.cdt, this.sizingField);

        const squaredLocalSize = this.minimumSquaredCircumradius(v);
        if (squaredLocalSize === 0) {
            return new Vector2Dd();
        }

        const squaredMoveRatio = move.lengthSquared() / squaredLocalSize;

        // Move point only if displacement is big enough w.r.t. local size
        if (squaredMoveRatio < this.squaredFreezeRatio) {
            return new Vector2Dd();
        }

        // Update big moves
        this.updateBigMoves(squaredMoveRatio);

        return move;
    }

    /** Returns the minimum cicumradius length of faces incident to `v`. */
    private minimumSquaredCircumradius(v: Vertex): number {
        const face = this.cdt.incidentFaces(v);
        const end = face.copy();

        // Get first face sq_circumradius_length
        // Initialize min
        let minimumSquaredRadius = Number.MAX_VALUE;
        // Find the minimum value
        do {
            if (!this.cdt.isInfinite(face.get())) {
                const sqr = this.squaredCircumradius(face.get());
                if (sqr < minimumSquaredRadius) {
                    minimumSquaredRadius = sqr;
                }
            }
            face.increment();
        } while (!face.equals(end));

        return minimumSquaredRadius;
    }

    private squaredCircumradius(f: _DelaunayMeshFaceBase2): number {
        const center = this.cdt.circumcenter(f);
        const p0 = f.vertex(0).point();
        return center.subtract(p0).lengthSquared();
    }

    /** update bigMoves list, from the largest to the smallest, with newSquaredMoveRatio value */
    private updateBigMoves(newSquaredMoveRatio: number): void {
        const last = this.bigMoves.length - 1;
        if (newSquaredMoveRatio > this.bigMoves[last]!) {
            // Remove last value
            this.bigMoves.pop();

            // Insert value at the right place
            let position = 0;
            while (position < last && !(this.bigMoves[position]! < newSquaredMoveRatio)) {
                ++position;
            }

            this.bigMoves.splice(position, 0, newSquaredMoveRatio);
        }
    }

    /**
    Convergence criterion. The one of section [TOUR2010b].3 stops when the largest move ratio of
    all the generators is less than p, with a typical value of 1%. Here it is the mean of the 1%
    of the moves with the largest ratios that has to be less than `convergenceRatio`.
    */
    private checkConvergence(): boolean {
        let sum = 0;
        for (const bigMove of this.bigMoves) {
            sum += Math.sqrt(bigMove);
        }

        return sum / this.bigMoves.length < this.convergenceRatio;
    }

    /**
    Updates the triangulation after the relocation of its vertices. Each vertex is removed, and
    inserted again in its new position.
    */
    private updateMesh(moves: readonly _LloydIteration.Move[]): void {
        // Apply moves in triangulation
        /// BORROW: element of `moves`; valid in this function
        for (const moveRef of moves) {
            const v = moveRef.getVertex();
            const newPosition = moveRef.getPosition();
            const size = v.getSizingInfo();

            //cdt.move(v, newPosition);
            //function not available, see _ConstrainedTriangulation2
            this.cdt.remove(v);
            const newV = this.cdt.insert(newPosition);

            newV.setSizingInfo(size);
        }
    }

    private beforeMove(): void {
        this.updateBlindFaces();
    }

    private afterMove(): void {
        //update inside/outside tags
        _DelaunayTerminator.markFacets(
            this.cdt,
            this.seeds,
            this.seedsMark /*faces that are not in domain are tagged false*/,
        );
    }

    private afterAllMoves(): void {
        this.updateBlindFaces();
    }

    /** Algorithm [TOUR2010b].1, that has to be repeated each time that the triangulation changes. */
    private updateBlindFaces(): void {
        const cvd = new _BoundedVoronoiDiagram(this.cdt);
        cvd.tagFacesBlind();
    }
}

export namespace _LloydIteration {
    export class Move {
        private readonly vertex: Vertex;
        private readonly position: Vector2Dd;

        public constructor(vertex: Vertex, position: Vector2Dd) {
            this.vertex = vertex;
            this.position = position;
        }

        public getVertex(): Vertex {
            return this.vertex;
        }

        public getPosition(): Vector2Dd {
            return this.position;
        }
    }
}

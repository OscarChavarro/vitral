// Copyright (c) 2004-2006  INRIA Sophia-Antipolis (France).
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
// [SHEW2002] Shewchuk, J. R. "Delaunay Refinement Algorithms for Triangular
//     Mesh Generation". Computational Geometry 22(1-3), 2002, pp. 21-74.
// [RINE2007] Rineau, L. and Yvinec, M. "A generic software design for Delaunay
//     refinement meshing". Computational Geometry 38(1-2), 2007, pp. 100-110.

import type { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import type { _ConstrainedMesh } from "../basicTriangulationRoutines/_ConstrainedMesh.js";
import type { _DelaunayMeshFaceBase2 } from "../basicTriangulationRoutines/constrainedDelaunay/_DelaunayMeshFaceBase2.js";
import type { _DelaunayMeshVertexBase2 } from "../basicTriangulationRoutines/constrainedDelaunay/_DelaunayMeshVertexBase2.js";
import { _Triangulation2 } from "../basicTriangulationRoutines/constrainedDelaunay/_Triangulation2.js";
import type { _EncroachedSubsegmentsLevelWithClusters } from "../basicTriangulationRoutines/encroachedSegments/_EncroachedSubsegmentsLevelWithClusters.js";
import { _TriangulationMesherLevelTraits2 } from "../basicTriangulationRoutines/mesherLevel/_TriangulationMesherLevelTraits2.js";
import { _PlanarBox } from "../basicTriangulationRoutines/planar/_PlanarBox.js";
import type { _PlanarTriangle } from "../basicTriangulationRoutines/planar/_PlanarTriangle.js";
import { _BadTriangleQueue } from "./_BadTriangleQueue.js";
import { _DelaunayMeshSizeCriteria2 } from "./_DelaunayMeshSizeCriteria2.js";
import { _NoAfterNoInsertion } from "./_NoAfterNoInsertion.js";
import { _TriangleBadness } from "./_TriangleBadness.js";

type Vertex = _DelaunayMeshVertexBase2;
type Face = _DelaunayMeshFaceBase2;
type Quality = _DelaunayMeshSizeCriteria2.Quality;
type Zone = _TriangulationMesherLevelTraits2.Zone;

/**
Base of the second level of the refinement: the faces that do not satisfy the criteria. It is the
level Facets_level_2 of section [RINE2007].4.1, with the primitive methods of section
[RINE2007].3.1 (see `_MesherLevel`).

It is the rule that splits the skinny triangles in the algorithm DelaunayRefine of section
[RUPP1995].2: the triangle is split at its circumcenter (SplitTri), unless that point encroaches
upon some segments, and then they are split instead. The test of the circumcenter is in the level
of the edges (`_EncroachedSubsegmentsLevelBaseWithClusters.checkRefinementPointImpl`).

The faces that are large are also split, as proposed in section [RUPP1995].6.

Previous is the whole previous subsegmentsLevel.
*/
export abstract class _BadTrianglesLevelBase extends _NoAfterNoInsertion<Face, _PlanarTriangle> {
    // --- PROTECTED MEMBER DATA ---

    /** The meshing criteria */
    protected readonly criteria: _DelaunayMeshSizeCriteria2;
    protected readonly previous: _EncroachedSubsegmentsLevelWithClusters;

    /** List of bad finite faces */
    protected readonly badTriangles: _BadTriangleQueue = new _BadTriangleQueue();

    protected currentBadness: _TriangleBadness = _TriangleBadness.GOOD;

    // CONSTRUCTORS

    public constructor(
        t: _ConstrainedMesh,
        initialCriteria: _DelaunayMeshSizeCriteria2,
        prev: _EncroachedSubsegmentsLevelWithClusters,
    ) {
        super(t, prev);
        this.criteria = initialCriteria;
        this.previous = prev;
    }

    // MESHER_LEVEL FUNCTIONS

    protected override geometryImpl(f: Face): _PlanarTriangle {
        return this.triangulationRefImpl().geometry(f);
    }

    /**
    Scans all faces in domain and put them in the map if they are
    bad. It is the primitive scan_triangulation of section [RINE2007].3.1,
    and lines 7 to 9 of figure [SHEW2002].38. With respect to that figure,
    the skinny triangles whose small angle separates two input segments
    are not excluded: it is the decision of the Terminator that drops them.
    */
    public override scanTriangulationImpl(): void {
        this.badTriangles.clear();

        for (const face of this.triangulationRefImpl().finiteFaceHandles()) {
            if (face.isInDomain()) {
                const q = new _DelaunayMeshSizeCriteria2.Quality();
                const badness = this.isBad(face, q);
                if (badness !== _TriangleBadness.GOOD) {
                    this.pushInBadTriangles(face, q);
                }
            }
        }
    }

    /**
    Triangles that the circumcenter p of the face will remove, with the Bowyer-Watson algorithm for
    constrained triangulations (section [SHEW2002].3.1). The search of p begins at the face, as
    proposed in section [RUPP1995].6. When there are not encroached edges, p is always inside of
    the triangulation (lemma 1 of section [SHEW2002].3.1).
    */
    public override conflictsZoneImpl(p: Vector2Dd, fh: Face): Zone {
        const zone = new _TriangulationMesherLevelTraits2.Zone();

        zone.setLocatedFace(this.triangulationRefImpl().locate(p, fh, zone.getPlace()));

        zone.setParentFace(fh);

        this.triangulationRefImpl().getConflictsAndBoundary(p, zone.getFaces(), zone.getBoundaryEdges(), fh);
        return zone;
    }

    /** Tells if the queue of bad triangles is empty or not. */
    public override isToBeRefinedEmptyImpl(): boolean {
        return this.badTriangles.empty();
    }

    /** Get the next bad triangle. */
    public override getNextElementImpl(): Face {
        const fh = this.badTriangles.front();
        this.currentBadness = this.isBad(this.badTriangles.frontQuality());

        return fh;
    }

    /** Pop the first face of the map. */
    public override popNextElementImpl(): void {
        this.badTriangles.popFront();
    }

    /** Returns the circumcenter of the face, as in the subroutine SplitTri of section [RUPP1995].2. */
    public override refinementPointImpl(f: Face): Vector2Dd {
        return this.triangulationRefImpl().circumcenter(f);
    }

    /**
    Says to the level of the edges whether the face is too large, that is
    condition B of section [SHEW2002].6.3.
    \todo ??
    */
    public override beforeConflictsImpl(): void {
        /// @todo modularize
        this.previous.setTriangleOversized(this.currentBadness === _TriangleBadness.OVERSIZED);
    }

    /** Remove the conflicting faces from the bad faces map. */
    public override beforeInsertionImpl(_f: Face | null, _p: Vector2Dd, zone: Zone): void {
        /** @todo Perhaps this function is useless. */
        for (const fh of zone.getFaces()) {
            if (fh.isInDomain()) {
                this.removeBadTriangle(fh);
            }
            if (zone.getPlace().getType() !== _Triangulation2.LocateType.VERTEX) {
                fh.setInDomain(false);
            }
        }
    }

    /** Second part of the Bowyer-Watson insertion: joins the boundary of the hole with p. */
    public override insertImpl(p: Vector2Dd, zone: Zone): Vertex {
        if (zone.getPlace().getType() === _Triangulation2.LocateType.VERTEX) {
            return zone.getLocatedFace()!.vertex(zone.getPlace().getIndex());
        }
        return this.triangulationRefImpl().starHole(p, zone.getBoundaryEdges(), zone.getFaces());
    }

    /**
    Restore markers in the star of `v`. It is the primitive after_insertion of section
    [RINE2007].3.1.
    */
    public override afterInsertionImpl(v: Vertex): void {
        const fc = this.triangulationRefImpl().incidentFaces(v);
        const fcbegin = fc.copy();
        do {
            fc.get().setInDomain(true);
            fc.increment();
        } while (!fc.equals(fcbegin));
        this.computeNewBadTriangles(v);
    }

    // AUXILIARY FUNCTIONS

    /** Auxiliary function called to put a new face in the map. */
    private pushInBadTriangles(fh: Face, q: Quality): void {
        this.badTriangles.insert(fh, q);
    }

    // Functions that maintain the map of bad faces.

    /**
    Updates the map with faces incident to the vertex `v`. It is public because the visitor of the
    edges calls it.

    Tests the new triangles, that are the ones incident to the new vertex: lines 50, 54 and 55 of the
    subroutine NewVertex in figure [SHEW2002].39. With respect to the article, current implementation
    adds an extra check: the triangles that are as small as the rounding errors are accepted.
    */
    public computeNewBadTriangles(v: Vertex): void;
    /** In the case of locateType == VERTEX */
    public computeNewBadTriangles(faces: readonly Face[]): void;
    public computeNewBadTriangles(changed: Vertex | readonly Face[]): void {
        if (changed instanceof Array) {
            this.computeNewBadTrianglesOfFaces(changed);
        } else {
            this.computeNewBadTrianglesOfVertex(changed as Vertex);
        }
    }

    private computeNewBadTrianglesOfVertex(v: Vertex): void {
        /// OWN: released at the end of this function
        const fc = this.triangulationRefImpl().incidentFaces(v);
        /// OWN: released at the end of this function
        const fcbegin = fc.copy();
        do {
            const face = fc.get();
            fc.increment();
            if (!this.triangulationRefImpl().isInfinite(face)) {
                if (face.isInDomain()) {
                    const q = new _DelaunayMeshSizeCriteria2.Quality();
                    const badness = this.isBad(face, q);
                    if (badness !== _TriangleBadness.GOOD) {
                        const box = new _PlanarBox(face.vertex(0).point());
                        box.include(face.vertex(1).point());
                        box.include(face.vertex(2).point());
                        if (box.isWithin(4)) {
                            continue;
                        }
                        this.pushInBadTriangles(face, q);
                    }
                }
            }
        } while (!fc.equals(fcbegin));
    }

    private computeNewBadTrianglesOfFaces(faces: readonly Face[]): void {
        for (const fh of faces) {
            if (!this.triangulationRefImpl().isInfinite(fh)) {
                if (fh.isInDomain()) {
                    const q = new _DelaunayMeshSizeCriteria2.Quality();
                    const badness = this.isBad(fh, q);
                    if (badness !== _TriangleBadness.GOOD) {
                        this.pushInBadTriangles(fh, q);
                    }
                }
            }
        }
    }

    /** Auxiliary function called to erase a face handle from the map. */
    public removeBadTriangle(fh: Face): void {
        this.badTriangles.erase(fh);
    }

    // ACCESS FUNCTION

    /** @param q receives the quality of the face */
    public isBad(f: Face, q: Quality): _TriangleBadness;
    public isBad(q: Quality): _TriangleBadness;
    public isBad(a: Face | Quality, q?: Quality): _TriangleBadness {
        if (q === undefined) {
            return this.criteria.isBadObject().testQuality(a as Quality);
        }
        return this.criteria.isBadObject().testFace(a as Face, q);
    }
}

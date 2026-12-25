// Copyright (c) 2003-2007  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org)
//
// $URL$
// $Id$
// SPDX-License-Identifier: LGPL-3.0-or-later OR LicenseRef-Commercial
//
//
// Author(s)     : Laurent RINEAU

// References:
// [RUPP1995] Ruppert, J. "A Delaunay Refinement Algorithm for Quality
//     2-Dimensional Mesh Generation". Journal of Algorithms 18(3), 1995,
//     pp. 548-585.
// [RINE2007] Rineau, L. and Yvinec, M. "A generic software design for Delaunay
//     refinement meshing". Computational Geometry 38(1-2), 2007, pp. 100-110.

import type { _DelaunayMeshFaceBase2 } from "../basicTriangulationRoutines/constrainedDelaunay/_DelaunayMeshFaceBase2.js";
import { _PlanarPredicates } from "../basicTriangulationRoutines/planar/_PlanarPredicates.js";
import { _HandleMap } from "../basicTriangulationRoutines/triangulationDataStructure/_HandleMap.js";
import type { _DelaunayMeshSizeCriteria2 } from "./_DelaunayMeshSizeCriteria2.js";
import { _Treap } from "./_Treap.js";

type Face = _DelaunayMeshFaceBase2;
type Quality = _DelaunayMeshSizeCriteria2.Quality;

/**
Faces sorted by their quality, the worst one first. It is the priority queue of skinny triangles
that section [RUPP1995].6 proposes to find the smallest angle of the mesh, and the set
to_be_refined of the level of the faces (section [RINE2007].3.1).

The result of the refinement depends on the order of the faces with the same quality, which is
not the one of their insertion. The articles do not define it. The place of a new face among them
depends on the next face by position, that is the first one whose vertices go after the ones of
the new face:
- if the next face has the same quality, the new one goes just before it;
- if the next face is worse, the new one goes before all of its equals;
- if the next face is better, or there is not any, it goes after all of them.
*/
export class _BadTriangleQueue {
    private readonly byPosition: _Treap<_BadTriangleQueue.Entry> = new _Treap();
    private readonly byQuality: _Treap<_BadTriangleQueue.Entry> = new _Treap();

    /** Null for the faces that are not in the queue. */
    private readonly entries: _HandleMap<Face, _BadTriangleQueue.Entry | null> = new _HandleMap(
        (): _BadTriangleQueue.Entry | null => null,
    );

    public empty(): boolean {
        return this.byQuality.isEmpty();
    }

    public clear(): void {
        while (!this.empty()) {
            this.popFront();
        }
    }

    /** Does nothing if the face was already in the queue. */
    public insert(face: Face, quality: Quality): void {
        if (this.entries.get(face) !== null) {
            return;
        }

        const entry = new _BadTriangleQueue.Entry(face, quality);
        entry.positionNode = this.byPosition.add(entry, _BadTriangleQueue.positionLess);
        const next = this.byPosition.next(entry.positionNode);
        if (next === null || quality.isLess(next.getValue()!.quality)) {
            entry.qualityNode = this.byQuality.add(entry, _BadTriangleQueue.isWorse);
        } else if (next.getValue()!.quality.isLess(quality)) {
            entry.qualityNode = this.byQuality.add(entry, _BadTriangleQueue.isNotBetter);
        } else {
            entry.qualityNode = this.byQuality.addBefore(entry, next.getValue()!.qualityNode!);
        }
        this.entries.set(face, entry);
    }

    /**
    Does nothing if the face is not in the queue. The vertices of the face must
    be the ones that it had when it was inserted.
    */
    public erase(face: Face): void {
        const entry = this.entries.get(face);
        if (entry === null) {
            return;
        }
        this.byPosition.remove(entry.positionNode!);
        this.byQuality.remove(entry.qualityNode!);
        this.entries.set(face, null);
    }

    public front(): Face {
        return this.byQuality.first().getValue()!.face;
    }

    public frontQuality(): Quality {
        return this.byQuality.first().getValue()!.quality;
    }

    public popFront(): void {
        const face = this.front();
        this.erase(face);
    }

    private static positionLess(a: _BadTriangleQueue.Entry, b: _BadTriangleQueue.Entry): boolean {
        for (let i = 0; i < 3; ++i) {
            const order = _PlanarPredicates.compareXY(a.face.vertex(i).point(), b.face.vertex(i).point());
            if (order !== 0) {
                return order < 0;
            }
        }
        return false;
    }

    private static isWorse(a: _BadTriangleQueue.Entry, b: _BadTriangleQueue.Entry): boolean {
        return a.quality.isLess(b.quality);
    }

    private static isNotBetter(a: _BadTriangleQueue.Entry, b: _BadTriangleQueue.Entry): boolean {
        return !b.quality.isLess(a.quality);
    }
}

export namespace _BadTriangleQueue {
    export class Entry {
        public readonly face: Face;
        public readonly quality: Quality;
        public positionNode: _Treap.Node<Entry> | null = null;
        public qualityNode: _Treap.Node<Entry> | null = null;

        public constructor(face: Face, quality: Quality) {
            this.face = face;
            this.quality = quality;
        }
    }
}

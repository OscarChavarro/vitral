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
    /// ARENA: the same entries of `entries`; taken out here before `erase` releases them
    private readonly byPosition: _Treap<_BadTriangleQueue.Entry> = new _Treap();
    /// ARENA: the same entries of `entries`; taken out here before `erase` releases them
    private readonly byQuality: _Treap<_BadTriangleQueue.Entry> = new _Treap();

    /** Null for the faces that are not in the queue. */
    /// OWN: elements are part of this object until `_BadTriangleQueue.erase` or `clear`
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

        /// OWN: handed to `entries`
        const entry = new _BadTriangleQueue.Entry(face, quality);
        entry.setPositionNode(this.byPosition.add(entry, _BadTriangleQueue.positionLess));
        /// ARENA: node of the treap `byPosition`; released by the treap
        const nextRef = this.byPosition.next(entry.getPositionNode()!);
        if (nextRef === null || quality.isLess(nextRef.getValue()!.getQuality())) {
            entry.setQualityNode(this.byQuality.add(entry, _BadTriangleQueue.isWorse));
        } else if (nextRef.getValue()!.getQuality().isLess(quality)) {
            entry.setQualityNode(this.byQuality.add(entry, _BadTriangleQueue.isNotBetter));
        } else {
            entry.setQualityNode(this.byQuality.addBefore(entry, nextRef.getValue()!.getQualityNode()!));
        }
        this.entries.set(face, entry);
    }

    /**
    Does nothing if the face is not in the queue. The vertices of the face must
    be the ones that it had when it was inserted.
    */
    public erase(face: Face): void {
        /// OWN: entry of `entries` for this face; taken out and released here
        const entry = this.entries.get(face);
        if (entry === null) {
            return;
        }
        this.byPosition.remove(entry.getPositionNode()!);
        this.byQuality.remove(entry.getQualityNode()!);
        this.entries.set(face, null);
    }

    public front(): Face {
        return this.byQuality.first().getValue()!.getFace();
    }

    public frontQuality(): Quality {
        return this.byQuality.first().getValue()!.getQuality();
    }

    public popFront(): void {
        const face = this.front();
        this.erase(face);
    }

    /// BORROW: `aRef`, `bRef`: valid during the call
    private static positionLess(aRef: _BadTriangleQueue.Entry, bRef: _BadTriangleQueue.Entry): boolean {
        for (let i = 0; i < 3; ++i) {
            const order = _PlanarPredicates.compareXY(
                aRef.getFace().vertex(i).point(),
                bRef.getFace().vertex(i).point(),
            );
            if (order !== 0) {
                return order < 0;
            }
        }
        return false;
    }

    /// BORROW: `aRef`, `bRef`: valid during the call
    private static isWorse(aRef: _BadTriangleQueue.Entry, bRef: _BadTriangleQueue.Entry): boolean {
        return aRef.getQuality().isLess(bRef.getQuality());
    }

    /// BORROW: `aRef`, `bRef`: valid during the call
    private static isNotBetter(aRef: _BadTriangleQueue.Entry, bRef: _BadTriangleQueue.Entry): boolean {
        return !bRef.getQuality().isLess(aRef.getQuality());
    }
}

export namespace _BadTriangleQueue {
    export class Entry {
        private readonly face: Face;
        private readonly quality: Quality;
        /// ARENA: node of the treap `byPosition`; released by the treap
        private positionNodeRef: _Treap.Node<Entry> | null = null;
        /// ARENA: node of the treap `byQuality`; released by the treap
        private qualityNodeRef: _Treap.Node<Entry> | null = null;

        /// BORROW: `qualityRef`: kept in attribute `ownerRef`
        public constructor(face: Face, qualityRef: Quality) {
            this.face = face;
            this.quality = qualityRef;
        }

        public getFace(): Face {
            return this.face;
        }

        public getQuality(): Quality {
            return this.quality;
        }

        /// ARENA (return): attribute `positionNodeRef`
        public getPositionNode(): _Treap.Node<Entry> | null {
            return this.positionNodeRef;
        }

        /// ARENA: `valueRef`: kept in attribute `positionNodeRef`
        public setPositionNode(valueRef: _Treap.Node<Entry> | null): void {
            this.positionNodeRef = valueRef;
        }

        /// ARENA (return): attribute `qualityNodeRef`
        public getQualityNode(): _Treap.Node<Entry> | null {
            return this.qualityNodeRef;
        }

        /// ARENA: `valueRef`: kept in attribute `qualityNodeRef`
        public setQualityNode(valueRef: _Treap.Node<Entry> | null): void {
            this.qualityNodeRef = valueRef;
        }
    }
}

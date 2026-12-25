// Copyright (c) 2003-2007  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org)
//
// SPDX-License-Identifier: LGPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s)     : Laurent RINEAU

// References:
// [RUPP1995] Ruppert, J. "A Delaunay Refinement Algorithm for Quality
//     2-Dimensional Mesh Generation". Journal of Algorithms 18(3), 1995,
//     pp. 548-585.
// [RINE2007] Rineau, L. and Yvinec, M. "A generic software design for Delaunay
//     refinement meshing". Computational Geometry 38(1-2), 2007, pp. 100-110.

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.delaunayRefinement;

import java.util.function.BiPredicate;

import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshFaceBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar._PlanarPredicates;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._HandleMap;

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
public class _BadTriangleQueue {
    private static class Entry {
        private final _DelaunayMeshFaceBase2 face;
        private final _DelaunayMeshSizeCriteria2.Quality quality;
        /// ARENA: node of the treap `byPosition`; released by the treap.
        private _Treap.Node<Entry> positionNodeRef;
        /// ARENA: node of the treap `byQuality`; released by the treap.
        private _Treap.Node<Entry> qualityNodeRef;

        public Entry(_DelaunayMeshFaceBase2 face, _DelaunayMeshSizeCriteria2.Quality quality) {
            this.face = face;
            this.quality = new _DelaunayMeshSizeCriteria2.Quality(quality);
            positionNodeRef = null;
            qualityNodeRef = null;
        }

        public _DelaunayMeshFaceBase2 getFace()
        {
            return face;
        }

        public _DelaunayMeshSizeCriteria2.Quality getQuality()
        {
            return quality;
        }

        /// BORROW (return): attribute `positionNodeRef`.
        public _Treap.Node<Entry> getPositionNode()
        {
            return positionNodeRef;
        }

        /// ARENA: `positionNodeRef`: node of this treap; released with the treap.
        public void setPositionNode(_Treap.Node<Entry> positionNodeRef)
        {
            this.positionNodeRef = positionNodeRef;
        }

        /// BORROW (return): attribute `qualityNodeRef`.
        public _Treap.Node<Entry> getQualityNode()
        {
            return qualityNodeRef;
        }

        /// ARENA: `qualityNodeRef`: node of this treap; released with the treap.
        public void setQualityNode(_Treap.Node<Entry> qualityNodeRef)
        {
            this.qualityNodeRef = qualityNodeRef;
        }
    }

    private static class PositionLess implements BiPredicate<Entry, Entry> {
        /// BORROW: `aRef`, `bRef`: valid during the call.
        @Override
        public boolean test(Entry aRef, Entry bRef) {
            for (int i = 0; i < 3; ++i) {
                int order = _PlanarPredicates.compareXY(aRef.getFace().vertex(i).point(), bRef.getFace().vertex(i).point());
                if (order != 0)
                    return order < 0;
            }
            return false;
        }
    }

    private static class IsWorse implements BiPredicate<Entry, Entry> {
        /// BORROW: `aRef`, `bRef`: valid during the call.
        @Override
        public boolean test(Entry aRef, Entry bRef) {
            return aRef.getQuality().isLessThan(bRef.getQuality());
        }
    }

    private static class IsNotBetter implements BiPredicate<Entry, Entry> {
        /// BORROW: `aRef`, `bRef`: valid during the call.
        @Override
        public boolean test(Entry aRef, Entry bRef) {
            return !bRef.getQuality().isLessThan(aRef.getQuality());
        }
    }

    /// ARENA: the same entries of `entries`; taken out here before `erase` releases them.
    private final _Treap<Entry> byPosition;
    /// ARENA: the same entries of `entries`; taken out here before `erase` releases them.
    private final _Treap<Entry> byQuality;
    /** Null for the faces that are not in the queue. */
    /// OWN: the elements belong to this object; released with it, or in `_BadTriangleQueue.erase`.
    private final _HandleMap<_DelaunayMeshFaceBase2, Entry> entries;

    public _BadTriangleQueue() {
        byPosition = new _Treap<>();
        byQuality = new _Treap<>();
        entries = new _HandleMap<>(() -> null);
    }

    public boolean empty() {
        return byQuality.isEmpty();
    }

    public void clear() {
        while (!empty())
            popFront();
    }

    /** Does nothing if the face was already in the queue. */
    public void insert(_DelaunayMeshFaceBase2 face, _DelaunayMeshSizeCriteria2.Quality quality) {
        if (entries.get(face) != null)
            return;

        /// OWN: handed to `entries`; released in `_BadTriangleQueue.erase`.
        Entry entry = new Entry(face, quality);
        entry.setPositionNode(byPosition.add(entry, new PositionLess()));
        /// ARENA: node of the treap `byPosition`; released by the treap.
        _Treap.Node<Entry> nextRef = byPosition.next(entry.getPositionNode());
        if (nextRef == null || quality.isLessThan(nextRef.getValue().getQuality()))
            entry.setQualityNode(byQuality.add(entry, new IsWorse()));
        else if (nextRef.getValue().getQuality().isLessThan(quality))
            entry.setQualityNode(byQuality.add(entry, new IsNotBetter()));
        else
            entry.setQualityNode(byQuality.addBefore(entry, nextRef.getValue().getQualityNode()));
        entries.set(face, entry);
    }

    /**
    Does nothing if the face is not in the queue. The vertices of the face must
    be the ones that it had when it was inserted.
    */
    public void erase(_DelaunayMeshFaceBase2 face) {
        /// OWN: entry of `entries` for this face; taken out; released at the end of this method.
        Entry entry = entries.get(face);
        if (entry == null)
            return;
        byPosition.remove(entry.getPositionNode());
        byQuality.remove(entry.getQualityNode());
        entries.set(face, null);
    }

    public _DelaunayMeshFaceBase2 front() {
        return byQuality.first().getValue().getFace();
    }

    public _DelaunayMeshSizeCriteria2.Quality frontQuality() {
        return byQuality.first().getValue().getQuality();
    }

    public void popFront() {
        _DelaunayMeshFaceBase2 face = front();
        erase(face);
    }
}

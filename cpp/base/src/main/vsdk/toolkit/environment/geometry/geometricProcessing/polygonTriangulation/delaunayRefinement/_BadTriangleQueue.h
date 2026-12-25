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

#ifndef CGAL_BAD_TRIANGLE_QUEUE_H
#define CGAL_BAD_TRIANGLE_QUEUE_H

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarPredicates.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/_Treap.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_HandleMap.h"

/**
 * Faces sorted by their quality, the worst one first. It is the priority queue of skinny triangles
 * that section [RUPP1995].6 proposes to find the smallest angle of the mesh, and the set
 * to_be_refined of the level of the faces (section [RINE2007].3.1).
 *
 * The result of the refinement depends on the order of the faces with the same quality, which is
 * not the one of their insertion. The articles do not define it. The place of a new face among them
 * depends on the next face by position, that is the first one whose vertices go after the ones of
 * the new face:
 * - if the next face has the same quality, the new one goes just before it;
 * - if the next face is worse, the new one goes before all of its equals;
 * - if the next face is better, or there is not any, it goes after all of them.
 */
template <class FaceHandle, class Quality>
class _BadTriangleQueue
{
public:
  _BadTriangleQueue() : entries(nullptr) {}
  _BadTriangleQueue(const _BadTriangleQueue&) = delete;
  _BadTriangleQueue& operator=(const _BadTriangleQueue&) = delete;

  ~_BadTriangleQueue() { clear(); }

  bool empty() const { return byQuality.isEmpty(); }

  void clear()
  {
    while(!empty())
      popFront();
  }

  // Does nothing if the face was already in the queue.
  void insert(const FaceHandle& face, const Quality& quality)
  {
    if(entries.get(face) != nullptr)
      return;

    /// OWN: handed to `entries`; deleted in `_BadTriangleQueue::erase`.
    Entry* entry = new Entry{face, quality, nullptr, nullptr};
    entry->positionNodeRef = byPosition.add(entry, PositionLess());
    /// ARENA: node of the treap `byPosition`; deleted by the treap.
    Node* nextRef = byPosition.next(entry->positionNodeRef);
    if(nextRef == nullptr || quality < nextRef->getValue()->quality)
      entry->qualityNodeRef = byQuality.add(entry, IsWorse());
    else if(nextRef->getValue()->quality < quality)
      entry->qualityNodeRef = byQuality.add(entry, IsNotBetter());
    else
      entry->qualityNodeRef = byQuality.addBefore(entry, nextRef->getValue()->qualityNodeRef);
    entries.get(face) = entry;
  }

  // Does nothing if the face is not in the queue. The vertices of the face must
  // be the ones that it had when it was inserted.
  void erase(const FaceHandle& face)
  {
    /// OWN: entry of `entries` for this face; taken out and deleted here.
    Entry* entry = entries.get(face);
    if(entry == nullptr)
      return;
    byPosition.remove(entry->positionNodeRef);
    byQuality.remove(entry->qualityNodeRef);
    entries.get(face) = nullptr;
    delete entry;
  }

  const FaceHandle& front() const { return byQuality.first()->getValue()->face; }
  const Quality& frontQuality() const { return byQuality.first()->getValue()->quality; }

  void popFront()
  {
    const FaceHandle face = front();
    erase(face);
  }

private:
  struct Entry;
  typedef typename _Treap<Entry*>::Node Node;

  struct Entry {
    FaceHandle face;
    Quality quality;
    /// ARENA: node of the treap `byPosition`; deleted by the treap.
    Node* positionNodeRef;
    /// ARENA: node of the treap `byQuality`; deleted by the treap.
    Node* qualityNodeRef;
  };

  class PositionLess {
  public:
    /// BORROW: `aRef`, `bRef`: valid during the call; never deleted here.
    bool operator()(const Entry* aRef, const Entry* bRef) const
    {
      for(int i = 0; i < 3; ++i) {
        const int order = _PlanarPredicates::compareXY(aRef->face->vertex(i)->point(),
                                                      bRef->face->vertex(i)->point());
        if(order != 0)
          return order < 0;
      }
      return false;
    }
  };

  class IsWorse {
  public:
    /// BORROW: `aRef`, `bRef`: valid during the call; never deleted here.
    bool operator()(const Entry* aRef, const Entry* bRef) const { return aRef->quality < bRef->quality; }
  };

  class IsNotBetter {
  public:
    /// BORROW: `aRef`, `bRef`: valid during the call; never deleted here.
    bool operator()(const Entry* aRef, const Entry* bRef) const { return !(bRef->quality < aRef->quality); }
  };

  /// ARENA: the same entries of `entries`; taken out here before `erase` deletes them.
  _Treap<Entry*> byPosition;
  /// ARENA: the same entries of `entries`; taken out here before `erase` deletes them.
  _Treap<Entry*> byQuality;
  // Null for the faces that are not in the queue.
  /// OWN: elements deleted in `_BadTriangleQueue::erase`, also called by `clear`.
  _HandleMap<FaceHandle, Entry*> entries;
};

#endif // CGAL_BAD_TRIANGLE_QUEUE_H

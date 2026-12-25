// Copyright (c) 2003,2004,2007-2010  INRIA Sophia-Antipolis (France).
// Copyright (c) 2014  GeometryFactory Sarl (France)
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org)
//
// $URL$
// $Id$
// SPDX-License-Identifier: LGPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s)     : Sylvain Pion

#ifndef CGAL_COMPACT_CONTAINER_H
#define CGAL_COMPACT_CONTAINER_H

#include <cstddef>
#include <cstdint>
#include <new>

#include "java/util/ArrayList.txx"

template <class T>
class _CompactContainer;

// Position of an element of a container. It is also the handle of the element,
// valid until the element is erased.
template <class T>
class _CompactContainerIterator
{
public:
  _CompactContainerIterator() : elementRef(nullptr) {}
  /// ARENA: `eRef`: place of a block of the `_CompactContainer`; valid until the element is erased.
  explicit _CompactContainerIterator(T* eRef) : elementRef(eRef) {}

  // Moves to the next element, or to the end of the container.
  _CompactContainerIterator& operator++()
  {
    typedef _CompactContainer<T> Container;

    while(true) {
      ++elementRef;
      switch(Container::type(elementRef)) {
      case Container::USED:
      case Container::START_END:
        return *this;
      case Container::BLOCK_BOUNDARY:
        elementRef = Container::cleanPointee(elementRef);
        break;
      case Container::FREE:
        break;
      }
    }
  }

  T& operator*() const { return *elementRef; }
  /// ARENA (return): place of a block of the `_CompactContainer`; valid until the element is
  /// erased.
  T* operator->() const { return elementRef; }

  // The order is the one in which the places of the elements were used for the
  // first time. It does not depend on their addresses.
  bool operator<(const _CompactContainerIterator& other) const
  {
    if(elementRef == nullptr || other.elementRef == nullptr)
      return elementRef == nullptr && other.elementRef != nullptr;
    return elementRef->getTimeStamp() < other.elementRef->getTimeStamp();
  }

  bool operator==(const _CompactContainerIterator& other) const { return elementRef == other.elementRef; }
  bool operator!=(const _CompactContainerIterator& other) const { return elementRef != other.elementRef; }

  // Can itself be used by the container to store its marks.
  /// ARENA (return): place of a block of the `_CompactContainer`; valid until the element is
  /// erased.
  void* forCompactContainer() const { return elementRef; }
  /// ARENA: `pRef`: place of a block of the `_CompactContainer`; valid until the element is erased.
  void forCompactContainer(void* pRef) { elementRef = static_cast<T*>(pRef); }

private:
  /// ARENA: place of a block of the `_CompactContainer`; valid until the element is erased.
  T* elementRef;
};

// Elements that never move, in blocks of increasing size. The places of the
// erased elements are the first ones to be used again.
//
// The elements have a pointer whose last two bits are always zero in the
// elements that are in use, available through forCompactContainer(), and a
// time stamp that belongs to the place: the container gives it when the place
// is used for the first time, and it is the same for all the elements that
// occupy the place. So the time stamps are consecutive numbers from zero.
template <class T>
class _CompactContainer
{
public:
  typedef _CompactContainerIterator<T> iterator;

  // Meaning of the last two bits of the pointer of each place, and of the rest
  // of the pointer.
  enum Type {
    USED = 0,           // the pointer belongs to the element
    BLOCK_BOUNDARY = 1, // next or previous block
    FREE = 2,           // next free place, or null
    START_END = 3       // null
  };

  _CompactContainer() { init(); }
  _CompactContainer(const _CompactContainer&) = delete;
  _CompactContainer& operator=(const _CompactContainer&) = delete;

  ~_CompactContainer() { clear(); }

  iterator begin()
  {
    if(empty())
      return end();
    iterator first(firstItemRef);
    return ++first;
  }

  iterator end() { return iterator(lastItemRef); }

  long size() const { return numberOfElements; }
  bool empty() const { return numberOfElements == 0; }

  // Constructs a new element in place.
  template <typename... Args>
  iterator emplace(Args&&... args)
  {
    if(freeListRef == nullptr)
      allocateNewBlock();

    /// BORROW: `freeListRef`; valid in this function; never deleted here.
    T* placeRef = freeListRef;
    freeListRef = cleanPointee(placeRef);
    const long stamp = placeRef->getTimeStamp();

    new (placeRef) T(static_cast<Args&&>(args)...);
    placeRef->setTimeStamp(stamp == UNUSED_PLACE ? placesUsed++ : stamp);
    ++numberOfElements;
    return iterator(placeRef);
  }

  void erase(iterator position)
  {
    /// BORROW: a member; valid in this function; never deleted here.
    T* placeRef = &*position;
    const long stamp = placeRef->getTimeStamp();
    placeRef->~T();
    placeRef->setTimeStamp(stamp);
    putOnFreeList(placeRef);
    --numberOfElements;
  }

  void clear()
  {
    for(long i = 0; i < blocks.size(); ++i) {
      const Block& block = blocks.get(i);
      /// ARENA: place of a block of this container; released in `_CompactContainer::clear`.
      for(T* placeRef = block.items + 1; placeRef != block.items + block.size + 1; ++placeRef) {
        if(type(placeRef) == USED)
          placeRef->~T();
      }
      ::operator delete(block.items);
    }
    init();
  }

  /// BORROW: `placeRef`: valid during the call; never deleted here.
  static Type type(const T* placeRef)
  {
    return static_cast<Type>(markedPointer(placeRef) & START_END);
  }

  // Pointer stored in a place, without its mark.
  /// BORROW: `placeRef`: valid during the call; never deleted here.
  /// ARENA (return): place of a block of this container; released in `_CompactContainer::clear`.
  static T* cleanPointee(const T* placeRef)
  {
    return reinterpret_cast<T*>(markedPointer(placeRef) & ~static_cast<std::uintptr_t>(START_END));
  }

private:
  static constexpr long UNUSED_PLACE = -1;
  static constexpr long FIRST_BLOCK_SIZE = 14;
  static constexpr long BLOCK_SIZE_INCREMENT = 16;

  // Block with a place before the first element and another one after the last
  // one, that mark its boundaries and are not included in its size.
  struct Block {
    /// OWN: memory of the block; released in `_CompactContainer::clear`, also called by the
    /// destructor.
    T* items;
    long size;
  };

  /// BORROW: `placeRef`: valid during the call; never deleted here.
  static std::uintptr_t markedPointer(const T* placeRef)
  {
    return reinterpret_cast<std::uintptr_t>(placeRef->forCompactContainer());
  }

  /// BORROW: `placeRef`, `pointerRef`: valid during the call; never deleted here.
  static void setType(T* placeRef, T* pointerRef, Type type)
  {
    placeRef->forCompactContainer(
      reinterpret_cast<void*>(reinterpret_cast<std::uintptr_t>(pointerRef) | type));
  }

  void init()
  {
    blocks.clear();
    blockSize = FIRST_BLOCK_SIZE;
    numberOfElements = 0;
    placesUsed = 0;
    freeListRef = nullptr;
    firstItemRef = nullptr;
    lastItemRef = nullptr;
  }

  /// ARENA: `placeRef`: place of a block of this container; released in `_CompactContainer::clear`.
  void putOnFreeList(T* placeRef)
  {
    setType(placeRef, freeListRef, FREE);
    freeListRef = placeRef;
  }

  void allocateNewBlock()
  {
    /// BORROW: result of `operator new`; valid in this function; never deleted here.
    T* itemsRef = static_cast<T*>(::operator new((blockSize + 2) * sizeof(T)));
    blocks.add(Block{itemsRef, blockSize});

    if(lastItemRef == nullptr) {
      firstItemRef = itemsRef;
      setType(firstItemRef, nullptr, START_END);
    }
    else {
      setType(lastItemRef, itemsRef, BLOCK_BOUNDARY);
      setType(itemsRef, lastItemRef, BLOCK_BOUNDARY);
    }
    lastItemRef = itemsRef + blockSize + 1;
    setType(lastItemRef, nullptr, START_END);

    // In reverse order, so that the order of insertion is the one of iteration.
    for(long i = blockSize; i >= 1; --i) {
      itemsRef[i].setTimeStamp(UNUSED_PLACE);
      putOnFreeList(itemsRef + i);
    }
    blockSize += BLOCK_SIZE_INCREMENT;
  }

  java::ArrayList<Block> blocks;
  long blockSize;
  long numberOfElements;
  long placesUsed;
  /// ARENA: first free place of the blocks, null when there is none; released with its block.
  T* freeListRef;
  /// ARENA: first place of the first block; released with its block.
  T* firstItemRef;
  /// ARENA: last place of the last block; released with its block.
  T* lastItemRef;
};

#endif // CGAL_COMPACT_CONTAINER_H

#ifndef __TREE_SET_TXX__
#define __TREE_SET_TXX__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "java/util/TreeSet.h"
#include "java/util/Comparator.h"

template <class T>
TreeSet<T>::TreeSet()
{
}

template <class T>
TreeSet<T>::TreeSet(const TreeSet<T> &other) : Set<T>(), map(other.map)
{
}

template <class T>
TreeSet<T>::~TreeSet()
{
}

template <class T>
TreeSet<T> &
TreeSet<T>::operator=(const TreeSet<T> &other)
{
    map = other.map;
    return *this;
}

/// ARENA: `nodeRef`: entry of the map of a set. Return: inside it.
template <class T>
const T &
TreeSet<T>::elementOf(const _TreeMapNode *nodeRef)
{
    return ((const _TreeMapEntry<T, BOOLEAN> *)nodeRef)->getKey();
}

template <class T>
void
TreeSet<T>::clear()
{
    map.clear();
}

template <class T>
long
TreeSet<T>::size() const
{
    return map.size();
}

template <class T>
BOOLEAN
TreeSet<T>::isEmpty() const
{
    return map.isEmpty();
}

template <class T>
BOOLEAN
TreeSet<T>::contains(const T &element) const
{
    return map.containsKey(element);
}

template <class T>
BOOLEAN
TreeSet<T>::add(const T &element)
{
    return map.putIfAbsent(element, TRUE) == NULL;
}

template <class T>
void
TreeSet<T>::_addLast(const T &element)
{
    map._addLast(element, TRUE);
}

template <class T>
BOOLEAN
TreeSet<T>::remove(const T &element)
{
    return map.remove(element).isPresent();
}

template <class T>
ArrayList<T>
TreeSet<T>::toArray() const
{
    ArrayList<T> elements;
    elements.ensureCapacity(map.size());
    /// ARENA: entry of the map; valid in this function.
    const _TreeMapNode *nodeRef = map._getTree().getFirst();
    while ( nodeRef != NULL ) {
        elements.add(elementOf(nodeRef));
        nodeRef = _RedBlackTree::getFollowing(nodeRef);
    }
    return elements;
}

template <class T>
BOOLEAN
TreeSet<T>::equals(const TreeSet<T> &other) const
{
    if ( map.size() != other.map.size() ) {
        return FALSE;
    }
    /// ARENA: entries of the maps in the same place of their order; valid in this function.
    const _TreeMapNode *aRef = map._getTree().getFirst();
    /// ARENA: as `aRef`.
    const _TreeMapNode *bRef = other.map._getTree().getFirst();
    while ( aRef != NULL ) {
        if ( _naturalOrderLess(elementOf(aRef), elementOf(bRef)) ||
             _naturalOrderLess(elementOf(bRef), elementOf(aRef)) ) {
            return FALSE;
        }
        aRef = _RedBlackTree::getFollowing(aRef);
        bRef = _RedBlackTree::getFollowing(bRef);
    }
    return TRUE;
}

/// BORROW: `setRef`: valid during the call; never deleted here.
template <class T>
long
TreeSet<T>::iteratorSize(const void *setRef)
{
    return ((const TreeSet<T> *)setRef)->size();
}

/// ARENA: `placeRef`: entry of the map of the set.
template <class T>
const T &
TreeSet<T>::iteratorNext(const void *&placeRef)
{
    /// ARENA: as `placeRef`.
    const _TreeMapNode *nodeRef = (const _TreeMapNode *)placeRef;
    placeRef = _RedBlackTree::getFollowing(nodeRef);
    return elementOf(nodeRef);
}

template <class T>
Iterator<T>
TreeSet<T>::iterator() const
{
    // The elements in order, through the links of the tree
    return _CollectionIterator<T>(this, iteratorSize, map._getTree().getFirst(), iteratorNext);
}

template <class T>
const T &
TreeSet<T>::first() const
{
    if ( map.isEmpty() ) {
        throw NoSuchElementException();
    }
    return elementOf(map._getTree().getFirst());
}

template <class T>
const T &
TreeSet<T>::last() const
{
    if ( map.isEmpty() ) {
        throw NoSuchElementException();
    }
    return elementOf(map._getTree().getLast());
}

#endif

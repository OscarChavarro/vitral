#ifndef __TREE_SET__
#define __TREE_SET__

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/Set.h"
#include "java/util/TreeMap.h"
#include "java/util/ArrayList.h"
#include "java/util/Iterator.h"
#include "java/util/NoSuchElementException.h"

/**
Emulation of `java.util.TreeSet`: the keys of a `TreeMap`, sorted with their
natural order (`compareTo`, or `operator<` for the primitive types), and
`iterator()` gives them in that order.
*/
template <class T>
class TreeSet: public Set<T> {
  private:
    TreeMap<T, BOOLEAN> map;

    /// ARENA: `nodeRef`: entry of the map of a set.
    static const T &elementOf(const _TreeMapNode *nodeRef);
    // The functions of `iterator()`
    /// BORROW: `setRef`: valid during the call; never deleted here.
    static long iteratorSize(const void *setRef);
    /// ARENA: `placeRef`: entry of the map of the set.
    static const T &iteratorNext(const void *&placeRef);

  public:
    TreeSet();
    TreeSet(const TreeSet &other);
    ~TreeSet();

    TreeSet &operator=(const TreeSet &other);

    void clear();
    long size() const;
    BOOLEAN isEmpty() const;
    BOOLEAN contains(const T &element) const;
    ArrayList<T> toArray() const;

    /**
    @return true if the element was not present before
    */
    BOOLEAN add(const T &element);

    /**
    @return true if the element was present
    */
    BOOLEAN remove(const T &element);

    /**
    @return true if both sets have the same elements (Java `Set.equals`)
    */
    BOOLEAN equals(const TreeSet &other) const;

    /**
    As Java `TreeSet.iterator`: the elements in ascending order.
    */
    Iterator<T> iterator() const;

    /**
    @throws NoSuchElementException when the set is empty
    */
    const T &first() const;

    /**
    @throws NoSuchElementException when the set is empty
    */
    const T &last() const;

    /**
    Adds an element that is greater than all the other ones, without comparing
    it (internal to `TreeMap`).
    */
    void _addLast(const T &element);
};

#include "java/util/TreeSet.txx"

#endif

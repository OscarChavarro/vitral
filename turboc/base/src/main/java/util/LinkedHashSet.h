#ifndef __LINKED_HASH_SET__
#define __LINKED_HASH_SET__

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "java/util/Set.h"
#include "java/util/Objects.h"
#include "java/util/_LinkedHashIterator.h"
#include "java/util/_LinkedHashTable.h"

/**
Emulation of `java.util.LinkedHashSet`: a hash table whose elements are given
in the order in which they were first added; adding an element that is present
does not change its place. The class of an element must declare `vsdkEquals`
and `vsdkHashCode`, as in `HashMap`. An element does not move while it is in
the set.

C++ port note: legacy compilers have no member templates, so `addAll` and
`containsAll` take only another set.
*/
template <class E>
class LinkedHashSet: public Set<E> {
  private:
    _LinkedHashTable<E, BOOLEAN> table;

  public:
    LinkedHashSet(): table() {}

    /**
    @throws IllegalArgumentException when `initialCapacity` is negative
    */
    explicit LinkedHashSet(long initialCapacity): table(initialCapacity) {}

    LinkedHashSet(const LinkedHashSet<E> &other): Set<E>(), table(other.table) {}

    ~LinkedHashSet() {}

    LinkedHashSet<E> &operator=(const LinkedHashSet<E> &other)
    {
        table = other.table;
        return *this;
    }

    /**
    As Java, the table keeps its capacity.
    */
    void clear() { table.clear(); }
    long size() const { return table.size(); }
    BOOLEAN isEmpty() const { return table.size() == 0; }

    BOOLEAN contains(const E &element) const { return table.find(element) != NULL; }
    ArrayList<E> toArray() const;

    /**
    @return true when all the elements of the other set are in this one
    */
    BOOLEAN containsAll(const LinkedHashSet<E> &other) const;

    /**
    @return true if the element was not present before
    */
    BOOLEAN add(const E &element);

    /**
    @return true if this set changed
    */
    BOOLEAN addAll(const LinkedHashSet<E> &other);

    /**
    @return true if the element was present
    */
    BOOLEAN remove(const E &element) { return table.remove(element); }

    /**
    As Java `LinkedHashSet.iterator`: the elements in the order of insertion.
    */
    _LinkedKeyIterator<E, BOOLEAN> iterator() const
    {
        return _LinkedKeyIterator<E, BOOLEAN>(table);
    }

    /**
    As Java `Set.equals`: the same elements, in any order.
    */
    BOOLEAN equals(const LinkedHashSet<E> &other) const
    {
        return size() == other.size() && containsAll(other);
    }

    /**
    As Java `Set.hashCode`: the sum of the ones of the elements.
    @return a number of 32 bits (see `Objects`)
    */
    long hashCode() const;
};

#include "java/util/LinkedHashSet.txx"

#endif

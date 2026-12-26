#ifndef __HASH_SET__
#define __HASH_SET__

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"
#include "java/util/Objects.h"
#include "java/util/Set.h"
#include "java/util/_HashSetIterator.h"

/**
Emulation of `java.util.HashSet`: the keys of a `HashMap`, with its equality and
its order of iteration, which is the one of a Java program when the hash of the
elements does not come from their address. The class of an element must declare
`vsdkEquals` and `vsdkHashCode`, as in `HashMap`.

C++ port note: legacy compilers have no member templates, so `addAll`,
`containsAll` and the copy take only another set or an `ArrayList`.
*/
template <class E>
class HashSet: public Set<E> {
  private:
    HashMap<E, BOOLEAN> map;

    static long
    capacityFor(long count)
    {
        const long capacity = (long)((float)count / 0.75F) + 1;
        return capacity > 16 ? capacity : 16;
    }

  public:
    HashSet(): map() {}

    /**
    @throws IllegalArgumentException when `initialCapacity` is negative
    */
    explicit HashSet(long initialCapacity): map(initialCapacity) {}

    /**
    As Java `HashSet(Collection)`.
    */
    explicit HashSet(const ArrayList<E> &collection): map(capacityFor(collection.size()))
    {
        addAll(collection);
    }

    HashSet(const HashSet<E> &other): Set<E>(), map(other.map) {}

    ~HashSet() {}

    HashSet<E> &operator=(const HashSet<E> &other)
    {
        map = other.map;
        return *this;
    }

    /**
    As Java, the table keeps its capacity.
    */
    void clear() { map.clear(); }
    long size() const { return map.size(); }
    BOOLEAN isEmpty() const { return map.isEmpty(); }
    BOOLEAN contains(const E &element) const { return map.containsKey(element); }

    /**
    @return true if the element was not present before
    */
    BOOLEAN
    add(const E &element)
    {
        const BOOLEAN present = TRUE;
        return !map.put(element, present).isPresent();
    }

    /**
    @return true if the element was present
    */
    BOOLEAN remove(const E &element) { return map.remove(element).isPresent(); }
    ArrayList<E> toArray() const { return map.keySet(); }

    /**
    @return true if this set changed
    */
    BOOLEAN
    addAll(const ArrayList<E> &collection)
    {
        const long previousSize = size();
        for ( long i = 0; i < collection.size(); i++ ) {
            add(collection.get(i));
        }
        return size() != previousSize;
    }

    BOOLEAN addAll(const HashSet<E> &other) { return addAll(other.toArray()); }

    /**
    @return true when all the elements of the list are in this set
    */
    BOOLEAN
    containsAll(const ArrayList<E> &collection) const
    {
        for ( long i = 0; i < collection.size(); i++ ) {
            if ( !contains(collection.get(i)) ) {
                return FALSE;
            }
        }
        return TRUE;
    }

    BOOLEAN containsAll(const HashSet<E> &other) const { return containsAll(other.toArray()); }

    _HashSetIterator<E> iterator() const { return _HashSetIterator<E>(map); }

    /**
    As Java `Set.equals`: the same elements, in any order.
    */
    BOOLEAN equals(const HashSet<E> &other) const { return size() == other.size() && containsAll(other); }

    /**
    As Java `Set.hashCode`: the sum of the ones of the elements.
    @return a number of 32 bits (see `Objects`)
    */
    long
    hashCode() const
    {
        unsigned long hash = 0;
        _HashSetIterator<E> elements(map);
        while ( elements.hasNext() ) {
            hash = (hash + (unsigned long)Objects<E>::hashCode(elements.next())) & 0xFFFFFFFFUL;
        }
        return vsdkJavaInt(hash);
    }
};

#endif

#ifndef __JAVA_LINKED_HASH_SET__
#define __JAVA_LINKED_HASH_SET__

#include "java/util/ArrayList.txx"
#include "java/util/Objects.h"
#include "java/util/Set.h"
#include "java/util/_LinkedHashTable.h"
#include "java/util/_LinkedHashView.h"

namespace java {

/**
Emulation of `java.util.LinkedHashSet`: a hash table whose elements are given
in the order in which they were first added; adding an element that is present
does not change its place. The class of an element must have `equals` and
`hashCode`, as in `HashMap`. An element does not move while it is in the set.
*/
template <class E>
class LinkedHashSet final: public Set<E> {
  private:
    _LinkedHashTable<E, bool> table;

  public:
    LinkedHashSet(): table(16) {}

    /**
    @throws IllegalArgumentException when `initialCapacity` is negative
    */
    explicit LinkedHashSet(long initialCapacity): table(initialCapacity) {}

    /**
    As Java, the table keeps its capacity.
    */
    void clear() override { table.clear(); }
    long size() const override { return table.size(); }
    bool isEmpty() const override { return table.size() == 0; }

    bool contains(const E &element) const override { return table.find(element) != nullptr; }

    /**
    @param collection any collection with an `iterator()`
    @return true when all its elements are in this set
    */
    template <class C>
    bool
    containsAll(const C &collection) const
    {
        auto iterator = collection.iterator();
        while ( iterator.hasNext() ) {
            if ( !contains(iterator.next()) ) {
                return false;
            }
        }
        return true;
    }

    /**
    @return true if the element was not present before
    */
    bool
    add(const E &element) override
    {
        bool isNew = false;
        table.findOrAdd(element, false, isNew);
        return isNew;
    }

    /**
    @param collection any collection with an `iterator()`
    @return true if this set changed
    */
    template <class C>
    bool
    addAll(const C &collection)
    {
        const long previousSize = size();
        auto iterator = collection.iterator();
        while ( iterator.hasNext() ) {
            add(iterator.next());
        }
        return size() != previousSize;
    }

    /**
    @return true if the element was present
    */
    bool remove(const E &element) override { return table.remove(element); }

    /**
    As Java `LinkedHashSet.iterator`: the elements in the order of insertion.
    */
    _LinkedHashIterator<E, bool, _LinkedHashKeyOf<E, bool>>
    iterator() const
    {
        return _LinkedHashIterator<E, bool, _LinkedHashKeyOf<E, bool>>(table);
    }

    ArrayList<E>
    toArray() const override
    {
        ArrayList<E> elements(size());
        auto element = iterator();
        while ( element.hasNext() ) {
            elements.add(element.next());
        }
        return elements;
    }

    /**
    As Java `Set.equals`: the same elements, in any order.
    */
    bool
    equals(const LinkedHashSet &other) const
    {
        return size() == other.size() && containsAll(other);
    }

    /**
    As Java `Set.hashCode`: the sum of the ones of the elements.
    */
    int
    hashCode() const
    {
        unsigned int hash = 0;
        auto elements = iterator();
        while ( elements.hasNext() ) {
            hash += static_cast<unsigned int>(Objects::hashCode(elements.next()));
        }
        return static_cast<int>(hash);
    }
};

}

#endif

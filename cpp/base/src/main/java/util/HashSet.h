#ifndef __JAVA_HASH_SET__
#define __JAVA_HASH_SET__

#include "java/util/ArrayList.txx"
#include "java/util/HashMap.h"
#include "java/util/Objects.h"
#include "java/util/Set.h"
#include "java/util/_HashSetIterator.h"

namespace java {

/**
Emulation of `java.util.HashSet`: the keys of a `HashMap`, with its equality and
its order of iteration, which is the one of a Java program when the hash of the
elements does not come from their address.
*/
template <class E>
class HashSet final: public Set<E> {
  private:
    HashMap<E, bool> map;

    static long
    capacityFor(long count)
    {
        const long capacity = static_cast<long>(static_cast<float>(count) / 0.75F) + 1;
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
    @param collection any collection with an `iterator()` and a `size()`
    */
    template <class C, class I = decltype((static_cast<const C *>(nullptr))->iterator())>
    explicit HashSet(const C &collection): map(capacityFor(collection.size()))
    {
        addAll(collection);
    }

    /**
    As Java, the table keeps its capacity.
    */
    void clear() override { map.clear(); }
    long size() const override { return map.size(); }
    bool isEmpty() const override { return map.isEmpty(); }
    bool contains(const E &element) const override { return map.containsKey(element); }
    bool add(const E &element) override { return !map.put(element, true).isPresent(); }
    bool remove(const E &element) override { return map.remove(element).isPresent(); }
    ArrayList<E> toArray() const override { return map.keySet(); }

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

    _HashSetIterator<E> iterator() const { return _HashSetIterator<E>(map); }

    /**
    As Java `Set.equals`: the same elements, in any order.
    */
    bool equals(const HashSet &other) const { return size() == other.size() && containsAll(other); }

    /**
    As Java `Set.hashCode`: the sum of the ones of the elements.
    */
    int
    hashCode() const
    {
        unsigned int hash = 0;
        _HashSetIterator<E> elements = iterator();
        while ( elements.hasNext() ) {
            hash += static_cast<unsigned int>(Objects::hashCode(elements.next()));
        }
        return static_cast<int>(hash);
    }
};

}

#endif
